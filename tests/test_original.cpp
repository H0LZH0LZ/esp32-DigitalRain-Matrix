// Vergleicht das Original-Layout (FormulaRain/original.cpp) Pixel für Pixel mit der ursprünglichen
// Bibliothek (src/DigitalRainAnimation.hpp). Beide bekommen dieselben Zufallszahlen.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "../FormulaRain/font_classic.h"
#include "../FormulaRain/rain.h"

// ---- Ersatz für die Teile von Arduino, die die Bibliothek benutzt ----
static uint32_t rng = 1, now = 1000000;
static long random(long lo, long hi) {
  rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
  return lo + long(rng % uint32_t(hi - lo));
}
static uint32_t millis() { return now; }
static long map(long x, long a, long b, long c, long d) { return (x - a) * (d - c) / (b - a) + c; }
struct String : std::string { explicit String(char c) : std::string(1, c) {} };

#include "../src/DigitalRainAnimation.hpp"

struct Screen {
  int w, h, x = 0, y = 0, size = 1;
  uint16_t fg = 0, bg = 0;
  std::vector<uint16_t> px;
  Screen(int w, int h) : w(w), h(h), px(size_t(w) * h) {}
  int width() { return w; }
  int height() { return h; }
  uint16_t color565(uint8_t r, uint8_t g, uint8_t b) { return uint16_t((r & 0xF8) << 8 | (g & 0xFC) << 3 | b >> 3); }
  void fillRect(int x0, int y0, int fw, int fh, uint16_t c) {
    for (int yy = std::max(0, y0); yy < std::min(h, y0 + fh); yy++)
      for (int xx = std::max(0, x0); xx < std::min(w, x0 + fw); xx++) px[size_t(yy) * w + xx] = c;
  }
  void setTextColor(uint16_t f, uint16_t b) { fg = f; bg = b; }
  void setTextSize(int s) { size = s; }
  void setCursor(int cx, int cy) { x = cx; y = cy; }
  void print(char c) { print(String(c)); }
  void print(const String& s) {                 // 5x7-Schrift mit Hintergrund, wie Adafruit GFX
    for (char c : s) {
      for (int i = 0; i < 6; i++)
        for (int j = 0; j < 8; j++)
          fillRect(x + i * size, y + j * size, size, size, i < 5 && (FONT_CLASSIC[c - 33][i] >> j & 1) ? fg : bg);
      x += 6 * size;
    }
  }
};

int main() {
  int failed = 0;
  const int sizes[][2] = {{170, 320}, {320, 170}};
  for (auto& s : sizes) {
    static FormulaRain rain;
    std::vector<uint16_t> img(size_t(s[0]) * s[1]);
    Screen screen(s[0], s[1]);
    DigitalRainAnimation<Screen> lib;
    rng = 4711;
    lib.init(&screen);
    lib.setTextAnimMode(MATRIX, "", 0, 0, 100);

    uint32_t t = 0;
    rain.set(P_ORIGINAL, 0);
    rain.set(P_FALL, 1);
    rain.begin(s[0], s[1], 1, false);
    rain.update(t);
    rain.seed(4711);
    rain.set(P_ORIGINAL, 1);
    rain.set(P_SPEED, 300);                     // darf keine Wirkung haben
    rain.set(P_BLOOM, 100);
    long different = 0, lit = 0;
    int frames = 0;
    for (; frames < 3000; frames++) {           // fünf Minuten
      lib.loop();
      now += 100;
      if (!frames) rain.update(t);
      else for (int k = 0; k < 5; k++) rain.update(t += 20);
      if (frames % 1000 == 500) rain.showMoment();
      rain.render(img.data());
      for (size_t i = 0; i < img.size(); i++) { different += img[i] != screen.px[i]; lit += img[i] != 0; }
    }
    printf("Original-Layout %dx%d: %d Bilder, %.1f %% der Pixel leuchten, %ld Pixel anders als die Bibliothek\n",
           s[0], s[1], frames, 100.0 * lit / frames / img.size(), different);
    failed += different != 0 || lit == 0;

    // Uhrzeit: nur wenn eingeschaltet, weiß, zusammenhängend von oben nach unten, mit laufenden Sekunden
    for (int variant = 0; variant < 3; variant++) {
      const bool on = variant > 0, en = variant == 2;
      int seen = 0, sec = 11 * 3600 + 55 * 60;
      bool was = false;
      rain.set(P_LANG, en);
      rain.set(P_CLOCK_EVERY, 30);
      rain.set(P_CLOCK, on);
      for (int f = 0; f < 6000; f++) {          // zehn Minuten, über Mittag
        if (f % 10 == 0) sec++;
        rain.setTime(sec / 3600, sec / 60 % 60, sec % 60);
        rain.update(t += 100);
        rain.render(img.data());
        char text[24];
        const int h = sec / 3600;
        if (en) snprintf(text, sizeof(text), "%02d:%02d%s", (h + 11) % 12 + 1, sec / 60 % 60, h < 12 ? "AM" : "PM");
        else    snprintf(text, sizeof(text), "%02d:%02d:%02d", h, sec / 60 % 60, sec % 60);
        const int n = int(strlen(text));
        bool hit = false;
        for (int x0 = 0; x0 + 12 <= s[0] && !hit; x0 += 12)
          for (int y0 = 0; y0 + n * 14 <= s[1] && !hit; y0++) {
            hit = true;
            for (int k = 0; k < n && hit; k++)
              for (int y = 0; y < 14 && hit; y++)
                for (int x = 0; x < 10 && hit; x++)
                  hit = (img[size_t(y0 + k * 14 + y) * s[0] + x0 + x] == 0xFFFF) == bool(FONT_CLASSIC[text[k] - 33][x / 2] >> (y / 2) & 1);
          }
        seen += hit && !was;
        was = hit;
      }
      printf("Original-Layout %dx%d, Uhrzeit %s: %d Mal in 10 Minuten ganz zu lesen\n", s[0], s[1], !on ? "aus" : en ? "englisch" : "deutsch", seen);
      failed += on ? seen < 10 : seen != 0;
    }
    rain.set(P_LANG, 0);
    rain.set(P_CLOCK, 0);

    rain.set(P_ORIGINAL, 0);                    // zurück zum Formelregen
    for (int k = 0; k < 500; k++) rain.update(t += 20);
    int formulas = 0;
    for (int c = 0; c < rain.cols(); c++) formulas += rain.formulasIn(c);
    if (!formulas) { printf("FEHLER: nach dem Ausschalten keine Formeln\n"); failed++; }
    rain.set(P_SPEED, 100);
    rain.set(P_BLOOM, 0);
  }
  puts(failed ? "FEHLER: Original-Layout weicht ab" : "OK: Original-Layout");
  return failed != 0;
}
