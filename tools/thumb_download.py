#!/usr/bin/env python3
"""Download de capas libretro-thumbnails com cache local.

Uso pessoal: baixa Named_Boxarts (capa) e Named_Snaps/Titles
(fundo) de thumbnails.libretro.com para o cache local do dono,
uma vez por jogo; depois tudo e offline. Falha de rede/404 nao
quebra o fluxo: retorna None e o chamador usa capa procedural
com faixa + aviso na fila. Nunca baixa ROM, so arte.
"""
import html, re, urllib.parse, urllib.request
from pathlib import Path

BASE = "https://thumbnails.libretro.com"
KINDS = {"capa": ["Named_Boxarts"],
         "fundo": ["Named_Snaps", "Named_Titles", "Named_Boxarts"]}


def thumb_name(stem):
    return re.sub(r'[&*/:<>?\\|]', "_", stem)


def _fetch(url, timeout=20):
    req = urllib.request.Request(
        url, headers={"User-Agent": "Metrone/0.1 (uso pessoal)"})
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return r.read()


def ensure_thumb(cache, thumb_system, kind, names, fetch=_fetch):
    """Retorna Path da arte no cache, baixando se faltar; ou None.

    names: candidatos em ordem (nome DAT/No-Intro, stem do arquivo,
    nome limpo). Cache: <cache>/<Sistema>/<Tipo>/<Nome>.png, igual
    ao layout libretro-thumbnails que find_art ja le.
    """
    if not cache or not thumb_system:
        return None
    seen = []
    for name in names:
        n = thumb_name(name or "")
        if n and n not in seen:
            seen.append(n)
    for folder in KINDS.get(kind, ["Named_Boxarts"]):
        for name in seen:
            dest = Path(cache) / thumb_system / folder / (name + ".png")
            if dest.exists() and dest.stat().st_size > 0:
                return dest
    def grab(folder, name):
        repo = thumb_system.replace(" ", "_")
        urls = ["{}/{}/{}/{}.png".format(
                    BASE, urllib.parse.quote(thumb_system),
                    folder, urllib.parse.quote(name)),
                "https://raw.githubusercontent.com/libretro-thumbnails/"
                "{}/master/{}/{}.png".format(
                    repo, folder, urllib.parse.quote(name))]
        data = None
        for url in urls:
            try:
                data = fetch(url)
                break
            except Exception:
                continue
        if data is None:
            return None
        if not data or data[:8] != b"\x89PNG\r\n\x1a\n":
            return None
        dest = Path(cache) / thumb_system / folder / (name + ".png")
        dest.parent.mkdir(parents=True, exist_ok=True)
        tmp = dest.with_suffix(".png.tmp")
        tmp.write_bytes(data)
        tmp.replace(dest)
        return dest

    # Variantes de regiao No-Intro a partir do titulo limpo
    # (Vectorman -> Vectorman (USA, Europe) etc.).
    variants = []
    for name in seen:
        base = re.sub(r"\s*[\(\[].*$", "", name).strip()
        for reg in ("(USA)", "(USA, Europe)", "(World)",
                    "(Europe)", "(Japan)"):
            cand = f"{base} {reg}"
            if cand not in seen and cand not in variants:
                variants.append(cand)
    for folder in KINDS.get(kind, ["Named_Boxarts"]):
        for name in seen + variants:
            got = grab(folder, name)
            if got:
                return got
    # Nome exato nao casou: busca
    # no indice do sistema por titulo limpo, preferindo
    # USA > World > Europe > Japan. Indice cacheado em disco.
    clean = re.sub(r"\s*[\(\[].*$", "", seen[-1]).strip().lower()
    if not clean:
        return None
    for folder in KINDS.get(kind, ["Named_Boxarts"]):
        index = Path(cache) / thumb_system / (folder + ".index.txt")
        if index.exists():
            listing = index.read_text(encoding="utf-8", errors="replace")
        else:
            try:
                raw = fetch("{}/{}/{}/".format(
                    BASE, urllib.parse.quote(thumb_system), folder))
                listing = raw.decode("utf-8", "replace")
            except Exception:
                continue
            index.parent.mkdir(parents=True, exist_ok=True)
            index.write_text(listing, encoding="utf-8")
        cands = []
        for href in re.findall(r'href="([^"]+\.png)"', listing):
            name = html.unescape(urllib.parse.unquote(href))[:-4]
            base = re.sub(r"\s*[\(\[].*$", "", name).strip().lower()
            if base == clean:
                rank = next((i for i, r in enumerate(
                    ("(USA", "(World", "(Europe", "(Japan"))
                    if r in name), 9)
                cands.append((rank, name))
        for _, name in sorted(cands):
            got = grab(folder, name)
            if got:
                return got
    return None
