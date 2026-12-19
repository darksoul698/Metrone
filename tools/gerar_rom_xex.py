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

Contrato unico autoboot (docs/RETRO.md): o stub grava o mesmo
autoboot.ini que o Metrone grava ao apertar A -- ROM, shader,
controle, retorno -- e lanca o runner. Assim o jogo abre solto de
qualquer dash (Aurora, Series360, XeXMenu, Metrone) com as
melhorias do Modal Y pre-gravadas neste rom.txt (shader=, controle=,
patch=...), espelhadas tambem no <jogo>.opt/salvia.cfg do Salvia.
Sem patch no core, vale a launch data nativa (so o caminho da ROM)
e o retorno cai na dash padrao do DashLaunch; com patch, o core le
o autoboot.ini e devolve p/ o campo retorno=. Nada e baixado.
"""
import argparse, hashlib, json, re, struct, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import s3art
import capa_faixa
import thumb_download

# sistema (pasta no Salvia) -> (nome exibido, core .xex, extensoes)
# Nomes de core sao os do pacote Salvia; conferir/ajustar com
# --core-map JSON {"snes": "Snes9x.xex", ...} se o pacote diferir.
SYSTEMS = {
    "nes":     ("NES / Famicom", "Nestopia.xex", {"nes", "fds", "unf", "unif", "zip"}),
    "snes":    ("Super Nintendo / Super Famicom", "Snes9x.xex",
                {"sfc", "smc", "fig", "gd3", "gd7", "dx2", "bsx", "swc", "zip"}),
    "genesis": ("Megadrive / Genesis", "Genesis-Plus-GX.xex", {"md", "gen", "smd", "bin", "zip"}),
    "megadrive": ("Megadrive / Genesis", "Genesis-Plus-GX.xex", {"md", "gen", "smd", "bin", "zip"}),
    "sms":     ("Master System / SG-1000", "Genesis-Plus-GX.xex", {"sms", "bms", "sg", "zip"}),
    "gb":      ("Game Boy / Game Boy Color", "Gambatte.xex", {"gb", "gbc", "zip"}),
    "gba":     ("Game Boy Advance", "mgba.xex", {"gba", "zip"}),
    "pce":     ("PC Engine / TurboGrafx-16", "beetle-pce.xex", {"pce", "zip"}),
    "psx":     ("PlayStation", "pcsxr-360.xex",
                {"cue", "chd", "m3u", "pbp", "iso", "img", "mdf", "cbn"}),
    "n64":     ("Nintendo 64", "xbox64.xex", {"n64", "z64", "v64", "zip"}),
    "fbneo":   ("Arcade FBNeo", "mame-2003-plus.xex", {"zip", "7z"}),
    "arcade":  ("Arcade", "mame-2003-plus.xex", {"zip", "7z"}),
    # Pastas reais de roms/ do dono (foto 2026-12-19, 39 pastas).
    # fbneo/mame2003 -> mame-2003-plus.xex: nao ha fbneo.xex na
    # pasta dele. Nome de pasta preservado no caminho da ROM
    # (ex.: roms\Genesis com G maiusculo).
    "3do":     ("3DO", "3dox.xex", {"cue", "chd", "iso", "bin"}),
    "amiga500": ("Amiga 500", "puae.xex", {"adf", "hdf", "zip", "lha"}),
    "amiga1200": ("Amiga 1200", "puae2021.xex", {"adf", "hdf", "zip", "lha"}),
    "amigacd32": ("Amiga CD32", "puae2021.xex", {"cue", "chd", "iso", "bin"}),
    "atari800": ("Atari 8-bit", "atari-800.xex", {"atr", "xfd", "atr", "zip", "cas"}),
    "atari2600": ("Atari 2600", "stella2014.xex", {"a26", "bin", "zip"}),
    "atari5200": ("Atari 5200", "atari-800.xex", {"a52", "bin", "zip"}),
    "atarilynx": ("Atari Lynx", "beetle-lynx.xex", {"lnx", "zip"}),
    "c64":     ("Commodore 64", "frodo-c64_sc.xex", {"d64", "t64", "prg", "crt", "zip"}),
    "cannonball": ("OutRun (Cannonball)", "cannonball.xex", {"zip"}),
    "dos":     ("MS-DOS", "dosbox-pure.xex", {"zip", "exe", "com", "bat", "iso", "cue"}),
    "gg":      ("Game Gear", "Genesis-Plus-GX.xex", {"gg", "zip"}),
    "mame2003": ("M.A.M.E.", "mame-2003-plus.xex", {"zip", "7z"}),
    "megacd":  ("Mega CD / Sega CD", "Genesis-Plus-GX.xex", {"cue", "chd", "iso", "bin", "m3u"}),
    "msx":     ("MSX", "blueMSX.xex", {"rom", "mx1", "dsk", "zip"}),
    "msx2":    ("MSX / MSX2 / MSX2+", "blueMSX.xex", {"rom", "mx2", "dsk", "zip"}),
    "ngp":     ("Neo Geo Pocket", "beetle-ngp.xex", {"ngp", "ngc", "zip"}),
    "virtualboy": ("Virtual Boy", "beetle-vb.xex", {"vb", "zip"}),
    "wonderswan": ("WonderSwan / Color", "beetle-wswan.xex", {"ws", "wsc", "zip"}),
    "x68000":  ("Sharp X68000", "px68k.xex", {"dim", "img", "d88", "zip", "hdf"}),
    "scummvm": ("ScummVM", "scummvm.xex", {"zip", "scummvm"}),
    "prboom":  ("Doom", "prboom.xex", {"wad", "zip"}),
    "quake":   ("Quake", "tyrquake.xex", {"pak", "zip"}),
    "pcecd":   ("PC Engine CD / TurboGrafx-CD", "beetle-pce.xex",
                {"cue", "chd", "ccd", "toc", "m3u", "zip"}),
    "pcfx":    ("PC-FX / SuperGrafx", "beetle-pce-fx.xex",
                {"pce", "sgx", "cue", "chd", "zip"}),
    "sega32x": ("Sega 32X", "picodrive.xex", {"32x", "zip"}),
    "spectrum": ("ZX Spectrum", "mame-2003-plus.xex", {"zip"}),
    "ngp-beetle": ("Neo Geo Pocket (Beetle)", "beetle-ngp.xex",
                {"zip", "ngp", "ngc", "ngpc", "npc"}),
}
TITLE_PREFIX = 0x4D540000  # "MT" + 16 bits de hash
# Pasta libretro-thumbnails por sistema (convencao do src/retro).
THUMB_SYSTEM = {
    "nes": "Nintendo - Nintendo Entertainment System",
    "snes": "Nintendo - Super Nintendo Entertainment System",
    "genesis": "Sega - Mega Drive - Genesis",
    "megadrive": "Sega - Mega Drive - Genesis",
    "sms": "Sega - Master System - Mark III",
    "gb": "Nintendo - Game Boy Color",
    "gba": "Nintendo - Game Boy Advance",
    "pce": "NEC - PC Engine - TurboGrafx 16",
    "psx": "Sony - PlayStation",
    "n64": "Nintendo - Nintendo 64",
    "fbneo": "FBNeo - Arcade Games",
    "arcade": "MAME",
}


def clean_name(stem: str) -> str:
    name = re.sub(r"\s*[\(\[][^\)\]]*[\)\]]", "", stem).strip()
    name = re.sub(r"\s+", " ", name)
    return name or stem


def _sanitize_folder_component(name: str, fallback: str) -> str:
    """Um componente de pasta FATX: invalido vira '-', controle
    vira espaco, espacos colapsam, sem ponto/espaco nas pontas.
    Mesma regra do Metrone (src/retro/retro_tab.cpp)."""
    out = []
    for ch in name:
        if ord(ch) < 0x20 or ord(ch) == 0x7F:
            out.append(" ")
        elif ch in '\\/:*?"<>|':
            out.append("-")
        else:
            out.append(ch)
    collapsed = re.sub(r" +", " ", "".join(out)).strip(" .")
    return collapsed or fallback


def system_folder_name(display: str) -> str:
    """Pasta do sistema: primeiro segmento antes de '/' ou '\\'
    com trim ("Megadrive / Genesis" -> "Megadrive"); display sem
    barra mantem, so sanitiza. Display completo segue na tela,
    capa, descricao e colecao -- so a pasta e um componente so
    (barra crua aninhava Games\\Retro\\Megadrive \\ Genesis\\<Jogo>)."""
    for seg in re.split(r"[/\\]", display):
        seg = seg.strip()
        if seg:
            return _sanitize_folder_component(seg, "Retro")
    return "Retro"


def game_folder_name(clean: str) -> str:
    """Pasta do jogo sanitizada p/ FATX; nome exibido/rom.txt nao muda."""
    return _sanitize_folder_component(clean, "Jogo")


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
        core_override = system in core_map
        core = core_map.get(system, core)
        seen = set()
        for rom in sorted(sys_dir.iterdir()):
            if not rom.is_file() or rom.suffix.lstrip(".").lower() not in exts:
                continue
            clean = clean_name(rom.stem)
            if clean.lower() in seen:  # .cue+.bin, discos: um stub so
                continue
            seen.add(clean.lower())
            # Patch solto ao lado da ROM (.ips/.bps/.ups/.ppf com o
            # mesmo stem ou stem + sufixo, ex. "Jogo BR - V.1.0.ips"):
            # detecta e oferece selo PT-BR. Softpatch depende do
            # core (Snes9x pode nao aplicar sozinho) -- nao promete.
            patch = ""
            for cand in sorted(sys_dir.iterdir()):
                if (cand.is_file() and cand.suffix.lower() in
                        (".ips", ".bps", ".ups", ".ppf") and
                        (cand.stem.lower().startswith(rom.stem.lower()) or
                         clean_name(cand.stem).lower().startswith(clean.lower()))):
                    patch = cand.name
                    break
            games.append(dict(system=system, display=display, core=core,
                              core_override=core_override,
                              rom_file=rom, clean=clean,
                              folder=sys_dir.name, patch=patch))
    return games


# Padrao de shader por sistema (mesma tabela do Modal Y no Metrone):
# 0 Pixel Puro, 1 Integer, 2 5xBR, 3 xBR, 4 HQ, 5 CRT-Lottes,
# 6 CRT-EasyMode, 7 Scanlines, 8 LCD3x.
DEFAULT_SHADER = {"gb": 8, "gba": 8, "arcade": 6, "fbneo": 6,
                  "psx": 2, "ps1": 2, "n64": 2}
# Runner por sistema no desenho autoboot; --core-map sobrescreve.
DEFAULT_RUNNER = {"psx": "pcsxr-360.xex", "ps1": "pcsxr-360.xex",
                  "n64": "xbox64.xex"}


def rom_txt(game, title_id, console_roms, console_salvia,
            console_cores=r"Hdd1:\Apps\Salvia360", retorno=r"game:\default.xex",
            modo="autoboot"):
    rom_console = console_roms.rstrip("\\/") + "\\" + \
        game.get("folder", game["system"]) + "\\" + game["rom_file"].name
    patch_console = ""
    if game.get("patch"):
        patch_console = console_roms.rstrip("\\/") + "\\" + \
            game.get("folder", game["system"]) + "\\" + game["patch"]
    # Caminho jogavel hoje: runner = .xex do core dentro da pasta
    # do Salvia do dono (Hdd1:\\Apps\\Salvia360\\Snes9x.xex etc.);
    # autoboot.ini nasce ao lado dele. Runner separado
    # (runner separado) entra via --core-map.
    runner_name = game["core"]
    if game.get("core_override"):
        runner_console = console_salvia.rstrip("\\/") + "\\" + game["core"]
    else:
        runner_console = console_cores.rstrip("\\/") + "\\" + runner_name
    shader = DEFAULT_SHADER.get(game["system"], 1)
    return (
        "# Gerado por tools/gerar_rom_xex.py -- editavel a mao.\n"
        "# O stub grava autoboot.ini (ao lado do runner) com estes\n"
        "# campos e lanca o runner: abre solto de qualquer dash.\n"
        "# Sem patch no core vale a launch data (so a ROM) e o retorno\n"
        "# cai na dash padrao; com patch, retorno= e honrado.\n"
        f"nome={game['clean']}\n"
        f"sistema={game['system']}\n"
        f"runner={runner_console}\n"
        f"rom={rom_console}\n"
        f"titleid={title_id:08X}\n"
        f"modo={modo}\n"
        f"retorno={retorno}\n"
        f"shader={shader}\n"
        "proporcao=0\n"
        "colunas_wide=0\n"
        "overclock=100\n"
        "fastboot=0\n"
        f"patch={patch_console}\n"
        "patch_crc32=\n"
        "patch_idioma=pt-BR\n"
        "patch_modo=0\n"
        "controle=0\n"
        "msu1=0\n"
        "ra=1\n"
        "atalho_opcoes=select+y\n"
        "atalho_sair=back+start\n"
    )


def _thumb_name(stem):
    return re.sub(r'[&*/:<>?\\|]', "_", stem)


def find_art(game, thumbs, kinds):
    """Arte local ao lado da ROM ou no cache libretro-thumbnails."""
    rom = game["rom_file"]
    local = {"capa": [rom.with_suffix(".png"), rom.parent / (rom.stem + "-capa.png")],
             "fundo": [rom.parent / (rom.stem + "-fundo.png"),
                       rom.parent / (rom.stem + "-snap.png")]}
    for kind in kinds:
        for cand in local[kind]:
            if cand.exists():
                return cand
    if thumbs:
        base = Path(thumbs) / THUMB_SYSTEM.get(game["system"], "")
        folders = {"capa": ["Named_Boxarts"], "fundo": ["Named_Snaps", "Named_Titles", "Named_Boxarts"]}
        for kind in kinds:
            for folder in folders[kind]:
                for stem in (_thumb_name(rom.stem), _thumb_name(game["clean"])):
                    cand = base / folder / (stem + ".png")
                    if cand.exists():
                        return cand
    return None


AVISOS_ARTE = []  # download falhou -> procedural (nunca sem capa)


def art_image(game, thumbs, kind, com_faixa=True, baixar=True,
              salvia_assets=None):
    """Capa 424x600 com faixa do console embutida (capa_faixa).

    Fluxo num passo so: arte local/cache -> download libretro-
    thumbnails p/ o cache (uso pessoal) -> faixa embutida. Se o
    download falhar, corpo procedural com faixa + aviso em
    AVISOS_ARTE. Fundo segue sem faixa.
    """
    from PIL import Image
    src = find_art(game, thumbs, [kind])
    if src is None and baixar and thumbs:
        names = [game.get("nome_dat", ""), game["rom_file"].stem,
                 game["clean"]]
        src = thumb_download.ensure_thumb(
            thumbs, THUMB_SYSTEM.get(game["system"], ""), kind, names)
        if src is None and kind == "capa":
            AVISOS_ARTE.append(
                f"{game['display']}/{game['clean']}: capa libretro "
                "nao baixada -- procedural com faixa")
    if kind == "capa":
        art = Image.open(src) if src else None
        logo = capa_faixa.find_logo(salvia_assets, game["system"])
        return capa_faixa.compose_capa(game["system"], game["display"],
                                       game["clean"], art, com_faixa,
                                       logo=logo)
    if src:
        return Image.open(src)
    return s3art.procedural(game["clean"], game["display"],
                            s3art.FUNDO_W, s3art.FUNDO_H,
                            game["system"] + "/" + game["clean"])


def merge_colecoes(existing_text, collections):
    """collections: {nome: [caminhos console]}. Retorna texto mesclado.

    Preserva tudo que ja existe; cria a colecao com id livre (>=1001,
    fora de 0=Favoritos/999=Ocultos) se faltar; nao duplica membro.
    """
    text = existing_text or ""
    sections = []  # (id, nome, [membros])
    cur = None
    for line in text.splitlines():
        m = re.match(r"#(\d+)\s+(.*)$", line.strip())
        if m:
            cur = (int(m.group(1)), m.group(2).strip(), [])
            sections.append(cur)
        elif line.strip() and cur is not None:
            cur[2].append(line.strip())
    used = {s[0] for s in sections}
    for nome, members in collections.items():
        target = next((s for s in sections if s[1].lower() == nome.lower()), None)
        if target is None:
            cid = 1001
            while cid in used:
                cid += 1
            used.add(cid)
            target = (cid, nome, [])
            sections.append(target)
        have = {m.lower() for m in target[2]}
        for m in members:
            if m.lower() not in have:
                target[2].append(m)
    out = []
    for cid, nome, members in sections:
        out.append(f"#{cid} {nome}")
        out.extend(members)
    return "\n".join(out) + "\n"


def emit_series360(games_tids, args):
    """Pacote Series360: capas/fundos .bin + trechos de mescla.

    Com --series360-dir (copia da pasta dele no PC): grava arte em
    capas//fundos/ (sem sobrescrever salvo --force-art) e mescla
    colecoes.txt com backup colecoes.txt.bak. Sem ele: tudo vai para
    <out>/series360/ como pacote + trechos para colar a mao.
    nomes/faixas/descricoes vao sempre como trecho separado: a chave
    de nomes.txt/faixas.txt e um id interno por copia (hash nao
    fechado; existe forma T<TitleID> observada) e a descricao da
    tela do jogo vem do banco do Aurora, nao de arquivo do Series360.
    """
    root = Path(args.series360_dir) if args.series360_dir else Path(args.out) / "series360"
    collections = {}
    nomes, faixas, descricoes = [], [], {}
    for game, tid in games_tids:
        nome_col = game["display"] if args.colecao_por_sistema else "Retrogames"
        console_path = (args.console_retro.rstrip("\\/") + "\\" +
                        system_folder_name(game["display"]) + "\\" +
                        game_folder_name(game["clean"]) + "\\default.xex")
        collections.setdefault(nome_col, []).append(console_path)
        nomes.append(f"T{tid:08X}|{game['clean']}")
        faixas.append(f"T{tid:08X}|3")  # 3=homebrew observado; conferir
        desc_src = game["rom_file"].with_suffix(".txt")
        descricoes[tid] = (desc_src.read_text(encoding="utf-8", errors="replace")
                           if desc_src.exists() else
                           f"{game['clean']} ({game['display']}) via Salvia.\n")
        if args.dry_run:
            print(f"  series360: capas/{tid:08X}.bin fundos/{tid:08X}.bin "
                  f"colecao={nome_col}")
            continue
        for kind, sub, packer in (("capa", "capas", s3art.capa_bin),
                                  ("fundo", "fundos", s3art.fundo_bin)):
            dest = root / sub / f"{tid:08X}.bin"
            if dest.exists() and not args.force_art:
                continue
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(packer(art_image(
                game, args.thumbs, kind,
                com_faixa=not getattr(args, "sem_faixa", False),
                baixar=not getattr(args, "sem_baixar", False),
                salvia_assets=getattr(args, "salvia_assets", None))))
    if args.dry_run:
        return
    root.mkdir(parents=True, exist_ok=True)
    if args.series360_dir:
        col_path = root / "colecoes.txt"
        old = col_path.read_text(encoding="utf-8", errors="replace") if col_path.exists() else ""
        merged = merge_colecoes(old, collections)
        if merged != old:
            if col_path.exists():
                (root / "colecoes.txt.bak").write_text(old, encoding="utf-8")
            col_path.write_text(merged, encoding="utf-8")
    else:
        (root / "colecoes-retro.txt").write_text(
            merge_colecoes("", collections), encoding="utf-8")
    (root / "nomes-retro.txt").write_text("\n".join(nomes) + "\n", encoding="utf-8")
    (root / "faixas-retro.txt").write_text("\n".join(faixas) + "\n", encoding="utf-8")
    ddir = root / "descricoes"
    ddir.mkdir(exist_ok=True)
    for tid, text in descricoes.items():
        (ddir / f"{tid:08X}.txt").write_text(text, encoding="utf-8")
    # Descricao de verdade mora no content.db do Aurora (colunas
    # Description/Developer/Publisher/ReleaseDate de ContentItems);
    # o Series360 le esse banco so leitura (usar_aurora.txt=1).
    # Emitimos SQL aditivo (UPDATE por TitleId, so onde vazio) e um
    # script Lua p/ o Utility Script do Aurora -- nunca mexemos no
    # banco direto. Aplicar com Aurora fechado e backup do content.db.
    sql = ["-- Descricoes retro p/ Aurora content.db (backup antes!)",
           "-- Conferir colunas: PRAGMA table_info(ContentItems);",
           "BEGIN TRANSACTION;"]
    lua = ["-- Metrone: descricoes retro via Aurora Utility Script",
           "-- Rodar dentro do Aurora depois da varredura dos stubs.",
           "local jogos = {"]
    for game, tid in games_tids:
        desc = descricoes[tid].strip().replace("'", "''")
        sql.append(
            "UPDATE ContentItems SET Description = '%s' "
            "WHERE TitleId = %d AND (Description IS NULL OR Description = '');"
            % (desc, tid))
        lua.append("  { tid = 0x%08X, nome = %r, desc = %r },"
                   % (tid, game["clean"], descricoes[tid].strip()))
    sql.append("COMMIT;")
    lua += ["}",
            "for _, j in ipairs(jogos) do",
            "  local achados = Content.FindContent(j.tid)",
            "  if achados then",
            "    for _, c in ipairs(achados) do",
            "      Content.SetTitle(c.Id or c.id, j.nome)",
            "      Content.SetDescription(c.Id or c.id, j.desc)",
            "    end",
            "  end",
            "end"]
    (root / "descricoes-aurora.sql").write_text("\n".join(sql) + "\n", encoding="utf-8")
    (root / "descricoes-aurora.lua").write_text("\n".join(lua) + "\n", encoding="utf-8")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--roms", required=True, help="pasta roms/<sistema>/ no PC")
    ap.add_argument("--out", required=True, help="saida Retro/ no PC")
    ap.add_argument("--stub", required=True, help="rom-stub.xex compilado")
    ap.add_argument("--console-roms", default=r"Hdd1:\Apps\Salvia360\roms",
                    help=r"caminho das ROMs no console (padrao: pasta roms do Salvia)")
    ap.add_argument("--console-salvia", default=r"Hdd1:\Apps\Salvia360",
                    help=r"pasta do Salvia no console (ex. Usb0:\Salvia)")
    ap.add_argument("--core-map", help='JSON {"sistema": "Core.xex"}')
    ap.add_argument("--console-cores", default=r"Hdd1:\Apps\Salvia360",
                    help=r"pasta do Salvia no console (autoboot.ini ao lado do core)")
    ap.add_argument("--retorno", default=r"game:\default.xex",
                    help="dash de origem p/ o campo retorno= do autoboot")
    ap.add_argument("--modo", choices=("autoboot", "launchdata"),
                    default="autoboot",
                    help="autoboot grava autoboot.ini; launchdata so ROM")
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--series360", action="store_true",
                    help="gera pacote Series360 (capas/fundos .bin + colecoes)")
    ap.add_argument("--series360-dir",
                    help="copia da pasta Series360 no PC p/ mesclar com backup")
    ap.add_argument("--thumbs",
                    help="cache libretro-thumbnails (padrao: "
                         "<out>/.thumbs-cache, baixado no fluxo)")
    ap.add_argument("--sem-baixar", action="store_true",
                    help="nao baixar capas (padrao: baixa p/ o cache; "
                         "falha vira procedural com faixa + aviso)")
    ap.add_argument("--console-retro", default=r"Usb0:\Retro",
                    help=r"onde a arvore Retro/ mora no console")
    ap.add_argument("--colecao-por-sistema", action="store_true",
                    help="uma colecao por sistema (padrao: Retrogames)")
    ap.add_argument("--force-art", action="store_true",
                    help="sobrescreve capa/fundo .bin existente")
    ap.add_argument("--salvia-assets",
                    help="pasta assets/ do Salvia no PC (ex. "
                         "F:/Apps/Salvia360/assets): logo original "
                         "do console (title.png) na faixa da capa, "
                         "lido de la, nunca copiado")
    ap.add_argument("--sem-faixa", action="store_true",
                    help="capa sem faixa embutida (padrao: faixa do "
                         "console na capa; ocultar a do Series360 "
                         "com faixa=0 no config.ini dele)")
    args = ap.parse_args(argv)

    roms, out = Path(args.roms), Path(args.out)
    if not args.thumbs:
        args.thumbs = str(out / ".thumbs-cache")
    stub = Path(args.stub).read_bytes()
    core_map = json.loads(Path(args.core_map).read_text()) if args.core_map else {}
    table_path = out / "titleids.json"
    table = json.loads(table_path.read_text()) if table_path.exists() else {}

    games = plan(roms, core_map)
    games_tids = []
    for game in games:
        tid = assign_title_id(game["system"], game["clean"], table)
        games_tids.append((game, tid))
        dest = out / system_folder_name(game["display"]) / \
            game_folder_name(game["clean"])
        print(f"{system_folder_name(game['display'])}/"
              f"{game_folder_name(game['clean'])}  titleid={tid:08X}  "
              f"core={game['core']}  rom={game['rom_file'].name}")
        if args.dry_run:
            continue
        dest.mkdir(parents=True, exist_ok=True)
        xex = patch_title_id(stub, tid)
        target = dest / "default.xex"
        if not target.exists() or target.read_bytes() != xex:
            target.write_bytes(xex)
        txt = rom_txt(game, tid, args.console_roms, args.console_salvia,
                      args.console_cores, args.retorno, args.modo)
        txt_path = dest / "rom.txt"
        # Nao sobrescreve rom.txt editado a mao (ips/som/opcoes do dono).
        if not txt_path.exists():
            txt_path.write_text(txt, encoding="utf-8")
        # capa.png ao lado do stub: mesma arte da dash (424x600,
        # faixa embutida) p/ Aurora/Metrone lerem sem o .bin.
        if not (dest / "capa.png").exists():
            art_image(game, args.thumbs, "capa",
                      com_faixa=not args.sem_faixa,
                      baixar=not args.sem_baixar,
                      salvia_assets=args.salvia_assets).save(
                          dest / "capa.png")
    if args.series360 or args.series360_dir:
        emit_series360(games_tids, args)
    if not args.dry_run:
        out.mkdir(parents=True, exist_ok=True)
        table_path.write_text(json.dumps(table, indent=1, sort_keys=True),
                              encoding="utf-8")
    for aviso in AVISOS_ARTE:
        print("aviso:", aviso)
    print(f"{len(games)} jogo(s)" + (" (dry-run, nada gravado)" if args.dry_run else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
