#!/usr/bin/env python3
"""Baixa subconjunto Fluent (MIT) e monta atlas de icones do Metrone.

Uso:
  pack_icons.py --download   baixa SVGs oficiais + LICENSE, depois empacota
  pack_icons.py              empacota a partir dos SVGs locais

Saidas:
  assets/icones-src/fluent/*.svg     SVGs oficiais (microsoft/fluentui-system-icons)
  assets/icones-src/proprios/*.svg   botoes Xbox desenhados por nos
  assets/icones/icones.bin           MTF1 com 2 subfontes de icones (32 e 48)
  assets/icones/icones.json          manifesto nome->codepoint/retangulo
  assets/icones-src/preview.png      folha de contato p/ aprovacao visual

Sem cairosvg/rsvg/inkscape no ambiente: rasterizador proprio de path SVG
(M/L/H/V/C/S/Q/T/A/Z, fill nonzero/even-odd, stroke com juntas redondas),
supersampling 4x, cobertura A8 via PIL. Ver docs/ICONES.md.
"""
import argparse, json, math, os, re, struct, sys
import urllib.parse, urllib.request
import xml.etree.ElementTree as ET

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
SRC = os.path.join(ROOT, "assets/icones-src")
FLUENT_DIR = os.path.join(SRC, "fluent")
OWN_DIR = os.path.join(SRC, "proprios")
OUT_DIR = os.path.join(ROOT, "assets/icones")
BASE = ("https://raw.githubusercontent.com/microsoft/"
        "fluentui-system-icons/main/")
SIZES = [32, 48]          # tamanhos nominais das subfontes de icones
CP_BASE = 0xE000          # area privada
SS = 4                    # supersampling

# slot, pasta no repo, nome do arquivo (ic_fluent_<nome>_24_<estilo>.svg)
ICONS = [
    ("home", "Home", "home"), ("search", "Search", "search"),
    ("library", "Library", "library"), ("apps", "Apps", "apps"),
    ("store", "Shopping Bag", "shopping_bag"),
    ("settings", "Settings", "settings"), ("person", "Person", "person"),
    ("wifi", "WiFi 1", "wifi_1"), ("power", "Power", "power"),
    ("download", "Arrow Download", "arrow_download"),
    ("star", "Star", "star"), ("folder", "Folder", "folder"),
    ("storage", "Hard Drive", "hard_drive"),
    ("xbox_controller", "Xbox Controller", "xbox_controller"),
    ("clock", "Clock", "clock"), ("history", "History", "history"),
    ("thermometer", "Temperature", "temperature"),
    ("play", "Play", "play"), ("pin", "Pin", "pin"),
    ("eye", "Eye", "eye"), ("eye_off", "Eye Off", "eye_off"),
    ("lock", "Lock Closed", "lock_closed"),
    ("checkmark", "Checkmark", "checkmark"),
    ("dismiss", "Dismiss", "dismiss"),
    ("chevron_down", "Chevron Down", "chevron_down"),
    ("chevron_up", "Chevron Up", "chevron_up"),
    ("chevron_left", "Chevron Left", "chevron_left"),
    ("chevron_right", "Chevron Right", "chevron_right"),
    ("more", "More Horizontal", "more_horizontal"),
    ("sign_out", "Sign Out", "sign_out"),
    ("refresh", "Arrow Sync", "arrow_sync"),
    ("image", "Image", "image"), ("color", "Color", "color"),
    ("text_font", "Text Font", "text_font"),
    ("trophy", "Trophy", "trophy"), ("cloud", "Cloud", "cloud"),
    ("usb", "Usb Stick", "usb_stick"),
    ("volume", "Speaker 2", "speaker_2"),
    ("brightness", "Brightness High", "brightness_high"),
    ("games", "Games", "games"), ("heart", "Heart", "heart"),
    ("delete", "Delete", "delete"), ("edit", "Edit", "edit"),
    ("add", "Add", "add"), ("info", "Info", "info"),
    ("warning", "Warning", "warning"), ("globe", "Globe", "globe"),
    ("language", "Local Language", "local_language"),
    ("battery", "Battery 5", "battery_5"),
    ("bluetooth", "Bluetooth", "bluetooth"),
]
STYLES = ["regular", "filled"]

