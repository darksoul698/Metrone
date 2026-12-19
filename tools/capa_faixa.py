#!/usr/bin/env python3
"""Capa retro com faixa do console embutida (padrao das dashes).

A capa sai no formato que a dash usa: Series360 S3DV 424x600
(tools/s3art.py), nome do arquivo = TitleID do stub. A faixa vai
desenhada na propria arte -- faixa preta com grade quadriculada fina
(estilo caixa original Sega), apenas o nome do console em branco,
sem slogan; com --salvia-assets, o logo original do console
(title.png dos assets do Salvia do dono, lido de la e nunca
copiado p/ o repo) entra centralizado na faixa, sem deformar.
Sem logo, fallback e o nome em texto. A cor da grade varia
para identificar de longe. Entao a faixa lateral do Series360 pode
ficar oculta (config.ini faixa=0, global) sem duplicar: a nossa ja
vai pronta na capa.

Arte de entrada (libretro-thumbnails Named_Boxarts ou capa ao lado
da ROM) entra abaixo da faixa sem deformar: vertical/quadrada com
crop "cover" ancorado no topo; horizontal (caixa de SNES e afins)
inteira, ajustada pela largura, sobre fundo desfocado/escurecido
da propria arte preenchendo o resto do corpo. Nome do jogo so no
corpo procedural (sem arte); com arte, a dash ja mostra o texto.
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


def _body_from_art(art, w, h):
    """Corpo da capa a partir da arte, sem deformar nunca.

    Horizontal (caixa de SNES, N64...): arte inteira ajustada
    pela largura, no terco superior do corpo; o resto e a
    propria arte em cover desfocada e escurecida. Vertical ou
    quadrada: cover ancorado no topo, como antes.
    """
    from PIL import Image, ImageEnhance, ImageFilter
    img = art.convert("RGB")
    if img.width <= img.height:
        return _cover_top(img, w, h)
    fundo = _cover_top(img, w, h).filter(
        ImageFilter.GaussianBlur(radius=18))
    fundo = ImageEnhance.Brightness(fundo).enhance(0.45)
    fit_h = max(1, round(w * img.height / img.width))
    fitted = img.resize((w, fit_h), Image.LANCZOS)
    fundo.paste(fitted, (0, max(0, (h - fit_h) // 3)))
    return fundo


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


# Pasta do sistema nos assets do Salvia pode usar outro nome que a
# pasta de ROMs; tentamos o sistema e os apelidos conhecidos.
LOGO_ALIASES = {
    "genesis": ["genesis", "megadrive", "mega-drive", "md"],
    "megadrive": ["megadrive", "genesis", "mega-drive", "md"],
    "sms": ["sms", "mastersystem", "master-system", "sega-master-system"],
    "snes": ["snes", "super-nintendo", "supernintendo"],
    "nes": ["nes", "nintendo", "famicom"],
    "n64": ["n64", "nintendo64", "nintendo-64"],
    "psx": ["psx", "ps1", "playstation", "psone"],
    "ps1": ["ps1", "psx", "playstation", "psone"],
    "gb": ["gb", "gameboy", "game-boy"],
    "gba": ["gba", "gameboyadvance", "game-boy-advance"],
    "gg": ["gg", "gamegear", "game-gear"],
    "megacd": ["megacd", "segacd", "sega-cd", "mega-cd"],
    "pce": ["pce", "pcengine", "pc-engine", "tg16"],
    "arcade": ["arcade", "fbneo", "mame"],
    "fbneo": ["fbneo", "arcade", "mame"],
    "mame2003": ["mame2003", "mame", "arcade"],
}


def find_logo(salvia_assets, system):
    """title.png do sistema nos assets do Salvia do dono, ou None.

    salvia_assets e a pasta assets/ da instalacao dele (no PC, ex.
    F:/Apps/Salvia360/assets). Somente leitura: o logo nunca e
    copiado p/ o repo, so assentado na capa gerada p/ ele.
    """
    if not salvia_assets:
        return None
    base = Path(salvia_assets)
    if not base.is_dir():
        return None
    syskey = (system or "").lower()
    for name in LOGO_ALIASES.get(syskey, [syskey]):
        for cand in (base / name / "title.png",
                     base / name / "title_bkg" / "title.png"):
            if cand.is_file():
                return cand
    # Pasta ja e a do sistema (assets/<emu>/)?
    direct = base / "title.png"
    return direct if direct.is_file() else None


def _logo_on_band(logo, w, band, fundo):
    """Logo escalado sem deformar p/ caber na faixa, ou None.

    Transparencia assenta direto; fundo branco/claro vira
    transparencia (logos das fotos sao brancos s/ fundo escuro);
    fundo escuro opaco ganha placa do proprio fundo, sem halo.
    """
    from PIL import Image
    try:
        img = logo if hasattr(logo, "size") else Image.open(logo)
        img = img.convert("RGBA")
    except Exception:
        return None
    # Recorta margem transparente/branca p/ logo ocupar a faixa.
    alpha = img.getchannel("A")
    had_alpha = alpha.getextrema()[0] < 250
    bbox = alpha.getbbox() if had_alpha else None
    if bbox:
        img = img.crop(bbox)
    max_w, max_h = w - 32, band - 12
    scale = min(max_w / img.width, max_h / img.height)
    if scale <= 0:
        return None
    img = img.resize((max(1, round(img.width * scale)),
                      max(1, round(img.height * scale))), Image.LANCZOS)
    # Branco opaco -> transparente (assenta no preto quadriculado);
    # na faixa clara do Master System o branco ja combina.
    if sum(fundo) < 200 and not had_alpha:
        px = img.load()
        for yy in range(img.height):
            for xx in range(img.width):
                r, g, b, a = px[xx, yy]
                if a > 0 and r > 235 and g > 235 and b > 235:
                    px[xx, yy] = (r, g, b, 0)
    return img



def compose_capa(system, display, clean, art=None, com_faixa=True,
                 logo=None):
    """Retorna PIL Image 424x600 pronta p/ s3art.capa_bin / PNG."""
    from PIL import Image, ImageDraw
    w, h = s3art.CAPA_W, s3art.CAPA_H
    nome, cor = faixa_info(system, display)
    band = FAIXA_H if com_faixa else 0
    body_h = h - band
    if art is not None:
        body = _body_from_art(art, w, body_h)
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
    if logo is not None:
        lg = _logo_on_band(logo, w, band, fundo)
        if lg is not None:
            # Placa na cor do fundo atras do logo p/ grade nao brigar.
            x = (w - lg.width) // 2
            y = (band - lg.height) // 2
            d.rectangle([x - 10, 4, x + lg.width + 10, band - 6],
                        fill=fundo)
            img.paste(lg, (x, y), lg)
            return img
    text = nome.upper()
    font = _text_fit(d, text, w - 48, 36)
    # Placa na cor do fundo atras do nome p/ grade nao brigar.
    tw = d.textlength(text, font=font)
    d.rectangle([16, 10, 32 + tw, band - 12], fill=fundo)
    d.text((24, band // 2 - 2), text, font=font, fill=texto_cor,
           anchor="lm")
    return img


def capa_bin_faixa(system, display, clean, art=None, com_faixa=True,
                   logo=None):
    """Bytes S3DV 424x600 com faixa embutida (nome = TitleID.bin)."""
    img = compose_capa(system, display, clean, art, com_faixa, logo)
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
