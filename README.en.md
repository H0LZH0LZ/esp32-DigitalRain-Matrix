# Formula Rain

🇩🇪 [Deutsch](README.md) · 🇬🇧 **English**

The Matrix effect for the **LILYGO T-Display-S3** (ESP32-S3): instead of Japanese characters,
124 electrical engineering formulas run down the screen in green and white, from Ohm's law to
Maxwell. A dim circuit trace with component symbols connects them.
Read them from bottom to top, the white symbol leads the way.

| Formulas stay in place | Formulas run down |
|:---:|:---:|
| <img src="docs/img/formula-rain-stay.gif" width="270" alt="Formulas stay in place"> | <img src="docs/img/formula-rain-run.gif" width="270" alt="Formulas run down"> |
| Only the light runs down | Formula and tail move together |

**[Project page with browser installation](https://h0lzh0lz.github.io/esp32-DigitalRain-Matrix/?lang=en)** · **[Demo](https://h0lzh0lz.github.io/esp32-DigitalRain-Matrix/demo/?lang=en)**

> **Status:** firmware built and animation checked on a PC, but not yet tested on the board.

## Features

- 124 formulas from fundamentals, networks, fields and AC circuits, each briefly explained on the project page
- Formulas stay in place or run down, with component symbols on a circuit trace
- Presets, formula of the moment, time in the rain, glow and power-on animation
- All four rotations, German and English, including the notation of the formulas

## Installation

- **In the browser:** open the project page in Chrome or Edge on a computer, *Install firmware*.
- **PlatformIO:** `pio run -t upload`
- **Arduino IDE:** install the *LovyanGFX* library, open `FormulaRain/FormulaRain.ino`, select the
  board *LilyGo T-Display-S3*, upload.

## Operation

| Button | Short press | Long press (0.7 s) |
|---|---|---|
| BOOT | rotate by another 90° (all four directions) | Wi-Fi info, open the setup Wi-Fi |
| KEY | pause / resume | speed: slow, normal, fast; hold 2 s: formula of the moment |

### Settings in the browser

The board opens the Wi-Fi **Formelregen** (no password) with a settings page at
`http://192.168.4.1`: presets (your own settings stay saved), symbols, number and brightness of the
formulas, subjects, speed, rotation, formula of the moment, time in the rain, display language German or English and more. Enter your own Wi-Fi there and the page is at
`http://formelregen.local` in your home network.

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

## Origin and licenses

Fork of [Digital Rain Animation](https://github.com/0015/TP_Arduino_DigitalRain_Anim) by Eric Nam
(MIT, [License.txt](License.txt)); the original library in `src/` and `examples/` is unchanged
([guide](README.library.md)). Display: [LovyanGFX](https://github.com/lovyan03/LovyanGFX) (FreeBSD).
Fonts: [JetBrains Mono](https://github.com/JetBrains/JetBrainsMono) and Raleway (SIL OFL 1.1). Browser
installation: [ESP Web Tools](https://github.com/esphome/esp-web-tools) (Apache 2.0).
