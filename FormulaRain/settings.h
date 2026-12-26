// Einstellungen, die sich auf der Webseite des Geräts ändern lassen. Diese Tabelle gilt für
// Firmware, Einstellungsseite, Vorschau und Demo; Grenzen und Standardwerte stehen nur hier.
#pragma once
#include <stdint.h>
#include <string.h>

enum Param : uint8_t {
  P_SYMBOLS, P_SYMBOL_LIGHT, P_WIRE, P_TAIL, P_BELOW, P_SWAP, P_FALL, P_UPWARD, P_MULTI, P_DENSITY, P_LIGHT, P_BLOOM, P_GLOW, P_SPEED, P_VARY, P_HOLD, P_FADE, P_LINGER,
  P_FIELDS, P_ROTATION, P_BACKLIGHT,
  P_MOMENT, P_MOMENT_EVERY, P_MOMENT_SHOW, P_CLOCK, P_CLOCK_EVERY, P_INTRO, P_ORIGINAL, P_ZONE, P_LANG, PARAM_COUNT
};

struct ParamInfo { const char* key; int16_t min, max, def; };   // key: höchstens 15 Zeichen (NVS)

static const ParamInfo PARAMS[PARAM_COUNT] = {
  {"symbols",    0, 100,  85},   // % der Lücken mit Schaltzeichen statt reiner Leitung
  {"symlight",   0, 100,  85},   // hellster Punkt des Schweifs, %
  {"wire",       0,   1,   1},   // reine Leitung zeichnen
  {"tail",       0,  16,  10},   // Schweif über der Formel, Anzahl Felder
  {"below",      0, 100,  10},   // Helligkeit unter der Formel, % (nie heller als symlight)
  {"change",     1, 101,   5},   // Schaltzeichen wechselt im Schnitt nach so viel 0,1 s; 101 = nie.
                                 // Zum Vergleich: Film etwa 5, ursprüngliche Arduino-Bibliothek 1
  {"fall",       0,   1,   1},   // 0 = Formeln stehen, das Licht läuft hinunter; 1 = Formeln laufen hinunter
  {"upward",     0,   1,   1},   // 1 = Formeln von unten nach oben lesen, das Formelzeichen führt den Tropfen an
  {"multi",      0,   1,   0},   // 0 = höchstens eine Formel je Spalte, 1 = mehrere
  {"density",    0, 100,  70},   // Formeldichte bei mehreren, %: weniger Formeln = mehr Platz für Schaltzeichen
  {"light",     20, 100, 100},   // Helligkeit der Formeln, %
  {"bloom",      0, 100,   0},   // Leuchtschein um weiße Zeichen, %; 0 = aus
  {"glow",       0,  60,  20},   // Nachglimmen verblasster Formeln, %
  {"speed",     25, 300, 100},   // Tempo, %
  {"vary",       0, 100,  50},   // Tempo-Unterschiede der Spalten (Regen und Zeichenwechsel): 0 = alle gleich, 100 = ein Drittel bis dreifach
  {"hold",       5, 100,  26},   // Formel bleibt hell, 0,1 s
  {"fade",       2,  60,  22},   // Formel verblasst, 0,1 s
  {"linger",     0, 100,  30},   // oberer Teil des Tropfens leuchtet so viel länger nach, 0,1 s
  {"fields",     1,  15,  15},   // Fachgebiete, ein Bit je Field (formulas.h)
  {"rotation",   0,   3,   1},   // Drehung in 90°-Schritten; 1 = quer mit USB rechts, 0 = hoch mit USB unten
  {"backlight",  5, 100,  78},   // Display-Beleuchtung, %
  {"moment",     0,   1,   1},   // Formel des Augenblicks an/aus
  {"momevery",   1,  60,   3},   // ... alle so viele Minuten
  {"momshow",    3,  30,   8},   // ... so viele Sekunden lang
  {"clock",      0,   1,   0},   // Uhrzeit als Tropfen an/aus
  {"clkevery",  10, 300,  30},   // ... alle so viele Sekunden
  {"intro",      0,   1,   1},   // Einschalt-Animation
  {"original",   0,   1,   0},   // Original-Layout: wie die ursprüngliche Bibliothek, nichts einstellbar
  {"zone",       0,  34,   0},   // Zeitzone, Nummer in zones.h (0 = Mitteleuropa)
  {"lang",       0,   1,   0},   // Sprache des Displays: 0 Deutsch, 1 Englisch
};

struct Settings {
  int16_t v[PARAM_COUNT];
  Settings() { reset(); }
  void reset() { for (int i = 0; i < PARAM_COUNT; i++) v[i] = PARAMS[i].def; }
  void set(int i, long x) {
    v[i] = int16_t(x < PARAMS[i].min ? PARAMS[i].min : x > PARAMS[i].max ? PARAMS[i].max : x);
  }
  int operator[](int i) const { return v[i]; }
};
