#!/usr/bin/env bash
# Prüft Formeln, Schrift und Animation auf dem PC (braucht nur g++ oder clang++).
set -euo pipefail
cd "$(dirname "$0")/.."
out="$(mktemp -d)"; trap 'rm -rf "$out"' EXIT
"${CXX:-g++}" -std=c++11 -O1 -g -Wall -Wextra -Wno-missing-field-initializers -fsanitize=address,undefined -fno-sanitize-recover \
  -o "$out/test" tests/test_rain.cpp FormulaRain/rain.cpp FormulaRain/moment.cpp FormulaRain/intro.cpp
"$out/test"
bash tests/names/run.sh
