# Formelregen

🇩🇪 **Deutsch** · 🇬🇧 [English](README.en.md)

Der Matrix-Effekt für das **LILYGO T-Display-S3** (ESP32-S3): Statt japanischer Schriftzeichen
laufen 124 Formeln der Elektrotechnik in Grün und Weiß den Bildschirm hinunter, vom Ohmschen
Gesetz bis zu Maxwell. Dazwischen verbindet eine
dunkle Leiterbahn mit Schaltzeichen die Formeln. Gelesen wird von unten nach oben, das weiße Formelzeichen läuft voraus.

| Formeln bleiben stehen | Formeln laufen hinunter |
|:---:|:---:|
| <img src="docs/readme/formelregen-stehend.gif" width="400" alt="Formeln bleiben stehen"> | <img src="docs/readme/formelregen-laufend.gif" width="400" alt="Formeln laufen hinunter"> |
| Nur das Licht läuft hinunter | Formel und Schweif wandern mit |

**[Projektseite mit Installation im Browser](https://h0lzh0lz.github.io/esp32-DigitalRain-Matrix/?lang=de)** · **[Demo](https://h0lzh0lz.github.io/esp32-DigitalRain-Matrix/demo/?lang=de)**

> **Stand:** Firmware gebaut, Animation am PC geprüft, aber noch nicht am Board getestet.

## Funktionen

- 124 Formeln aus Grundlagen, Netzwerken, Feldern und Wechselstrom, jede auf der Projektseite kurz erklärt
- Formeln bleiben stehen oder laufen hinunter, dazu Schaltzeichen auf einer Leiterbahn
- Voreinstellungen, Formel des Augenblicks, Uhrzeit im Regen mit einstellbarer Zeitzone, Leuchtschein und Einschalt-Animation
- Original-Layout: auf Wunsch der Matrix-Effekt des ursprünglichen Projekts
- Einstellungen als Datei sichern und auf ein anderes Board übertragen
- Querformat als Standard, alle vier Drehrichtungen wählbar. Quer laufen 94 der 124 Formeln, die längeren brauchen das Hochformat
- Deutsch und Englisch, Deutsch und Englisch, auch in der Schreibweise der Formeln

## Installation

**Schnellstart:** zwei Seiten zum Ausdrucken, [Deutsch](docs/Schnellstart.pdf) und [Englisch](docs/Quick-start.pdf)

- **Im Browser (am einfachsten):** [Projektseite](https://h0lzh0lz.github.io/esp32-DigitalRain-Matrix/?lang=de#kap2) in Chrome oder Edge am PC öffnen, Board anschließen, „Firmware installieren“. Bei einem Update das Löschen nicht ankreuzen, dann bleiben die Einstellungen erhalten.
- **Arduino IDE:** über *Code → Download ZIP* laden, `FormulaRain/FormulaRain.ino` öffnen. Im Boardverwalter „esp32 by Espressif“ installieren (geprüft mit 3.3.12), im Bibliotheksverwalter *LovyanGFX* 1.3.1. Board *LilyGo T-Display-S3*, *USB CDC On Boot*: *Enabled*, hochladen.
- **PlatformIO:** Repository klonen, dann `pio run -t upload`.

Board nicht erkannt? `BOOT` halten, `RST` drücken, `BOOT` loslassen und neu versuchen.

## Bedienung

| Taste | Kurz | Lang (0,7 s) |
|---|---|---|
| BOOT | um 90° weiterdrehen (alle vier Richtungen) | WLAN-Info, Setup-WLAN öffnen |
| KEY | Pause / weiter | Tempo: langsam, normal, schnell; 2 s halten: Formel des Augenblicks |

### WLAN einrichten

Das ist freiwillig, der Formelregen läuft auch ohne WLAN.

1. Das Handy mit dem WLAN **Formelregen** verbinden, ab Werk ohne Passwort.
2. Die Einstellungsseite öffnet sich meist von selbst, sonst `http://192.168.4.1` aufrufen.
3. Unter **WLAN** das eigene Netz suchen, antippen, Passwort eingeben und speichern.
4. Danach liegt die Seite im Heimnetz unter `http://formelregen.local`.

### Einstellungen im Browser

Im Heimnetz unter `http://formelregen.local`, im Setup-WLAN unter `http://192.168.4.1`. Ohne Board kannst du alles in der [Demo](https://h0lzh0lz.github.io/esp32-DigitalRain-Matrix/demo/?lang=de) ausprobieren. Mehrere Boards im selben Netz nummerieren sich selbst: Das erste heißt `formelregen-1.local`, das zweite `formelregen-2.local`. Auf `formelregen.local` hört das erste. Unter **Status**, **Protokoll** und **Zurücksetzen** siehst du Verbindung und Meldungen des Boards, startest es neu oder löschst alles.

| Einstellung | Bedeutung | Standard |
|---|---|---|
| Voreinstellungen | Standard, Film, Ruhig zum Lesen, Schnell oder die eigenen Einstellungen, die dabei gespeichert bleiben | eigene (wie Standard) |
| Original-Layout | der Matrix-Effekt des ursprünglichen Projekts: zufällige Zeichen, festes Tempo, nichts einstellbar außer der Uhrzeit | aus |
| Einstellungen sichern | alle Einstellungen als Datei sichern und wieder laden, auch auf ein zweites Board; ohne WLAN und Passwörter | – |
| **Formeln** |  |  |
| Bewegung der Formeln | stehen bleiben (nur das Licht läuft) oder hinunterlaufen | hinunterlaufen |
| Formeln pro Spalte | eine oder mehrere | eine |
| Fachgebiete | Grundlagen, Netzwerke, elektrische und magnetische Felder, Wechselstrom | alle |
| **Tempo und Display** |  |  |
| Tempo | 25 bis 300 % | 100 % |
| Helligkeit des Displays | 5 bis 100 % | 78 % |
| Sprache des Displays | gilt auch für die Schreibweise der Formeln (englisch `V` statt `U`) | Deutsch |
| Drehung | 0°, 90°, 180° oder 270°; 90° ist quer mit USB rechts, 0° hochkant mit USB unten | 90° (quer) |
| **Extras** |  |  |
| Formel des Augenblicks | eine Formel groß mit Namen, alle 1 bis 60 Minuten für 3 bis 30 Sekunden | ein; alle 3 Minuten, 8 Sekunden |
| Uhrzeit im Regen | mit laufenden Sekunden (englisch ohne, dafür mit AM/PM), fällt als weißer Tropfen, alle 10 bis 300 Sekunden | aus; alle 30 Sekunden |
| Zeitzone | 35 Zonen zur Auswahl oder die des Browsers; Sommer- und Winterzeit stellt das Board selbst um | Mitteleuropa |
| Einschalt-Animation | der Schriftzug fällt Buchstabe für Buchstabe | ein |
| **Erweitert** |  |  |
| Helligkeit des Schweifs | Schaltzeichen direkt über einer Formel | 85 % |
| Länge des Schweifs | 0 bis 16 Zeichen | 10 |
| Helligkeit unter der Formel | höchstens so hell wie der Schweif | 10 % |
| Leuchtschein | Schein um die weißen Zeichen; kostet Rechenzeit, 0 schaltet ihn ab | aus |
| Helligkeit der Formeln | 20 bis 100 % | 100 % |
| Nachglimmen | so hell bleibt eine verblasste Formel stehen | 20 % |
| Bleibt hell für, verblasst innerhalb von | 0,5 bis 10 s und 0,2 bis 6 s | 2,6 s und 2,2 s |
| Oben länger nachleuchten | jeder Tropfen erlischt von unten nach oben, 0 bis 10 s | 3 s |
| Häufigkeit der Schaltzeichen | Anteil der Lücken mit Schaltzeichen, der Rest ist Leitung | 85 % |
| Schaltzeichen wechseln | im Schnitt alle 0,1 bis 10 s oder nie | 0,5 s |
| Leitungen zeichnen | Leiterbahn zwischen den Schaltzeichen | ein |
| Unterschiedliches Tempo der Spalten | 0 = alle gleich schnell, 100 = sehr verschieden | 50 % |
| Leserichtung | von unten nach oben oder von oben nach unten | von unten nach oben |
| Wie dicht | nur bei mehreren Formeln pro Spalte | 70 % |

Jede Änderung ist gleich auf dem Display zu sehen und bleibt gespeichert.

**WLAN:** Bis zu 8 Netze lassen sich speichern, das Board nimmt das stärkste. Der ESP32 kann nur 2,4 GHz. Für das Setup-WLAN kannst du ein Passwort festlegen (8 bis 63 Zeichen). Vergessen? `BOOT` lang drücken, das Display zeigt es an.

**Sicherheit:** Die Seite hat kein eigenes Passwort: Wer im selben WLAN ist, kann die Einstellungen ändern. Gespeicherte WLAN-Passwörter zeigt sie nie an.

## Hardware

Gebraucht wird nur das [LILYGO T-Display-S3](https://github.com/Xinyuan-LilyGO/T-Display-S3) und ein USB-C-Datenkabel, zu verdrahten ist nichts. **Nicht geeignet** sind die Versionen AMOLED, Pro und Long, sie haben andere Displays. Die Touch-Version sollte gehen, der Touchscreen wird aber nicht benutzt.

| | |
|---|---|
| Chip | ESP32-S3R8, 16 MB Flash, 8 MB PSRAM |
| Display | 1,9″-LCD, ST7789, 320 × 170 Pixel, 8-Bit-Parallelbus |
| Daten D0 bis D7 | GPIO 39, 40, 41, 42, 45, 46, 47, 48 |
| WR / RD / DC / CS / RST | GPIO 8 / 9 / 7 / 6 / 5 |
| Hintergrundlicht / Display-Strom | GPIO 38 / 15 |
| Tasten BOOT / KEY | GPIO 0 / 14 |

## Technik

- **Ein Animationscode für alles:** `rain.cpp` kennt weder Arduino noch WLAN. Derselbe Code läuft auf dem Board, in den Tests am PC und als WebAssembly auf der Projektseite.
- **Einstellungen aus einer Tabelle:** Grenzen und Standardwerte stehen nur in `FormulaRain/settings.h`. Firmware, Einstellungsseite und Demo lesen sie von dort.
- **WLAN nebenher:** Verbinden, Suchen und Einstellungsseite laufen neben der Animation, ohne sie anzuhalten.
- **Tests:** Sie lesen die Formeln aus der laufenden Animation zurück und vergleichen alle 124 in beiden Sprachen mit der Liste.

## Fehlersuche

| Problem | Abhilfe |
|---|---|
| Kein Port zur Auswahl | `BOOT` halten, `RST` antippen, `BOOT` loslassen und erneut versuchen. Sonst ein anderes USB-Kabel nehmen, manche laden nur. |
| Display bleibt nach der Installation dunkel | `RST` drücken oder das Board kurz abstecken. |
| Bildstörungen | In `FormulaRain/board.h` `LCD_FREQ` auf 16000000 senken. |
| Bild steht | Vermutlich Pause: `KEY` kurz drücken. |
| Bild läuft nicht flüssig | Falls eingeschaltet, den **Leuchtschein** auf 0 stellen. Die Bildrate steht unter „Status“. |
| `formelregen.local` öffnet sich nicht | `BOOT` lang drücken und die angezeigte IP-Adresse im Browser eingeben. Manche Router und Gastnetze lassen `.local`-Namen nicht durch. |
| Das Heimnetz erscheint nicht in der Liste | Der ESP32 kann nur 2,4 GHz. Am Router prüfen, ob dieses Band eingeschaltet ist. |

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
| `FormulaRain/` | Firmware: `formulas.h` Formeln, `symbols.h` Schaltzeichen, `rain.cpp` Animation, `moment.cpp` große Formel und Uhrzeit, `text.cpp` Text und WLAN-Info, `intro.cpp` Einschalt-Animation, `original.cpp` Original-Layout, `profiles.h` Voreinstellungen, `zones.h` Zeitzonen, `settings.h` Einstellungen, `net.cpp` WLAN, `web.cpp` Schnittstelle, `board.h` Pins |
| `web/` | Einstellungsseite des Boards, `tools/gen_pages.py` baut daraus Firmware-Daten und Demo |
| `docs/` | Projektseite mit Web-Flasher und Demo |
| `emu/` | bindet `rain.cpp` als WebAssembly an die Projektseite an |
| `src/`, `examples/` | die ursprüngliche Arduino-Bibliothek, unverändert ([Anleitung](README.library.md)) |

### Version

Die erste Stelle zeigt den Stand: `0` noch nicht am Board getestet, `1` getestet, `2` getestet und auf einem fremden Projekt aufgebaut. Die mittlere zählt größere Änderungen, die letzte kleinere. Diese zählt von selbst: Jeder Commit mit einer Änderung an Code oder Webseite erhöht sie um eins, reine Text- und Doku-Änderungen nicht. Für eine größere Änderung setzt man die Grundversion `FIRMWARE_VERSION` in `FormulaRain/config.h` von Hand, zum Beispiel auf `1.3.0`. `python3 tools/version.py` zeigt die aktuelle Nummer. Auf dem Gerät steht sie unter „Status“ auf der Einstellungsseite und in der WLAN-Info auf dem Display (`BOOT` lang). Damit die neue Nummer auf der Projektseite ankommt, `tools/build_web.sh` ausführen und das Ergebnis mit committen.

## Herkunft und Lizenzen

Fork von [Digital Rain Animation](https://github.com/0015/TP_Arduino_DigitalRain_Anim) von Eric Nam
(MIT, [License.txt](License.txt)). Display: [LovyanGFX](https://github.com/lovyan03/LovyanGFX)
(FreeBSD). Schriften: [JetBrains Mono](https://github.com/JetBrains/JetBrainsMono) für die Formeln und [Raleway](https://github.com/impallari/Raleway) für übrige Texte auf Display und Webseite (SIL OFL 1.1).
Installation im Browser: [ESP Web Tools](https://github.com/esphome/esp-web-tools) (Apache 2.0).
