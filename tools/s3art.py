#!/usr/bin/env python3
"""Arte no formato de cache do Series360 (S3DV capa / S3DB fundo).

Medido nos arquivos reais do dono (2026-12-19), somente formato:
header de 8 bytes = magic + u16be largura + u16be altura, seguido de
DXT1 com palavras BIG-ENDIAN (endpoints RGB565 e indices), blocos 4x4,
sem mipmaps. Capa tipica 424x600 (127208 B) ou 448x632 (141576 B);
fundo 1280x720 (460808 B). Decodificar os exemplos como little-endian
da ruido; big-endian da imagem suave -- e o formato D3D do Xenos.
"""
import struct

CAPA_W, CAPA_H = 424, 600
FUNDO_W, FUNDO_H = 1280, 720


def _rgb565(r, g, b):
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def _expand(v):
    r, g, b = (v >> 11) & 31, (v >> 5) & 63, v & 31
    return (r * 255 // 31, g * 255 // 63, b * 255 // 31)


def encode_dxt1(img):
    """img: PIL Image RGB com w/h multiplos de 4 -> bytes DXT1 BE."""
    w, h = img.size
    px = img.load()
    out = bytearray()
    for by in range(0, h, 4):
        for bx in range(0, w, 4):
            block = [px[bx + x, by + y] for y in range(4) for x in range(4)]
            # Endpoints: par mais distante (busca nos cantos + extremos).
            lo = min(block, key=sum)
            hi = max(block, key=sum)
            c0, c1 = _rgb565(*hi), _rgb565(*lo)
            if c0 < c1:
                c0, c1 = c1, c0
            if c0 == c1:
                c1 = max(0, c1 - 1)
            cols = [_expand(c0), _expand(c1)]
            cols.append(tuple((2 * a + b) // 3 for a, b in zip(cols[0], cols[1])))
            cols.append(tuple((a + 2 * b) // 3 for a, b in zip(cols[0], cols[1])))
            bits = 0
            for i, p in enumerate(block):
                idx = min(range(4), key=lambda k: sum(
                    (p[j] - cols[k][j]) ** 2 for j in range(3)))
                bits |= idx << (2 * i)
            out += struct.pack(">HHI", c0, c1, bits)
    return bytes(out)


def decode_dxt1(data, w, h):
    """Inverso de encode_dxt1 (testes/ida-e-volta). Retorna PIL Image."""
    from PIL import Image
    img = Image.new("RGB", (w, h))
    px = img.load()
    for by in range(h // 4):
        for bx in range(w // 4):
            o = (by * (w // 4) + bx) * 8
            c0, c1, bits = struct.unpack_from(">HHI", data, o)
            cols = [_expand(c0), _expand(c1)]
            if c0 > c1:
                cols.append(tuple((2 * a + b) // 3
                                  for a, b in zip(cols[0], cols[1])))
                cols.append(tuple((a + 2 * b) // 3
                                  for a, b in zip(cols[0], cols[1])))
            else:
                cols.append(tuple((a + b) // 2
                                  for a, b in zip(cols[0], cols[1])))
                cols.append((0, 0, 0))
            for i in range(16):
                px[bx * 4 + i % 4, by * 4 + i // 4] = cols[(bits >> (2 * i)) & 3]
    return img


def _fit(img, w, h):
    """Crop central para a proporcao alvo + resize (cover)."""
    from PIL import Image
    img = img.convert("RGB")
    scale = max(w / img.width, h / img.height)
    nw, nh = max(w, round(img.width * scale)), max(h, round(img.height * scale))
    img = img.resize((nw, nh), Image.LANCZOS)
    x, y = (nw - w) // 2, (nh - h) // 2
    return img.crop((x, y, x + w, y + h))


def procedural(clean, display, w, h, seed_text):
    """Capa/fundo procedural nosso: gradiente escuro + inicial + nome."""
    from PIL import Image, ImageDraw, ImageFont
    hue = sum(seed_text.encode()) % 360
    import colorsys
    top = tuple(int(c * 255) for c in colorsys.hsv_to_rgb(hue / 360, .55, .28))
    bot = tuple(int(c * 255) for c in
                colorsys.hsv_to_rgb(((hue + 40) % 360) / 360, .65, .10))
    img = Image.new("RGB", (w, h))
    d = ImageDraw.Draw(img)
    for y in range(h):
        t = y / max(1, h - 1)
        d.line([(0, y), (w, y)],
               fill=tuple(int(top[i] + (bot[i] - top[i]) * t) for i in range(3)))
    try:
        big = ImageFont.load_default(size=h // 3)
        small = ImageFont.load_default(size=max(18, h // 24))
    except TypeError:  # PIL antigo sem size
        big = small = ImageFont.load_default()
    initial = (clean[:1] or "?").upper()
    d.text((w // 2, h // 2 - h // 10), initial, font=big,
           fill=(255, 255, 255), anchor="mm")
    d.text((w // 2, h - h // 8), clean[:42], font=small,
           fill=(230, 230, 230), anchor="mm")
    d.text((w // 2, h // 14), display.upper(), font=small,
           fill=(200, 220, 200), anchor="mm")
    return img


def pack(magic, img, w, h):
    return magic + struct.pack(">HH", w, h) + encode_dxt1(_fit(img, w, h))


def capa_bin(img):
    return pack(b"S3DV", img, CAPA_W, CAPA_H)


def fundo_bin(img):
    return pack(b"S3DB", img, FUNDO_W, FUNDO_H)


def parse_header(data):
    if len(data) < 8 or data[:2] != b"S3":
        raise ValueError("nao e arte S3*")
    w, h = struct.unpack_from(">HH", data, 4)
    return data[:4], w, h
