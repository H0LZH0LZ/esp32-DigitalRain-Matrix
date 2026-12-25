#!/usr/bin/env python3
"""Erzeugt docs/img/formelregen.gif aus dem Animationscode der Firmware.

    pip install pillow        (dazu g++ oder clang++)
    python3 tools/make_gif.py

Links bleiben die Formeln stehen, rechts laufen sie hinunter, beides mit Standardwerten.
Am Übergang der Schleife blendet das Bild kurz ab und wieder auf, statt zu springen.
"""
import os
import subprocess
import tempfile
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
W, H, SCALE = 170, 320, 2
FPS, SECONDS, FADE = 20, 8, 7            # FADE: Bilder zum Ab- und Aufblenden
PAD, GAP, FRAME = 16, 24, 10             # Rand, Abstand der Displays, Gehäuse
COLORS = 32

MAIN = r"""
#include <cstdio>
#include <cstdlib>
#include "rain.h"
int main(int argc, char** argv) {   // fall, Startwert, Bilder, ms je Bild
  static FormulaRain rain;
  static uint16_t px[170 * 320];
  uint32_t t = 0;
  rain.set(P_FALL, atoi(argv[1]));
  rain.begin(170, 320, atoi(argv[2]), false);
  while (t < 20000) rain.update(t += 20);
  const int ms = atoi(argv[4]);
  for (int i = atoi(argv[3]); i--; ) {
    for (int k = 0; k < ms; k += 10) rain.update(t += 10);
    rain.render(px);
    fwrite(px, 2, 170 * 320, stdout);
  }
}
"""


def frames(exe, fall, seed, n):
    raw = subprocess.run([exe, str(fall), str(seed), str(n), str(1000 // FPS)], check=True, capture_output=True).stdout
    size = W * H * 2
    lut = lambda bits: [(v << (8 - bits)) | (v >> (2 * bits - 8)) for v in range(1 << bits)]
    c5, c6 = lut(5), lut(6)
    for i in range(n):
        px = memoryview(raw[i * size:(i + 1) * size]).cast("H")
        rgb = bytearray()
        for p in px:
            rgb += bytes((c5[p >> 11], c6[(p >> 5) & 63], c5[p & 31]))
        yield Image.frombytes("RGB", (W, H), bytes(rgb))


def main():
    n = FPS * SECONDS
    with tempfile.TemporaryDirectory() as tmp:
        src, exe = Path(tmp, "main.cpp"), str(Path(tmp, "gif"))
        src.write_text(MAIN)
        subprocess.run([os.environ.get("CXX", "g++"), "-O2", f"-I{ROOT}/FormulaRain", "-o", exe, src,
                        ROOT / "FormulaRain/rain.cpp"], check=True)
        both = [list(frames(exe, fall, seed, n)) for fall, seed in ((0, 11), (1, 4))]

    dw, dh = W * SCALE, H * SCALE
    size = (2 * (PAD + FRAME + dw + FRAME) + GAP, 2 * (PAD + FRAME) + dh)
    base = Image.new("RGB", size, "#16181c")
    draw = ImageDraw.Draw(base)
    xs = [PAD + FRAME, PAD + FRAME + dw + FRAME + GAP + FRAME]
    for x in xs:
        draw.rounded_rectangle((x - FRAME, PAD, x + dw + FRAME - 1, PAD + 2 * FRAME + dh - 1), 14, "#050506", "#34373e", 2)

    out = []
    for i in range(n):
        img = base.copy()
        for x, seq in zip(xs, both):
            edge = min(i, n - 1 - i)     # Abstand zum Übergang
            f = seq[i] if edge >= FADE else seq[i].point(lambda v: v * (edge + 1) // (FADE + 1))
            img.paste(f.resize((dw, dh), Image.NEAREST), (x, PAD + FRAME))
        out.append(img)
    out = out[n // 2:] + out[:n // 2]    # nicht mit dem dunklen Bild beginnen (Standbild)

    # Eine gemeinsame Palette für alle Bilder, sonst flackern die Farben
    sample = Image.new("RGB", (size[0], size[1] * 6))
    for k in range(6):
        sample.paste(out[k * n // 6], (0, k * size[1]))
    palette = sample.quantize(COLORS, method=Image.Quantize.MEDIANCUT)
    out = [f.quantize(palette=palette, dither=Image.Dither.NONE) for f in out]
    path = ROOT / "docs/img/formelregen.gif"
    out[0].save(path, save_all=True, append_images=out[1:], duration=1000 // FPS, loop=0, optimize=True)
    print(f"{path.name}: {size[0]}x{size[1]}, {n} Bilder, {path.stat().st_size / 1e6:.1f} MB")


if __name__ == "__main__":
    main()
