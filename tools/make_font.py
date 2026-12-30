#!/usr/bin/env python3
"""Erzeugt FormulaRain/font.h, font_large.h und font_halo.h: genau die Zeichen, die in formulas.h vorkommen.
Dazu font_text.h: Raleway Bold (docs/schnellstart/fonts/) für den Namen der Formel des Augenblicks und die WLAN-Info.

    pip install pillow fonttools
    python3 tools/make_font.py [JetBrainsMono-Bold.ttf]

Ohne Angabe wird JetBrains Mono (SIL Open Font License 1.1) von GitHub geladen.
Nur nötig, wenn eine Formel ein Zeichen enthält, das es bisher nicht gab.
"""
import io
import re
import sys
import urllib.request
from pathlib import Path

from fontTools.ttLib import TTFont
from PIL import Image, ImageDraw, ImageFilter, ImageFont

URL = "https://raw.githubusercontent.com/JetBrains/JetBrainsMono/master/fonts/ttf/JetBrainsMono-Bold.ttf"
ROOT = Path(__file__).resolve().parent.parent
BIG = dict(size=18, w=11, h=20, base=15)     # Kasten und Grundlinie in Pixeln
SMALL = dict(size=10, w=6, h=11, base=8)
XL = dict(size=32, w=20, h=38, base=29)      # Formel des Augenblicks
RALEWAY = ROOT / "docs/schnellstart/fonts/Raleway-Bold.ttf"
TEXT = (("SMALL", 13, 12), ("TITLE", 16, 15))   # Größe und Grundlinie: Fließtext, Titel der WLAN-Info
TEXT_CHARS = [chr(c) for c in (*range(32, 127), *range(0xC0, 0x100))] + list("ẞŒœ–…„“”‘’")
CLOCK = "0123456789:"
TITLE = "FORMELREGENFORMULARAIN"                      # Einschalt-Animation (intro.cpp)
HALO_PAD = 5                                 # Leuchtschein: so viele Pixel über das Zeichen hinaus

# "m" und "M" sind in 6 px Breite nur graue Flecken, darum von Hand: Zeilen über der Grundlinie
SMALL_OVERRIDES = {"M": ["#...#.", "##.##.", "#.#.#.", "#.#.#.", "#...#.", "#...#.", "#...#."],
                   "m": ["####..", "#.#.#.", "#.#.#.", "#.#.#.", "#.#.#."]}


def used_chars():
    src = (ROOT / "FormulaRain/formulas.h").read_text(encoding="utf-8")
    big, small = set(), set()
    texts = re.findall(r'^\s*\{\w+,\s*"([^"]+)"', src, re.M)
    texts += re.findall(r'^\s*\{\w+,(?:\s*"[^"]+",){3}\s*"([^"]+)"', src, re.M)      # englische Schreibweise
    for text in texts:
        for m in re.finditer(r"_\{([^}]*)\}|[_^](.)|([²³])|(.)", text):
            if m[1] or m[2]:
                small.update(m[1] or m[2])
            elif m[3]:
                small.add({"²": "2", "³": "3"}[m[3]])
            else:
                big.add(m[4])
    names = set("".join(a + b for a, b in re.findall(r'^\s*\{\w+,\s*"[^"]+",\s*"([^"]+)",\s*"([^"]+)"', src, re.M)))
    # Die große Schrift setzt Hoch- und Tiefstellungen aus BIG, darum stehen die kleinen Zeichen auch dort
    return sorted(big | small | set(CLOCK)), sorted(small | set("APM")), sorted(big | set(TITLE)), sorted(names - {" "})


def render(ttf, spec, ch):
    img = Image.new("L", (spec["w"], spec["h"]))
    font = ImageFont.truetype(io.BytesIO(ttf), spec["size"])
    x = (spec["w"] - font.getlength(ch)) / 2
    ImageDraw.Draw(img).text((x, spec["base"]), ch, font=font, fill=255, anchor="ls")
    px = [round(v / 17) for v in img.tobytes()]
    if spec is SMALL and ch in SMALL_OVERRIDES:
        rows = SMALL_OVERRIDES[ch]
        top = spec["base"] - len(rows)
        px = [0] * len(px)
        for r, row in enumerate(rows):
            px[(top + r) * spec["w"]:(top + r + 1) * spec["w"]] = [15 if c == "#" else 0 for c in row]
    if len(px) & 1:
        px.append(0)
    return [px[i] << 4 | px[i + 1] for i in range(0, len(px), 2)]


def halo(ttf, ch):
    """Weichgezeichnetes Zeichen aus BIG, 4 Bit je Pixel"""
    img = Image.new("L", (BIG["w"] + 2 * HALO_PAD, BIG["h"] + 2 * HALO_PAD))
    font = ImageFont.truetype(io.BytesIO(ttf), BIG["size"])
    x = (BIG["w"] - font.getlength(ch)) / 2 + HALO_PAD
    ImageDraw.Draw(img).text((x, BIG["base"] + HALO_PAD), ch, font=font, fill=255, anchor="ls")
    img = img.filter(ImageFilter.GaussianBlur(2.6))
    top = max(img.tobytes()) or 1
    px = [round(15 * v / top) for v in img.tobytes()]
    if len(px) & 1:
        px.append(0)
    return [px[i] << 4 | px[i + 1] for i in range(0, len(px), 2)]


