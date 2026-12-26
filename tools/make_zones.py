#!/usr/bin/env python3
"""Erzeugt FormulaRain/zones.h: Zeitzonen mit ihren Sommerzeit-Regeln aus der Zeitzonen-Datenbank.

    python3 tools/make_zones.py

Gespeichert wird auf dem Board die Nummer in dieser Liste. Darum neue Zonen nur HINTEN anfügen.
tests/test_zones.py vergleicht die Regeln mit der Datenbank.
"""
import re
from datetime import datetime
from pathlib import Path
from zoneinfo import TZPATH, ZoneInfo

ZONES = [   # IANA-Name, deutsch, englisch
    ("Europe/Berlin", "Berlin, Wien, Zürich, Paris, Rom", "Berlin, Paris, Rome, Madrid"),
    ("Europe/London", "London, Dublin, Lissabon", "London, Dublin, Lisbon"),
    ("Europe/Athens", "Athen, Helsinki, Kiew", "Athens, Helsinki, Kyiv"),
    ("Europe/Istanbul", "Istanbul, Moskau, Riad, Nairobi", "Istanbul, Moscow, Riyadh, Nairobi"),
    ("Etc/UTC", "UTC (Weltzeit)", "UTC"),
    ("America/New_York", "New York, Toronto", "New York, Toronto"),
    ("America/Chicago", "Chicago, Dallas", "Chicago, Dallas"),
    ("America/Denver", "Denver, Calgary", "Denver, Calgary"),
    ("America/Phoenix", "Phoenix", "Phoenix"),
    ("America/Los_Angeles", "Los Angeles, Vancouver", "Los Angeles, Vancouver"),
    ("America/Anchorage", "Anchorage", "Anchorage"),
    ("Pacific/Honolulu", "Honolulu", "Honolulu"),
    ("America/Halifax", "Halifax", "Halifax"),
    ("America/St_Johns", "Neufundland", "Newfoundland"),
    ("America/Mexico_City", "Mexiko-Stadt", "Mexico City"),
    ("America/Bogota", "Bogotá, Lima", "Bogotá, Lima"),
    ("America/Santiago", "Santiago de Chile", "Santiago"),
    ("America/Sao_Paulo", "São Paulo, Buenos Aires", "São Paulo, Buenos Aires"),
    ("Africa/Lagos", "Lagos, Algier", "Lagos, Algiers"),
    ("Africa/Cairo", "Kairo", "Cairo"),
    ("Africa/Johannesburg", "Johannesburg", "Johannesburg"),
    ("Asia/Jerusalem", "Jerusalem", "Jerusalem"),
    ("Asia/Tehran", "Teheran", "Tehran"),
    ("Asia/Dubai", "Dubai", "Dubai"),
    ("Asia/Karachi", "Karatschi, Taschkent", "Karachi, Tashkent"),
    ("Asia/Kolkata", "Delhi, Mumbai", "Delhi, Mumbai"),
    ("Asia/Kathmandu", "Kathmandu", "Kathmandu"),
    ("Asia/Dhaka", "Dhaka", "Dhaka"),
    ("Asia/Bangkok", "Bangkok, Jakarta, Hanoi", "Bangkok, Jakarta, Hanoi"),
    ("Asia/Shanghai", "Peking, Singapur, Perth", "Beijing, Singapore, Perth"),
    ("Asia/Tokyo", "Tokio, Seoul", "Tokyo, Seoul"),
    ("Australia/Adelaide", "Adelaide", "Adelaide"),
    ("Australia/Brisbane", "Brisbane", "Brisbane"),
    ("Australia/Sydney", "Sydney, Melbourne", "Sydney, Melbourne"),
    ("Pacific/Auckland", "Auckland", "Auckland"),
]
ROOT = Path(__file__).resolve().parent.parent


def rule(name):
    """POSIX-Regel aus der letzten Zeile der Datenbankdatei"""
    data = next(Path(p, name).read_bytes() for p in TZPATH if Path(p, name).exists())
    text = data.rstrip(b"\n").rsplit(b"\n", 1)[1].decode()
    # Namen wie <+03> versteht die C-Bibliothek des ESP32 nicht überall, die Namen selbst sind egal
    names = iter(("STD", "DST"))
    return re.sub(r"<[^>]+>", lambda m: next(names), text)


def offset(name, month):
    return int(ZoneInfo(name).utcoffset(datetime(2027, month, 1, 12)).total_seconds() // 60)


def main():
    out = ["// ERZEUGT von tools/make_zones.py, nicht von Hand ändern. Zeitzonen mit Sommerzeit-Regel (POSIX).",
           "// Gespeichert wird die Nummer, darum bleibt die Reihenfolge fest: neue Zonen nur hinten anfügen.",
           "#pragma once", "#include <stdint.h>", "",
           "struct Zone {", "  const char* id;", "  const char* de;", "  const char* en;", "  const char* rule;",
           "  int16_t january, july;   // Abstand zu UTC in Minuten", "};", "", "static const Zone ZONES[] = {"]
    for name, de, en in ZONES:
        out.append(f'  {{"{name}", "{de}", "{en}", "{rule(name)}", {offset(name, 1)}, {offset(name, 7)}}},')
    out += ["};", "static constexpr int ZONE_COUNT = sizeof(ZONES) / sizeof(ZONES[0]);", ""]
    (ROOT / "FormulaRain/zones.h").write_text("\n".join(out), encoding="utf-8")
    print(len(ZONES), "Zeitzonen")


if __name__ == "__main__":
    main()
