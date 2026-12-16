#!/usr/bin/env python3
"""Gera os assets externos de exemplo do Metrone (arte propria).

  assets/fontes/fontes*.bin        DejaVu Sans (padrao)
  assets/fontes/fontes_alt*.bin    Liberation Sans (alternativa)
  assets/faixas/faixa_*.bin        procedurais, DXT1
  assets/sons/padrao/*.wav         tons senoidais proprios, 48 kHz

Fontes sao abertas (DejaVu/Liberation, licencas livres); trocar a
fonte do console e so substituir o .bin, sem recompilar.
"""
import math, os, struct, sys, wave
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pack_banner, pack_font

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
FAMILIES = {
    "": "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    "_alt": "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
}
VARIANTS = [("", False, False), ("_c", True, False),
            ("_hd", False, True), ("_c_hd", True, True)]


def make_sounds():
    out_dir = os.path.join(ROOT, "assets/sons/padrao")
    os.makedirs(out_dir, exist_ok=True)
    tones = {"mover": (880, 0.05), "confirmar": (1320, 0.12),
             "voltar": (660, 0.12)}
    for name, (freq, dur) in tones.items():
        path = os.path.join(out_dir, name + ".wav")
        with wave.open(path, "wb") as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(48000)
            frames = b"".join(
                struct.pack("<h", int(12000 * math.sin(
                    2 * math.pi * freq * i / 48000) *
                    (1 - i / (48000 * dur))))
                for i in range(int(48000 * dur)))
            w.writeframes(frames)
        print(path, os.path.getsize(path), "bytes")


def main():
    fontes = os.path.join(ROOT, "assets/fontes")
    os.makedirs(fontes, exist_ok=True)
    only = sys.argv[1] if len(sys.argv) > 1 else ""
    for fam, ttf in FAMILIES.items():
        if only and fam != only:
            continue
        for suffix, compact, hd in VARIANTS:
            out = os.path.join(fontes, f"fontes{fam}{suffix}.bin")
            print(out, pack_font.pack(ttf, out, compact, hd), "bytes")
    faixas = os.path.join(ROOT, "assets/faixas")
    os.makedirs(faixas, exist_ok=True)
    for name in pack_banner.PLATFORMS:
        out = os.path.join(faixas, f"faixa_{name}.bin")
        print(out, pack_banner.pack(pack_banner.procedural(name), out),
              "bytes")
    make_sounds()


if __name__ == "__main__":
    main()
