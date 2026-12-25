// Prüft Formeln und Animation auf dem PC: tests/run.sh
#include <cstdio>
#include <cstring>
#include <vector>
#include "../FormulaRain/rain.h"
#include "../FormulaRain/formulas.h"
#include "../FormulaRain/symbols.h"

static int failed = 0;
#define CHECK(ok, ...) do { if (!(ok)) { failed++; printf("FEHLER: " __VA_ARGS__); printf("\n"); } } while (0)

int main() {
  Token t[FormulaRain::MAX_ROWS];
  int landscape = 0;
  for (const Formula& f : FORMULAS) {
    const int n = FormulaRain::parse(f.text, t, FormulaRain::MAX_ROWS);
    CHECK(n > 0, "%s: %s", f.text, n == -2 ? "zu lang (max. 16 Felder)" : "Zeichen fehlt in font.h oder Schreibweise falsch");
    CHECK(f.field < FIELD_COUNT, "%s: Fachgebiet", f.text);
    if (n > 0 && n <= 8) landscape++;
  }
  CHECK(landscape >= 20, "nur %d Formeln passen ins Querformat", landscape);

  for (auto& symbol : SYMBOLS)
    for (const char* row : symbol) CHECK(row && strlen(row) == SYMBOL_W, "Schaltzeichen: Zeile falsch lang");

  // Schreibweise
  CHECK(FormulaRain::parse("U_1", t, 16) == 1 && t[0].sub >= 0, "U_1");
  CHECK(FormulaRain::parse("I²", t, 16) == 1 && t[0].sup >= 0, "I²");
  CHECK(FormulaRain::parse("P_{ab}", t, 16) == 2 && t[1].small[1] >= 0 && t[1].small[2] < 0, "P_{ab}");
  for (const char* bad : {"_1", "U_", "U_{", "U_{}", "U_{abab}", "U\xE2\x82\xAC", "P_{ab}²"})
    CHECK(FormulaRain::parse(bad, t, 16) == -1, "'%s' müsste abgelehnt werden", bad);
  CHECK(FormulaRain::parse("U=R·I", t, 4) == -2, "Längenprüfung");

  // Zehn Minuten Regen je Displaygröße; Wächter vor und hinter dem Bild
  static FormulaRain rain;
  const int sizes[][2] = {{170, 320}, {320, 170}};
  for (auto& s : sizes) {
    const int n = s[0] * s[1];
    std::vector<uint16_t> buf(n + 2000, 0xDEAD);
    rain.begin(s[0], s[1], 42, false);
    long lit = 0; int frames = 0;
    // Startzeit kurz vor dem Überlauf von millis()
    uint32_t now = 0xFFFFFFFFu - 60000;
    for (int i = 0; i < 30000; i++, now += 20) {
      rain.update(now);
      if (i % 50) continue;
      rain.render(&buf[1000]);
      frames++;
      for (int k = 0; k < n; k++) lit += buf[1000 + k] != 0;
      if (i % 2500 == 0) rain.setSpeed(i / 2500);
    }
    // Jede Spalte ist von oben bis unten durchgehend gefüllt
    for (int c = 0; c < rain.cols(); c++)
      for (int r = 0; r < rain.rows(); r++) {
        bool any = false;
        for (int y = r * s[1] / rain.rows(); y < (r + 1) * s[1] / rain.rows(); y++)
          for (int x = c * s[0] / rain.cols(); x < (c + 1) * s[0] / rain.cols(); x++) any |= buf[1000 + y * s[0] + x] != 0;
        CHECK(any, "Lücke in Spalte %d, Zeile %d", c, r);
      }
    for (int k = 0; k < 1000; k++) CHECK(buf[k] == 0xDEAD && buf[1000 + n + k] == 0xDEAD, "außerhalb des Bilds gezeichnet");
    const double pct = 100.0 * lit / frames / n;
    printf("%dx%d: %d Spalten, %d Zeilen, %.1f %% der Pixel leuchten\n", s[0], s[1], rain.cols(), rain.rows(), pct);
    CHECK(pct > 3 && pct < 40, "Bild zu leer oder zu voll");
  }

  // Nur Grün und Weiß: der Grünanteil ist überall mindestens so hoch wie Rot und Blau
  {
    std::vector<uint16_t> img(320 * 170);
    rain.render(img.data());
    for (uint16_t p : img) {
      const int r = p >> 11, g = (p >> 5) & 63, b = p & 31;
      CHECK(g / 2 >= r && g / 2 >= b, "Farbe %04X ist weder Grün noch Weiß", p);
    }
  }

  // Pause hält das Bild an
  std::vector<uint16_t> a(320 * 170), b(320 * 170);
  rain.render(a.data()); rain.setPaused(true); rain.update(1); rain.update(5000); rain.render(b.data());
  CHECK(a == b, "Pause");

  printf(failed ? "%d Fehler\n" : "OK: %d Fehler, ", failed);
  if (!failed) printf("%d Formeln, davon %d im Querformat\n", FORMULA_COUNT, landscape);
  return failed != 0;
}
