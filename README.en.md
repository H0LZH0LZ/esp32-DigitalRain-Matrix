# Formula Rain

🇩🇪 [Deutsch](README.md) · 🇬🇧 **English**

The Matrix effect for the **LILYGO T-Display-S3** (ESP32-S3): instead of Japanese characters,
124 electrical engineering formulas run down the screen in green and white, from Ohm's law to
Maxwell. A dim circuit trace with component symbols connects them.
Read them from bottom to top, the white symbol leads the way.

| Formulas stay in place | Formulas run down |
|:---:|:---:|
| <img src="docs/readme/formula-rain-stay.gif" width="400" alt="Formulas stay in place"> | <img src="docs/readme/formula-rain-run.gif" width="400" alt="Formulas run down"> |
| Only the light runs down | Formula and tail move together |

**[Project page with browser installation](https://h0lzh0lz.github.io/esp32-DigitalRain-Matrix/?lang=en)** · **[Demo](https://h0lzh0lz.github.io/esp32-DigitalRain-Matrix/demo/?lang=en)**

> **Status:** firmware built and animation checked on a PC, but not yet tested on the board.

## Features

- 124 formulas from fundamentals, networks, fields and AC circuits, each briefly explained on the project page
- Formulas stay in place or run down, with component symbols on a circuit trace
- Presets, formula of the moment, time in the rain with a selectable time zone, glow and power-on animation
- Original layout: the Matrix effect of the original project, if you like
- Save the settings as a file and transfer them to another board
- Landscape by default, all four rotations available. 94 of the 124 formulas run in landscape, the longer ones need portrait
- German and English, including the notation of the formulas

## Installation

**Quick start:** two pages for printing, [English](docs/Quick-start.pdf) and [German](docs/Schnellstart.pdf)

- **In the browser (easiest):** open the [project page](https://h0lzh0lz.github.io/esp32-DigitalRain-Matrix/?lang=en#kap2) in Chrome or Edge on a PC, connect the board, “Install firmware”. When updating, leave the erase box unticked to keep your settings.
- **Arduino IDE:** get it via *Code → Download ZIP*, open `FormulaRain/FormulaRain.ino`. Install “esp32 by Espressif” in the Boards Manager (checked with 3.3.12) and *LovyanGFX* 1.3.1 in the Library Manager. Board *LilyGo T-Display-S3*, *USB CDC On Boot*: *Enabled*, upload.
- **PlatformIO:** clone the repository, then `pio run -t upload`.

Board not detected? Hold `BOOT`, press `RST`, release `BOOT` and try again.

## Operation

| Button | Short press | Long press (0.7 s) |
|---|---|---|
| BOOT | rotate by another 90° (all four directions) | Wi-Fi info, open the setup Wi-Fi |
| KEY | pause / resume | speed: slow, normal, fast; hold 2 s: formula of the moment |

### Setting up Wi-Fi

This is optional, Formula Rain also runs without Wi-Fi.

1. Connect your phone to the Wi-Fi **Formelregen**, which has no password by default.
2. The settings page usually opens by itself, otherwise go to `http://192.168.4.1`.
3. Under **Wi-Fi** search for your network, tap it, enter the password and save.
4. After that the page is at `http://formelregen.local` in your home network.

### Settings in the browser

In your home network at `http://formelregen.local`, in the setup Wi-Fi at `http://192.168.4.1`. Without a board you can try everything in the [demo](https://h0lzh0lz.github.io/esp32-DigitalRain-Matrix/demo/?lang=en). Several boards on the same network number themselves: the first is called `formelregen-1.local`, the second `formelregen-2.local`. The first one also answers to `formelregen.local`. Under **Status**, **Log** and **Reset** you see the connection and the messages of the board, restart it or delete everything.

| Setting | Meaning | Default |
|---|---|---|
| Presets | Standard, Film, Calm for reading, Fast or your own settings, which stay saved | your own (same as Standard) |
| Original layout | the Matrix effect of the original project: random characters, fixed speed, no settings except the time | off |
| Back up settings | save all settings as a file and load them again, also on a second board; without Wi-Fi and passwords | – |
| **Formulas** |  |  |
| Motion of the formulas | stay in place (only the light runs) or run down | run down |
| Formulas per column | one or several | one |
| Subjects | basics, networks, electric and magnetic fields, alternating current | all |
| **Speed and display** |  |  |
| Speed | 25 to 300 % | 100 % |
| Display brightness | 5 to 100 % | 78 % |
| Display language | also applies to the notation of the formulas (`V` instead of `U` in English) | German |
| Rotation | 0°, 90°, 180° or 270°; 90° is landscape with USB on the right, 0° portrait with USB at the bottom | 90° (landscape) |
| **Extras** |  |  |
| Formula of the moment | one formula large with its name, every 1 to 60 minutes for 3 to 30 seconds | on; every 3 minutes, 8 seconds |
| Time in the rain | with AM/PM (in German with seconds), falls as a white drop, every 10 to 300 seconds | off; every 30 seconds |
| Time zone | 35 zones to choose from or that of the browser; the board switches between summer and winter time by itself | Central Europe |
| Start-up animation | the name falls into place letter by letter | on |
| **Advanced** |  |  |
| Brightness of the tail | symbols right above a formula | 85 % |
| Length of the tail | 0 to 16 characters | 10 |
| Brightness below the formula | never brighter than the tail | 10 % |
| Glow | glow around the white characters; costs computing time, 0 switches it off | off |
| Brightness of the formulas | 20 to 100 % | 100 % |
| Afterglow | how bright a faded formula stays | 20 % |
| Stays bright for, fades within | 0.5 to 10 s and 0.2 to 6 s | 2.6 s and 2.2 s |
| Longer afterglow at the top | each drop goes out from bottom to top, 0 to 10 s | 3 s |
| Frequency of the symbols | share of gaps with a symbol, the rest is plain wire | 85 % |
| Change symbols | on average every 0.1 to 10 s or never | 0.5 s |
| Draw wires | circuit trace between the symbols | on |
| Different speeds of the columns | 0 = all the same, 100 = very different | 50 % |
| Reading direction | bottom to top or top to bottom | bottom to top |
| How dense | only with several formulas per column | 70 % |

Every change shows on the display at once and stays saved.

**Wi-Fi:** up to 8 networks can be saved, the board picks the strongest. The ESP32 only supports 2.4 GHz. You can set a password for the setup Wi-Fi (8 to 63 characters). Forgotten? Long-press `BOOT`, the display shows it.

**Security:** the page has no password of its own: anyone on the same Wi-Fi can change the settings. It never shows saved Wi-Fi passwords.

## Hardware

You only need the [LILYGO T-Display-S3](https://github.com/Xinyuan-LilyGO/T-Display-S3) and a USB-C data cable, no wiring. The AMOLED, Pro and Long versions are **not suitable**, they have different displays. The touch version should work, but the touch screen is not used.

| | |
|---|---|
| Chip | ESP32-S3R8, 16 MB flash, 8 MB PSRAM |
| Display | 1.9″ LCD, ST7789, 320 × 170 pixels, 8-bit parallel bus |
| Data D0 to D7 | GPIO 39, 40, 41, 42, 45, 46, 47, 48 |
| WR / RD / DC / CS / RST | GPIO 8 / 9 / 7 / 6 / 5 |
| Backlight / display power | GPIO 38 / 15 |
| Buttons BOOT / KEY | GPIO 0 / 14 |

## How it works

- **One animation code for everything:** `rain.cpp` knows neither Arduino nor Wi-Fi. The same code runs on the board, in the tests on a PC and as WebAssembly on the project page.
- **Settings from one table:** limits and defaults exist only in `FormulaRain/settings.h`. Firmware, settings page and demo read them from there.
- **Wi-Fi alongside:** connecting, scanning and the settings page run next to the animation without stopping it.
- **Tests:** they read the formulas back from the running animation and compare all 124 in both languages with the list.

## Troubleshooting

| Problem | Fix |
|---|---|
| No port to choose | Hold `BOOT`, tap `RST`, release `BOOT` and try again. Otherwise try another USB cable, some only charge. |
| Display stays dark after installing | Press `RST` or unplug the board briefly. |
| Picture glitches | Lower `LCD_FREQ` in `FormulaRain/board.h` to 16000000. |
| Picture is frozen | Probably paused: short-press `KEY`. |
| Picture is not smooth | If switched on, set the **glow** to 0. The frame rate is shown under “Status”. |
| `formelregen.local` does not open | Long-press `BOOT` and enter the IP address shown in the browser. Some routers and guest networks block `.local` names. |
| Your home network is not in the list | The ESP32 only supports 2.4 GHz. Check on the router whether this band is switched on. |

## Building it yourself

### Your own formulas

Edit `FormulaRain/formulas.h`, one line per formula, with an extra English notation where it differs (`V` instead of `U`). The notation (`I²`, `R_1`, `P_{ab}`) is
explained at the top of the file. Add a short sentence for the project page
to `web/erklaerungen.txt`. After changes:

```bash
python3 tools/make_font.py    # only for new special characters (pip install pillow fonttools)
bash tests/run.sh             # checks length, characters and animation
python3 tools/make_gif.py     # regenerates the GIFs (pip install pillow)
bash tools/build_web.sh       # rebuilds firmware and page (pip install platformio ziglang)
```

### Structure

| Path | Content |
|---|---|
| `FormulaRain/` | firmware: `formulas.h` formulas, `symbols.h` symbols, `rain.cpp` animation, `moment.cpp` large formula and time, `text.cpp` text and Wi-Fi info, `intro.cpp` start-up animation, `original.cpp` original layout, `profiles.h` presets, `zones.h` time zones, `settings.h` settings, `net.cpp` Wi-Fi, `web.cpp` interface, `board.h` pins |
| `web/` | settings page of the board; `tools/gen_pages.py` turns it into firmware data and demo |
| `docs/` | project page with web flasher and demo |
| `emu/` | connects `rain.cpp` to the project page as WebAssembly |
| `src/`, `examples/` | the original Arduino library, unchanged ([guide](README.library.md)) |

### Version

The first digit shows the status: `0` not yet tested on the board, `1` tested, `2` tested and based on someone else’s project. The middle one counts larger changes, the last one smaller ones. It counts by itself: every commit that changes code or web pages raises it by one, pure text and documentation changes do not. For a larger change, set the base version `FIRMWARE_VERSION` in `FormulaRain/config.h` by hand, for example to `1.3.0`. `python3 tools/version.py` shows the current number. On the device it is listed under “Status” on the settings page and in the Wi-Fi info on the display (hold `BOOT`). To get the new number onto the project page, run `tools/build_web.sh` and commit the result.

## Origin and licenses

Fork of [Digital Rain Animation](https://github.com/0015/TP_Arduino_DigitalRain_Anim) by Eric Nam
(MIT, [License.txt](License.txt)); the original library in `src/` and `examples/` is unchanged
([guide](README.library.md)). Display: [LovyanGFX](https://github.com/lovyan03/LovyanGFX) (FreeBSD).
Fonts: [JetBrains Mono](https://github.com/JetBrains/JetBrainsMono) for the formulas and [Raleway](https://github.com/impallari/Raleway) for the other texts on the display and web page (SIL OFL 1.1). Browser
installation: [ESP Web Tools](https://github.com/esphome/esp-web-tools) (Apache 2.0).
