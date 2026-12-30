#!/usr/bin/env python3
"""Erzeugt die GIFs der deutschen und der englischen README (docs/img/) aus dem Animationscode der Firmware.

    pip install pillow        (dazu g++ oder clang++)
    python3 tools/make_gif.py

formelregen-stehend.gif: Formeln bleiben stehen; formelregen-laufend.gif: sie laufen hinunter;
formula-rain-stay.gif und formula-rain-run.gif: dasselbe in englischer Schreibweise.
Beide mit Standardwerten.
Am Übergang der Schleife blendet das Bild kurz ab und wieder auf, statt zu springen.
"""
import os
import subprocess
import tempfile
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
W, H, SCALE = 320, 170, 2
FPS, SECONDS, FADE = 20, 8, 7            # FADE: Bilder zum Ab- und Aufblenden
FRAME = 10                               # Gehäuse
COLORS = 32

MAIN = r"""
#include <cstdio>
#include <cstdlib>
#include "rain.h"
int main(int argc, char** argv) {   // fall, Startwert, Bilder, ms je Bild, englisch
  static FormulaRain rain;
  static uint16_t px[320 * 170];
  uint32_t t = 0;
  rain.set(P_FALL, atoi(argv[1]));
  rain.set(P_LANG, atoi(argv[5]));
  rain.begin(320, 170, atoi(argv[2]), false);
  while (t < 20000) rain.update(t += 20);
  const int ms = atoi(argv[4]);
  for (int i = atoi(argv[3]); i--; ) {
    for (int k = 0; k < ms; k += 10) rain.update(t += 10);
    rain.render(px);
    fwrite(px, 2, 320 * 170, stdout);
  }
}
"""


def frames(exe, fall, seed, n, english):
    raw = subprocess.run([exe, str(fall), str(seed), str(n), str(1000 // FPS), str(english)], check=True, capture_output=True).stdout
    size = W * H * 2
    lut = lambda bits: [(v << (8 - bits)) | (v >> (2 * bits - 8)) for v in range(1 << bits)]
    c5, c6 = lut(5), lut(6)
    for i in range(n):
        px = memoryview(raw[i * size:(i + 1) * size]).cast("H")
        rgb = bytearray()
        for p in px:
            rgb += bytes((c5[p >> 11], c6[(p >> 5) & 63], c5[p & 31]))
        yield Image.frombytes("RGB", (W, H), bytes(rgb))


def build(name, seq):
    n, dw, dh = len(seq), W * SCALE, H * SCALE
    size = (dw + 2 * FRAME, dh + 2 * FRAME)
    out = []
    for i, f in enumerate(seq):
        edge = min(i, n - 1 - i)         # Abstand zum Übergang
        if edge < FADE:
            f = f.point(lambda v: v * (edge + 1) // (FADE + 1))
        img = Image.new("RGB", size, "#050506")
        ImageDraw.Draw(img).rectangle((0, 0, size[0] - 1, size[1] - 1), outline="#34373e", width=2)
        img.paste(f.resize((dw, dh), Image.NEAREST), (FRAME, FRAME))
        out.append(img)
    out = out[n // 2:] + out[:n // 2]    # nicht mit dem dunklen Bild beginnen (Standbild)

    # Eine gemeinsame Palette für alle Bilder, sonst flackern die Farben
    sample = Image.new("RGB", (size[0], size[1] * 6))
    for k in range(6):
        sample.paste(out[k * n // 6], (0, k * size[1]))
    palette = sample.quantize(COLORS, method=Image.Quantize.MEDIANCUT)
    out = [f.quantize(palette=palette, dither=Image.Dither.NONE) for f in out]
    path = ROOT / "docs/img" / name
    out[0].save(path, save_all=True, append_images=out[1:], duration=1000 // FPS, loop=0, optimize=True)
    print(f"{name}: {size[0]}x{size[1]}, {n} Bilder, {path.stat().st_size / 1e6:.1f} MB")


def main():
    with tempfile.TemporaryDirectory() as tmp:
        src, exe = Path(tmp, "main.cpp"), str(Path(tmp, "gif"))
        src.write_text(MAIN)
        subprocess.run([os.environ.get("CXX", "g++"), "-O2", f"-I{ROOT}/FormulaRain", "-o", exe, src,
                        ROOT / "FormulaRain/rain.cpp", ROOT / "FormulaRain/moment.cpp", ROOT / "FormulaRain/text.cpp", ROOT / "FormulaRain/intro.cpp", ROOT / "FormulaRain/original.cpp"], check=True)
        for name, fall, seed, english in (("formelregen-stehend.gif", 0, 11, 0), ("formelregen-laufend.gif", 1, 4, 0),
                                          ("formula-rain-stay.gif", 0, 11, 1), ("formula-rain-run.gif", 1, 4, 1)):
            build(name, list(frames(exe, fall, seed, FPS * SECONDS, english)))


if __name__ == "__main__":
    main()
