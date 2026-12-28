#!/usr/bin/env python3
"""Baut aus web/ alles, was der Browser bekommt:

  docs/erklaerungen.js    kurze Erklärung je Formel (web/erklaerungen.txt)
  docs/rain.js            Animation als WebAssembly + web/rain-view.js (Projektseite)
  FormulaRain/webpage.h   Einstellungsseite des Geräts (gzip) und Schrift
  docs/demo/              dieselbe Einstellungsseite mit simuliertem Gerät

Aufruf:  python3 tools/gen_pages.py rain.wasm    (macht tools/build_web.sh)
"""
import base64
import gzip
import hashlib
import json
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


def explanations():
    """Zu jeder Formel genau eine Erklärung, sonst Abbruch"""
    out = {}
    for line in read("web/erklaerungen.txt").splitlines():
        if line and not line.startswith("#"):
            formula, de, en = line.split("|")
            out[formula] = [de, en]
    formulas = set(re.findall(r'^  \{\w+, *"([^"]+)"', read("FormulaRain/formulas.h"), re.M))
    if formulas != set(out):
        sys.exit(f"web/erklaerungen.txt: fehlt {sorted(formulas - set(out))}, überzählig {sorted(set(out) - formulas)}")
    return out


LANG_JS = """<script>/* ?lang=de oder ?lang=en in der Adresse geht vor */try{const l=new URLSearchParams(location.search).get('lang');if(l==='de'||l==='en')localStorage.setItem('formelregen.lang',l)}catch(e){}</script>"""


# BOOT dreht um 90° weiter wie am Board, KEY ist der Pausenknopf der Seite
TASTEN = """<style>.btns:has(>#pauseBtn){display:none}</style>
<script src="tasten.js"></script>
<script>boardKeys('.pcb',{boot:function(){var r=[].slice.call(document.querySelectorAll('#rotation input'));r[(r.findIndex(function(x){return x.checked})+1)%r.length].click()},
key:document.getElementById('pauseBtn'),text:{boot:['Bild drehen','rotate the picture'],key:['Regen anhalten','pause the rain']}})</script>
"""


def main():
    wasm = base64.b64encode(Path(sys.argv[1]).read_bytes()).decode()
    rain = f"window.RAIN_WASM='{wasm}';\n" + read("web/rain-view.js")
    write("docs/rain.js", f"/* {NOTE} */\n{rain}")

    # Versionskennung, damit Browser nach einer Änderung nicht die alte Datei benutzen
    explain = "window.ERKLAERUNGEN=" + json.dumps(explanations(), ensure_ascii=False, separators=(",", ":")) + ";\n"
    write("docs/erklaerungen.js", f"/* {NOTE} */\n{explain}")
    html = read("docs/index.html")
    for name, text in (("rain", rain), ("erklaerungen", explain)):
        tag = hashlib.sha256(text.encode()).hexdigest()[:8]
        html = re.sub(name + r"\.js\?v=\w+", f"{name}.js?v={tag}", html)
    write("docs/index.html", html)

    page = read("web/index.html").replace("/*RAIN*/", rain + explain)
    device = re.sub(r"<!--.*?-->\n?", "", page.replace("<script>/*MOCK*/</script>\n", ""), flags=re.S)
    gz = gzip.compress(device.encode(), 9, mtime=0)
    font = (ROOT / "web/font.woff2").read_bytes()
    write("FormulaRain/webpage.h", f"// {NOTE}\n// Quelle: web/index.html; Schrift Raleway, SIL Open Font License (web/font-OFL.txt)\n"
          "#pragma once\n#include <Arduino.h>\n\n" + c_array("PAGE_GZ", gz) + c_array("FONT_WOFF2", font))

    # In der Demo steht view (RainView) erst später bereit, darum greift der Ersatz erst beim Aufruf darauf zu
    demo = page.replace("/*MOCK*/", read("web/mock-api.js")).replace(
        "<!--DEMO-->", '<p class="demo" data-i="demo"><b>Demo:</b> Das ist die Seite, die dein Board ausliefert. Hier ist alles simuliert, es wird nichts übertragen.</p>')
    demo = demo.replace('<meta charset="utf-8">', '<meta charset="utf-8">\n' + LANG_JS, 1)
    demo = demo.replace("</head>", "<style>\n" + read("web/board.css") + "</style></head>", 1)
    demo = demo.replace("</body>", TASTEN + "</body>", 1)
    shutil.copy(ROOT / "web/tasten.js", ROOT / "docs/demo/tasten.js")   # Tasten am gezeichneten Board, auch für die Projektseite
    write("docs/demo/index.html", demo.replace("<title>Formelregen</title>", "<title>Formelregen – Demo der Einstellungen</title>"))
    shutil.copy(ROOT / "web/font.woff2", ROOT / "docs/demo/font.woff2")
    print(f"Einstellungsseite: {len(device.encode())} Bytes, komprimiert {len(gz)}")


if __name__ == "__main__":
    main()
