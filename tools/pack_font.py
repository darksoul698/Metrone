#!/usr/bin/env python3
"""Empacota fonte aberta (TTF) no formato proprio MTF1 do Metrone.

Uso:
  pack_font.py --font DejaVuSans.ttf --out assets/fontes/fontes.bin
  pack_font.py --font X.ttf --out fontes_c.bin --compact
  pack_font.py --font X.ttf --out fontes_hd.bin --hd

Gera atlas A8 + metricas (docs/ASSETS.md). Sem PIL, gera atlas
sintetico de teste (caixas) para validar o loader.
"""
import argparse, struct, sys

SIZES = [11, 13, 15, 17, 20, 22, 26, 30, 32, 44]
CHARSET = (list(range(0x20, 0x7F)) + list(range(0xA0, 0x100)) +
           [0x2013, 0x2014, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022,
            0x2026, 0x2122])
ICONS = list(range(0xE700, 0xE714))  # icones procedurais proprios


def shelf_pack(items, atlas_w, atlas_h):
    """items: lista de (w,h). Retorna [(x,y)] ou None se nao couber."""
    x = y = row_h = 0
    pos = []
    for w, h in items:
        if x + w > atlas_w:
            x = 0
            y += row_h + 1
            row_h = 0
        if y + h > atlas_h or w > atlas_w:
            return None
        pos.append((x, y))
        x += w + 1
        row_h = max(row_h, h)
    return pos


def render_glyphs(font_path, scale, compact):
    """Retorna subfontes: [(nominal, ascent, line, [(cp,img,offx,offy,adv)])]"""
    from PIL import Image, ImageDraw, ImageFont
    squeeze = 0.85 if compact else 1.0
    subfonts = []
    for nominal in SIZES:
        px = max(6, round(nominal * scale))
        font = ImageFont.truetype(font_path, px)
        ascent, descent = font.getmetrics()
        if compact:
            ascent = round(ascent * 0.9)
        glyphs = []
        for cp in CHARSET:
            ch = chr(cp)
            adv = round(font.getlength(ch) * squeeze)
            bbox = font.getbbox(ch)
            if bbox is None or cp == 0x20:
                glyphs.append((cp, None, 0, 0, max(adv, 1)))
                continue
            w = max(1, bbox[2] - bbox[0])
            h = max(1, bbox[3] - bbox[1])
            img = Image.new("L", (w, h), 0)
            ImageDraw.Draw(img).text((-bbox[0], -bbox[1]), ch,
                                     font=font, fill=255)
            if compact and w > 2:
                img = img.resize((max(1, round(w * squeeze)), h),
                                 Image.LANCZOS)
            glyphs.append((cp, img, round(bbox[0] * squeeze),
                           ascent + bbox[1], max(adv, 1)))
        line = round((ascent + descent) * (0.9 if compact else 1.0))
        subfonts.append((nominal, ascent, line, glyphs))
    # Subfonte de icones: formas simples desenhadas, arte propria.
    nominal, px = 20, round(20 * scale)
    glyphs = []
    for i, cp in enumerate(ICONS):
        img = Image.new("L", (px, px), 0)
        d = ImageDraw.Draw(img)
        m = max(1, px // 8)
        if i % 4 == 0:
            d.ellipse([m, m, px - m, px - m], outline=255, width=2)
        elif i % 4 == 1:
            d.rectangle([m, m, px - m, px - m], outline=255, width=2)
        elif i % 4 == 2:
            d.polygon([(m, m), (px - m, px // 2), (m, px - m)], fill=255)
        else:
            d.line([m, px // 2, px - m, px // 2], fill=255, width=3)
            d.line([px // 2, m, px // 2, px - m], fill=255, width=3)
        glyphs.append((cp, img, 0, 0, px + 2))
    subfonts.append((nominal, px, px + 4, glyphs))
    return subfonts


def synthetic(scale, compact):
    from PIL import Image, ImageDraw
    subfonts = []
    for nominal in SIZES:
        px = max(6, round(nominal * scale))
        glyphs = []
        for cp in CHARSET:
            img = Image.new("L", (px // 2, px), 0)
            ImageDraw.Draw(img).rectangle(
                [0, 0, px // 2 - 1, px - 1], outline=255)
            glyphs.append((cp, img, 0, 0, px // 2 + 2))
        subfonts.append((nominal, px, px + 4, glyphs))
    return subfonts


def pack(font_path, out_path, compact=False, hd=False):
    scale = 1.5 if hd else 1.0
    atlas_w, atlas_h = 1024, 2048 if hd else 1024
    try:
        subfonts = render_glyphs(font_path, scale, compact)
    except ImportError:
        print("PIL indisponivel: atlas sintetico de teste", file=sys.stderr)
        subfonts = synthetic(scale, compact)
    flat = [g for _, _, _, gs in subfonts for g in gs if g[1] is not None]
    pos = shelf_pack([(g[1].width, g[1].height) for g in flat],
                     atlas_w, atlas_h)
    if pos is None:
        raise SystemExit("atlas nao coube: aumente o atlas ou reduza tamanhos")
    from PIL import Image
    atlas = Image.new("L", (atlas_w, atlas_h), 0)
    placed = {}
    for g, (x, y) in zip(flat, pos):
        atlas.paste(g[1], (x, y))
        placed[id(g[1])] = (x, y)  # imagem e unica por glifo
    out = bytearray()
    out += b"MTF1" + struct.pack(">HHHHH", 1, atlas_w, atlas_h,
                                  len(subfonts), round(scale * 100))
    out += struct.pack(">H", 0)
    for nominal, ascent, line, glyphs in subfonts:
        out += struct.pack(">HHHH", nominal, ascent, line, len(glyphs))
        for cp, img, offx, offy, adv in glyphs:
            x, y = placed.get(id(img), (0, 0)) if img is not None else (0, 0)
            out += struct.pack(">IHHHHhhH", cp, x, y,
                               img.width if img else 0,
                               img.height if img else 0,
                               offx, offy, adv)
    out += atlas.tobytes()
    with open(out_path, "wb") as f:
        f.write(out)
    return len(out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--font", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--compact", action="store_true")
    ap.add_argument("--hd", action="store_true")
    a = ap.parse_args()
    n = pack(a.font, a.out, a.compact, a.hd)
    print(f"{a.out}: {n} bytes")


if __name__ == "__main__":
    main()
