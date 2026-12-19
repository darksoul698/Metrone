#!/usr/bin/env python3
"""Gera um .xex-por-ROM (stub Metrone + rom.txt) para cada ROM.

Varre roms/<sistema>/ (layout do Salvia), gera
Retro/<Sistema>/<Jogo>/default.xex + rom.txt (+ capa.png opcional se
houver arte ao lado da ROM). Nenhuma ROM e copiada: rom.txt aponta
para onde ela ja esta no console. Idempotente; --dry-run so lista.

TitleID: FNV-1a(sistema+nome limpo) numa faixa propria 0x4D54xxxx
("MT"), anti-colisao com deslocamento deterministico, tabela
persistida em <out>/titleids.json e gravado no rom.txt -- nunca muda
ao regenerar. O stub e remendado no execution info do XEX2
(optional header 0x00040006, title_id em +12) com header digest
SHA-1 recalculado (security info +0x164), como o elf2xex do xsdk.

Opcoes por jogo (IPS/som/filtro/core options) moram nos arquivos do
proprio Salvia (<jogo>.opt ao lado da ROM, config/core_<core>.opt,
salvia.cfg); o rom.txt so registra metadados (ips=, som=, filtro=,
opcoes=) para o Metrone mostrar/editar depois. Nada e baixado.
"""
import argparse, hashlib, json, re, struct, sys
from pathlib import Path

# sistema (pasta no Salvia) -> (nome exibido, core .xex, extensoes)
# Nomes de core sao os do pacote Salvia; conferir/ajustar com
# --core-map JSON {"snes": "Snes9x.xex", ...} se o pacote diferir.
SYSTEMS = {
    "nes":     ("NES", "Nestopia.xex", {"nes", "fds", "unf", "unif", "zip"}),
    "snes":    ("Super Nintendo", "Snes9x.xex",
                {"sfc", "smc", "fig", "gd3", "gd7", "dx2", "bsx", "swc", "zip"}),
    "genesis": ("Mega Drive", "GenesisPlusGX.xex", {"md", "gen", "smd", "bin", "zip"}),
    "megadrive": ("Mega Drive", "GenesisPlusGX.xex", {"md", "gen", "smd", "bin", "zip"}),
    "sms":     ("Master System", "GenesisPlusGX.xex", {"sms", "bms", "sg", "zip"}),
    "gb":      ("Game Boy", "Gambatte.xex", {"gb", "gbc", "zip"}),
    "gba":     ("Game Boy Advance", "mGBA.xex", {"gba", "zip"}),
    "pce":     ("PC Engine", "BeetlePCE.xex", {"pce", "zip"}),
    "psx":     ("PlayStation", "PCSXReARMed.xex",
                {"cue", "chd", "m3u", "pbp", "iso", "img", "mdf", "cbn"}),
    "n64":     ("Nintendo 64", "Mupen64Plus.xex", {"n64", "z64", "v64", "zip"}),
    "fbneo":   ("Arcade", "FBNeo.xex", {"zip", "7z"}),
    "arcade":  ("Arcade", "FBNeo.xex", {"zip", "7z"}),
}
TITLE_PREFIX = 0x4D540000  # "MT" + 16 bits de hash


def clean_name(stem: str) -> str:
    name = re.sub(r"\s*[\(\[][^\)\]]*[\)\]]", "", stem).strip()
    name = re.sub(r"\s+", " ", name)
    return name or stem


def fnv1a(text: str) -> int:
    h = 0x811C9DC5
    for b in text.encode("utf-8", "replace"):
        h = ((h ^ b) * 0x01000193) & 0xFFFFFFFF
    return h


def assign_title_id(system: str, clean: str, table: dict) -> int:
    key = f"{system}/{clean.lower()}"
    if key in table:
        return int(table[key], 16)
    used = {int(v, 16) for v in table.values()}
    tid = TITLE_PREFIX | (fnv1a(key) & 0xFFFF)
    while tid in used:  # deslocamento deterministico anti-colisao
        tid = TITLE_PREFIX | ((tid + 1) & 0xFFFF)
    table[key] = f"{tid:08X}"
    return tid


def patch_title_id(xex: bytes, title_id: int) -> bytes:
    """Remenda execution info (0x00040006) e recalcula header digest."""
    if xex[:4] != b"XEX2":
        raise ValueError("stub nao e XEX2")
    data = bytearray(xex)
    header_size, security_offset, count = struct.unpack_from(">III", data, 8)[0], \
        struct.unpack_from(">I", data, 16)[0], struct.unpack_from(">I", data, 20)[0]
    found = False
    for i in range(count):
        key, value = struct.unpack_from(">II", data, 0x18 + 8 * i)
        if key == 0x00040006:  # HEADER_EXECUTION_INFO
            struct.pack_into(">I", data, value + 12, title_id)
            found = True
    if not found:
        raise ValueError("stub sem execution info (build sem TITLE_ID?)")
    digest = hashlib.sha1(bytes(data[security_offset + 0x17C:header_size])
                          + bytes(data[:security_offset + 8])).digest()
    data[security_offset + 0x164:security_offset + 0x178] = digest
    return bytes(data)


