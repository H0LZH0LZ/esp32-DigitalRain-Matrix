// Einschalt-Animation: Der Schriftzug fällt Buchstabe für Buchstabe herunter, bleibt kurz stehen
// und stürzt dann ab. Hinter ihm fällt der Regen ins Bild.
#include "rain.h"
#include "font_large.h"

namespace {
constexpr uint32_t STAGGER = 90, DROP = 700, HOLD_UNTIL = 2700, SPREAD = 450, EXIT = 1100;
constexpr uint32_t TOTAL = HOLD_UNTIL + SPREAD + EXIT;
constexpr int LINE = 44, TRAIL = 4;

int glyph(char ch) {
  for (int i = 0; i < FONT_XL_N; i++) if (FONT_XL_CP[i] == uint8_t(ch)) return i;
  return -1;
}
// Feste, aber unregelmäßige Verzögerung je Buchstabe bzw. Spalte
uint32_t jitter(int i) { return uint32_t(i * 7 + 3) % 11 * SPREAD / 11; }
}  // namespace

void FormulaRain::playIntro() { introOn_ = true; introAge_ = 0; }

void FormulaRain::updateIntro(uint32_t dt) {
  if (introOn_ && (introAge_ += dt) >= TOTAL) introOn_ = false;
}

// Bis zu welcher Zeile ist der Regen in Spalte c schon ins Bild gefallen?
int FormulaRain::introReveal(int c) const {
  const uint32_t start = HOLD_UNTIL + jitter(c + 4);
  if (introAge_ <= start) return 0;
  const int t = int(introAge_ - start);
  const int y = int(int64_t(h_ + LINE) * t / int(EXIT) * t / int(EXIT));
  return y < h_ ? y : h_;
}

void FormulaRain::drawIntro(uint16_t* buf) const {
  for (int c = 0; c < cols_; c++)
    for (int y = introReveal(c), x0 = c * w_ / cols_, x1 = (c + 1) * w_ / cols_; y < h_; y++)
      for (int x = x0; x < x1; x++) buf[y * w_ + x] = 0;

  const bool wide = w_ > h_;                          // quer: eine Zeile, hoch: zwei
  static const char* const TITLE[2][3] = {{"FORMELREGEN", "FORMEL", "REGEN"}, {"FORMULA RAIN", "FORMULA", "RAIN"}};
  const char* const* title = TITLE[set_[P_LANG]];
  const char* const lines[2] = {wide ? title[0] : title[1], wide ? "" : title[2]};
  for (int trails = 1; trails >= 0; trails--)          // erst alle Leuchtspuren, dann die Buchstaben
  for (int line = 0, n = 0; line < 2; line++) {
    int len = 0;
    while (lines[line][len]) len++;
    const int target = h_ / 2 - (wide ? LINE / 2 : LINE) + line * LINE;
    for (int i = 0; i < len; i++, n++) {
      const uint32_t start = uint32_t(n) * STAGGER, leave = HOLD_UNTIL + jitter(n);
      if (introAge_ <= start) continue;
      int y = target, speed = 0;                      // speed 0..256: Länge der Leuchtspur
      if (introAge_ < start + DROP) {                 // fällt und bremst ab
        const int rest = int((start + DROP - introAge_) * 256 / DROP);
        y = target - (target + LINE) * rest / 256 * rest / 256;
        speed = rest;
      } else if (introAge_ > leave) {                 // stürzt ab
        const int t = int(introAge_ - leave);
        y = target + int(int64_t(h_) * t / int(EXIT) * t / int(EXIT));
        speed = t * 256 / int(EXIT);
        if (speed > 256) speed = 256;
      }
      const int x = (w_ - len * FONT_XL_W) / 2 + i * FONT_XL_W, g = glyph(lines[line][i]);
      if (g < 0) continue;
      for (int k = trails ? TRAIL : 0; k >= trails; k--) {
        const int level = k ? 34 * speed / 256 * (TRAIL + 1 - k) / TRAIL : 63;
        if (level) drawGlyph(buf, w_, h_, FONT_XL[g], FONT_XL_W, FONT_XL_H, x, y - k * 16, level, palette_[k ? 0 : 7]);
      }
    }
  }
}
