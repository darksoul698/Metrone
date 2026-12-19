#!/usr/bin/env python3
"""Enriquecedor da biblioteca Salvia (PC, offline-first).

Varre roms/<sistema>/, identifica cada jogo (nome limpo + CRC32),
casa com fontes LOCAIS (cache libretro-thumbnails, DATs do
libretro-database, catalogo de patches do dono) e monta uma FILA
de enriquecimento (fila.json + fila.txt) para aprovacao por item.
Com --aplicar, grava so os itens aprovados nos formatos certos:
capas/fundos Series360 .bin, descricoes + SQL/Lua do Aurora,
< jogo>.opt e salvia.cfg (backup .bak, escrita atomica).

Nada e baixado: rede e fase futura (BearSSL no xex ou busca no PC
com chave do dono). Nenhuma ROM e copiada nem patcheada aqui:
traducao entra como patch IPS/BPS/UPS referenciado, casado por
CRC32 obrigatorio; aplicar patch e do core (FBNeo) ou de copia
local gerada pelo dono a partir da ROM dele.
"""
import argparse, binascii, hashlib, json, re, sys, zipfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import gerar_rom_xex as gen
import s3art

# Campos de metadados que um DAT suplementar pode contribuir.
META_FIELDS = ("genre", "developer", "publisher", "releaseyear",
               "releasemonth", "description", "users", "franchise")


def crc32_file(path):
    crc = 0
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            crc = binascii.crc32(chunk, crc)
    return crc & 0xFFFFFFFF


def _ascii(data, start, length):
    return data[start:start + length].split(b"\0")[0].decode(
        "ascii", "replace").strip()


def read_header(system, data, rom_name=""):
    """Header interno por sistema: a identidade mora no conteudo.

    Retorna dict com titulo_interno/serial/regiao_codigo/revisao e
    offset_dados (header copiador/iNES a desconsiderar no CRC DAT).
    Nome do arquivo nunca entra aqui.
    """
    h = {"offset_dados": 0}
    if system == "nes" and data[:4] == b"NES\x1a":
        h.update(formato="iNES", offset_dados=16,
                 mapper=(data[6] >> 4) | (data[7] & 0xF0),
                 prg_kb=data[4] * 16, chr_kb=data[5] * 8)
    elif system == "snes":
        # Header copiador de 512 B: tamanho % 1024 == 512.
        base = 512 if len(data) % 1024 == 512 else 0
        h["offset_dados"] = base
        for off, kind in ((0x7FC0, "LoROM"), (0xFFC0, "HiROM"),
                          (0x40FFC0, "ExHiROM")):
            p = base + off
            if p + 32 <= len(data):
                title = _ascii(data, p, 21)
                csum = int.from_bytes(data[p + 30:p + 32], "little")
                comp = int.from_bytes(data[p + 28:p + 30], "little")
                if title and (csum ^ comp) == 0xFFFF:
                    h.update(formato=kind, titulo_interno=title,
                             serial=_ascii(data, p + 0x10, 4) if False else "",
                             regiao_codigo=data[p + 25],
                             revisao=data[p + 27], checksum=f"{csum:04X}")
                    break
    elif system in ("genesis", "megadrive") and len(data) > 0x200:
        h.update(formato=_ascii(data, 0x100, 16),
                 titulo_interno=_ascii(data, 0x150, 48) or _ascii(data, 0x120, 48),
                 serial=_ascii(data, 0x180, 14),
                 regiao_codigo=_ascii(data, 0x1F0, 3))
    elif system in ("gb", "gbc") and len(data) > 0x150:
        h.update(formato="GB/GBC", titulo_interno=_ascii(data, 0x134, 16),
                 serial=_ascii(data, 0x13F, 4), revisao=data[0x14C],
                 regiao_codigo=data[0x14A])
    elif system == "gba" and len(data) > 0xC0:
        h.update(formato="GBA", titulo_interno=_ascii(data, 0xA0, 12),
                 serial=_ascii(data, 0xAC, 4), revisao=data[0xBC])
    elif system == "psx":
        m = re.search(rb"BOOT\s*=\s*cdrom:\\?([A-Z]{4})[_-]?(\d{3})\.(\d{2})",
                      data[:1 << 20])
        if m:
            h.update(formato="PS1 SYSTEM.CNF",
                     serial=f"{m.group(1).decode()}-{m.group(2).decode()}"
                            f"{m.group(3).decode()}")
    elif system in ("fbneo", "arcade"):
        # Arcade: o driver e o nome do zip (convencao MAME/FBNeo);
        # conteudo interno sao os CRCs dos arquivos do zip.
        h.update(formato="arcade zip", driver=Path(rom_name).stem)
    return {k: v for k, v in h.items() if v not in ("", None)}


