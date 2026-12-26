#!/usr/bin/env python3
"""Vergleicht jede Regel in FormulaRain/zones.h mit der Zeitzonen-Datenbank: zwei Jahre, alle 3 Stunden."""
import os
import re
import sys
import time
from datetime import datetime, timezone
from pathlib import Path
from zoneinfo import ZoneInfo

ROOT = Path(__file__).resolve().parent.parent
rows = re.findall(r'^  \{"([^"]+)", "[^"]+", "[^"]+", "([^"]+)", (-?\d+), (-?\d+)\}',
                  (ROOT / "FormulaRain/zones.h").read_text(encoding="utf-8"), re.M)
count = int(re.search(r'\{"zone", +0, +(\d+),', (ROOT / "FormulaRain/settings.h").read_text(encoding="utf-8"))[1]) + 1
failed = 0
if count != len(rows):
    failed += 1
    print(f"FEHLER: settings.h erlaubt {count} Zeitzonen, zones.h hat {len(rows)}")
start = int(datetime(2027, 1, 1, tzinfo=timezone.utc).timestamp())
for name, rule, *_ in rows:
    os.environ["TZ"] = rule
    time.tzset()
    zone = ZoneInfo(name)
    wrong = [t for t in range(start, start + 2 * 365 * 86400, 3 * 3600)
             if time.localtime(t)[:5] != datetime.fromtimestamp(t, zone).timetuple()[:5]]
    if wrong:
        failed += 1
        print(f"FEHLER: {name} ({rule}) falsch ab {datetime.fromtimestamp(wrong[0], timezone.utc)}, {len(wrong)} Mal")
print("FEHLER bei den Zeitzonen" if failed else f"OK: {len(rows)} Zeitzonen stimmen mit der Datenbank überein")
sys.exit(failed != 0)
