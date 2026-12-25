#!/usr/bin/env python3
"""Baut aus web/ alles, was der Browser bekommt:

  docs/rain.js            Animation als WebAssembly + web/rain-view.js (Projektseite)
  FormulaRain/webpage.h   Einstellungsseite des Geräts (gzip) und Schrift
  docs/demo/              dieselbe Einstellungsseite mit simuliertem Gerät

Aufruf:  python3 tools/gen_pages.py rain.wasm    (macht tools/build_web.sh)
"""
import base64
import gzip
import hashlib
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NOTE = "ERZEUGT von tools/gen_pages.py, nicht von Hand ändern."


def read(p):
    return (ROOT / p).read_text(encoding="utf-8")


def write(p, s):
    (ROOT / p).parent.mkdir(parents=True, exist_ok=True)
    (ROOT / p).write_text(s, encoding="utf-8")


def c_array(name, data):
    rows = (",".join(map(str, data[i:i + 32])) for i in range(0, len(data), 32))
    return f"static const uint8_t {name}[] PROGMEM = {{\n" + ",\n".join(rows) + f"\n}};\nstatic const size_t {name}_LEN = {len(data)};\n"


def main():
    wasm = base64.b64encode(Path(sys.argv[1]).read_bytes()).decode()
    rain = f"window.RAIN_WASM='{wasm}';\n" + read("web/rain-view.js")
    write("docs/rain.js", f"/* {NOTE} */\n{rain}")

    # Versionskennung, damit Browser nach einer Änderung nicht die alte Datei benutzen
    tag = hashlib.sha256(rain.encode()).hexdigest()[:8]
    write("docs/index.html", re.sub(r"rain\.js\?v=\w+", f"rain.js?v={tag}", read("docs/index.html")))

    page = read("web/index.html").replace("/*RAIN*/", rain)
    device = re.sub(r"<!--.*?-->\n?", "", page.replace("<script>/*MOCK*/</script>\n", ""), flags=re.S)
    gz = gzip.compress(device.encode(), 9, mtime=0)
    font = (ROOT / "web/font.woff2").read_bytes()
    write("FormulaRain/webpage.h", f"// {NOTE}\n// Quelle: web/index.html; Schrift Raleway, SIL Open Font License (web/font-OFL.txt)\n"
          "#pragma once\n#include <Arduino.h>\n\n" + c_array("PAGE_GZ", gz) + c_array("FONT_WOFF2", font))

    # In der Demo steht view (RainView) erst später bereit, darum greift der Ersatz erst beim Aufruf darauf zu
    demo = page.replace("/*MOCK*/", read("web/mock-api.js")).replace(
        "<!--DEMO-->", '<p class="demo" data-i="demo"><b>Demo:</b> Das ist die Seite, die dein Board ausliefert. Hier ist alles simuliert, es wird nichts übertragen.</p>')
    write("docs/demo/index.html", demo.replace("<title>Formelregen</title>", "<title>Formelregen – Demo der Einstellungen</title>"))
    shutil.copy(ROOT / "web/font.woff2", ROOT / "docs/demo/font.woff2")
    print(f"Einstellungsseite: {len(device.encode())} Bytes, komprimiert {len(gz)}")


if __name__ == "__main__":
    main()