# --- botoes Xbox proprios (SVG simples, traco consistente) ----------------
def _btn(letter_paths):
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" '
            'viewBox="0 0 24 24" fill="none"><circle cx="12" cy="12" r="9.5" '
            'stroke="#212121" stroke-width="1.8"/>'
            + "".join(f'<path d="{d}" stroke="#212121" stroke-width="1.8" '
                      'stroke-linecap="round" stroke-linejoin="round"/>'
                      for d in letter_paths) + "</svg>")

def _pill(label_paths):
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" '
            'viewBox="0 0 24 24" fill="none"><rect x="2.5" y="6" width="19" '
            'height="12" rx="6" stroke="#212121" stroke-width="1.8"/>'
            + "".join(f'<path d="{d}" stroke="#212121" stroke-width="1.6" '
                      'stroke-linecap="round" stroke-linejoin="round"/>'
                      for d in label_paths) + "</svg>")

# letras em tracos simples, caixa ~8x10 centrada
_L = {
    "A": ["M8.5 16.5 L12 7.5 L15.5 16.5", "M10 13.5 L14 13.5"],
    "B": ["M9.5 7.5 L9.5 16.5", "M9.5 7.5 L12.8 7.5 C15 7.5 15 11.5 12.8 11.5 L9.5 11.5",
          "M9.5 11.5 L13.2 11.5 C15.6 11.5 15.6 16.5 13.2 16.5 L9.5 16.5"],
    "X": ["M8.5 8 L15.5 16", "M15.5 8 L8.5 16"],
    "Y": ["M8.5 7.5 L12 12 L15.5 7.5", "M12 12 L12 16.5"],
}
def _small(text, x0=6.2):
    # letras minusculas em tracos, altura 6, largura 3.6
    glyphs = {
        "L": ["M0 0 L0 6 L3.2 6"],
        "R": ["M0 6 L0 0 L2.2 0 C3.8 0 3.8 3 2.2 3 L0 3", "M2 3 L3.6 6"],
        "B": ["M0 0 L0 6", "M0 0 L2 0 C3.4 0 3.4 2.8 2 2.8 L0 2.8",
              "M0 2.8 L2.3 2.8 C3.8 2.8 3.8 6 2.3 6 L0 6"],
        "T": ["M0 0 L3.6 0", "M1.8 0 L1.8 6"],
        "V": ["M0 0 L1.8 6 L3.6 0"],
        "I": ["M1.8 0 L1.8 6"],
        "E": ["M3.4 0 L0 0 L0 6 L3.4 6", "M0 3 L2.8 3"],
        "W": ["M0 0 L0.9 6 L1.8 2.4 L2.7 6 L3.6 0"],
        "M": ["M0 6 L0 0 L1.8 3.4 L3.6 0 L3.6 6"],
        "N": ["M0 6 L0 0 L3.6 6 L3.6 0"],
        "U": ["M0 0 L0 4.6 C0 6.4 3.6 6.4 3.6 4.6 L3.6 0"],
        "G": ["M3.5 1.6 C2.8 0 0.6 0.2 0.2 2.6 C-0.2 5.4 1.6 6.4 3.6 5.6 L3.6 3.4 L2 3.4"],
        "D": ["M0 0 L0 6", "M0 0 L1.6 0 C3.8 0 3.8 6 1.6 6 L0 6"],
    }
    out, x = [], x0
    for ch in text:
        for d in glyphs[ch]:
            out.append(re.sub(r"(-?\d+\.?\d*) (-?\d+\.?\d*)",
                              lambda m: f"{float(m.group(1))+x:.2f} "
                                        f"{float(m.group(2))+9:.2f}", d))
        x += 4.6
    return out

OWN = {
    "btn_a": _btn(_L["A"]), "btn_b": _btn(_L["B"]),
    "btn_x": _btn(_L["X"]), "btn_y": _btn(_L["Y"]),
    "btn_lb": _pill(_small("LB")), "btn_rb": _pill(_small("RB")),
    "btn_lt": _pill(_small("LT")), "btn_rt": _pill(_small("RT")),
    "btn_view": _btn(["M7 9.5 L13 9.5 L13 15.5 L7 15.5 Z",
                      "M10.5 7 L17 7 L17 13"]),
    "btn_menu": _btn(["M8 9 L16 9", "M8 12 L16 12", "M8 15 L16 15"]),
    "btn_guide": _btn(["M12 6.5 C8.8 8.8 6.8 11.8 6.8 14.8 C6.8 16.8 8.4 18 10.2 17.2 "
                       "C11 16.8 11.4 15.8 12 14.6 C12.6 15.8 13 16.8 13.8 17.2 "
                       "C15.6 18 17.2 16.8 17.2 14.8 C17.2 11.8 15.2 8.8 12 6.5 Z"]),
}

