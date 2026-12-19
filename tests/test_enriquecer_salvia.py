#!/usr/bin/env python3
"""Testes do enriquecedor Salvia (fixtures sinteticas, sem ROM real)."""
import binascii, json, sys, tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent.parent / "tools"))
import enriquecer_salvia as enr

ROM_BYTES = b"METRONE-TEST-ROM" * 64
CRC = f"{binascii.crc32(ROM_BYTES) & 0xFFFFFFFF:08X}"


def make_tree(root):
    roms = root / "roms" / "snes"
    roms.mkdir(parents=True)
    (roms / "Jogo Teste (USA).sfc").write_bytes(ROM_BYTES)
    (roms / "Jogo Teste (USA).txt").write_text("Sinopse de teste.\n")
    (roms / "Outro Jogo (Japan).sfc").write_bytes(b"outra" * 32)
    dats = root / "dats"
    dats.mkdir()
    (dats / "genre.dat").write_text(
        'clrmamepro ( name "SNES" )\n'
        f'game ( comment "Jogo Teste (USA)" genre "Platform" '
        f'rom ( crc {CRC} ) )\n')
    (dats / "dev.dat").write_text(
        f'game ( name "Jogo Teste (USA)" developer "Studio Teste" '
        f'releaseyear "1994" rom ( name "x.sfc" crc {CRC} ) )\n')
    patches = root / "patches.json"
    patches.write_text(json.dumps([
        {"sistema": "snes", "crc": CRC, "titulo": "Jogo Teste PT-BR",
         "idioma": "pt-BR", "patch": "patches/teste.bps", "formato": "bps",
         "fonte": "exemplo"},
        {"sistema": "snes", "crc": "", "titulo": "Sem CRC nao casa",
         "patch": "patches/x.ips", "formato": "ips"},
    ]))
    return root / "roms", dats, patches


def test_scan_crc_e_fila():
    with tempfile.TemporaryDirectory() as td:
        roms, dats, patches = make_tree(Path(td))
        fila = enr.scan(roms, enr.load_dats(dats),
                        enr.load_patch_catalog(patches), None)
        assert len(fila) == 2
        jogo = next(i for i in fila if i["nome"] == "Jogo Teste")
        assert jogo["crc32"] == CRC and jogo["identificado"]
        assert jogo["metadados"]["genre"] == "Platform"
        assert jogo["metadados"]["developer"] == "Studio Teste"
        assert len(jogo["traducoes"]) == 1  # sem CRC nao casou
        outro = next(i for i in fila if i["nome"] == "Outro Jogo")
        assert not outro["identificado"] and not outro["traducoes"]
        assert "Jogo Teste" in enr.fila_txt(fila)


def test_aplicar_e_cfg():
    with tempfile.TemporaryDirectory() as td:
        root = Path(td)
        roms, dats, patches = make_tree(root)
        out = root / "out"
        assert enr.main(["--roms", str(roms), "--out", str(out),
                         "--dats", str(dats), "--patches", str(patches), "--sem-baixar"]) == 0
        fila = json.loads((out / "fila.json").read_text())
        fila[0]["aprovado"] = True
        (out / "fila.json").write_text(json.dumps(fila))
        tids = {"snes/jogo teste": "4D540001", "snes/outro jogo": "4D540002"}
        (root / "titleids.json").write_text(json.dumps(tids))
        assert enr.main(["--roms", str(roms), "--out", str(out), "--aplicar",
                         "--titleids", str(root / "titleids.json")]) == 0
        capa = out / "series360" / "capas" / "4D540001.bin"
        if fila[0]["nome"] == "Jogo Teste":
            assert capa.exists() and capa.stat().st_size == 127208
            assert (out / "series360" / "descricoes" / "4D540001.txt").exists()
        # salvia.cfg: edita preservando, com backup
        cfg = root / "salvia.cfg"
        cfg.write_text("animBG=yes\nmidiEnabled=no\n")
        assert enr.main(["--roms", str(roms), "--out", str(out),
                         "--salvia-cfg", str(cfg),
                         "--cfg", "midiEnabled=yes",
                         "--cfg", "enableAchievements=yes"]) == 0
        text = cfg.read_text()
        assert "animBG=yes" in text and "midiEnabled=yes" in text
        assert "enableAchievements=yes" in text
        assert Path(str(cfg) + ".bak").exists()


def test_headers_sinteticos():
    import binascii as bz
    with tempfile.TemporaryDirectory() as td:
        root = Path(td)
        # NES iNES: CRC do DAT e sem o header de 16 B.
        body = b"\x00" * 32768
        nes = root / "qualquer-nome.nes"
        nes.write_bytes(b"NES\x1a\x02\x01\x00\x00" + b"\0" * 8 + body)
        crc_body = f"{bz.crc32(body) & 0xFFFFFFFF:08X}"
        ident = enr.identify("nes", nes, {crc_body: {"name": "Jogo NES (USA)"}})
        assert ident["header"]["formato"] == "iNES"
        assert ident["confianca"] == "dat-crc"
        # SNES LoROM com header copiador de 512 B + checksum valido.
        rom = bytearray(0x8000)
        rom[0x7FC0:0x7FC0 + 21] = b"JOGO SNES TESTE      "[:21]
        rom[0x7FD9] = 1   # regiao
        rom[0x7FDB] = 2   # revisao
        rom[0x7FDC:0x7FE0] = (0x1234).to_bytes(2, "little") + \
            (0x1234 ^ 0xFFFF).to_bytes(2, "little")
        snes = root / "renomeado.sfc"
        snes.write_bytes(b"\0" * 512 + bytes(rom))
        ident = enr.identify("snes", snes, {})
        assert ident["header"]["titulo_interno"].startswith("JOGO SNES")
        assert ident["header"]["offset_dados"] == 512
        assert ident["header"]["revisao"] == 2
        # Mega Drive: titulo + serial internos; CRC nao casa mas
        # serial casa -> aviso de patcheada/variante.
        md = bytearray(0x10000)
        md[0x100:0x110] = b"SEGA MEGA DRIVE "
        md[0x150:0x150 + 11] = b"JOGO MD TES"
        md[0x180:0x18E] = b"GM 00001051-00"
        md_path = root / "x.bin"; md_path.write_bytes(bytes(md))
        dats = {"DEADBEEF": {"name": "Jogo MD (USA) (Rev 1)",
                             "serial": "00001051"}}
        ident = enr.identify("genesis", md_path, dats,
                             enr.dats_by_serial(dats))
        assert ident["header"]["titulo_interno"].startswith("JOGO MD")
        assert "patcheada" in ident["confianca"]
        # GBA: titulo + codigo interno.
        gba = bytearray(0x1000)
        gba[0xA0:0xAC] = b"JOGO GBA    "
        gba[0xAC:0xB0] = b"AGTE"
        gba_path = root / "y.gba"; gba_path.write_bytes(bytes(gba))
        ident = enr.identify("gba", gba_path, {})
        assert ident["header"]["serial"] == "AGTE"
        assert ident["confianca"] == "sem-dat"  # homebrew/desconhecido


if __name__ == "__main__":
    test_scan_crc_e_fila()
    test_aplicar_e_cfg()
    test_headers_sinteticos()
    print("test_enriquecer_salvia: OK")
