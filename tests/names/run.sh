#!/usr/bin/env bash
# Prüft FormulaRain/names.cpp mit mehreren simulierten Boards im selben WLAN: Nummern, kurzer Name, Ausfall, Funkstörung.
set -euo pipefail
cd "$(dirname "$0")"
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT
for i in $(seq 10); do g++ -std=c++17 -O1 -fPIC -shared -Istub -I../../FormulaRain ../../FormulaRain/names.cpp -o "$tmp/n$i.so"; done
g++ -std=c++17 -O1 -rdynamic sim.cpp -o "$tmp/sim" -ldl
cd "$tmp" && ./sim
