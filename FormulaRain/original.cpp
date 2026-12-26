// Original-Layout: der Matrix-Effekt der Arduino-Bibliothek, von der dieses Projekt abstammt
// (src/DigitalRainAnimation.hpp, Eric Nam, MIT), mit deren Standardwerten. Zufällige Zeichen,
// die sich alle 0,1 s ändern, festes Tempo, nichts einstellbar. tests/test_original.cpp
// vergleicht das Bild Pixel für Pixel mit der Bibliothek; darum dieselbe Reihenfolge der
// Zufallszahlen und dieselben krummen Zahlen. Einzige Zutat, nur wenn eingeschaltet: die Uhrzeit.
#include "rain.h"
#include "font_classic.h"

namespace {
constexpr int LINE_W = 12, LETTER_H = 14, SCALE = 2;
constexpr int LEN_MIN = 3, LEN_MAX = 20, SPEED_MIN = 3, SPEED_MAX = 15;
constexpr uint32_t STEP = 100;
constexpr int CLOCK_MIN = 13;                    // Mindestlänge einer Kette mit Uhrzeit
}  // namespace

uint8_t FormulaRain::originalChar() {
  return random(2) == 0 ? uint8_t(33 + random(65 - 33)) : uint8_t(91 + random(126 - 91));
}

void FormulaRain::resetOriginal() {
  origCols_ = (w_ + LINE_W - 1) / LINE_W;
  if (origCols_ > ORIG_COLS) origCols_ = ORIG_COLS;
  for (int i = 0; i < origCols_; i++) {
    OrigLine& l = orig_[i];
    l.next  = LEN_MIN + int(random(LEN_MAX - LEN_MIN + 1));
    l.pos   = l.next * -20 - LETTER_H;
    l.speed = SPEED_MIN + int(random(SPEED_MAX - SPEED_MIN + 1));
    l.withClock = l.nextClock = false;
    l.len   = 0;                       // noch nichts gezeichnet
  }
  origWait_ = STEP;                    // das erste Bild sofort
}

// Nimmt die Uhrzeit in die nächste Kette dieser Spalte auf, wenn sie an der Reihe ist: weiß, mitten
// zwischen den zufälligen Zeichen, von oben nach unten zu lesen
void FormulaRain::originalClock(int line) {
  OrigLine& l = orig_[line];
  l.nextClock = set_[P_CLOCK] && hour_ >= 0 && clockWait_ >= uint32_t(set_[P_CLOCK_EVERY]) * 1000;
  if (!l.nextClock) return;
  clockWait_ = 0;
  if (l.next < CLOCK_MIN) l.next = CLOCK_MIN;
}

void FormulaRain::updateOriginal(uint32_t dt) {
  clockWait_ += dt;
  for (origWait_ += dt; origWait_ >= STEP; origWait_ -= STEP)
    for (int i = 0; i < origCols_; i++) {
      OrigLine& l = orig_[i];
      l.len = l.next;
      l.withClock = l.nextClock;
      l.y   = l.pos;
      for (int j = 0; j <= l.len; j++) l.ch[j] = originalChar();     // das letzte ist der Kopf
      l.pos += l.speed;
      if (l.pos < h_) continue;
      l.next  = LEN_MIN + int(random(LEN_MAX - LEN_MIN + 1));
      originalClock(i);
      l.pos   = l.next * -20;
      l.speed = SPEED_MIN + int(random(SPEED_MAX - SPEED_MIN + 1));
    }
}

void FormulaRain::drawOriginal(uint16_t* buf) const {
  const auto color = [this](uint16_t c) { return swap_ ? uint16_t(c << 8 | c >> 8) : c; };
  char clock[10];
  const int clockLen = clockText(clock);
  for (int i = 0; i < origCols_; i++) {
    const OrigLine& l = orig_[i];
    if (!l.len) continue;
    for (int j = 0; j <= l.len; j++) {
      const int lum = 10 + j * (255 - 10) / l.len;                   // Grün, nach unten heller
      const int  k      = j - (l.len - clockLen) / 2;               // Stelle der Uhrzeit
      const bool isTime = l.withClock && k >= 0 && k < clockLen;
      const uint16_t c = color(j == l.len || isTime ? 0xFFFF : uint16_t(((255 * lum + 255) >> 8 & 0xFC) << 3));
      const int x0 = i * LINE_W, y0 = l.y + (j - 1) * LETTER_H;
      const uint8_t* glyph = FONT_CLASSIC[(isTime ? uint8_t(clock[k]) : l.ch[j]) - 33];
      // Kästchen von 6x8 Punkten mit schwarzem Grund, doppelt so groß
      for (int y = 0; y < 8 * SCALE; y++) {
        if (y0 + y < 0 || y0 + y >= h_) continue;
        uint16_t* row = buf + (y0 + y) * w_;
        for (int x = 0; x < 6 * SCALE && x0 + x < w_; x++) {
          const int col = x / SCALE;
          row[x0 + x] = col < 5 && (glyph[col] >> (y / SCALE) & 1) ? c : 0;
        }
      }
    }
  }
}
