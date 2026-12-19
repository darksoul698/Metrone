#!/usr/bin/env python3
"""Testes do gerador .xex-por-ROM: TitleID estavel, idempotencia, dry-run."""
import json, struct, subprocess, sys, tempfile, unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent.parent / "tools"))
from gerar_rom_xex import (assign_title_id, clean_name, game_folder_name,
                           patch_title_id, read_title_id,
                           system_folder_name)


def fake_xex(title_id=0x4D54524F):
    # XEX2 minimo: 1 optional header (execution info) + security info.
    security_offset = 0x30
    header_size = 0x400
    data = bytearray(header_size + 16)
    struct.pack_into(">4sIIIII", data, 0, b"XEX2", 1, header_size, 0,
                     security_offset, 1)
    exec_offset = 0x200
    struct.pack_into(">II", data, 0x18, 0x00040006, exec_offset)
    struct.pack_into(">IIIIBBBBI", data, exec_offset,
                     0, 0x10000001, 0, title_id, 0, 0, 1, 1, 0)
    return bytes(data)


class TestTitleId(unittest.TestCase):
    def test_stable_and_collision_free(self):
        table = {}
        a = assign_title_id("snes", "Super Mario World", table)
        self.assertEqual(a, assign_title_id("snes", "Super Mario World", table))
        self.assertEqual(a >> 16, 0x4D54)
        ids = {assign_title_id("snes", f"Jogo {i}", table) for i in range(300)}
        self.assertEqual(len(ids), 300)

    def test_clean_name(self):
        self.assertEqual(clean_name("Super Mario World (USA) [!]"),
                         "Super Mario World")

    def test_pasta_um_componente_sem_barra(self):
        # Display com barra nao aninha pasta (bug 2026-12-19).
        self.assertEqual(system_folder_name("Megadrive / Genesis"),
                         "Megadrive")
        self.assertEqual(
            system_folder_name("Super Nintendo / Super Famicom"),
            "Super Nintendo")
        self.assertEqual(system_folder_name("Mega Drive"), "Mega Drive")
        self.assertEqual(system_folder_name("M.A.M.E."), "M.A.M.E")
        self.assertEqual(game_folder_name("Jogo:  Teste."), "Jogo- Teste")

    def test_patch_roundtrip(self):
        patched = patch_title_id(fake_xex(), 0x4D54ABCD)
        self.assertEqual(read_title_id(patched), 0x4D54ABCD)


class TestGenerator(unittest.TestCase):
    def run_gen(self, tmp, *extra):
        return subprocess.run(
            [sys.executable, str(Path(__file__).parent.parent /
                                 "tools/gerar_rom_xex.py"),
             "--roms", str(tmp / "roms"), "--out", str(tmp / "Retro"),
             "--stub", str(tmp / "stub.xex"), "--sem-baixar", *extra],
            capture_output=True, text=True)

    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())
        (self.tmp / "roms/snes").mkdir(parents=True)
        (self.tmp / "roms/snes/Jogo Teste (USA).sfc").write_bytes(b"rom")
        (self.tmp / "stub.xex").write_bytes(fake_xex())

    def test_dry_run_writes_nothing(self):
        r = self.run_gen(self.tmp, "--dry-run")
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertFalse((self.tmp / "Retro").exists())

    def test_idempotent_and_preserves_edits(self):
        self.assertEqual(self.run_gen(self.tmp).returncode, 0)
        dest = self.tmp / "Retro/Super Nintendo/Jogo Teste"
        self.assertFalse((self.tmp / "Retro/Super Nintendo ").exists())
        txt = (dest / "rom.txt").read_text()
        self.assertIn("titleid=4D54", txt)
        self.assertIn(r"rom=Hdd1:\Apps\Salvia360\roms\snes\Jogo Teste (USA).sfc", txt)
        tid = read_title_id((dest / "default.xex").read_bytes())
        (dest / "rom.txt").write_text(txt.replace("patch=", "patch=traducao.ips"))
        self.assertEqual(self.run_gen(self.tmp).returncode, 0)
        self.assertIn("patch=traducao.ips", (dest / "rom.txt").read_text())
        self.assertEqual(tid, read_title_id((dest / "default.xex").read_bytes()))
        table = json.loads((self.tmp / "Retro/titleids.json").read_text())
        self.assertEqual(list(table.values()), [f"{tid:08X}"])


    def test_rom_txt_contrato_autoboot(self):
        # Stub abre solto de qualquer dash: rom.txt carrega runner,
        # retorno e melhorias do Modal Y pre-gravadas.
        import gerar_rom_xex as g
        game = dict(system="psx", clean="Jogo PS1",
                    rom_file=Path("Jogo PS1.cue"), core="pcsxr-360.xex",
                    core_override=False)
        txt = g.rom_txt(game, 0x4D541234, r"Usb0:\roms", r"Usb0:\Salvia",
                        r"Hdd1:\Apps\Salvia360", r"Hdd1:\Apps\Series360\default.xex")
        self.assertIn(r"runner=Hdd1:\Apps\Salvia360\pcsxr-360.xex", txt)
        self.assertIn(r"retorno=Hdd1:\Apps\Series360\default.xex", txt)
        self.assertIn("modo=autoboot", txt)
        self.assertIn("shader=2", txt)  # PS1: upscale
        self.assertIn("atalho_opcoes=select+y", txt)
        game["system"] = "n64"; game["core"] = "xbox64.xex"; game["rom_file"] = Path("Jogo.z64")
        txt = g.rom_txt(game, 0x4D541235, r"Usb0:\roms", r"Usb0:\Salvia")
        self.assertIn(r"runner=Hdd1:\Apps\Salvia360\xbox64.xex", txt)
        game["system"] = "snes"; game["core"] = "Snes9x.xex"; game["rom_file"] = Path("Jogo.sfc")
        txt = g.rom_txt(game, 0x4D541236, r"Usb0:\roms", r"Usb0:\Salvia")
        self.assertIn(r"runner=Hdd1:\Apps\Salvia360\Snes9x.xex", txt)

