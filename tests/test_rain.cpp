// Prüft Formeln und Animation auf dem PC: tests/run.sh
#include <cstdio>
#include <cstring>
#include <vector>
#include "../FormulaRain/rain.h"
#include "../FormulaRain/formulas.h"
#include "../FormulaRain/profiles.h"
#include "../FormulaRain/symbols.h"
#include "../FormulaRain/font_text.h"

static int failed = 0;
#define CHECK(ok, ...) do { if (!(ok)) { failed++; printf("FEHLER: " __VA_ARGS__); printf("\n"); } } while (0)

int main() {
  Token t[FormulaRain::MAX_ROWS];
  int landscape = 0;
  for (const Formula& f : FORMULAS) {
    const int n = FormulaRain::parse(f.text, t, FormulaRain::MAX_ROWS);
    CHECK(n > 0, "%s: %s", f.text, n == -2 ? "zu lang (max. 16 Felder)" : "Zeichen fehlt in font.h oder Schreibweise falsch");
    CHECK(f.field < FIELD_COUNT, "%s: Fachgebiet", f.text);
    CHECK(FormulaRain::parse(f.textFor(true), t, FormulaRain::MAX_ROWS) > 0, "%s: englische Schreibweise %s", f.text, f.textFor(true));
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
  for (int fall = 0; fall <= 1; fall++)
  for (auto& s : sizes) {
    rain.set(P_FALL, fall);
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
      if (i % 2500 == 0) rain.set(P_SPEED, 50 + i / 100);
    }
    // Jede Spalte ist von oben bis unten durchgehend gefüllt
    for (int c = 0; c < rain.cols(); c++)
      for (int r = 0; r < rain.rows(); r++) {
        bool any = false;
        for (int y = r * s[1] / rain.rows(); y < (r + 1) * s[1] / rain.rows(); y++)
          for (int x = c * s[0] / rain.cols(); x < (c + 1) * s[0] / rain.cols(); x++) any |= buf[1000 + y * s[0] + x] != 0;
        CHECK(any || fall, "Lücke in Spalte %d, Zeile %d", c, r);
      }
    for (int k = 0; k < 1000; k++) CHECK(buf[k] == 0xDEAD && buf[1000 + n + k] == 0xDEAD, "außerhalb des Bilds gezeichnet");
    const double pct = 100.0 * lit / frames / n;
    printf("%dx%d: %d Spalten, %d Zeilen, %.1f %% der Pixel leuchten\n", s[0], s[1], rain.cols(), rain.rows(), pct);
    CHECK(pct > 3 && pct < 40, "Bild zu leer oder zu voll");
  }

  // Einstellungen: Grenzwerte in allen Kombinationen von klein und groß, ohne Absturz
  {
    std::vector<uint16_t> img(320 * 170);
    auto lit = [&] { rain.render(img.data()); long n = 0; for (uint16_t p : img) n += p != 0; return n; };
    uint32_t mask = 1, now = 0;
    for (int round = 0; round < 3000; round++) {
      mask ^= mask << 13; mask ^= mask >> 17; mask ^= mask << 5;      // zufällige Kombination
      for (int p = 0; p < PARAM_COUNT; p++) rain.set(p, mask >> p & 1 ? 9999 : -9999);
      rain.setTime(round % 25 - 1, round % 60, round * 7 % 60);
      if (round % 5 == 0) rain.showMoment();
      for (int i = 0; i < 40; i++) rain.update(now += 150);
      rain.render(img.data());
    }
    rain.set(99, 1);
    for (int p = 0; p < PARAM_COUNT; p++) {
      CHECK(rain.get(p) >= PARAMS[p].min && rain.get(p) <= PARAMS[p].max, "Grenzen von %s", PARAMS[p].key);
      CHECK(strlen(PARAMS[p].key) <= 15, "%s: Schlüssel zu lang für den Flash-Speicher", PARAMS[p].key);
      rain.set(p, PARAMS[p].def);
    }
    CHECK(PARAMS[P_FIELDS].max == (1 << FIELD_COUNT) - 1, "Fachgebiete in settings.h");
    rain.resize(170, 320);         // im Querformat passt oft nur eine Formel je Spalte
    auto run = [&] { static uint32_t t = 0; for (int i = 0; i < 300; i++) rain.update(t += 100); };
    auto with = [&](int p, int v) { rain.set(p, v); run(); long n = 0; for (int i = 0; i < 20; i++) { run(); n += lit(); } return n; };
    CHECK(with(P_SYMBOLS, 100) > with(P_SYMBOLS, 0) * 11 / 10, "Häufigkeit der Schaltzeichen wirkt nicht");
    rain.set(P_SYMBOLS, 85);
    const long on = with(P_SYMBOL_LIGHT, 38);
    CHECK(with(P_SYMBOL_LIGHT, 0) < on, "Helligkeit 0 blendet Schaltzeichen nicht aus");
    rain.set(P_SYMBOL_LIGHT, 0);   // nur noch Formeln zählen
    rain.set(P_MULTI, 1);          // die Dichte gilt nur bei mehreren Formeln je Spalte
    CHECK(with(P_DENSITY, 100) > with(P_DENSITY, 0) * 13 / 10, "Formeldichte wirkt nicht");
    for (int p = 0; p < PARAM_COUNT; p++) rain.set(p, PARAMS[p].def);
    rain.resize(320, 170);
    run();
  }

  rain.set(P_FALL, 0);
  // Tropfen: über der Formel hell und nach oben dunkler, darunter dunkel
  for (int multi = 0; multi <= 1; multi++) {
    std::vector<uint16_t> img(170 * 320);
    rain.resize(170, 320);
    rain.set(P_MULTI, multi);
    double sum[4] = {}; long cnt[4] = {};       // direkt darüber, 3 darüber, 6 darüber, direkt darunter
    static uint32_t t = 0;
    for (int i = 0; i < 4000; i++) {
      rain.update(t += 100);
      rain.render(img.data());
      for (int c = 0; c < rain.cols(); c++)
        for (int r = 0; r < rain.rows(); r++) {
          if (rain.wireAt(c, r) < 0) continue;
          int peak = 0;
          for (int y = r * 20; y < r * 20 + 20; y++)
            for (int x = c * 17; x < c * 17 + 17; x++) { const int g = (img[y * 170 + x] >> 5) & 63; peak = g > peak ? g : peak; }
          int d = 1;
          while (r + d < rain.rows() && rain.wireAt(c, r + d) >= 0) d++;
          const bool formula = r + d < rain.rows();
          const int k = !formula ? (r && rain.wireAt(c, r - 1) < 0 ? 3 : -1) : d == 1 ? 0 : d == 3 ? 1 : d == 6 ? 2 : -1;
          if (k >= 0) { sum[k] += peak; cnt[k]++; }
        }
    }
    double a[4];
    for (int k = 0; k < 4; k++) a[k] = cnt[k] ? sum[k] / cnt[k] : 0;
    printf("Helligkeit (0-63) direkt über der Formel %.1f, 3 darüber %.1f, 6 darüber %.1f, darunter %.1f\n", a[0], a[1], a[2], a[3]);
    CHECK(a[0] > a[1] && a[1] > a[2], "Schweif wird nach oben nicht dunkler");
    CHECK(a[0] > 1.8 * a[3], "unter der Formel nicht dunkler als darüber");
  }

  // Ein Tropfen erlischt von unten nach oben
  {
    std::vector<uint16_t> img(170 * 320);
    rain.set(P_MULTI, 0);
    rain.resize(170, 320);
    auto peak = [&](int c, int r) {
      int m = 0;
      for (int y = r * 20; y < r * 20 + 20; y++)
        for (int x = c * 17; x < c * 17 + 17; x++) { const int g = (img[y * 170 + x] >> 5) & 63; m = g > m ? g : m; }
      return m;
    };
    long topLonger = 0, bottomLonger = 0;
    static uint32_t t = 0;
    for (int i = 0; i < 6000; i++) {
      rain.update(t += 100);
      rain.render(img.data());
      for (int c = 0; c < rain.cols(); c++) {
        int a = 0;
        while (a < rain.rows() && rain.wireAt(c, a) >= 0) a++;
        int b = a;
        while (b + 1 < rain.rows() && rain.wireAt(c, b + 1) < 0) b++;
        if (b >= rain.rows() || b - a < 4) continue;
        const int top = peak(c, a), bottom = peak(c, b);
        topLonger += top > bottom + 5;
        bottomLonger += bottom > top + 5;
      }
    }
    printf("Nachleuchten: oben heller %ld, unten heller %ld Bilder\n", topLonger, bottomLonger);
    CHECK(topLonger > 5 * (bottomLonger + 1), "oberer Teil leuchtet nicht länger nach");

    // Nach dem Start dürfen nicht alle Spalten gleichzeitig hell und dann gleichzeitig dunkel sein.
    // Nur die ersten Sekunden zählen, später verteilt der Zufall sie von selbst.
    long dark = 0, frames = 0;
    for (int start = 0; start < 60; start++) {
      rain.resize(170, 320);
      for (int i = 0; i < 200; i++) {
        rain.update(t += 100);
        if (i < 100) continue;
        rain.render(img.data());
        int brightCols = 0;
        for (int c = 0; c < rain.cols(); c++) {
          bool bright = false;
          for (int r = 0; r < rain.rows(); r++) bright |= rain.wireAt(c, r) < 0 && peak(c, r) > 30;
          brightCols += bright;
        }
        dark += brightCols < 3;
        frames++;
      }
    }
    printf("Fast dunkel nach dem Start: %.1f %% der Zeit\n", 100.0 * dark / frames);
    CHECK(dark < frames / 20, "Spalten laufen nach dem Start zu gleichzeitig");
    rain.set(P_MULTI, 1);
  }

  // Schaltzeichen wechseln so oft wie eingestellt
  {
    rain.resize(170, 320);
    rain.set(P_SYMBOLS, 100);
    double perSecond[3];
    const int rates[3] = {101, 20, 1};
    rain.set(P_VARY, 0);
    for (int k = 0; k < 3; k++) {
      rain.set(P_SWAP, rates[k]);
      static uint32_t t = 0;
      static int before[FormulaRain::MAX_COLS][FormulaRain::MAX_ROWS];
      long changes = 0, fields = 0;
      for (int i = 0; i < 6000; i++) {
        rain.update(t += 20);
        for (int c = 0; c < rain.cols(); c++)
          for (int r = 0; r < rain.rows(); r++) {
            const int w = rain.wireAt(c, r);
            if (i && w >= 0 && before[c][r] >= 0) { fields++; changes += w != before[c][r]; }
            before[c][r] = w;
          }
      }
      perSecond[k] = changes * 50.0 / fields;
    }
    printf("Wechsel je Schaltzeichen und Sekunde: nie %.2f, alle 2 s %.2f, alle 0,1 s %.2f\n", perSecond[0], perSecond[1], perSecond[2]);
    CHECK(perSecond[0] < 0.25, "Schaltzeichen wechseln, obwohl abgeschaltet");
    CHECK(perSecond[1] - perSecond[0] > 0.4 && perSecond[1] - perSecond[0] < 0.6, "Wechsel normal");
    CHECK(perSecond[2] > 8.5 && perSecond[2] < 10.5, "Wechsel schnell");
    rain.set(P_SYMBOLS, 85);
    // Je Spalte eigene Rate: bei vollem Unterschied deutlich verschieden, sonst gleich
    for (int vary = 0; vary <= 100; vary += 100) {
      rain.set(P_VARY, vary);
      rain.set(P_SWAP, 5);
      static uint32_t t = 0;
      static int before[FormulaRain::MAX_COLS][FormulaRain::MAX_ROWS];
      double lo = 1e9, hi = 0;
      long changes[FormulaRain::MAX_COLS] = {}, fields[FormulaRain::MAX_COLS] = {};
      for (int i = 0; i < 12000; i++) {
        rain.update(t += 20);
        for (int c = 0; c < rain.cols(); c++)
          for (int r = 0; r < rain.rows(); r++) {
            const int w = rain.wireAt(c, r);
            if (i && w >= 0 && before[c][r] >= 0) { fields[c]++; changes[c] += w != before[c][r]; }
            before[c][r] = w;
          }
      }
      for (int c = 0; c < rain.cols(); c++) { const double q = double(changes[c]) / fields[c]; lo = q < lo ? q : lo; hi = q > hi ? q : hi; }
      printf("Zeichenwechsel schnellste zu langsamste Spalte bei %d %%: %.1f\n", vary, hi / lo);
      CHECK(vary ? hi / lo > 2.5 : hi / lo < 1.3, "Wechselrate je Spalte");
    }
    rain.set(P_VARY, 50);
    rain.set(P_SWAP, PARAMS[P_SWAP].def);
  }

  // Leserichtung: Jede ganz sichtbare Formel muss gelesen genau eine aus der Liste ergeben
  for (int fall = 0; fall <= 1; fall++)
  for (int up = 0; up <= 1; up++) {
    auto same = [](const Token& a, const Token& b) {
      return a.base == b.base && a.sub == b.sub && a.sup == b.sup && !memcmp(a.small, b.small, sizeof(a.small));
    };
    rain.set(P_FALL, fall);
    rain.set(P_UPWARD, up);
    rain.set(P_MULTI, 0);
    rain.resize(170, 320);
    Token eq, sample[1];
    FormulaRain::parse("=", sample, 1); eq = sample[0];
    static uint32_t t = 0;
    long seen = 0, ok = 0, white = 0;
    for (int i = 0; i < 4000; i++) {
      rain.update(t += 100);
      for (int c = 0; c < rain.cols(); c++) {
        int a = 0;
        while (a < rain.rows() && rain.wireAt(c, a) >= 0) a++;
        int b = a;
        while (b < rain.rows() && rain.wireAt(c, b) < 0 && !rain.tokenAt(c, b).blank()) b++;
        if (!a || a >= rain.rows() || b >= rain.rows() || rain.tokenAt(c, b).blank()) continue;
        seen++;
        for (const Formula& f : FORMULAS) {
          Token m[FormulaRain::MAX_ROWS];
          const int n = FormulaRain::parse(f.text, m, FormulaRain::MAX_ROWS);
          bool hit = n == b - a;
          for (int k = 0; k < n && hit; k++) hit = same(m[k], rain.tokenAt(c, up ? b - 1 - k : a + k));
          if (!hit) continue;
          ok++;
          // Weiß: beim Lesen von unten alles vor dem Gleichheitszeichen, sonst der Kopf (nur laufend)
          bool right = true, left = true;
          for (int k = 0; k < n; k++) {
            if (same(m[k], eq)) left = false;
            right &= rain.tokenAt(c, up ? b - 1 - k : a + k).white == (up ? left : fall && k == n - 1);
          }
          white += right;
          break;
        }
      }
    }
    printf("Leserichtung %s, %s: %ld Formeln, %.1f %% richtig gelesen, %.1f %% richtig eingefärbt\n", up ? "aufwärts" : "abwärts",
           fall ? "laufend" : "stehend", seen, 100.0 * ok / seen, 100.0 * white / seen);
    // Stehend wird manche Formel gerade erst geschrieben und ist deshalb noch unvollständig
    CHECK(seen > 1000 && ok > seen * (fall ? 1.0 : 0.8) - 1 && white == ok, "Leserichtung");
    rain.set(P_MULTI, 1);
    rain.set(P_UPWARD, 1);
  }

  // Tempo-Unterschiede zwischen den Spalten
  for (int fall = 0; fall <= 1; fall++) {
    rain.set(P_FALL, fall);
    rain.resize(320, 170);
    double ratio[2];
    for (int k = 0; k < 2; k++) {
      rain.set(P_VARY, k * 100);
      uint32_t lo = 1u << 30, hi = 0;
      for (int c = 0; c < rain.cols(); c++) { const uint32_t s = rain.stepMs(c); lo = s < lo ? s : lo; hi = s > hi ? s : hi; }
      ratio[k] = double(hi) / lo;
    }
    printf("Tempo schnellste zu langsamste Spalte, %s: aus %.2f, voll %.2f\n", fall ? "laufend" : "stehend", ratio[0], ratio[1]);
    CHECK(ratio[0] == 1, "Tempo trotz 0 %% verschieden");
    CHECK(ratio[1] > 3 && ratio[1] <= 9.2, "Tempo-Unterschiede");
    rain.set(P_VARY, 50);
  }

  // Eine oder mehrere Formeln je Spalte, stehend und laufend
  for (int fall = 0; fall <= 1; fall++)
  for (int multi = 0; multi <= 1; multi++) {
    int most = 0, empty = 0, n = 0;
    rain.set(P_MULTI, multi);
    rain.set(P_FALL, fall);
    rain.resize(170, 320);
    for (int i = 0; i < 6000; i++) {
      static uint32_t t = 0;
      rain.update(t += 100);
      if (i > 300) for (int c = 0; c < rain.cols(); c++) { const int k = rain.formulasIn(c); most = k > most ? k : most; empty += !k; n++; }
    }
    printf("%s, %s: höchstens %d je Spalte, %.0f %% der Zeit leer\n", fall ? "laufend" : "stehend", multi ? "Mehrere" : "Eine", most, 100.0 * empty / n);
    CHECK(multi ? most > 1 : most == 1, "Formeln je Spalte: %d", most);
    CHECK(empty < n / (fall && !multi ? 2 : 4), "Spalten zu oft ohne Formel");
  }
  rain.set(P_FALL, 0);
  rain.resize(320, 170);

  // WLAN-Info: auch mit langen Namen, Umlauten und langem Passwort vollständig im Bild
  for (int quer = 0; quer <= 1; quer++) {
    const int w = quer ? 320 : 170, h = quer ? 170 : 320;
    std::vector<uint16_t> px(size_t(w) * h);
    const int usual = drawInfo(px.data(), w, h, "Formula Rain 0.19.99", "Home network\n>Wohnzimmer Grün 2,4 GHz\n>formelregen-1.local\n>192.168.178.142\nSetup Wi-Fi\n>Formelregen\n>192.168.4.1\nPassword\n>MeinPasswort123\n", true);
    CHECK(usual <= h, "WLAN-Info %s: %d Pixel hoch", quer ? "quer" : "hoch", usual);
    CHECK(quer || usual == 4 + 24 + 9 * 16 || usual == 4 + 24 + 10 * 16, "WLAN-Info: Titel bricht um (%d)", usual);
    drawInfo(px.data(), w, h, "Formelregen", ">WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW\n>WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW\n>\xE6\x97\xA5\xF0\n", true);
  }
  CHECK(textGlyph(TEXT_SMALL, 0x65E5).cp == '?', "unbekanntes Zeichen");

  // Formel des Augenblicks: jede Formel passt in beiden Sprachen und Formaten ins Bild
  for (int quer = 0; quer <= 1; quer++) {
    rain.resize(quer ? 320 : 170, quer ? 170 : 320);
    int tallest = 0;
    for (int lang = 0; lang <= 1; lang++) {
      rain.set(P_LANG, lang);
      for (int i = 0; i < FORMULA_COUNT; i++) {
        FormulaRain::Layout l;
        CHECK(rain.layoutMoment(i, l), "Augenblick: %s passt nicht (%s)", FORMULAS[i].text, quer ? "quer" : "hoch");
        for (int k = 0; k < l.lines; k++) CHECK(l.lineWidth[k] <= rain.cols() * 17 + 6, "Augenblick: %s zu breit", FORMULAS[i].text);
        for (int k = 0; k < l.textLines; k++) CHECK(l.textWidth[k] <= (quer ? 320 : 170), "Augenblick: Name %s zu breit", l.name);
        for (const char* p = l.name; *p;) { const uint32_t cp = nextCodepoint(p); CHECK(textGlyph(TEXT_SMALL, cp).cp == cp, "Zeichen fehlt in font_text.h: %s", l.name); }
        tallest = l.height > tallest ? l.height : tallest;
      }
    }
    printf("Augenblick %s: höchstens %d Pixel hoch\n", quer ? "quer" : "hoch", tallest);
  }
  rain.set(P_LANG, 0);
  {
    static uint32_t t = 0;
    int shown = 0;
    auto count = [&](int minutes) {
      int starts = 0; bool was = rain.momentOn();
      for (int i = 0; i < minutes * 600; i++) { rain.update(t += 100); starts += rain.momentOn() && !was; was = rain.momentOn(); }
      return starts;
    };
    rain.set(P_MOMENT, 0); count(1);
    CHECK(count(20) == 0, "Augenblick erscheint, obwohl abgeschaltet");
    rain.showMoment(); CHECK(rain.momentOn(), "Augenblick auf Knopfdruck"); count(1);
    CHECK(!rain.momentOn(), "Augenblick endet nicht");
    rain.set(P_MOMENT, 1); rain.set(P_MOMENT_EVERY, 3); shown = count(32);
    CHECK(shown == 10, "Augenblick: %d statt 10 Mal", shown);
    rain.set(P_MOMENT, 0);

    // Uhrzeit: nur wenn eingeschaltet und bekannt, von oben nach unten lesbar, läuft im Fallen weiter
    for (int variant = 0; variant < 8; variant++) {
      const int fall = variant & 1, lang = variant >> 1 & 1, quer = variant >> 2;
      int now = 17 * 3600 + 42 * 60;                            // Sekunden seit Mitternacht
      long wrong = 0, ticks = 0, pending = 0;
      auto clocks = [&](int minutes, bool known) {
        int n = 0; bool was = false;
        for (int i = 0; i < minutes * 600; i++) {
          if (i % 10 == 0) now = (now + 1) % 86400;
          if (known) rain.setTime(now / 3600, now / 60 % 60, now % 60); else rain.setTime(-1, 0, 0);
          rain.update(t += 100);
          bool seen = false;
          for (int c = 0; c < rain.cols(); c++)
            for (int r = 0; r + (lang ? 6 : 8) <= rain.rows(); r++) {
              const int digits = lang ? 5 : 8, h = now / 3600;
              if (rain.tokenAt(c, r).clock != 1 || rain.tokenAt(c, r + digits - 1).clock != digits) continue;
              char text[24];
              if (lang) snprintf(text, sizeof(text), "%02d:%02d", (h + 11) % 12 + 1, now / 60 % 60);
              else      snprintf(text, sizeof(text), "%02d:%02d:%02d", h, now / 60 % 60, now % 60);
              Token want[8], ampm[2];
              FormulaRain::parse(text, want, 8);
              for (int k = 0; k < digits; k++) wrong += rain.tokenAt(c, r + k).base != want[k].base || !rain.tokenAt(c, r + k).white;
              FormulaRain::parse(h < 12 ? "_{AM}" : "_{PM}", ampm, 2);
              const Token& last = rain.tokenAt(c, r + 5);
              if (lang && last.clock != 9) pending++;                // Kopf ist noch nicht dort
              else if (lang) wrong += last.small[0] != ampm[0].small[0] || last.small[1] != ampm[0].small[1];
              seen = true;
              ticks++;
            }
          n += seen && !was; was = seen;
        }
        return n;
      };
      rain.set(P_FALL, fall); rain.set(P_LANG, lang); rain.set(P_MULTI, 0);
      rain.resize(quer ? 320 : 170, quer ? 170 : 320);
      rain.set(P_CLOCK, 0);
      CHECK(clocks(2, true) == 0, "Uhrzeit erscheint, obwohl abgeschaltet");
      rain.set(P_CLOCK, 1); rain.set(P_CLOCK_EVERY, 60);
      CHECK(clocks(2, false) == 0, "unbekannte Uhrzeit erscheint");
      now = 11 * 3600 + 50 * 60;                                 // über Mittag, AM wird PM
      const int n = clocks(20, true);
      printf("Uhrzeit %s, %s, %s: %d Mal in 20 Minuten, %ld Bilder gelesen, %ld falsch\n", lang ? "englisch" : "deutsch",
             quer ? "quer" : "hoch", fall ? "laufend" : "stehend", n, ticks, wrong);
      CHECK(n >= 14 && n <= 21 && !wrong && pending <= ticks / 10, "Uhrzeit");
      rain.set(P_CLOCK, 0);
    }
    rain.set(P_LANG, 0);
    rain.set(P_FALL, 0);
    rain.set(P_MOMENT, 1);
    rain.resize(320, 170);
  }

  // Einschalt-Animation und Leuchtschein: nichts außerhalb des Bilds, Anfang schwarz, endet von selbst
  for (int quer = 0; quer <= 1; quer++)
  for (int fall = 0; fall <= 1; fall++) {
    const int w = quer ? 320 : 170, h = quer ? 170 : 320, n = w * h;
    std::vector<uint16_t> img(n + 2000, 0xDEAD);
    static uint32_t t = 0;
    rain.set(P_FALL, fall);
    rain.set(P_BLOOM, 100);
    rain.resize(w, h);
    for (int i = 0; i < 200; i++) rain.update(t += 100);
    rain.playIntro();
    rain.render(&img[1000]);
    long lit = 0;
    for (int k = 0; k < n; k++) lit += img[1000 + k] != 0;
    CHECK(!lit, "Einschalt-Animation beginnt nicht schwarz");
    int frames = 0;
    for (; rain.introOn() && frames < 1000; frames++) { rain.update(t += 20); rain.render(&img[1000]); }
    CHECK(frames > 150 && frames < 300, "Einschalt-Animation dauert %d Bilder", frames);
    long with = 0, without = 0;
    rain.render(&img[1000]);
    for (int k = 0; k < n; k++) with += img[1000 + k] != 0;
    rain.set(P_BLOOM, 0);
    rain.render(&img[1000]);
    for (int k = 0; k < n; k++) without += img[1000 + k] != 0;
    CHECK(with > without, "Leuchtschein ist nicht zu sehen");
    for (int k = 0; k < 1000; k++) CHECK(img[k] == 0xDEAD && img[1000 + n + k] == 0xDEAD, "Einschalt-Animation zeichnet außerhalb");
    rain.set(P_BLOOM, PARAMS[P_BLOOM].def);
  }

  // Jede der Formeln in beiden Sprachen vom Bild zurücklesen: Schreibweise muss genau stimmen
  for (int lang = 0; lang <= 1; lang++) {
    static uint32_t t = 0;
    static bool found[256];
    memset(found, 0, sizeof(found));
    long wrong = 0;
    rain.set(P_FALL, 1); rain.set(P_MULTI, 0); rain.set(P_LANG, lang);
    rain.resize(170, 320);
    for (int i = 0; i < 40000; i++) {
      rain.update(t += 100);
      for (int c = 0; c < rain.cols(); c++) {
        int a = 0;
        while (a < rain.rows() && rain.wireAt(c, a) >= 0) a++;
        int b = a;
        while (b < rain.rows() && rain.wireAt(c, b) < 0) b++;
        if (!a || a >= rain.rows() || b >= rain.rows()) continue;
        int hit = -1;
        for (int f = 0; f < FORMULA_COUNT && hit < 0; f++) {
          Token m[FormulaRain::MAX_ROWS];
          const int n = FormulaRain::parse(FORMULAS[f].textFor(lang), m, FormulaRain::MAX_ROWS);
          bool same = n == b - a;
          for (int k = 0; k < n && same; k++) {
            const Token& x = rain.tokenAt(c, b - 1 - k);
            same = m[k].base == x.base && m[k].sub == x.sub && m[k].sup == x.sup && !memcmp(m[k].small, x.small, sizeof(x.small));
          }
          if (same) hit = f;
        }
        if (hit < 0) wrong++; else found[hit] = true;
      }
    }
    int n = 0;
    for (int f = 0; f < FORMULA_COUNT; f++) n += found[f];
    printf("Vom Bild gelesen, %s: %d von %d Formeln, %ld falsch\n", lang ? "englisch" : "deutsch", n, FORMULA_COUNT, wrong);
    CHECK(n == FORMULA_COUNT && !wrong, "Schreibweise im Bild");
  }
  rain.set(P_MULTI, 1);

  // Englisches Display: V statt U, und zwar überall und sofort
  for (int fall = 0; fall <= 1; fall++)
  for (int lang = 1; lang >= 0; lang--) {
    Token u[1], v[1];
    FormulaRain::parse("U", u, 1); FormulaRain::parse("V", v, 1);
    static uint32_t t = 0;
    long us = 0, vs = 0;
    rain.set(P_FALL, fall);
    rain.set(P_LANG, lang);
    for (int i = 0; i < 3000; i++) {
      rain.update(t += 100);
      for (int c = 0; c < rain.cols(); c++)
        for (int r = 0; r < rain.rows(); r++) { us += rain.tokenAt(c, r).base == u[0].base; vs += rain.tokenAt(c, r).base == v[0].base; }
    }
    CHECK(lang ? !us && vs > 100 : us > 100 && !vs, "Sprache %d: U %ld, V %ld", lang, us, vs);
  }
  rain.set(P_FALL, 0);

  // Liste der zuletzt erschienenen Formeln
  for (int fall = 0; fall <= 1; fall++) {
    static uint32_t t = 0;
    rain.set(P_FALL, fall);
    rain.set(P_MOMENT, 0);
    rain.set(P_FIELDS, 1 << NETWORKS);
    rain.resize(170, 320);
    const uint32_t before = rain.recentSeq();
    for (int i = 0; i < 3000; i++) rain.update(t += 100);
    const uint32_t n = rain.recentSeq() - before;
    printf("Zuletzt erschienen, %s: %u Formeln in 5 Minuten\n", fall ? "laufend" : "stehend", unsigned(n));
    CHECK(n > 150 && n < 1000 && rain.recentCount() == FormulaRain::RECENT, "Liste der letzten Formeln");
    for (int k = 0; k < rain.recentCount(); k++) {
      CHECK(FORMULAS[rain.recentFormula(k)].field == NETWORKS, "Liste: falsches Fachgebiet");
      CHECK(!k || rain.recentAgeMs(k) >= rain.recentAgeMs(k - 1), "Liste: Reihenfolge");
    }
    // Die neueste Formel steht kurz darauf wirklich im Bild
    const int f = rain.recentFormula(0);
    Token m[FormulaRain::MAX_ROWS];
    const int len = FormulaRain::parse(FORMULAS[f].text, m, FormulaRain::MAX_ROWS);
    bool found = false;
    for (int i = 0; i < 150 && !found; i++) {
      rain.update(t += 100);
      for (int c = 0; c < rain.cols(); c++)
        for (int r = 0; r + len <= rain.rows(); r++) {
          bool hit = true;
          for (int k = 0; k < len && hit; k++) hit = rain.tokenAt(c, r + len - 1 - k).base == m[k].base && rain.wireAt(c, r + len - 1 - k) < 0;
          found |= hit;
        }
    }
    CHECK(found, "Liste: %s war nicht im Bild", FORMULAS[f].text);
    rain.set(P_FIELDS, PARAMS[P_FIELDS].def);
  }
  rain.set(P_FALL, 0);
  rain.set(P_MOMENT, 1);
  rain.resize(320, 170);

  // Profile: Eigene Einstellungen überstehen jeden Wechsel
  {
    Profiles p;
    auto go = [&](int m) { p.mode = uint8_t(m); for (int k = 0; k < LOOK_COUNT; k++) { rain.set(LOOK[k], p.value(m, k)); p.note(LOOK[k], rain.get(LOOK[k])); } };
    auto user = [&](int param, int v) { rain.set(param, v); return p.note(param, rain.get(param)); };
    go(MINE);
    CHECK(user(P_TAIL, 3) && user(P_SPEED, 144), "eigene Änderung wird nicht gemerkt");
    for (int m = STANDARD; m < MODE_COUNT; m++) {
      go(m);
      CHECK(!p.modified(rain), "Voreinstellung %d außerhalb der Grenzen", m);
      CHECK(!user(P_TAIL, 1) && p.modified(rain), "Änderung an Voreinstellung %d", m);
      go(MINE);
      CHECK(rain.get(P_TAIL) == 3 && rain.get(P_SPEED) == 144 && !p.modified(rain), "eigene Einstellungen verloren");
    }
    go(STANDARD);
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
