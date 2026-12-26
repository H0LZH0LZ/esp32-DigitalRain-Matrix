# Formelregen

🇩🇪 **Deutsch** · 🇬🇧 [English](README.en.md)

Der Matrix-Effekt für das **LILYGO T-Display-S3** (ESP32-S3): Statt japanischer Schriftzeichen
laufen 124 Formeln der Elektrotechnik in Grün und Weiß den Bildschirm hinunter, vom Ohmschen
Gesetz bis zu Maxwell. Dazwischen verbindet eine
dunkle Leiterbahn mit Schaltzeichen die Formeln. Gelesen wird von unten nach oben, das weiße Formelzeichen läuft voraus.

| Formeln bleiben stehen | Formeln laufen hinunter |
|:---:|:---:|
| <img src="docs/img/formelregen-stehend.gif" width="270" alt="Formeln bleiben stehen"> | <img src="docs/img/formelregen-laufend.gif" width="270" alt="Formeln laufen hinunter"> |
| Nur das Licht läuft hinunter | Formel und Schweif wandern mit |

**[Projektseite mit Installation im Browser](https://h0lzh0lz.github.io/esp32-DigitalRain-Matrix/?lang=de)** · **[Demo](https://h0lzh0lz.github.io/esp32-DigitalRain-Matrix/demo/?lang=de)**

> **Stand:** Firmware gebaut, Animation am PC geprüft, aber noch nicht am Board getestet.

## Funktionen

- 124 Formeln aus Grundlagen, Netzwerken, Feldern und Wechselstrom, jede auf der Projektseite kurz erklärt
- Formeln bleiben stehen oder laufen hinunter, dazu Schaltzeichen auf einer Leiterbahn
- Voreinstellungen, Formel des Augenblicks, Uhrzeit im Regen, Leuchtschein und Einschalt-Animation
- Alle vier Drehrichtungen, Deutsch und Englisch, auch in der Schreibweise der Formeln

## Installation

- **Im Browser:** Projektseite in Chrome oder Edge am Computer öffnen, *Firmware installieren*.
- **PlatformIO:** `pio run -t upload`
- **Arduino IDE:** Bibliothek *LovyanGFX* installieren, `FormulaRain/FormulaRain.ino` öffnen,
  Board *LilyGo T-Display-S3* wählen, hochladen.

## Bedienung

| Taste | Kurz | Lang (0,7 s) |
|---|---|---|
| BOOT | um 90° weiterdrehen (alle vier Richtungen) | WLAN-Info, Setup-WLAN öffnen |
| KEY | Pause / weiter | Tempo: langsam, normal, schnell; 2 s halten: Formel des Augenblicks |

### Einstellungen im Browser

Das Board öffnet das WLAN **Formelregen** (ohne Passwort) mit einer Einstellungsseite unter
`http://192.168.4.1`: fertige Voreinstellungen (die eigenen bleiben gespeichert), Schaltzeichen, Anzahl und Helligkeit der
Formeln, Fachgebiete, Tempo, Drehung, Formel des Augenblicks, Uhrzeit im Regen, Displaysprache Deutsch oder Englisch und mehr. Trägt man dort das eigene WLAN ein, ist die Seite
im Heimnetz unter `http://formelregen.local` erreichbar.

## Selbst bauen

### Eigene Formeln

In `FormulaRain/formulas.h`, eine Zeile pro Formel, bei Bedarf mit englischer Schreibweise (`V` statt `U`). Die Schreibweise (`I²`, `R_1`, `P_{ab}`) steht
oben in der Datei. Dazu gehört ein kurzer Satz in `web/erklaerungen.txt`
für die Projektseite. Nach Änderungen:

```bash
python3 tools/make_font.py    # nur bei neuen Sonderzeichen (pip install pillow fonttools)
bash tests/run.sh             # prüft Länge, Zeichen und Animation
python3 tools/make_gif.py     # die GIFs neu erzeugen (pip install pillow)
bash tools/build_web.sh       # Firmware und Webseite neu bauen (pip install platformio ziglang)
```

### Aufbau

| Pfad | Inhalt |
|---|---|
| `FormulaRain/` | Firmware: `formulas.h` Formeln, `symbols.h` Schaltzeichen, `rain.cpp` Animation, `moment.cpp` große Formel und Uhrzeit, `intro.cpp` Einschalt-Animation, `profiles.h` Voreinstellungen, `settings.h` Einstellungen, `net.cpp` WLAN, `web.cpp` Schnittstelle, `board.h` Pins |
| `web/` | Einstellungsseite des Boards, `tools/gen_pages.py` baut daraus Firmware-Daten und Demo |
| `docs/` | Projektseite mit Web-Flasher und Demo |
| `emu/` | bindet `rain.cpp` als WebAssembly an die Projektseite an |
| `src/`, `examples/` | die ursprüngliche Arduino-Bibliothek, unverändert ([Anleitung](README.library.md)) |

## Herkunft und Lizenzen

Fork von [Digital Rain Animation](https://github.com/0015/TP_Arduino_DigitalRain_Anim) von Eric Nam
(MIT, [License.txt](License.txt)). Display: [LovyanGFX](https://github.com/lovyan03/LovyanGFX)
(FreeBSD). Schriften: [JetBrains Mono](https://github.com/JetBrains/JetBrainsMono) und Raleway (SIL OFL 1.1).
Installation im Browser: [ESP Web Tools](https://github.com/esphome/esp-web-tools) (Apache 2.0).
