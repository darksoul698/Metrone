#!/usr/bin/env python3
"""Capa retro com faixa do console embutida (padrao das dashes).

A capa sai no formato que a dash usa: Series360 S3DV 424x600
(tools/s3art.py), nome do arquivo = TitleID do stub. A faixa vai
desenhada na propria arte -- faixa preta com grade quadriculada fina
(estilo caixa original Sega), apenas o nome do console em branco,
sem slogan e sem logo oficial; a cor da grade varia por sistema
para identificar de longe. Entao a faixa lateral do Series360 pode
ficar oculta (config.ini faixa=0, global) sem duplicar: a nossa ja
vai pronta na capa.

Arte de entrada (libretro-thumbnails Named_Boxarts ou capa ao lado
da ROM) entra abaixo da faixa com crop "cover" centrado no topo,
sem deformar. Sem arte, fundo procedural nosso com inicial/nome.
"""
import colorsys
from pathlib import Path

import s3art

# sistema -> (nome na faixa, cor da faixa RGB)
FAIXAS = {
    "nes": ("Nintendo", (198, 40, 40)),
    "snes": ("Super Nintendo", (106, 76, 147)),
    "genesis": ("Mega Drive", (64, 190, 160)),
    "megadrive": ("Mega Drive", (64, 190, 160)),
    "megacd": ("Mega CD", (2, 119, 189)),
    "sega32x": ("Sega 32X", (40, 53, 147)),
    "sms": ("Master System", (200, 30, 40)),
    "gg": ("Game Gear", (0, 105, 92)),
    "gb": ("Game Boy", (85, 139, 47)),
    "gba": ("Game Boy Advance", (69, 39, 160)),
    "n64": ("Nintendo 64", (46, 125, 50)),
    "psx": ("PlayStation", (55, 71, 79)),
    "ps1": ("PlayStation", (55, 71, 79)),
    "pce": ("PC Engine", (239, 108, 0)),
    "pcecd": ("PC Engine CD", (245, 124, 0)),
    "arcade": ("Arcade", (249, 168, 37)),
    "fbneo": ("Arcade", (249, 168, 37)),
    "mame2003": ("Arcade", (249, 168, 37)),
    "atari2600": ("Atari 2600", (191, 54, 12)),
    "atari5200": ("Atari 5200", (160, 64, 20)),
    "atari800": ("Atari 800", (120, 70, 30)),
    "lynx": ("Atari Lynx", (230, 126, 34)),
    "atarilynx": ("Atari Lynx", (230, 126, 34)),
    "c64": ("Commodore 64", (90, 80, 160)),
    "amiga500": ("Amiga 500", (200, 60, 60)),
    "amiga1200": ("Amiga 1200", (180, 50, 70)),
    "amigacd32": ("Amiga CD32", (160, 40, 80)),
    "3do": ("3DO", (78, 52, 46)),
    "ngp": ("Neo Geo Pocket", (30, 90, 160)),
    "vb": ("Virtual Boy", (183, 28, 28)),
    "virtualboy": ("Virtual Boy", (183, 28, 28)),
    "wswan": ("WonderSwan", (0, 121, 107)),
    "wonderswan": ("WonderSwan", (0, 121, 107)),
    "msx": ("MSX", (38, 50, 120)),
    "msx2": ("MSX2", (38, 50, 120)),
    "dos": ("MS-DOS", (60, 60, 60)),
    "x68000": ("Sharp X68000", (80, 80, 90)),
    "scummvm": ("ScummVM", (100, 60, 140)),
    "doom": ("Doom", (140, 30, 20)),
    "quake": ("Quake", (90, 60, 40)),
    "cannonball": ("Arcade", (249, 168, 37)),
}
FAIXA_H = 64  # altura da faixa na capa 424x600

# Padrao nacional reconhecivel: caixa classica brasileira TecToy do
# Master System e grade quadriculada sobre fundo claro/branco, nome
# escuro -- diferente do preto do Mega Drive. Sem logo oficial, so
# padrao de cores/grade + nome. sistema -> (fundo, grade, texto)
ESTILOS_CLAROS = {
    "sms": ((245, 245, 242), (170, 175, 180), (20, 20, 24)),
}


def faixa_info(system, display=""):
    return FAIXAS.get((system or "").lower(),
                      (display or system or "Retro", (70, 70, 80)))


def _font(size, bold=True):
    from PIL import ImageFont
    names = (["DejaVuSans-Bold.ttf", "NotoSans-Bold.ttf",
              "LiberationSans-Bold.ttf"] if bold else
             ["DejaVuSans.ttf", "NotoSans-Regular.ttf"])
    roots = [Path("/usr/share/fonts/truetype/dejavu"),
             Path("/usr/share/fonts/truetype/noto"),
             Path("/usr/share/fonts/truetype/liberation"),
             Path("C:/Windows/Fonts")]
    for root in roots:
        for name in names:
            p = root / name
            if p.exists():
                return ImageFont.truetype(str(p), size)
    try:
        return ImageFont.load_default(size=size)
    except TypeError:
        return ImageFont.load_default()


