// Feste Vorgaben. Was man im Betrieb ändern kann, steht in settings.h.
#pragma once
#include <stdint.h>

#define FIRMWARE_VERSION "1.9.0"

static constexpr const char* AP_NAME  = "Formelregen";   // Setup-WLAN
static constexpr const char* HOSTNAME = "formelregen";   // http://formelregen.local

static constexpr uint32_t FRAME_MS = 20;                 // 50 Bilder/s
static constexpr uint32_t INFO_MS  = 30000;              // WLAN-Info auf dem Display

// Tasten, Zeiten in ms
static constexpr uint32_t BTN_DEBOUNCE_MS  = 30;
static constexpr uint32_t BTN_LONG_MS      = 700;
static constexpr uint32_t BTN_VERY_LONG_MS = 2000;
static constexpr uint32_t BTN_DOUBLE_MS    = 0;   // kein Doppelklick, kurzer Druck wirkt sofort

// Regen: Zeiten in ms bei Tempo 100 %
static constexpr uint32_t STEP_MIN_MS  = 90;      // Zeit pro Zeichen, schnellste Spalte
static constexpr uint32_t STEP_MAX_MS  = 190;     // ... langsamste Spalte
static constexpr uint32_t FALL_MIN_MS  = 280;     // Formeln laufen hinunter: Zeit pro Feld, schnellste Spalte
static constexpr uint32_t FALL_MAX_MS  = 480;     // ... langsamste Spalte
static constexpr uint32_t PAUSE_MIN_MS = 1450;    // Pause, bevor die Spalte neu beginnt
static constexpr uint32_t PAUSE_MAX_MS = 2950;