# --- download --------------------------------------------------------------
def download():
    os.makedirs(FLUENT_DIR, exist_ok=True)
    got, missing = [], []
    urls = [(f"{slot}_{style}",
             f"{BASE}assets/{urllib.parse.quote(folder)}/SVG/"
             f"ic_fluent_{name}_24_{style}.svg")
            for slot, folder, name in ICONS for style in STYLES]
    urls.append(("LICENSE", BASE + "LICENSE"))
    for fname, url in urls:
        dest = os.path.join(FLUENT_DIR, fname if fname == "LICENSE"
                            else fname + ".svg")
        try:
            with urllib.request.urlopen(url, timeout=30) as r:
                data = r.read()
            with open(dest, "wb") as f:
                f.write(data)
            got.append(fname)
        except Exception as e:  # registra e segue; validacao acusa depois
            missing.append((fname, url, str(e)))
    print(f"baixados: {len(got)}  faltando: {len(missing)}")
    for m in missing:
        print("  FALTOU", m)
    return missing

def write_own():
    os.makedirs(OWN_DIR, exist_ok=True)
    for name, svg in OWN.items():
        with open(os.path.join(OWN_DIR, name + ".svg"), "w") as f:
            f.write(svg + "\n")

# --- parser/rasterizador de path SVG ---------------------------------------
TOKEN = re.compile(r"[MmLlHhVvCcSsQqTtAaZz]|-?\d*\.?\d+(?:e[-+]?\d+)?")

def _flatten_cubic(p0, p1, p2, p3, out, n=24):
    for i in range(1, n + 1):
        t = i / n; u = 1 - t
        out.append((u**3*p0[0] + 3*u*u*t*p1[0] + 3*u*t*t*p2[0] + t**3*p3[0],
                    u**3*p0[1] + 3*u*u*t*p1[1] + 3*u*t*t*p2[1] + t**3*p3[1]))

def _flatten_quad(p0, p1, p2, out, n=16):
    for i in range(1, n + 1):
        t = i / n; u = 1 - t
        out.append((u*u*p0[0] + 2*u*t*p1[0] + t*t*p2[0],
                    u*u*p0[1] + 2*u*t*p1[1] + t*t*p2[1]))

def _flatten_arc(p0, rx, ry, rot, large, sweep, p1, out):
    if rx == 0 or ry == 0 or p0 == p1:
        out.append(p1); return
    rx, ry = abs(rx), abs(ry)
    phi = math.radians(rot % 360); cp, sp = math.cos(phi), math.sin(phi)
    dx, dy = (p0[0]-p1[0])/2, (p0[1]-p1[1])/2
    x1 = cp*dx + sp*dy; y1 = -sp*dx + cp*dy
    lam = x1*x1/rx**2 + y1*y1/ry**2
    if lam > 1:
        s = math.sqrt(lam); rx *= s; ry *= s
    num = rx**2*ry**2 - rx**2*y1**2 - ry**2*x1**2
    den = rx**2*y1**2 + ry**2*x1**2
    co = math.sqrt(max(0.0, num/den)) * (1 if large != sweep else -1)
    cx1, cy1 = co*rx*y1/ry, -co*ry*x1/rx
    cx = cp*cx1 - sp*cy1 + (p0[0]+p1[0])/2
    cy = sp*cx1 + cp*cy1 + (p0[1]+p1[1])/2
    def ang(ux, uy, vx, vy):
        d = math.sqrt((ux*ux+uy*uy)*(vx*vx+vy*vy))
        a = math.acos(max(-1, min(1, (ux*vx+uy*vy)/d)))
        return -a if ux*vy-uy*vx < 0 else a
    th = ang(1, 0, (x1-cx1)/rx, (y1-cy1)/ry)
    dth = ang((x1-cx1)/rx, (y1-cy1)/ry, (-x1-cx1)/rx, (-y1-cy1)/ry)
    if not sweep and dth > 0: dth -= 2*math.pi
    if sweep and dth < 0: dth += 2*math.pi
    n = max(8, int(abs(dth) / (math.pi/16)))
    for i in range(1, n + 1):
        t = th + dth*i/n
        out.append((cp*rx*math.cos(t) - sp*ry*math.sin(t) + cx,
                    sp*rx*math.cos(t) + cp*ry*math.sin(t) + cy))

