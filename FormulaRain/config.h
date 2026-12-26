// Feste Vorgaben. Was man im Betrieb ändern kann, steht in settings.h.
#pragma once
#include <stdint.h>

#define FIRMWARE_VERSION "1.18.1"
// Grundversion, die letzte Stelle zählt der Bau selbst hoch: tools/version.py
#ifdef BUILD_VERSION
#define VERSION_TEXT_(x) #x
#define VERSION_TEXT(x) VERSION_TEXT_(x)
#undef FIRMWARE_VERSION
#define FIRMWARE_VERSION VERSION_TEXT(BUILD_VERSION)
#endif

static constexpr const char* AP_NAME  = "Formelregen";   // Setup-WLAN
static constexpr const char* HOSTNAME = "formelregen";   // http://formelregen.local

static constexpr uint32_t FRAME_MS = 20;                 // 50 Bilder/s
static constexpr const char* TIMEZONE = "CET-1CEST,M3.5.0,M10.5.0/3";   // Mitteleuropa mit Sommerzeit

static constexpr uint32_t MOMENT_FADE_MS = 700;          // Ein- und Ausblenden der Formel des Augenblicks
static constexpr uint32_t INFO_MS  = 30000;              // WLAN-Info auf dem Display

// Tasten, Zeiten in ms
static constexpr uint32_t BTN_DEBOUNCE_MS  = 30;
static constexpr uint32_t BTN_LONG_MS      = 700;
static constexpr uint32_t BTN_VERY_LONG_MS = 2000;
static constexpr uint32_t BTN_DOUBLE_MS    = 0;   // kein Doppelklick, kurzer Druck wirkt sofort

// Regen: Zeiten in ms bei Tempo 100 %
static constexpr uint32_t STEP_MS      = 135;     // Zeit pro Zeichen, mittlere Spalte
static constexpr uint32_t FALL_MS      = 370;     // Formeln laufen hinunter: Zeit pro Feld, mittlere Spalte
static constexpr uint32_t PAUSE_MIN_MS = 1450;    // Pause, bevor die Spalte neu beginnt
static constexpr uint32_t PAUSE_MAX_MS = 2950;
