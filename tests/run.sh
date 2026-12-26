#!/usr/bin/env bash
# Prüft Formeln, Schrift, Animation, Original-Layout und Namen im Netz auf dem PC (braucht nur
# g++ oder clang++). Alle Prüfungen laufen gleichzeitig, ausgegeben werden sie nacheinander.
set -euo pipefail
cd "$(dirname "$0")/.."
out="$(mktemp -d)"; trap 'rm -rf "$out"' EXIT
code="FormulaRain/rain.cpp FormulaRain/moment.cpp FormulaRain/intro.cpp FormulaRain/original.cpp"

build_and_run() {   # Name, weitere Compiler-Optionen
  # shellcheck disable=SC2086
  "${CXX:-g++}" -std=c++11 -O1 -g -Wall $2 -fsanitize=address,undefined -fno-sanitize-recover \
    -o "$out/$1" "tests/$1.cpp" $code && "$out/$1"
}
build_and_run test_rain "-Wextra -Wno-missing-field-initializers" > "$out/1.txt" 2>&1 & a=$!
build_and_run test_original "-Wno-sign-compare" > "$out/2.txt" 2>&1 & b=$!   # Warnungen aus der alten Bibliothek
bash tests/names/run.sh > "$out/3.txt" 2>&1 & c=$!

failed=0
wait $a || failed=1; cat "$out/1.txt"
wait $b || failed=1; cat "$out/2.txt"
wait $c || failed=1; cat "$out/3.txt"
exit $failed