def text_font(names):
    """Raleway, Zeichen verschieden breit, gleich hohe Ziffern (lnum)"""
    chars = sorted(set(TEXT_CHARS) | set(names))
    missing = set(chars) - {chr(c) for c in TTFont(RALEWAY).getBestCmap()}
    if missing:
        sys.exit(f"Nicht in Raleway: {' '.join(sorted(missing))}")
    out = ["// ERZEUGT von tools/make_font.py aus Raleway Bold – nicht von Hand ändern.",
           "// SIL Open Font License 1.1 (LICENSE.Raleway). 4 Bit Deckkraft je Pixel.", "#pragma once", '#include "text.h"', ""]
    for name, size, base in TEXT:
        font = ImageFont.truetype(str(RALEWAY), size, layout_engine=ImageFont.Layout.RAQM)
        glyphs, bits = [], []
        for ch in chars:
            x0, y0, x1, y1 = font.getbbox(ch, anchor="ls", features=["lnum"])
            w, h = x1 - x0, y1 - y0
            px = []
            if w and h:
                img = Image.new("L", (w, h))
                ImageDraw.Draw(img).text((-x0, -y0), ch, font=font, fill=255, anchor="ls", features=["lnum"])
                px = [round(v / 17) for v in img.tobytes()]
            glyphs.append(f"{{0x{ord(ch):04X},{w},{h},{x0},{base + y0},{round(font.getlength(ch, features=['lnum']) * 16)},{len(bits)}}}")
            bits += [px[i] << 4 | (px[i + 1] if i + 1 < len(px) else 0) for i in range(0, len(px), 2)]
        out += [f"static const TextGlyph TEXT_{name}_G[] = {{"] + ["  " + ",".join(glyphs[i:i + 8]) + "," for i in range(0, len(glyphs), 8)]
        out += ["};", f"static const uint8_t TEXT_{name}_BITS[] = {{"] + ["  " + ",".join(map(str, bits[i:i + 40])) + "," for i in range(0, len(bits), 40)]
        out += ["};", f"static const TextFont TEXT_{name} = {{TEXT_{name}_G, {len(chars)}, TEXT_{name}_BITS}};", ""]
        print(f"TEXT_{name}: {len(chars)} Zeichen, {len(bits) + 12 * len(chars)} Bytes")
    (ROOT / "FormulaRain/font_text.h").write_text("\n".join(out), encoding="utf-8")


def main():
    ttf = Path(sys.argv[1]).read_bytes() if len(sys.argv) > 1 else urllib.request.urlopen(URL).read()
    cmap = TTFont(io.BytesIO(ttf)).getBestCmap()
    big, small, xl, names = used_chars()
    for file, fonts in (("font.h", (("BIG", BIG, big), ("SMALL", SMALL, small))),
                        ("font_large.h", (("XL", XL, xl),))):
        out = ["// ERZEUGT von tools/make_font.py aus JetBrains Mono Bold – nicht von Hand ändern.",
               "// Copyright 2020 The JetBrains Mono Project Authors, SIL Open Font License 1.1",
               "// (LICENSE.JetBrainsMono). 4 Bit Deckkraft je Pixel, zeilenweise, linkes Pixel oben.",
               "#pragma once", "#include <stdint.h>", ""]
        for name, spec, chars in fonts:
            missing = [c for c in chars if ord(c) not in cmap]
            if missing:
                sys.exit(f"Nicht in der Schrift: {' '.join(missing)}")
            size = (spec["w"] * spec["h"] + 1) // 2
            out += [f"static constexpr int FONT_{name}_W = {spec['w']}, FONT_{name}_H = {spec['h']}, FONT_{name}_N = {len(chars)};",
                    f"static const uint16_t FONT_{name}_CP[] = {{", "  " + ", ".join(f"0x{ord(c):04X}" for c in chars), "};",
                    f"static const uint8_t FONT_{name}[][{size}] = {{"]
            out += [f"  /* {c} */ {{" + ",".join(map(str, render(ttf, spec, c))) + "}," for c in chars]
            out += ["};", ""]
            print(f"{name}: {len(chars)} Zeichen, {len(chars) * size} Bytes")
        (ROOT / "FormulaRain" / file).write_text("\n".join(out), encoding="utf-8")

    text_font(names)

    w, h = BIG["w"] + 2 * HALO_PAD, BIG["h"] + 2 * HALO_PAD
    out = ["// ERZEUGT von tools/make_font.py – nicht von Hand ändern. Leuchtschein zu den Zeichen in FONT_BIG,",
           "// gleiche Reihenfolge. JetBrains Mono, SIL Open Font License 1.1 (LICENSE.JetBrainsMono).",
           "#pragma once", "#include <stdint.h>", "",
           f"static constexpr int HALO_PAD = {HALO_PAD}, HALO_W = {w}, HALO_H = {h};",
           f"static const uint8_t HALO[][{(w * h + 1) // 2}] = {{"]
    out += [f"  /* {c} */ {{" + ",".join(map(str, halo(ttf, c))) + "}," for c in big] + ["};", ""]
    (ROOT / "FormulaRain/font_halo.h").write_text("\n".join(out), encoding="utf-8")
    print(f"HALO: {len(big)} Zeichen, {len(big) * ((w * h + 1) // 2)} Bytes")


if __name__ == "__main__":
    main()
