// Formel des Augenblicks: Der Regen wird dunkel, eine Formel erscheint groß und waagerecht mit
// ihrem Namen und verschwindet wieder. Außerdem: die Uhrzeit als Tropfen.
#include "rain.h"
#include "config.h"
#include "font.h"
#include "font_large.h"
#include "formulas.h"
#include "utf8.h"

namespace {
constexpr int LINE_H = 42, TEXT_LINE = 18, GAP = 16, MARGIN = 6, INDEX_STEP = 10, EQUALS_PAD = 5;

template <class T> int find(const T* table, int n, uint32_t cp) {
  for (int i = 0; i < n; i++) if (table[i] == cp) return i;
  return -1;
}
uint32_t baseOf(const Token& t) { return t.base < 0 ? 0 : FONT_BIG_CP[t.base]; }

int tokenWidth(const Token& t) {
  if (t.base < 0) {
    int n = 0;
    while (n < 3 && t.small[n] >= 0) n++;
    return n * INDEX_STEP + 2;
  }
  return FONT_XL_W + (t.sub >= 0 || t.sup >= 0 ? INDEX_STEP : 0) + (baseOf(t) == '=' ? 2 * EQUALS_PAD : 0);
}
}  // namespace

// Bricht Formel und Name passend zur Breite um
bool FormulaRain::layoutMoment(int formula, Layout& l) const {
  l = Layout();
  l.n    = parse(FORMULAS[formula].textFor(set_[P_LANG]), l.token, MAX_ROWS);
  l.name = set_[P_LANG] ? FORMULAS[formula].en : FORMULAS[formula].de;
  const int maxW = w_ - 2 * MARGIN;
  if (l.n < 1) return false;

  int start = 0, width = 0, cut = 0, cutWidth = 0;    // cut: letzte gute Trennstelle in der Zeile
  for (int i = 0; i < l.n; i++) {
    const uint32_t cp = baseOf(l.token[i]);
    const int tw = tokenWidth(l.token[i]);
    if (i > start && (cp == '=' || cp == '+' || cp == '-' || cp == '/' || cp == 0xB7 || cp == 0xD7)) { cut = i; cutWidth = width; }
    if (width + tw > maxW) {
      if (cut <= start) { cut = i; cutWidth = width; }
      if (l.lines == Layout::MAX_LINES - 1) return false;
      l.lineWidth[l.lines] = cutWidth;
      l.lineEnd[l.lines++] = cut;
      width -= cutWidth;
      start = cut;
    }
    width += tw;
  }
  l.lineWidth[l.lines] = width;
  l.lineEnd[l.lines++] = l.n;

  const int maxChars = maxW / FONT_TEXT_W;
  const char* p = l.name;
  while (*p) {
    if (l.textLines == Layout::MAX_LINES) return false;
    const char* end = p;                              // Ende des letzten ganzen Worts
    int count = 0, endCount = 0;
    for (const char* q = p;;) {
      const char* before = q;
      const uint32_t cp = nextCodepoint(q);
      if (cp == 0 || cp == ' ') { end = before; endCount = count; }
      if (cp == 0) break;
      if (++count > maxChars) break;
    }
    if (end == p) return false;                       // ein Wort ist breiter als das Bild
    l.text[l.textLines] = p;
    l.textEnd[l.textLines] = end;
    l.textChars[l.textLines++] = endCount;
    p = *end == ' ' ? end + 1 : end;
  }
  l.height = l.lines * LINE_H + GAP + l.textLines * TEXT_LINE;
  return l.height <= h_;
}

void FormulaRain::showMoment() {
  if (original()) return;
  Layout l;
  int choice = -1;
  for (int tries = 0; tries < 300 && choice < 0; tries++) {
    const int i = int(random(FORMULA_COUNT));
    if (i != momentFormula_ && (set_[P_FIELDS] >> FORMULAS[i].field & 1) && layoutMoment(i, l)) choice = i;
  }
  if (choice < 0) return;
  momentFormula_ = choice;
  momentAge_     = 0;
  momentOn_      = true;
  momentWait_    = 0;
  note(choice);
}

void FormulaRain::updateMoment(uint32_t dt) {
  if (momentOn_) {
    momentAge_ += dt;
    if (momentAge_ >= 2 * MOMENT_FADE_MS + uint32_t(set_[P_MOMENT_SHOW]) * 1000) momentOn_ = false;
    return;
  }
  if (!set_[P_MOMENT] || paused_) { momentWait_ = 0; return; }
  momentWait_ += dt;
  if (momentWait_ >= uint32_t(set_[P_MOMENT_EVERY]) * 60000) showMoment();
}

// 0 = nicht zu sehen .. 256 = ganz da
int FormulaRain::momentLevel() const {
  if (!momentOn_) return 0;
  const uint32_t end = 2 * MOMENT_FADE_MS + uint32_t(set_[P_MOMENT_SHOW]) * 1000;
  const uint32_t edge = momentAge_ < end - momentAge_ ? momentAge_ : end - momentAge_;
  return edge >= MOMENT_FADE_MS ? 256 : int(edge * 256 / MOMENT_FADE_MS);
}