def parse_path(d):
    """Retorna lista de subpaths [(pontos, fechado)]."""
    toks = TOKEN.findall(d); i = 0; subs = []; cur = None
    x = y = sx = sy = 0.0; cmd = None; prev_c = prev_q = None
    def nums(k):
        nonlocal i
        v = [float(t) for t in toks[i:i+k]]; i += k; return v
    while i < len(toks):
        if toks[i].isalpha():
            cmd = toks[i]; i += 1
            if cmd in "Zz":
                if cur: subs.append((cur, True)); cur = None
                x, y = sx, sy; prev_c = prev_q = None
                continue
        rel = cmd.islower(); c = cmd.upper()
        if c == "M":
            a, b = nums(2)
            if rel: a += x; b += y
            if cur: subs.append((cur, False))
            x, y = sx, sy = a, b; cur = [(x, y)]
            cmd = "l" if rel else "L"; prev_c = prev_q = None
        elif c == "L":
            a, b = nums(2)
            if rel: a += x; b += y
            x, y = a, b; cur.append((x, y)); prev_c = prev_q = None
        elif c == "H":
            (a,) = nums(1); x = x + a if rel else a
            cur.append((x, y)); prev_c = prev_q = None
        elif c == "V":
            (b,) = nums(1); y = y + b if rel else b
            cur.append((x, y)); prev_c = prev_q = None
        elif c in "CS":
            if c == "C":
                a, b, e, f, g, h = nums(6)
            else:
                e, f, g, h = nums(4)
                a, b = (2*x-prev_c[0], 2*y-prev_c[1]) if prev_c else (x, y)
                if rel: e += x; f += y; g += x; h += y
                _flatten_cubic((x, y), (a, b), (e, f), (g, h), cur)
                prev_c, prev_q = (e, f), None; x, y = g, h; continue
            if rel: a += x; b += y; e += x; f += y; g += x; h += y
            _flatten_cubic((x, y), (a, b), (e, f), (g, h), cur)
            prev_c, prev_q = (e, f), None; x, y = g, h
        elif c in "QT":
            if c == "Q":
                a, b, g, h = nums(4)
                if rel: a += x; b += y; g += x; h += y
            else:
                g, h = nums(2)
                if rel: g += x; h += y
                a, b = (2*x-prev_q[0], 2*y-prev_q[1]) if prev_q else (x, y)
            _flatten_quad((x, y), (a, b), (g, h), cur)
            prev_q, prev_c = (a, b), None; x, y = g, h
        elif c == "A":
            rx, ry, rot, large, sweep, g, h = nums(7)
            if rel: g += x; h += y
            _flatten_arc((x, y), rx, ry, rot, large, sweep, (g, h), cur)
            prev_c = prev_q = None; x, y = g, h
        else:
            raise ValueError(f"comando SVG nao suportado: {cmd}")
    if cur: subs.append((cur, False))
    return subs

def _scanline_fill(polys, w, h, even_odd):
    """polys: subpaths fechados em coords de pixel. Retorna bytearray w*h."""
    out = bytearray(w * h); edges = []
    for pts in polys:
        for (x0, y0), (x1, y1) in zip(pts, pts[1:] + pts[:1]):
            if y0 != y1:
                edges.append((y0, y1, x0, (x1-x0)/(y1-y0)))
    for row in range(h):
        yc = row + 0.5; hits = []
        for y0, y1, x0, slope in edges:
            if (y0 <= yc < y1) or (y1 <= yc < y0):
                hits.append((x0 + (yc-y0)*slope, 1 if y1 > y0 else -1))
        if not hits: continue
        hits.sort(); wind = 0; start = None
        for hx, d in hits:
            before = wind; wind += d
            inside = (wind % 2 != 0) if even_odd else (wind != 0)
            was = (before % 2 != 0) if even_odd else (before != 0)
            if inside and not was: start = hx
            elif was and not inside and start is not None:
                a = max(0, math.ceil(start - 0.5)); b = min(w, math.ceil(hx - 0.5))
                for px in range(a, b):
                    out[row*w+px] = 255
                start = None
    return out

