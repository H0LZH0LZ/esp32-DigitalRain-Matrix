// Browser-Emulation: bindet den unveränderten Firmware-Code (rain.cpp, formulas.h) an
// JavaScript an. Gebaut von tools/build_web.sh, benutzt in docs/index.html.
#include "../FormulaRain/rain.h"
#include "../FormulaRain/formulas.h"
#include "../FormulaRain/profiles.h"
#include "../FormulaRain/zones.h"

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

static FormulaRain rain;
static uint16_t    frame[320 * 170];
static uint32_t    rgba[320 * 170];
static int         pixels;

EXPORT(begin) void begin_(int w, int h, uint32_t seed) { pixels = w * h; rain.begin(w, h, seed, false); }
EXPORT(resize) void resize_(int w, int h) { pixels = w * h; rain.resize(w, h); }
EXPORT(set) void set_(int param, int value) { rain.set(param, value); }
// Einstellungen: what 0 kleinster, 1 größter, 2 Standardwert
EXPORT(params) int params_() { return PARAM_COUNT; }
EXPORT(key) const char* key_(int i) { return PARAMS[i].key; }
EXPORT(limit) int limit_(int i, int what) { return what == 0 ? PARAMS[i].min : what == 1 ? PARAMS[i].max : PARAMS[i].def; }
// Voreinstellungen: Wert des k-ten Aussehen-Parameters in Voreinstellung m
EXPORT(looks) int looks_() { return LOOK_COUNT; }
EXPORT(look) int look_(int k) { return LOOK[k]; }
EXPORT(preset) int preset_(int m, int k) { static const Profiles p; return p.value(m, k); }
EXPORT(moment) void moment_() { rain.showMoment(); }
// Zeitzonen: what 0 IANA-Name, 1 deutsch, 2 englisch; Abstand zu UTC in Minuten im Januar bzw. Juli
EXPORT(zones) int zones_() { return ZONE_COUNT; }
EXPORT(zone) const char* zone_(int i, int what) { return what == 0 ? ZONES[i].id : what == 1 ? ZONES[i].de : ZONES[i].en; }
EXPORT(zoneOffset) int zoneOffset_(int i, int july) { return july ? ZONES[i].july : ZONES[i].january; }
EXPORT(intro) void intro_() { rain.playIntro(); }
EXPORT(time) void time_(int h, int m, int s) { rain.setTime(h, m, s); }
EXPORT(recentSeq) uint32_t recentSeq_() { return rain.recentSeq(); }
EXPORT(recentCount) int recentCount_() { return rain.recentCount(); }
EXPORT(recentFormula) int recentFormula_(int k) { return rain.recentFormula(k); }
EXPORT(recentAge) uint32_t recentAge_(int k) { return rain.recentAgeMs(k); }
EXPORT(pause) void pause_(int p) { rain.setPaused(p != 0); }

EXPORT(frame) const uint32_t* frame_(double ms) {
  rain.update(uint32_t(ms));
  rain.render(frame);
  for (int i = 0; i < pixels; i++) {
    const uint32_t r = frame[i] >> 11, g = (frame[i] >> 5) & 63, b = frame[i] & 31;
    rgba[i] = 0xFF000000u | (((b << 3) | (b >> 2)) << 16) | (((g << 2) | (g >> 4)) << 8) | ((r << 3) | (r >> 2));
  }
  return rgba;
}

// Formelliste für die Tabelle auf der Webseite: what 0 Formel, 1 deutsch, 2 englisch,
// 3 Formel in englischer Schreibweise
EXPORT(count) int count_() { return FORMULA_COUNT; }
EXPORT(field) int field_(int i) { return FORMULAS[i].field; }
EXPORT(text) const char* text_(int i, int what) {
  return what == 0 ? FORMULAS[i].text : what == 1 ? FORMULAS[i].de : what == 2 ? FORMULAS[i].en : FORMULAS[i].textFor(true);
}