def identify(system, rom_path, dats_by_crc, dats_by_serial=None):
    """Identifica pelo conteudo: header + CRC32/MD5/SHA1 + DAT.

    Casa CRC bruto e CRC sem header (iNES/copiador). Se o CRC nao
    casa mas o serial do header casa com o DAT, e ROM patcheada/
    variante: avisa e usa o registro como referencia, sem fingir
    casamento exato. Sem DAT: homebrew/desconhecido, nome do
    arquivo e so dica (campo nome_dica, fora da identidade).
    """
    rom_path = Path(rom_path)
    if rom_path.suffix.lower() == ".zip" and system in ("fbneo", "arcade"):
        with zipfile.ZipFile(rom_path) as z:
            entries = [{"arquivo": i.filename, "crc32": f"{i.CRC:08X}",
                        "tamanho": i.file_size} for i in z.infolist()]
        data = b""
        header = read_header(system, data, rom_path.name)
        header["arquivos_zip"] = entries
        crc = f"{crc32_file(rom_path):08X}"
        meta = dats_by_crc.get(crc, {})
        return {"header": header, "crc32": crc, "crc32_sem_header": crc,
                "md5": "", "sha1": "", "meta": meta,
                "confianca": "dat" if meta else "driver"}
    data = rom_path.read_bytes()
    header = read_header(system, data, rom_path.name)
    offset = header.get("offset_dados", 0)
    body = data[offset:]
    crc_raw = f"{binascii.crc32(data) & 0xFFFFFFFF:08X}"
    crc_body = f"{binascii.crc32(body) & 0xFFFFFFFF:08X}"
    meta, confianca = {}, "sem-dat"
    for crc in (crc_body, crc_raw):
        if crc in dats_by_crc:
            meta, confianca = dats_by_crc[crc], "dat-crc"
            break
    if not meta and dats_by_serial and header.get("serial"):
        key = re.sub(r"[^A-Z0-9]", "", header["serial"].upper())
        ref = dats_by_serial.get(key) or next(
            (v for k, v in dats_by_serial.items() if k and k in key), None)
        if ref:
            meta, confianca = ref, "serial-sem-crc (patcheada/variante?)"
    return {"header": header, "crc32": crc_raw,
            "crc32_sem_header": crc_body,
            "md5": hashlib.md5(body).hexdigest().upper(),
            "sha1": hashlib.sha1(body).hexdigest().upper(),
            "meta": meta, "confianca": confianca}


def parse_dat(text):
    """DAT clrmamepro -> {crc_hex: {campo: valor}} + {nome: {...}}.

    Aceita os dois padroes do libretro-database: registro primario
    (name + rom crc/md5/sha1/serial) e suplementar (comment + campo
    + rom crc). Chave de casamento e o CRC; nome e so referencia.
    """
    by_crc, by_name = {}, {}
    for block in re.findall(r"game\s*\((.*?)\)\s*(?=game\s*\(|\Z)", text, re.S):
        rec = {}
        for field in ("name", "comment", "serial") + META_FIELDS:
            m = re.search(rf'\b{field}\s+"([^"]*)"', block)
            if not m:
                m = re.search(rf"\b{field}\s+([^\s()]+)", block)
            if m:
                rec[field] = m.group(1)
        rom = re.search(r"rom\s*\((.*?)\)", block, re.S)
        if rom:
            for field in ("crc", "md5", "sha1", "serial", "size"):
                m = re.search(rf"\b{field}\s+([0-9A-Fa-f]+)", rom.group(1))
                if m:
                    rec[field] = m.group(1).upper()
        if "crc" in rec:
            by_crc.setdefault(rec["crc"].zfill(8), {}).update(rec)
        if "name" in rec:
            by_name[rec["name"]] = rec
    return by_crc, by_name


def load_dats(dat_dir):
    """Todos os .dat de uma pasta (recursivo) mesclados por CRC."""
    by_crc = {}
    if not dat_dir:
        return by_crc
    for dat in sorted(Path(dat_dir).rglob("*.dat")):
        found, _ = parse_dat(dat.read_text(encoding="utf-8", errors="replace"))
        for crc, rec in found.items():
            by_crc.setdefault(crc, {}).update(rec)
    return by_crc