def rasterize(svg_path, size):
    """SVG (viewBox quadrado) -> PIL Image 'L' size x size, cobertura A8."""
    from PIL import Image
    tree = ET.parse(svg_path); root = tree.getroot()
    vb = [float(v) for v in root.get("viewBox", "0 0 24 24").split()]
    scale = size * SS / vb[2]; W = size * SS
    acc = bytearray(W * W)
    def tx(pts):
        return [((px-vb[0])*scale, (py-vb[1])*scale) for px, py in pts]
    for el in root.iter():
        tag = el.tag.split("}")[-1]
        subs, stroke_w, even = [], None, False
        if tag == "path":
            subs = parse_path(el.get("d", ""))
            even = el.get("fill-rule") == "evenodd"
            if el.get("stroke") and el.get("fill") in (None, "none"):
                stroke_w = float(el.get("stroke-width", "1")) * scale
        elif tag == "circle":
            cx, cy, r = (float(el.get(k)) for k in ("cx", "cy", "r"))
            pts = [(cx + r*math.cos(t), cy + r*math.sin(t))
                   for t in [i*math.pi/32 for i in range(64)]]
            subs = [(pts, True)]
            if el.get("stroke") and el.get("fill") in (None, "none"):
                stroke_w = float(el.get("stroke-width", "1")) * scale
        elif tag == "rect":
            x0, y0 = float(el.get("x", 0)), float(el.get("y", 0))
            w0, h0 = float(el.get("width")), float(el.get("height"))
            rx = float(el.get("rx", 0))
            pts = []
            for cx, cy, a0 in [(x0+w0-rx, y0+rx, -90), (x0+w0-rx, y0+h0-rx, 0),
                               (x0+rx, y0+h0-rx, 90), (x0+rx, y0+rx, 180)]:
                for i in range(9):
                    t = math.radians(a0 + i*11.25)
                    pts.append((cx + rx*math.cos(t), cy + rx*math.sin(t)))
            subs = [(pts, True)]
            if el.get("stroke") and el.get("fill") in (None, "none"):
                stroke_w = float(el.get("stroke-width", "1")) * scale
        else:
            continue
        if stroke_w:
            # traco: carimba discos ao longo dos segmentos (juntas redondas)
            r = stroke_w / 2; ri = math.ceil(r)
            for pts, closed in subs:
                seq = tx(pts + pts[:1]) if closed else tx(pts)
                for (x0, y0), (x1, y1) in zip(seq, seq[1:]):
                    steps = max(1, int(math.hypot(x1-x0, y1-y0) * 2))
                    for s in range(steps + 1):
                        cx = x0 + (x1-x0)*s/steps; cy = y0 + (y1-y0)*s/steps
                        for dy in range(-ri, ri + 1):
                            yy = int(round(cy)) + dy
                            if not 0 <= yy < W: continue
                            dxm = math.sqrt(max(0.0, r*r - dy*dy))
                            a = max(0, int(round(cx-dxm)))
                            b = min(W, int(round(cx+dxm)) + 1)
                            for px in range(a, b):
                                acc[yy*W+px] = 255
        else:
            polys = [tx(pts) for pts, _ in subs if len(pts) > 2]
            filled = _scanline_fill(polys, W, W, even)
            for i, v in enumerate(filled):
                if v: acc[i] = 255
    img = Image.frombytes("L", (W, W), bytes(acc))
    return img.resize((size, size), Image.LANCZOS)

# --- empacotamento ---------------------------------------------------------
def entries():
    """[(nome, caminho_svg, origem)] em ordem estavel de codepoint."""
    out = []
    for slot, _, _ in ICONS:
        for style in STYLES:
            name = slot if style == "regular" else slot + "_filled"
            out.append((name, os.path.join(FLUENT_DIR, f"{slot}_{style}.svg"),
                        "fluent"))
    for name in OWN:
        out.append((name, os.path.join(OWN_DIR, name + ".svg"), "proprio"))
    return out