def read_title_id(xex: bytes):
    count = struct.unpack_from(">I", xex, 20)[0]
    for i in range(count):
        key, value = struct.unpack_from(">II", xex, 0x18 + 8 * i)
        if key == 0x00040006:
            return struct.unpack_from(">I", xex, value + 12)[0]
    return None


def plan(roms: Path, core_map: dict):
    games = []
    for sys_dir in sorted(p for p in roms.iterdir() if p.is_dir()):
        system = sys_dir.name.lower()
        if system not in SYSTEMS:
            continue
        display, core, exts = SYSTEMS[system]
        core = core_map.get(system, core)
        seen = set()
        for rom in sorted(sys_dir.iterdir()):
            if not rom.is_file() or rom.suffix.lstrip(".").lower() not in exts:
                continue
            clean = clean_name(rom.stem)
            if clean.lower() in seen:  # .cue+.bin, discos: um stub so
                continue
            seen.add(clean.lower())
            games.append(dict(system=system, display=display, core=core,
                              rom_file=rom, clean=clean))
    return games


def rom_txt(game, title_id, console_roms, console_salvia):
    rom_console = console_roms.rstrip("\\/") + "\\" + game["system"] + \
        "\\" + game["rom_file"].name
    core_console = console_salvia.rstrip("\\/") + "\\" + game["core"]
    return (
        "# Gerado por tools/gerar_rom_xex.py -- editavel a mao.\n"
        "# ips/som/filtro/opcoes sao metadados p/ o Metrone; quem aplica\n"
        "# e o Salvia (<jogo>.opt ao lado da ROM, salvia.cfg, core options).\n"
        f"nome={game['clean']}\n"
        f"sistema={game['system']}\n"
        f"core={core_console}\n"
        f"rom={rom_console}\n"
        f"titleid={title_id:08X}\n"
        "ips=\n"
        "som=\n"
        "filtro=\n"
        "opcoes=\n"
    )


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--roms", required=True, help="pasta roms/<sistema>/ no PC")
    ap.add_argument("--out", required=True, help="saida Retro/ no PC")
    ap.add_argument("--stub", required=True, help="rom-stub.xex compilado")
    ap.add_argument("--console-roms", default=r"Usb0:\roms",
                    help=r"caminho das ROMs no console (ex. Usb0:\roms)")
    ap.add_argument("--console-salvia", default=r"Usb0:\Salvia",
                    help=r"pasta do Salvia no console (ex. Usb0:\Salvia)")
    ap.add_argument("--core-map", help='JSON {"sistema": "Core.xex"}')
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args(argv)

    roms, out = Path(args.roms), Path(args.out)
    stub = Path(args.stub).read_bytes()
    core_map = json.loads(Path(args.core_map).read_text()) if args.core_map else {}
    table_path = out / "titleids.json"
    table = json.loads(table_path.read_text()) if table_path.exists() else {}

    games = plan(roms, core_map)
    for game in games:
        tid = assign_title_id(game["system"], game["clean"], table)
        dest = out / game["display"] / game["clean"]
        print(f"{game['display']}/{game['clean']}  titleid={tid:08X}  "
              f"core={game['core']}  rom={game['rom_file'].name}")
        if args.dry_run:
            continue
        dest.mkdir(parents=True, exist_ok=True)
        xex = patch_title_id(stub, tid)
        target = dest / "default.xex"
        if not target.exists() or target.read_bytes() != xex:
            target.write_bytes(xex)
        txt = rom_txt(game, tid, args.console_roms, args.console_salvia)
        txt_path = dest / "rom.txt"
        # Nao sobrescreve rom.txt editado a mao (ips/som/opcoes do dono).
        if not txt_path.exists():
            txt_path.write_text(txt, encoding="utf-8")
        capa = game["rom_file"].with_suffix(".png")
        if capa.exists() and not (dest / "capa.png").exists():
            (dest / "capa.png").write_bytes(capa.read_bytes())
    if not args.dry_run:
        out.mkdir(parents=True, exist_ok=True)
        table_path.write_text(json.dumps(table, indent=1, sort_keys=True),
                              encoding="utf-8")
    print(f"{len(games)} jogo(s)" + (" (dry-run, nada gravado)" if args.dry_run else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