if __name__ == "__main__":
    unittest.main()


class TestSeries360(unittest.TestCase):
    def test_merge_colecoes_preserva_e_nao_duplica(self):
        from gerar_rom_xex import merge_colecoes
        old = "#0 Favoritos\nHdd1:\\Games\\X\\default.xex\n#1000 Minha\nUsb0:\\A\\default.xex\n"
        out = merge_colecoes(old, {"Retrogames": [r"Usb0:\Retro\SNES\Jogo\default.xex"]})
        self.assertIn("#0 Favoritos", out)
        self.assertIn("#1001 Retrogames", out)
        out2 = merge_colecoes(out, {"Retrogames": [r"Usb0:\Retro\SNES\Jogo\default.xex"]})
        self.assertEqual(out, out2)

    def test_s3art_roundtrip_e_tamanhos(self):
        import s3art
        from PIL import Image
        img = Image.new("RGB", (100, 80), (200, 40, 40))
        capa = s3art.capa_bin(img)
        self.assertEqual(len(capa), 127208)
        self.assertEqual(s3art.parse_header(capa), (b"S3DV", 424, 600))
        fundo = s3art.fundo_bin(img)
        self.assertEqual(len(fundo), 460808)
        self.assertEqual(s3art.parse_header(fundo), (b"S3DB", 1280, 720))
        dec = s3art.decode_dxt1(capa[8:], 424, 600)
        r, g, b = dec.getpixel((10, 10))
        self.assertGreater(r, 150); self.assertLess(g, 90)

    def test_series360_pacote_e_backup(self):
        tmp = Path(tempfile.mkdtemp())
        (tmp / "roms/snes").mkdir(parents=True)
        (tmp / "roms/snes/Jogo Teste (USA).sfc").write_bytes(b"rom")
        (tmp / "stub.xex").write_bytes(fake_xex())
        s360 = tmp / "Series360"; s360.mkdir()
        (s360 / "colecoes.txt").write_text("#0 Favoritos\nHdd1:\\X\\default.xex\n")
        cmd = [sys.executable, str(Path(__file__).parent.parent / "tools/gerar_rom_xex.py"),
               "--roms", str(tmp / "roms"), "--out", str(tmp / "Retro"),
               "--stub", str(tmp / "stub.xex"), "--series360-dir", str(s360)]
        r = subprocess.run(cmd, capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stderr)
        capas = list((s360 / "capas").glob("*.bin"))
        self.assertEqual(len(capas), 1)
        self.assertEqual(capas[0].stat().st_size, 127208)
        self.assertTrue((s360 / "colecoes.txt.bak").exists())
        self.assertIn("Retrogames", (s360 / "colecoes.txt").read_text())
        self.assertIn("UPDATE ContentItems", (s360 / "descricoes-aurora.sql").read_text())
        # segunda rodada: sem duplicar colecao
        before = (s360 / "colecoes.txt").read_text()
        self.assertEqual(subprocess.run(cmd, capture_output=True, text=True).returncode, 0)
        self.assertEqual(before, (s360 / "colecoes.txt").read_text())


class TestPastasReais(unittest.TestCase):
    def test_genesis_maiusculo_e_ips_ao_lado(self):
        import tempfile
        import gerar_rom_xex as g
        with tempfile.TemporaryDirectory() as td:
            roms = Path(td) / "roms"
            (roms / "Genesis").mkdir(parents=True)
            (roms / "Genesis" / "Vectorman (USA).md").write_bytes(b"x")
            (roms / "snes").mkdir()
            (roms / "snes" / "Jogo RPG (USA).sfc").write_bytes(b"x")
            (roms / "snes" / "Jogo RPG BR - V.1.0.ips").write_bytes(b"PATCH")
            games = g.plan(roms, {})
            by_sys = {x["system"]: x for x in games}
            self.assertEqual(by_sys["genesis"]["core"], "Genesis-Plus-GX.xex")
            self.assertEqual(by_sys["genesis"]["folder"], "Genesis")
            txt = g.rom_txt(by_sys["genesis"], 0x4D540001,
                            r"Hdd1:\Apps\Salvia360\roms", r"Hdd1:\Apps\Salvia360")
            self.assertIn(r"rom=Hdd1:\Apps\Salvia360\roms\Genesis\Vectorman (USA).md", txt)
            self.assertIn(r"runner=Hdd1:\Apps\Salvia360\Genesis-Plus-GX.xex", txt)
            self.assertEqual(by_sys["snes"]["patch"], "Jogo RPG BR - V.1.0.ips")
            txt = g.rom_txt(by_sys["snes"], 0x4D540002,
                            r"Hdd1:\Apps\Salvia360\roms", r"Hdd1:\Apps\Salvia360")
            self.assertIn(r"patch=Hdd1:\Apps\Salvia360\roms\snes\Jogo RPG BR - V.1.0.ips", txt)
            self.assertIn(r"runner=Hdd1:\Apps\Salvia360\Snes9x.xex", txt)