def pack():
    from PIL import Image, ImageDraw, ImageFont
    os.makedirs(OUT_DIR, exist_ok=True)
    ents = entries()
    for name, path, _ in ents:
        ET.parse(path)  # XML valido ou explode aqui
    subfonts, manifest = [], {"codepoint_base": hex(CP_BASE), "icons": {}}
    atlas_w = atlas_h = 1024
    atlas = Image.new("L", (atlas_w, atlas_h), 0)
    x = y = row_h = 0
    for size in SIZES:
        glyphs = []
        for idx, (name, path, origin) in enumerate(ents):
            img = rasterize(path, size)
            if x + size > atlas_w:
                x = 0; y += row_h + 2; row_h = 0
            if y + size > atlas_h:
                raise SystemExit("atlas de icones nao coube em 1024x1024")
            atlas.paste(img, (x, y))
            cp = CP_BASE + idx
            glyphs.append((cp, x, y, size, size, 0, 0, size + 2))
            if size == SIZES[0]:
                manifest["icons"][name] = {
                    "codepoint": hex(cp), "origin": origin,
                    "rects": {}}
            manifest["icons"][name]["rects"][str(size)] = [x, y, size, size]
            x += size + 2; row_h = max(row_h, size)
        x = 0; y += row_h + 2; row_h = 0
        subfonts.append((size, size, size + 4, glyphs))
    out = bytearray(b"MTF1" + struct.pack(
        ">HHHHH", 1, atlas_w, atlas_h, len(subfonts), 100) + b"\0\0")
    for nominal, ascent, line, glyphs in subfonts:
        out += struct.pack(">HHHH", nominal, ascent, line, len(glyphs))
        for cp, gx, gy, w, h, ox, oy, adv in sorted(glyphs):
            out += struct.pack(">IHHHHhhH", cp, gx, gy, w, h, ox, oy, adv)
    out += atlas.tobytes()
    bin_path = os.path.join(OUT_DIR, "icones.bin")
    with open(bin_path, "wb") as f: f.write(out)
    with open(os.path.join(OUT_DIR, "icones.json"), "w") as f:
        json.dump(manifest, f, indent=1, ensure_ascii=False)
    _preview(ents, Image, ImageDraw, ImageFont)
    print(f"{bin_path}: {len(out)} bytes, {len(ents)} icones x "
          f"{len(SIZES)} tamanhos, atlas usado ate y={y}")
    return len(ents)

def _preview(ents, Image, ImageDraw, ImageFont):
    cols, cell, label_h = 8, 96, 22
    rows = math.ceil(len(ents) / cols)
    img = Image.new("RGB", (cols*cell, rows*(cell+label_h)), (18, 18, 20))
    d = ImageDraw.Draw(img)
    try:
        font = ImageFont.truetype(
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 13)
    except Exception:
        font = ImageFont.load_default()
    for i, (name, path, _) in enumerate(ents):
        cx, cy = (i % cols)*cell, (i//cols)*(cell+label_h)
        glyph = rasterize(path, 64)
        white = Image.new("RGB", (64, 64), (245, 245, 245))
        img.paste(white, (cx + (cell-64)//2, cy + 8), glyph)
        tw = d.textlength(name, font=font)
        d.text((cx + (cell-tw)/2, cy + cell - 6), name,
               font=font, fill=(200, 200, 200))
    img.save(os.path.join(SRC, "preview.png"))
    print("preview:", os.path.join(SRC, "preview.png"), img.size)

def validate():
    ents = entries()
    with open(os.path.join(OUT_DIR, "icones.json")) as f:
        man = json.load(f)
    assert len(man["icons"]) == len(ents), "manifesto != entradas"
    data = open(os.path.join(OUT_DIR, "icones.bin"), "rb").read()
    assert data[:4] == b"MTF1"
    ver, aw, ah, nsub, scale = struct.unpack(">HHHHH", data[4:14])
    off = 16; total = 0
    for _ in range(nsub):
        nominal, ascent, line, n = struct.unpack(">HHHH", data[off:off+8])
        off += 8; total += n
        for _ in range(n):
            cp, gx, gy, w, h, ox, oy, adv = struct.unpack(
                ">IHHHHhhH", data[off:off+18]); off += 18
            assert gx + w <= aw and gy + h <= ah, "glifo fora do atlas"
    assert off + aw*ah == len(data), "tamanho do .bin nao fecha"
    nonempty = sum(1 for name, path, _ in ents
                   if rasterize(path, 32).getextrema()[1] > 0)
    print(f"validacao ok: {nsub} subfontes, {total} glifos, "
          f"{nonempty}/{len(ents)} icones com cobertura > 0")
    assert nonempty == len(ents), "icone vazio apos rasterizar"

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--download", action="store_true")
    a = ap.parse_args()
    if a.download:
        download()
    write_own()
    pack()
    validate()

if __name__ == "__main__":
    main()
