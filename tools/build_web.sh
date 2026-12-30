#!/usr/bin/env bash
# Baut alles neu: Animation als WebAssembly, Einstellungsseite, Demo, Firmware für den Web-Flasher.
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

tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT
$ZIG c++ -target wasm32-wasi -O2 -std=c++17 -fno-exceptions -fno-rtti -mexec-model=reactor \
  -Wall -Wl,--strip-all -o "$tmp/rain.wasm" emu/emu.cpp FormulaRain/rain.cpp FormulaRain/moment.cpp FormulaRain/text.cpp FormulaRain/intro.cpp FormulaRain/original.cpp
python3 tools/gen_pages.py "$tmp/rain.wasm"

# Firmware: vier Teile statt eines Gesamtimages, so bleiben gespeicherte Einstellungen erhalten
$PIO run -e t-display-s3
build=.pio/build/t-display-s3
core="$($PIO system info --json-output | python3 -c 'import json,sys; print(json.load(sys.stdin)["core_dir"]["value"])')"
mkdir -p docs/firmware
cp "$build/bootloader.bin" "$build/partitions.bin" "$build/firmware.bin" docs/firmware/
cp "$core/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin" docs/firmware/
version="$(python3 tools/version.py)"
sed -i.bak -E "s/(<span class=\"ver\">v)[^<]*/\1$version/" docs/index.html && rm docs/index.html.bak
# ?v=… an den Dateien: sonst liefert der Zwischenspeicher von GitHub Pages nach einem Update bis zu
# 10 Minuten lang die alte Firmware zur neuen Versionsangabe
sed -i.bak -E -e "s/\"version\": \".*\"/\"version\": \"$version\"/" -e "s/\.bin(\?v=[^\"]*)?\"/.bin?v=$version\"/" \
  docs/firmware/manifest.json && rm docs/firmware/manifest.json.bak
ls -l docs/firmware docs/rain.js