void FormulaRain::drawMoment(uint16_t* buf, int m) const {
  Layout l;
  if (!layoutMoment(momentFormula_, l)) return;
  const int level = 63 * m / 256;
  int y = (h_ - l.height) / 2, i = 0;
  int white = 7;                                      // links vom Gleichheitszeichen
  for (int line = 0; line < l.lines; line++, y += LINE_H) {
    int x = (w_ - l.lineWidth[line]) / 2;
    for (; i < l.lineEnd[line]; i++) {
      const Token& t = l.token[i];
      if (baseOf(t) == '=') white = 0;
      const uint16_t* pal = palette_[white];
      const auto index = [&](int8_t g, int px, int py) {
        const int k = g < 0 ? -1 : find(FONT_BIG_CP, FONT_BIG_N, FONT_SMALL_CP[g]);
        if (k >= 0) drawGlyph(buf, w_, h_, FONT_BIG[k], FONT_BIG_W, FONT_BIG_H, px, py, level, pal);
      };
      if (t.base < 0) {
        for (int k = 0; k < 3; k++) index(t.small[k], x + k * INDEX_STEP, y + 20);
      } else {
        const int pad = baseOf(t) == '=' ? EQUALS_PAD : 0, g = find(FONT_XL_CP, FONT_XL_N, baseOf(t));
        if (g >= 0) drawGlyph(buf, w_, h_, FONT_XL[g], FONT_XL_W, FONT_XL_H, x + pad, y, level, pal);
        index(t.sub, x + FONT_XL_W - 1, y + 20);
        index(t.sup, x + FONT_XL_W - 1, y);
      }
      x += tokenWidth(t);
    }
  }
  y += GAP;
  for (int line = 0; line < l.textLines; line++, y += TEXT_LINE) {
    int x = (w_ - l.textChars[line] * FONT_TEXT_W) / 2;
    for (const char* p = l.text[line]; p < l.textEnd[line]; x += FONT_TEXT_W) {
      const int g = find(FONT_TEXT_CP, FONT_TEXT_N, nextCodepoint(p));
      if (g >= 0) drawGlyph(buf, w_, h_, FONT_TEXT[g], FONT_TEXT_W, FONT_TEXT_H, x, y, level * 3 / 4, palette_[2]);
    }
  }
}

// ---- Uhrzeit als Tropfen ----------------------------------------------------
void FormulaRain::setTime(int hour, int minute, int second) {
  if (hour == hour_ && minute == minute_ && second == second_) return;
  hour_   = int8_t(hour);
  minute_ = int8_t(minute);
  second_ = int8_t(second);
  if (hour < 0) return;
  // Die Uhr läuft im Fallen weiter
  for (int c = 0; c < cols_; c++) {
    for (int r = 0; r < MAX_ROWS + 2; r++) if (cells_[c][r].token.clock) setClockToken(cells_[c][r].token);
    for (int r = 0; r < MAX_ROWS; r++) if (columns_[c].next[r].clock) setClockToken(columns_[c].next[r]);
  }
}

int FormulaRain::clockText(char* out) const {
  const bool en = set_[P_LANG];
  const int h = en ? (hour_ + 11) % 12 + 1 : hour_;
  const int v[3] = {h, minute_, second_};
  for (int k = 0; k < 3; k++) {
    if (k) out[k * 3 - 1] = ':';
    out[k * 3]     = char('0' + v[k] / 10);
    out[k * 3 + 1] = char('0' + v[k] % 10);
  }
  if (!en) return 8;
  out[8] = hour_ < 12 ? 'A' : 'P';
  out[9] = 'M';
  return 10;
}

void FormulaRain::setClockToken(Token& t) const {
  char text[10];
  clockText(text);
  if (t.clock == 9) {
    t.small[0] = int8_t(find(FONT_SMALL_CP, FONT_SMALL_N, text[8]));
    t.small[1] = int8_t(find(FONT_SMALL_CP, FONT_SMALL_N, 'M'));
    return;
  }
  t.base = int8_t(find(FONT_BIG_CP, FONT_BIG_N, text[t.clock - 1]));
  if (t.sup >= 0) t.sup = int8_t(find(FONT_SMALL_CP, FONT_SMALL_N, text[8]));
}

// Ist die Uhrzeit an der Reihe? Dann nach out, sonst 0. Sie steht immer von oben nach unten,
// rückwärts gelesen wäre sie falsch.
int FormulaRain::placeClock(Token* out, int maxTokens) {
  if (!set_[P_CLOCK] || prefill_ || hour_ < 0 || maxTokens < 8 || clockWait_ < uint32_t(set_[P_CLOCK_EVERY]) * 1000) return 0;
  clockWait_ = 0;
  // AM/PM bekommt ein eigenes Feld; quer ist dafür kein Platz, dort steht es klein an der letzten Ziffer
  const int n = set_[P_LANG] && maxTokens > 8 ? 9 : 8;
  for (int i = 0; i < n; i++) {
    out[i]       = Token();
    out[i].clock = uint8_t(i + 1);
    out[i].white = true;
  }
  if (set_[P_LANG] && n == 8) { out[7].sup = 0; out[7].sub = int8_t(find(FONT_SMALL_CP, FONT_SMALL_N, 'M')); }
  for (int i = 0; i < n; i++) setClockToken(out[i]);
  return n;
}
