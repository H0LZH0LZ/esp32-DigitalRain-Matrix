// Voreinstellungen für das Aussehen und die eigenen Einstellungen.
//
// "Meine Einstellungen" (MINE) merkt sich alles, was man dort verstellt. Wechselt man zu einer
// fertigen Voreinstellung, bleiben sie unangetastet und lassen sich jederzeit zurückholen.
// Drehung, Beleuchtung, Fachgebiete, Uhrzeit usw. gehören nicht dazu und gelten immer.
#pragma once
#include "settings.h"

enum Mode : uint8_t { MINE, STANDARD, FILM, CALM, FAST, MODE_COUNT };

static const uint8_t LOOK[] = {
  P_SYMBOLS, P_SYMBOL_LIGHT, P_WIRE, P_TAIL, P_BELOW, P_SWAP, P_FALL, P_UPWARD, P_MULTI,
  P_DENSITY, P_LIGHT, P_BLOOM, P_GLOW, P_SPEED, P_VARY, P_HOLD, P_FADE, P_LINGER,
};
static constexpr int LOOK_COUNT = sizeof(LOOK) / sizeof(LOOK[0]);

// Spalten wie LOOK. STANDARD steht nicht hier, das sind die Standardwerte aus settings.h
static const int16_t PRESETS[MODE_COUNT - FILM][LOOK_COUNT] = {
  // sym hell Ltg Schw unt  chg  fall auf mehr dicht hell schein glow tempo vary hold fade linger
  {  85,  85,  1,  14,   5,   5,   0,  1,  1,   60, 100,  85,  10,  170,  60,  12,  20,  40},   // Film
  {  60,  45,  1,   6,  10,  30,   0,  1,  0,   50, 100,  25,  30,   70,  20,  60,  30,  30},   // Ruhig zum Lesen
  {  90,  85,  1,  10,   8,   2,   1,  1,  1,   60, 100,  60,  20,  220,  80,  15,  15,  20},   // Schnell
};

struct Profiles {
  uint8_t mode = MINE;
  int16_t mine[LOOK_COUNT];

  Profiles() { for (int k = 0; k < LOOK_COUNT; k++) mine[k] = PARAMS[LOOK[k]].def; }

  static int lookIndex(int param) {
    for (int k = 0; k < LOOK_COUNT; k++) if (LOOK[k] == param) return k;
    return -1;
  }
  int value(int m, int k) const {
    return m == MINE ? mine[k] : m == STANDARD ? PARAMS[LOOK[k]].def : PRESETS[m - FILM][k];
  }
  // Nach jeder Änderung aufrufen; true, wenn sich dadurch die eigenen Einstellungen geändert haben
  bool note(int param, int v) {
    const int k = lookIndex(param);
    if (mode != MINE || k < 0 || mine[k] == v) return false;
    mine[k] = int16_t(v);
    return true;
  }
  // Weicht das aktuelle Bild von der gewählten Voreinstellung ab?
  template <class R> bool modified(const R& r) const {
    for (int k = 0; k < LOOK_COUNT; k++) if (r.get(LOOK[k]) != value(mode, k)) return true;
    return false;
  }
};
