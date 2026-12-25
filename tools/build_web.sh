#!/usr/bin/env bash
# Baut Firmware und Browser-Emulation neu und legt beides für die Projektseite in docs/ ab.
#
#   pip install platformio ziglang
#   bash tools/build_web.sh
#
# PIO / ZIG: eigene Aufrufe, z. B. PIO="$HOME/.platformio/penv/bin/pio" ZIG="zig"
set -euo pipefail
cd "$(dirname "$0")/.."
PIO="${PIO:-pio}"
ZIG="${ZIG:-python3 -m ziglang}"

bash tests/run.sh

# Firmware: vier Teile statt eines Gesamtimages, so bleiben gespeicherte Einstellungen erhalten
$PIO run -e t-display-s3
build=.pio/build/t-display-s3
core="$($PIO system info --json-output | python3 -c 'import json,sys; print(json.load(sys.stdin)["core_dir"]["value"])')"
mkdir -p docs/firmware
cp "$build/bootloader.bin" "$build/partitions.bin" "$build/firmware.bin" docs/firmware/
cp "$core/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin" docs/firmware/

# Emulation: derselbe Animationscode als WebAssembly, base64 in einer JS-Datei
# (läuft damit auch, wenn docs/index.html direkt von der Platte geöffnet wird)
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT
$ZIG c++ -target wasm32-wasi -O2 -std=c++17 -fno-exceptions -fno-rtti -mexec-model=reactor \
  -Wall -Wl,--strip-all -o "$tmp/rain.wasm" emu/emu.cpp FormulaRain/rain.cpp
{
  echo "/* ERZEUGT von tools/build_web.sh: FormulaRain/rain.cpp als WebAssembly */"
  echo "window.RAIN_WASM='$(base64 < "$tmp/rain.wasm" | tr -d '\n')';"
} > docs/rain.js
# Versionskennung, damit Browser nach einer Änderung nicht die alte Datei benutzen
hash="$(python3 -c 'import hashlib; print(hashlib.sha256(open("docs/rain.js","rb").read()).hexdigest()[:8])')"
python3 - "$hash" <<'PY'
import pathlib, re, sys
page = pathlib.Path("docs/index.html")
page.write_text(re.sub(r"rain\.js\?v=\w+", "rain.js?v=" + sys.argv[1], page.read_text(encoding="utf-8")), encoding="utf-8")
PY
ls -l docs/firmware docs/rain.js
