#!/usr/bin/env python3
"""Empacota faixa/imagem no formato proprio MTBX do Metrone.

Uso:
  pack_banner.py --all --out-dir assets/faixas     # procedurais proprias
  pack_banner.py --image arte.png --out assets/faixas/faixa_360.bin
  pack_banner.py --image arte.ppm --out capa.bin --argb

Padrao: DXT1 (94x512 vira ~24 KB). --argb grava pixels crus.
Arte procedural e gerada aqui (gradiente + nome da plataforma),
sem copiar arte de nenhum outro projeto.
"""
import argparse, struct

# Cores proprias por plataforma: (topo, base, rotulo)
PLATFORMS = {
    "360":      ((62, 155, 53),  (18, 59, 30),   "XBOX 360"),
    "xbla":     ((240, 138, 28), (107, 58, 8),   "ARCADE"),
    "indie":    ((255, 198, 26), (122, 77, 0),   "INDIE"),
    "xbox":     ((46, 125, 50),  (5, 5, 5),      "XBOX"),
    "homebrew": ((47, 140, 240), (15, 53, 102),  "HOMEBREW"),
}
W, H = 94, 512


def procedural(name):
    from PIL import Image, ImageDraw, ImageFont
    top, bottom, label = PLATFORMS[name]
    img = Image.new("RGB", (W, H))
    d = ImageDraw.Draw(img)
    for y in range(H):
        t = y / (H - 1)
        d.line([(0, y), (W, y)],
               fill=tuple(round(top[i] + (bottom[i] - top[i]) * t)
                          for i in range(3)))
    d.rectangle([W - 6, 0, W - 1, H - 1], fill=(255, 255, 255))
    try:
        font = ImageFont.truetype(
            "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 30)
    except Exception:
        font = ImageFont.load_default()
    text = Image.new("RGBA", (H, 44), (0, 0, 0, 0))
    ImageDraw.Draw(text).text((12, 4), label, font=font,
                              fill=(255, 255, 255, 255))
    img.paste(text.rotate(90, expand=True), (8, 24),
              text.rotate(90, expand=True))
    return img.convert("RGBA")


def load_image(path):
    from PIL import Image
    return Image.open(path).convert("RGBA")


def to565(r, g, b):
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def encode_dxt1(img):
    """Encoder DXT1 simples (min/max por bloco), suficiente p/ faixa."""
    w, h = img.size
    px = img.load()
    out = bytearray()
    for by in range(0, h, 4):
        for bx in range(0, w, 4):
            block = [px[min(bx + i % 4, w - 1), min(by + i // 4, h - 1)]
                     for i in range(16)]
            colors = [(r, g, b) for r, g, b, a in block]
            cmin = tuple(min(c[i] for c in colors) for i in range(3))
            cmax = tuple(max(c[i] for c in colors) for i in range(3))
            e0, e1 = to565(*cmax), to565(*cmin)
            if e0 < e1:
                e0, e1 = e1, e0
                cmax, cmin = cmin, cmax
            pal = [cmax, cmin,
                   tuple((2 * cmax[i] + cmin[i]) // 3 for i in range(3)),
                   tuple((cmax[i] + 2 * cmin[i]) // 3 for i in range(3))]
            bits = 0
            for r, g, b, a in block:
                best = min(range(4), key=lambda k: sum(
                    (pal[k][i] - (r, g, b)[i]) ** 2 for i in range(3)))
                bits = (bits << 2) | best
            out += struct.pack(">HHI", e0, e1, bits)
    return bytes(out)


def pack(img, out_path, argb=False):
    w, h = img.size
    if argb:
        payload = bytearray()
        for r, g, b, a in img.getdata():
            payload += bytes([a, r, g, b])
        fmt = 0
    else:
        payload = encode_dxt1(img)
        fmt = 1
    header = b"MTBX" + struct.pack(">HHHHI", 1, fmt, w, h, len(payload))
    with open(out_path, "wb") as f:
        f.write(header + payload)
    return len(header) + len(payload)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--out-dir", default="assets/faixas")
    ap.add_argument("--image")
    ap.add_argument("--out")
    ap.add_argument("--argb", action="store_true")
    a = ap.parse_args()
    import os
    if a.all:
        os.makedirs(a.out_dir, exist_ok=True)
        for name in PLATFORMS:
            path = os.path.join(a.out_dir, f"faixa_{name}.bin")
            print(path, pack(procedural(name), path, a.argb), "bytes")
    elif a.image and a.out:
        print(a.out, pack(load_image(a.image), a.out, a.argb), "bytes")
    else:
        ap.error("use --all ou --image/--out")


if __name__ == "__main__":
    main()