def _shade(rgb, f):
    return tuple(max(0, min(255, int(c * f))) for c in rgb)


def _text_fit(draw, text, max_w, start=34):
    size = start
    while size > 14:
        font = _font(size)
        if draw.textlength(text, font=font) <= max_w:
            return font
        size -= 2
    return _font(14)


def _cover_top(img, w, h):
    """Cover sem deformar; ancora no topo (titulo da caixa fica)."""
    from PIL import Image
    img = img.convert("RGB")
    scale = max(w / img.width, h / img.height)
    nw, nh = max(w, round(img.width * scale)), max(h, round(img.height * scale))
    img = img.resize((nw, nh), Image.LANCZOS)
    x = (nw - w) // 2
    return img.crop((x, 0, x + w, h))


def _procedural_body(clean, system, w, h):
    from PIL import Image, ImageDraw
    hue = sum((system + "/" + clean).encode()) % 360
    top = tuple(int(c * 255) for c in colorsys.hsv_to_rgb(hue / 360, .55, .30))
    bot = tuple(int(c * 255) for c in
                colorsys.hsv_to_rgb(((hue + 40) % 360) / 360, .65, .10))
    img = Image.new("RGB", (w, h))
    d = ImageDraw.Draw(img)
    for y in range(h):
        t = y / max(1, h - 1)
        d.line([(0, y), (w, y)],
               fill=tuple(int(top[i] + (bot[i] - top[i]) * t) for i in range(3)))
    # Diagonais discretas p/ nao ficar chapado.
    for i in range(-h, w, 56):
        d.line([(i, h), (i + h // 2, 0)], fill=_shade(top, 1.25), width=10)
    d.text((w // 2, h // 2 - 40), (clean[:1] or "?").upper(),
           font=_font(190), fill=(255, 255, 255), anchor="mm",
           stroke_width=3, stroke_fill=_shade(bot, 0.7))
    name = clean if len(clean) <= 26 else clean[:25] + "…"
    d.text((w // 2, h - 56), name, font=_text_fit(d, name, w - 40, 36),
           fill=(240, 240, 240), anchor="mm")
    return img


def compose_capa(system, display, clean, art=None, com_faixa=True):
    """Retorna PIL Image 424x600 pronta p/ s3art.capa_bin / PNG."""
    from PIL import Image, ImageDraw
    w, h = s3art.CAPA_W, s3art.CAPA_H
    nome, cor = faixa_info(system, display)
    band = FAIXA_H if com_faixa else 0
    body_h = h - band
    if art is not None:
        body = _cover_top(art, w, body_h)
    else:
        body = _procedural_body(clean, system, w, body_h)
    img = Image.new("RGB", (w, h))
    img.paste(body, (0, band))
    if not com_faixa:
        return img
    d = ImageDraw.Draw(img)
    # Faixa preta com grade quadriculada fina na cor do sistema
    # (referencia: caixa original Mega Drive), nome em branco,
    # sem slogan, sem logo oficial.
    claro = ESTILOS_CLAROS.get((system or "").lower())
    if claro:
        fundo, grade, texto_cor = claro
        linha = grade
    else:
        fundo, texto_cor = (8, 8, 10), (255, 255, 255)
        grade = tuple(int(c + (255 - c) * 0.35) for c in cor)
        linha = _shade(grade, 0.55)
    d.rectangle([0, 0, w, band - 1], fill=fundo)
    passo = 14
    for x in range(0, w, passo):
        d.line([(x, 0), (x, band - 1)], fill=linha, width=1)
    for y in range(0, band, passo):
        d.line([(0, y), (w, y)], fill=linha, width=1)
    d.rectangle([0, band - 3, w, band - 1], fill=cor if claro else grade)
    text = nome.upper()
    font = _text_fit(d, text, w - 48, 36)
    # Placa na cor do fundo atras do nome p/ grade nao brigar.
    tw = d.textlength(text, font=font)
    d.rectangle([16, 10, 32 + tw, band - 12], fill=fundo)
    d.text((24, band // 2 - 2), text, font=font, fill=texto_cor,
           anchor="lm")
    return img


def capa_bin_faixa(system, display, clean, art=None, com_faixa=True):
    """Bytes S3DV 424x600 com faixa embutida (nome = TitleID.bin)."""
    img = compose_capa(system, display, clean, art, com_faixa)
    return s3art.pack(b"S3DV", img, s3art.CAPA_W, s3art.CAPA_H)


if __name__ == "__main__":  # amostras p/ aprovacao visual
    import sys
    out = Path(sys.argv[1] if len(sys.argv) > 1 else "amostras-capas")
    out.mkdir(parents=True, exist_ok=True)
    for system, display, clean in (
            ("genesis", "Mega Drive", "Vectorman"),
            ("snes", "Super Nintendo", "Super Mario RPG"),
            ("gb", "Game Boy", "Tetris")):
        img = compose_capa(system, display, clean)
        img.save(out / f"capa-{system}.png")
        (out / f"capa-{system}.bin").write_bytes(
            capa_bin_faixa(system, display, clean))
        print(out / f"capa-{system}.png")