def dats_by_serial(by_crc):
    out = {}
    for rec in by_crc.values():
        if rec.get("serial"):
            out[re.sub(r"[^A-Z0-9]", "", rec["serial"].upper())] = rec
    return out


def region_revision(dat_name):
    region = re.search(r"\((USA|Europe|Japan|World|Brazil|Korea|Australia|"
                       r"Germany|France|Spain|Italy|Canada|Asia)\)", dat_name or "")
    rev = re.search(r"\(Rev\s*([0-9A-Z]+)\)", dat_name or "")
    return (region.group(1) if region else "",
            rev.group(1) if rev else "")


def load_patch_catalog(path):
    """Catalogo de traducoes/patches do dono (JSON).

    Formato: [{"sistema":"snes","crc":"0A2F8288","titulo":"...",
    "idioma":"pt-BR","patch":"patches/jogo-ptbr.bps",
    "formato":"bps","fonte":"romhacking.net/...","autor":"..."}]
    CRC e obrigatorio: sem CRC nao casa, nunca casa so por nome.
    """
    if not path:
        return {}
    entries = json.loads(Path(path).read_text(encoding="utf-8"))
    out = {}
    for e in entries:
        crc = str(e.get("crc", "")).upper().zfill(8)
        if re.fullmatch(r"[0-9A-F]{8}", crc):
            out.setdefault(crc, []).append(e)
    return out


def scan(roms, dats_by_crc, patches_by_crc, thumbs, baixar=True):
    """Monta a fila num passo so: identifica pelo conteudo e ja
    baixa capa/fundo libretro p/ o cache (nome DAT primeiro).
    Download falhou: aviso no item e capa procedural com faixa
    na aplicacao -- nunca jogo sem capa."""
    fila = []
    for game in gen.plan(Path(roms), {}):
        rom = game["rom_file"]
        ident = identify(game["system"], rom, dats_by_crc,
                         dats_by_serial(dats_by_crc))
        crc = ident["crc32_sem_header"]
        meta = ident["meta"]
        region, revision = region_revision(meta.get("name", ""))
        capa = gen.find_art(game, thumbs, ["capa"])
        fundo = gen.find_art(game, thumbs, ["fundo"])
        aviso_capa = ""
        if baixar and thumbs and (capa is None or fundo is None):
            import thumb_download
            names = [meta.get("name", ""), rom.stem, game["clean"]]
            tsys = gen.THUMB_SYSTEM.get(game["system"], "")
            if capa is None:
                capa = thumb_download.ensure_thumb(thumbs, tsys, "capa", names)
                if capa is None:
                    aviso_capa = ("capa libretro nao baixada -- "
                                  "procedural com faixa")
            if fundo is None:
                fundo = thumb_download.ensure_thumb(thumbs, tsys, "fundo", names)
        desc_local = rom.with_suffix(".txt")
        item = {
            "sistema": game["system"], "display": game["display"],
            "nome": gen.clean_name(meta.get("name", "")) or
                    ident["header"].get("titulo_interno") or game["clean"],
            "nome_dica_arquivo": game["clean"],
            "rom": rom.name, "crc32": crc,
            "crc32_arquivo": ident["crc32"], "md5": ident["md5"],
            "sha1": ident["sha1"], "header": ident["header"],
            "confianca": ident["confianca"],
            "regiao": region, "revisao": revision,
            "identificado": ident["confianca"] == "dat-crc",
            "metadados": {k: meta[k] for k in META_FIELDS if k in meta},
            "nome_dat": meta.get("name", ""),
            "capa": str(capa) if capa else "",
            "fundo": str(fundo) if fundo else "",
            "aviso_capa": aviso_capa,
            "descricao_local": str(desc_local) if desc_local.exists() else "",
            "traducoes": patches_by_crc.get(crc, []),
            "aprovado": False,
        }
        item["faltando"] = [k for k, ok in (
            ("capa", capa), ("fundo", fundo),
            ("descricao", desc_local.exists() or meta.get("description")),
            ("metadados", meta)) if not ok]
        fila.append(item)
    return fila


