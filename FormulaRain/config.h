// Einstellungen des Formelregens – hier wird "gedreht".
#pragma once
#include <stdint.h>

// Startwerte beim allerersten Start (danach merkt sich das Board die letzte Auswahl)
static constexpr uint8_t DEFAULT_ROTATION = 0;   // 0/2 Hochformat, 1/3 Querformat
static constexpr uint8_t DEFAULT_SPEED    = 1;   // 0 langsam, 1 normal, 2 schnell

static constexpr uint8_t  LCD_BRIGHTNESS  = 200; // 0..255
static constexpr uint32_t FRAME_MS        = 20;  // 50 Bilder/s

// Tasten, Zeiten in ms
static constexpr uint32_t BTN_DEBOUNCE_MS  = 30;
static constexpr uint32_t BTN_LONG_MS      = 700;
static constexpr uint32_t BTN_VERY_LONG_MS = 2000;
static constexpr uint32_t BTN_DOUBLE_MS    = 0;   // kein Doppelklick, kurzer Druck wirkt sofort

// Regen: Zeiten in ms bei Tempo "normal"
static constexpr uint32_t STEP_MIN_MS = 90;      // Zeit pro Zeichen, schnellste Spalte
static constexpr uint32_t STEP_MAX_MS = 190;     // ... langsamste Spalte
static constexpr uint32_t HOLD_MS     = 2600;    // so lange bleibt ein Zeichen hell
static constexpr uint32_t FADE_MS     = 2200;    // danach verblasst es
static constexpr uint32_t PAUSE_MIN_MS = 150;    // Pause, bevor die Spalte neu beginnt
static constexpr uint32_t PAUSE_MAX_MS = 1500;

// Helligkeit 0..63 (Formeln leuchten mit 63)
static constexpr int GLOW_LEVEL = 13;            // Nachglimmen verblasster Formeln
static constexpr int WIRE_LEVEL = 24;            // Leiterbahn zwischen den Formeln
static constexpr uint32_t SYMBOL_PERCENT = 85;   // so oft ein Schaltzeichen statt Leitung