def fila_txt(fila):
    lines = ["Fila de enriquecimento Salvia/Metrone",
             "Marque aprovado=true no fila.json por item e rode --aplicar.", ""]
    for i, it in enumerate(fila):
        lines.append(f"[{i}] {it['display']} / {it['nome']}  crc={it['crc32']}"
                     f"  {'DAT ok' if it['identificado'] else 'sem DAT'}")
        if it["metadados"]:
            lines.append("    " + " · ".join(f"{k}={v}" for k, v in
                                             it["metadados"].items()))
        lines.append(f"    capa={'sim' if it['capa'] else 'NAO'} "
                     f"fundo={'sim' if it['fundo'] else 'NAO'} "
                     f"descricao={'sim' if it['descricao_local'] else 'NAO'} "
                     f"traducoes={len(it['traducoes'])}")
        if it.get("aviso_capa"):
            lines.append(f"    aviso: {it['aviso_capa']}")
        for t in it["traducoes"]:
            lines.append(f"    traducao {t.get('idioma','?')}: "
                         f"{t.get('titulo','')} ({t.get('formato','?')}, "
                         f"{t.get('fonte','sem fonte')})")
    return "\n".join(lines) + "\n"


def _atomic_write(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_suffix(path.suffix + ".tmp")
    if isinstance(data, bytes):
        tmp.write_bytes(data)
    else:
        tmp.write_text(data, encoding="utf-8")
    tmp.replace(path)


def edit_kv_file(path, updates):
    """Edita chave=valor preservando o resto; backup .bak uma vez."""
    old = path.read_text(encoding="utf-8", errors="replace") if path.exists() else ""
    lines, seen = [], set()
    for line in old.splitlines():
        m = re.match(r"\s*([^#=]+)=", line)
        if m and m.group(1).strip() in updates:
            key = m.group(1).strip()
            lines.append(f"{key}={updates[key]}")
            seen.add(key)
        else:
            lines.append(line)
    for key, value in updates.items():
        if key not in seen:
            lines.append(f"{key}={value}")
    new = "\n".join(lines) + "\n"
    if new != old:
        if path.exists() and not Path(str(path) + ".bak").exists():
            Path(str(path) + ".bak").write_text(old, encoding="utf-8")
        _atomic_write(path, new)
    return new != old


def apply_queue(fila, roms, out, titleids, com_faixa=True,
                salvia_assets=None):
    """Grava itens aprovados: arte Series360, descricao, .opt.

    titleids: tabela do gerador {sistema/nome: HEX} p/ nomear arte.
    Retorna relatorio (lista de strings). Patch nao e aplicado aqui:
    vai referenciado no relatorio (FBNeo runtime ou copia local).
    """
    out = Path(out)
    report = []
    for it in fila:
        if not it.get("aprovado"):
            continue
        game = {"system": it["sistema"], "display": it["display"],
                "clean": it["nome"],
                "rom_file": Path(roms) / it["sistema"] / it["rom"]}
        tid = titleids.get(f"{it['sistema']}/{it['nome'].lower()}")
        if tid:
            for kind, sub, packer in (("capa", "capas", s3art.capa_bin),
                                      ("fundo", "fundos", s3art.fundo_bin)):
                dest = out / "series360" / sub / f"{tid}.bin"
                if not dest.exists():
                    # Capa sai com faixa do console embutida
                    # (capa_faixa via gen.art_image); fundo nao.
                    if kind == "capa":
                        art = None
                        if it[kind]:
                            from PIL import Image
                            art = Image.open(it[kind])
                        import capa_faixa
                        logo = capa_faixa.find_logo(
                            salvia_assets, game["system"])
                        img = capa_faixa.compose_capa(
                            game["system"], game["display"],
                            game["clean"], art, com_faixa, logo=logo)
                    elif it[kind]:
                        from PIL import Image
                        img = Image.open(it[kind])
                    else:
                        img = gen.art_image(game, None, kind)
                    _atomic_write(dest, packer(img))
                    report.append(f"{it['nome']}: {sub}/{tid}.bin")
        desc = ""
        if it["descricao_local"]:
            desc = Path(it["descricao_local"]).read_text(
                encoding="utf-8", errors="replace").strip()
        elif it["metadados"].get("description"):
            desc = it["metadados"]["description"]
        if desc and tid:
            _atomic_write(out / "series360" / "descricoes" / f"{tid}.txt",
                          desc + "\n")
            report.append(f"{it['nome']}: descricao {tid}.txt")
        opt_updates = {}
        if it["traducoes"]:
            t = it["traducoes"][0]
            opt_updates["# traducao"] = \
                f"{t.get('idioma','')} {t.get('patch','')} (CRC {it['crc32']})"
            report.append(f"{it['nome']}: traducao referenciada "
                          f"{t.get('patch','')} -- aplicar no core/copia local")
        if opt_updates:
            # .opt mora ao lado da ROM; aqui so emitimos o trecho
            # proposto, sem tocar na pasta de ROMs do dono.
            trecho = "".join(f"{k}={v}\n" for k, v in opt_updates.items())
            _atomic_write(out / "opt-propostos" /
                          (Path(it["rom"]).stem + ".opt.txt"), trecho)
    return report


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--roms", required=True, help="roms/<sistema>/")
    ap.add_argument("--out", required=True, help="saida (fila + pacote)")
    ap.add_argument("--dats", help="pasta com .dat do libretro-database")
    ap.add_argument("--thumbs",
                    help="cache libretro-thumbnails (padrao: "
                         "<out>/.thumbs-cache, baixado no scan)")
    ap.add_argument("--sem-baixar", action="store_true",
                    help="nao baixar capas (padrao: baixa; falha "
                         "vira procedural com faixa + aviso)")
    ap.add_argument("--patches", help="catalogo JSON de patches/traducoes")
    ap.add_argument("--titleids", help="titleids.json do gerador")
    ap.add_argument("--aplicar", action="store_true",
                    help="aplica itens aprovado=true do fila.json existente")
    ap.add_argument("--salvia-cfg", help="salvia.cfg p/ editar com --cfg")
    ap.add_argument("--cfg", action="append", default=[],
                    help="chave=valor p/ salvia.cfg (repetivel, backup .bak)")
    ap.add_argument("--salvia-assets",
                    help="pasta assets/ do Salvia no PC (ex. "
                         "F:/Apps/Salvia360/assets): logo original "
                         "do console na faixa da capa")
    ap.add_argument("--sem-faixa", action="store_true",
                    help="capa sem faixa embutida (padrao: com faixa)")
    args = ap.parse_args(argv)
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)

    if args.cfg:
        if not args.salvia_cfg:
            ap.error("--cfg exige --salvia-cfg")
        updates = dict(kv.split("=", 1) for kv in args.cfg)
        changed = edit_kv_file(Path(args.salvia_cfg), updates)
        print(f"salvia.cfg: {'atualizado (backup .bak)' if changed else 'sem mudanca'}")

    fila_path = out / "fila.json"
    if args.aplicar:
        if not fila_path.exists():
            print("sem fila.json: rode sem --aplicar primeiro")
            return 1
        fila = json.loads(fila_path.read_text(encoding="utf-8"))
        titleids = json.loads(Path(args.titleids).read_text()) \
            if args.titleids and Path(args.titleids).exists() else {}
        for line in apply_queue(fila, args.roms, out, titleids,
                                com_faixa=not args.sem_faixa,
                                salvia_assets=args.salvia_assets):
            print(" ", line)
        print(f"{sum(1 for i in fila if i.get('aprovado'))} aprovado(s) aplicado(s)")
        return 0

    fila = scan(args.roms, load_dats(args.dats),
                load_patch_catalog(args.patches),
                args.thumbs or str(out / ".thumbs-cache"),
                baixar=not args.sem_baixar)
    # Preserva aprovacoes anteriores ao revarrer.
    if fila_path.exists():
        old = {(i["sistema"], i["crc32"]): i.get("aprovado")
               for i in json.loads(fila_path.read_text(encoding="utf-8"))}
        for it in fila:
            it["aprovado"] = bool(old.get((it["sistema"], it["crc32"])))
    _atomic_write(fila_path, json.dumps(fila, indent=1, ensure_ascii=False))
    _atomic_write(out / "fila.txt", fila_txt(fila))
    # Lista simples p/ o xex de config ler no console (offline).
    # v2: sistema e arquivo da ROM entram p/ o xex gerar executavel
    # no console (Retro/<Sistema>/<Nome>/default.xex + rom.txt).
    _atomic_write(out / "biblioteca.txt", "".join(
        f"{i['sistema']}|{i['display']}|{i['nome']}|{i['rom']}|{i['crc32']}|"
        f"{'capa' if i['capa'] else '-'}|{len(i['traducoes'])}\n"
        for i in fila))
    print(f"{len(fila)} jogo(s); identificados por CRC: "
          f"{sum(1 for i in fila if i['identificado'])}; "
          f"com traducao casada: {sum(1 for i in fila if i['traducoes'])}")
    print(f"fila em {fila_path} -- aprove por item e rode --aplicar")
    return 0


if __name__ == "__main__":
    sys.exit(main())
