#include "rain.h"
#include <math.h>
#include "config.h"
#include "font.h"
#include "font_halo.h"
#include "formulas.h"
#include "symbols.h"
#include "utf8.h"

static uint32_t lastUse[FORMULA_COUNT];
static uint8_t  formulaLen[FORMULA_COUNT];   // 0 = nicht darstellbar

// ---- Formeln lesen ----------------------------------------------------------
static int8_t find(const uint16_t* table, int n, uint32_t cp) {
  for (int i = 0; i < n; i++) if (table[i] == cp) return int8_t(i);
  return -1;
}
static int8_t bigGlyph(uint32_t cp)   { return find(FONT_BIG_CP, FONT_BIG_N, cp); }
static int8_t smallGlyph(uint32_t cp) { return find(FONT_SMALL_CP, FONT_SMALL_N, cp); }

int FormulaRain::parse(const char* p, Token* out, int maxTokens) {
  int n = 0;
  while (uint32_t cp = nextCodepoint(p)) {
    if (cp == '_' && *p == '{') {               // zwei bis drei kleine Zeichen, eigenes Feld
      p++;
      Token t;
      int k = 0;
      while ((cp = nextCodepoint(p)) != '}') {
        if (!cp || k == 3 || (t.small[k] = smallGlyph(cp)) < 0) return -1;
        k++;
      }
      if (!k) return -1;
      if (n == maxTokens) return -2;
      out[n++] = t;
    } else if (cp == '_' || cp == '^' || cp == 0xB2 || cp == 0xB3) {
      const bool sub = cp == '_';
      cp = cp == 0xB2 ? '2' : cp == 0xB3 ? '3' : nextCodepoint(p);
      const int8_t g = smallGlyph(cp);
      if (!n || g < 0 || out[n - 1].base < 0) return -1;
      (sub ? out[n - 1].sub : out[n - 1].sup) = g;
    } else {
      Token t;
      if ((t.base = bigGlyph(cp)) < 0) return -1;
      if (n == maxTokens) return -2;
      out[n++] = t;
    }
  }
  return n;
}

// ---- Ablauf -----------------------------------------------------------------
uint32_t FormulaRain::random(uint32_t n) {
  rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5;
  return rng_ % n;
}

// Länge jeder Formel in der eingestellten Sprache
void FormulaRain::measureFormulas() {
  Token tmp[MAX_ROWS];
  for (int i = 0; i < FORMULA_COUNT; i++) {
    const int n = parse(FORMULAS[i].textFor(set_[P_LANG]), tmp, MAX_ROWS);
    formulaLen[i] = n > 0 ? uint8_t(n) : 0;
  }
}

void FormulaRain::begin(int width, int height, uint32_t seed, bool swapBytes) {
  rng_  = seed ? seed : 1;
  swap_ = swapBytes;
  for (int i = 0; i < FORMULA_COUNT; i++) lastUse[i] = 0;
  measureFormulas();
  buildPalette();
  resize(width, height);
}

// Faktor 1/3 .. 3 für eine ausgewürfelte Zahl -100 .. 100, je nach eingestelltem Unterschied
float FormulaRain::spread(int luck) const { return powf(3, luck * set_[P_VARY] / 10000.0f); }

void FormulaRain::setStep(Column& c) const {
  const uint32_t before = c.stepMs;
  c.stepMs = uint32_t((falling() ? FALL_MS : STEP_MS) * spread(c.luck));
  if (falling()) c.due = c.due * c.stepMs / before;   // Lage zwischen zwei Feldern beibehalten
}

// So lange steht ein Tropfen, bevor der nächste kommt. Nach 2/3 der Zeit ist er fast verblasst.
uint32_t FormulaRain::dropMs() const {
  return uint32_t(set_[P_HOLD]) * 100 + uint32_t(set_[P_FADE] + (set_[P_MULTI] ? 0 : set_[P_LINGER])) * 200 / 3;
}

void FormulaRain::resize(int width, int height) {
  w_ = width; h_ = height;
  cols_ = w_ / CELL_W; if (cols_ > MAX_COLS) cols_ = MAX_COLS;
  rows_ = h_ / CELL_H; if (rows_ > MAX_ROWS) rows_ = MAX_ROWS;
  if (original()) { resetOriginal(); return; }
  for (auto& col : cells_) for (auto& cell : col) cell = Cell();
  for (int c = 0; c < cols_; c++) {
    Column& col = columns_[c];
    col = Column();
    col.swapLuck = int(random(201)) - 100;
    if (falling()) {                          // Bild gleich füllen, jede Spalte an anderer Stelle
      col.luck = int(random(201)) - 100;
      setStep(col);
      prefill_ = true;
      for (int i = 3 * MAX_ROWS + int(random(2 * MAX_ROWS)); i > 0; i--) feed(c);
      prefill_ = false;
    } else {
      prefill_ = true;
      fill(col);
      prefill_ = false;
      // Starts gleichmäßig über einen Durchgang verteilt, in gemischter Reihenfolge: sonst
      // wären alle Spalten gleichzeitig hell und gleichzeitig dunkel
      const uint32_t slot = (uint32_t(rows_) * STEP_MS + dropMs()) / uint32_t(cols_);
      col.due = time_ + slot * (uint32_t(c) * 7 % uint32_t(cols_)) + random(slot);
    }
  }
}

// ---- Formeln laufen hinunter ------------------------------------------------
// Schiebt eine Spalte um ein Feld nach unten. Oben kommt nach: die Formel vom letzten Zeichen
// an, dann ihr Schweif, dann die nächste Formel.
void FormulaRain::feed(int c) {
  Column& col = columns_[c];
  for (int r = usedRows() - 1; r > 0; r--) cells_[c][r] = cells_[c][r - 1];
  Cell& cell = cells_[c][0];
  cell = Cell();
  cell.lit = true;
  if (!col.left && !col.gap) {
    col.left = placeClock(col.next, rows_);
    const int i = col.left ? -1 : pick(rows_);
    if (i >= 0) { col.left = place(i, col.next, MAX_ROWS); note(i); }
    if (!set_[P_MULTI]) {                       // die vorige Formel ist schon aus dem Bild
      col.luck = int(random(201)) - 100;
      setStep(col);
    }
    // Eine Formel je Spalte: Abstand größer als das Bild. Mehrere: je nach Dichte
    col.gap  = set_[P_MULTI] ? 2 + int(random(uint32_t(1 + rows_ * (100 - set_[P_DENSITY]) / 100))) : rows_ + 2;
    col.dist = 0;
  }
  if (col.left) {
    cell.token = col.next[--col.left];
  } else {
    if (col.gap) col.gap--;
    if (col.dist < 255) col.dist++;
    cell.dist = uint8_t(col.dist);
    rollWire(cell.token);
  }
}

void FormulaRain::updateFall(uint32_t dt) {
  for (int c = 0; c < cols_; c++) {
    columns_[c].due += dt;                    // hier: Zeit seit dem letzten ganzen Feld
    while (columns_[c].due >= columns_[c].stepMs) {
      columns_[c].due -= columns_[c].stepMs;
      feed(c);
    }
  }
}

// Wählt aus ein paar Zufallstreffern die Formel, die am längsten nicht zu sehen war
int FormulaRain::pick(int maxLen) {
  int best = -1;
  for (int tries = 0, hits = 0; tries < 400 && hits < 8; tries++) {
    const int i = int(random(FORMULA_COUNT));
    if (!formulaLen[i] || formulaLen[i] > maxLen || !(set_[P_FIELDS] >> FORMULAS[i].field & 1)) continue;
    hits++;
    if (best < 0 || lastUse[i] < lastUse[best]) best = i;
  }
  if (best >= 0) lastUse[best] = ++useCounter_;
  return best;
}

void FormulaRain::note(int formula) {
  if (prefill_) return;                         // beim Füllen des Bilds noch nicht zu sehen
  recent_[recentSeq_++ % RECENT] = {uint8_t(formula), real_};
}

// Felder einer Formel in der Reihenfolge von oben nach unten im Bild
int FormulaRain::place(int formula, Token* out, int maxTokens) const {
  const int n = parse(FORMULAS[formula].textFor(set_[P_LANG]), out, maxTokens);
  if (n < 1) return 0;
  if (!set_[P_UPWARD]) {
    out[n - 1].white = falling();               // Kopf des Tropfens
    return n;
  }
  // Von unten nach oben: Alles links vom Gleichheitszeichen führt den Tropfen weiß an
  const int8_t equals = bigGlyph('=');
  for (int i = 0; i < n && out[i].base != equals; i++) out[i].white = true;
  for (int a = 0, b = n - 1; a < b; a++, b--) { const Token t = out[a]; out[a] = out[b]; out[b] = t; }
  return n;
}

// Stellt den nächsten Durchgang einer Spalte zusammen: so viele ganze Formeln wie passen,
// dazwischen Schaltzeichen und kurze Stücke Leiterbahn
void FormulaRain::fill(Column& c) {
  for (int r = 0; r < MAX_ROWS; r++) c.next[r] = Token();
  int row = 0;
  Token clock[9];
  if (const int n = placeClock(clock, rows_ < 9 ? rows_ : 9)) {     // Uhrzeit: hat die Spalte für sich
    row = int(random(uint32_t(rows_ - n) + 1));
    for (int i = 0; i < n; i++) c.next[row + i] = clock[i];
    row = rows_;
  }
  while (row < rows_) {
    const int i = pick(rows_ - row);
    if (i < 0) break;
    const int len = formulaLen[i], spare = rows_ - row - len;
    // Bei geringer Dichte darf der Anfang weiter unten liegen, sonst stünden alle Formeln oben
    const int density = set_[P_MULTI] ? set_[P_DENSITY] : 0;
    const int shift = spare <= 3 ? spare : 3 + (spare - 3) * (100 - density) / 100;
    row += int(random(uint32_t(shift) + 1));
    place(i, &c.next[row], MAX_ROWS - row);
    note(i);
    row += len + 1;
    if (random(100) >= uint32_t(density)) break;
  }
  for (int r = 0; r < rows_; r++) {
    if (c.next[r].blank()) rollWire(c.next[r]);
  }
  c.head   = 0;
  c.luck   = int(random(201)) - 100;            // jeder Durchgang mit eigenem Tempo
  setStep(c);
}

// Leitung oder Schaltzeichen, je nach eingestellter Häufigkeit
void FormulaRain::rollWire(Token& t) {
  t.wire = 0;
  if (random(100) >= uint32_t(set_[P_SYMBOLS])) return;
  // Mit zufälliger Schrittweite weiter: nie zweimal dasselbe hintereinander
  lastSymbol_ = uint8_t((lastSymbol_ + 1 + random(SYMBOL_COUNT - 1)) % SYMBOL_COUNT);
  t.wire = int8_t(1 + lastSymbol_);
}

void FormulaRain::set(int param, long value) {
  if (param < 0 || param >= PARAM_COUNT) return;
  const int before = set_[param];
  set_.set(param, value);
  if (param == P_INTRO && set_[param] > before) playIntro();             // eingeschaltet: gleich zeigen
  if (param == P_CLOCK && set_[param] != before) clockWait_ = 1u << 30;   // gleich zeigen
  if (param == P_LANG && set_[param] != before) { measureFormulas(); if (!original()) resize(w_, h_); }
  if (param == P_ORIGINAL && set_[param] != before) { momentOn_ = false; resize(w_, h_); return; }
  if (original()) return;                       // alles andere wirkt erst wieder danach
  if ((param == P_FALL || param == P_UPWARD) && set_[param] != before) resize(w_, h_);
  if (param == P_VARY) for (int c = 0; c < cols_; c++) setStep(columns_[c]);
  if (param != P_SYMBOLS || set_[param] == before) return;
  for (int c = 0; c < cols_; c++)               // gleich sichtbar, nicht erst im nächsten Durchgang
    for (int r = 0; r < usedRows(); r++) {
      if (cells_[c][r].token.wire >= 0) rollWire(cells_[c][r].token);
      if (r < rows_ && columns_[c].next[r].wire >= 0) rollWire(columns_[c].next[r]);
    }
}

void FormulaRain::update(uint32_t now) {
  if (!started_) { started_ = true; lastNow_ = now; }
  uint32_t dt = now - lastNow_;
  lastNow_ = now;
  if (dt > 200) dt = 200;                       // z. B. Browser-Tab war im Hintergrund
  real_ += dt;
  updateIntro(dt);
  if (original()) { if (!paused_) updateOriginal(dt); return; }
  updateMoment(introOn_ ? 0 : dt);
  if (paused_) return;
  clockWait_ += dt;
  const uint32_t scaled = dt * uint32_t(set_[P_SPEED]) / 100;
  time_ += scaled;

  // Wie im Film: Schaltzeichen wechseln zufällig, unabhängig vom Tempo. Formeln bleiben stehen.
  if (set_[P_SWAP] < PARAMS[P_SWAP].max)
    for (int c = 0; c < cols_; c++) {
      const uint32_t every = uint32_t(set_[P_SWAP] * 100 * spread(columns_[c].swapLuck));   // ms, je Spalte anders
      for (int r = 0; r < usedRows(); r++)
        if (cells_[c][r].lit && cells_[c][r].token.wire >= 0 && random(every) < dt) rollWire(cells_[c][r].token);
    }

  if (falling()) { updateFall(scaled); return; }

  for (int c = 0; c < cols_; c++) {
    Column& col = columns_[c];
    while (int32_t(time_ - col.due) >= 0) {
      if (col.head >= rows_) fill(col);         // neuer Durchgang überschreibt den alten
      Cell& cell = cells_[c][col.head];
      cell.token = col.next[col.head];
      cell.lit   = !cell.token.blank();
      cell.since = col.due;
      if (cell.token.wire < 0) {
        if (!set_[P_MULTI] && (col.head == 0 || col.next[col.head - 1].wire >= 0)) {
          // Nur eine Formel je Spalte: Reste der alten weiter unten weichen der Leiterbahn
          for (int r = col.head + 1; r < rows_; r++)
            if (cells_[c][r].lit && cells_[c][r].token.wire < 0) {
              cells_[c][r].token = Token();
              rollWire(cells_[c][r].token);
            }
        }
        col.lastText = col.due;
      }
      col.head++;
      if (col.head < rows_) { col.due += col.stepMs; continue; }
      col.due += PAUSE_MIN_MS + random(PAUSE_MAX_MS - PAUSE_MIN_MS);
      // Der nächste Durchgang wartet, bis es unten dunkel ist, bei nur einer Formel bis ganz oben
      const uint32_t faded = col.lastText + dropMs();
      if (int32_t(faded - col.due) > 0) col.due = faded + random(1000);
    }
  }
}

int FormulaRain::formulasIn(int col) const {
  int n = 0;
  bool text = false;
  for (int r = 0; r < usedRows(); r++) {
    const bool t = cells_[col][r].lit && cells_[col][r].token.wire < 0;
    n += t && !text;
    text = t;
  }
  return n;
}

// ---- Zeichnen ---------------------------------------------------------------
void FormulaRain::buildPalette() {
  static const uint8_t GREEN[3] = {0, 255, 80};
  for (int white = 0; white < 8; white++)
    for (int l = 0; l < 64; l++) {
      int v[3];
      for (int k = 0; k < 3; k++) v[k] = (GREEN[k] + (255 - GREEN[k]) * white / 7) * l / 63;
      const uint16_t p = uint16_t(((v[0] >> 3) << 11) | ((v[1] >> 2) << 5) | (v[2] >> 3));
      palette_[white][l] = swap_ ? uint16_t((p << 8) | (p >> 8)) : p;
    }
}

// Zeichen mit 4 Bit Deckkraft je Pixel, level 0..63. least: Mindesthelligkeit der weichen Kanten,
// damit im Leuchtschein kein dunkler Rand entsteht
void FormulaRain::drawGlyph(uint16_t* buf, int stride, int height, const uint8_t* bits, int gw, int gh,
                            int x, int y, int level, const uint16_t* pal, int least) {
  int i = 0;
  for (int yy = 0; yy < gh; yy++) {
    if (y + yy < 0 || y + yy >= height) { i += gw; continue; }   // oben und unten angeschnitten
    uint16_t* row = buf + (y + yy) * stride + x;
    for (int xx = 0; xx < gw; xx++, i++) {
      const int a = (i & 1) ? bits[i >> 1] & 15 : bits[i >> 1] >> 4;
      if (!a) continue;
      const int l = a * level / 15;
      row[xx] = pal[l > least ? l : least];
    }
  }
}

// Senkrechte Leitung von y0 bis vor y1, in der Mitte ggf. ein Schaltzeichen
void FormulaRain::drawWire(uint16_t* buf, int x, int y0, int y1, int wire, const uint16_t* pal, int level) const {
  const int top = y0 + (y1 - y0 - SYMBOL_H) / 2;
  for (int y = y0 < 0 ? 0 : y0; y < y1 && y < h_; y++) {
    uint16_t* row = buf + y * w_ + x;
    const int s = y - top;
    if (wire > 0 && s >= 0 && s < SYMBOL_H) {
      const char* bits = SYMBOLS[wire - 1][s];
      for (int i = 0; i < SYMBOL_W; i++) if (bits[i] == '#') row[i] = pal[level];
    } else {
      row[SYMBOL_W / 2] = pal[level];
    }
  }
}

// Helligkeit eines Felds. Jede Formel ist ein Tropfen: Darüber hängt ihr Schweif, nach oben
// dunkler, darunter bleibt es dunkel. Der Tropfen erlischt von unten nach oben.
int FormulaRain::dropLevel(int c, int r, int bright, int glow, int peak, int dark) const {
  const int head = columns_[c].head, tail = set_[P_TAIL];
  // Oberhalb des Kopfs gilt der laufende Durchgang, auch wenn dessen Formel noch gar nicht
  // geschrieben ist; unterhalb steht noch der vorige.
  const bool current = r < head;
  auto text = [&](int k) {
    const Token& t = current ? columns_[c].next[k] : cells_[c][k].token;
    return !t.blank() && t.wire < 0;
  };
  int first = r;                                // oberstes Zeichen der Formel oder das Feld selbst
  while (first < rows_ && first - r <= tail && !text(first)) first++;
  const int d = first - r;                      // Abstand zur Formel, 0 = Teil der Formel
  if (first >= rows_ || d > tail) return dark;
  const int from = d ? dark + (peak - dark) * (tail + 1 - d) / tail : bright, to = d ? dark : glow;

  int last = first;
  while (last + 1 < rows_ && text(last + 1)) last++;
  if (current && last >= head) return from;     // Formel wird noch geschrieben
  const int over = int(time_ - cells_[c][last].since) - set_[P_HOLD] * 100;
  if (over <= 0) return from;
  const int fade = set_[P_FADE] * 100 + set_[P_LINGER] * 100 * (last - r) / (rows_ - 1);
  if (over >= fade) return to;
  const int rest = (fade - over) * 63 / fade;
  return to + (from - to) * rest * rest / (63 * 63);
}

// Weicher grüner Schein um ein weißes Zeichen. Überlappende Scheine: der hellere gewinnt
void FormulaRain::drawHalo(uint16_t* buf, const Token& t, int x0, int y0, int y1, int level) const {
  const bool idx = t.sub >= 0 || t.sup >= 0;
  const int x = x0 + (idx ? 0 : (CELL_W - FONT_BIG_W) / 2) - HALO_PAD, y = y0 + (y1 - y0 - CELL_H) / 2 - HALO_PAD;
  const int peak = level * set_[P_BLOOM] / 100;
  const uint8_t* bits = HALO[t.base];
  int i = 0;
  for (int yy = y; yy < y + HALO_H; yy++) {
    if (yy < 0 || yy >= h_) { i += HALO_W; continue; }
    uint16_t* row = buf + yy * w_;
    for (int xx = x; xx < x + HALO_W; xx++, i++) {
      const int a = (i & 1) ? bits[i >> 1] & 15 : bits[i >> 1] >> 4;
      if (!a || xx < 0 || xx >= w_) continue;
      const uint16_t p = palette_[0][a * peak / 15];
      const auto green = [this](uint16_t v) { return (swap_ ? uint16_t(v << 8 | v >> 8) : v) & 0x07E0; };
      if (green(p) > green(row[xx])) row[xx] = p;
    }
  }
}

// Ein Feld, y0 bis vor y1. halo: nur den Leuchtschein zeichnen, der liegt unter allen Zeichen
void FormulaRain::drawCell(uint16_t* buf, const Token& t, int x0, int y0, int y1, int level, int white, bool halo) const {
  const uint16_t* pal = palette_[white];
  level = level * (256 - momentLevel() * 236 / 256) / 256;     // Regen tritt hinter die große Formel zurück
  if (!level) return;
  if (halo) {
    if (white > 1 && t.base >= 0) drawHalo(buf, t, x0, y0, y1, level * white / 7);
    return;
  }
  if (t.wire >= 0) { drawWire(buf, x0 + (CELL_W - SYMBOL_W) / 2, y0, y1, t.wire, pal, level); return; }
  y0 += (y1 - y0 - CELL_H) / 2;
  if (t.base >= 0) {
    const bool idx = t.sub >= 0 || t.sup >= 0;
    const int  x   = x0 + (idx ? 0 : (CELL_W - FONT_BIG_W) / 2);
    drawGlyph(buf, w_, h_, FONT_BIG[t.base], FONT_BIG_W, FONT_BIG_H, x, y0, level, pal,
              white > 1 ? level * white / 7 * set_[P_BLOOM] / 200 : 0);
    const int xs = x0 + CELL_W - FONT_SMALL_W;
    if (t.sub >= 0) drawGlyph(buf, w_, h_, FONT_SMALL[t.sub], FONT_SMALL_W, FONT_SMALL_H, xs, y0 + CELL_H - FONT_SMALL_H, level, pal);
    if (t.sup >= 0) drawGlyph(buf, w_, h_, FONT_SMALL[t.sup], FONT_SMALL_W, FONT_SMALL_H, xs, y0, level, pal);
    return;
  }
  int n = 0;
  while (n < 3 && t.small[n] >= 0) n++;
  const int width = n * FONT_SMALL_W - (n == 3);               // drei Zeichen: 17 px
  for (int k = 0; k < n; k++) {
    const int x = x0 + (CELL_W - width) / 2 + k * FONT_SMALL_W - (n == 3 && k == 2);
    drawGlyph(buf, w_, h_, FONT_SMALL[t.small[k]], FONT_SMALL_W, FONT_SMALL_H, x, y0 + 2, level, pal);
  }
}

void FormulaRain::render(uint16_t* buf) const {
  for (int i = 0, n = w_ * h_; i < n; i++) buf[i] = 0;

  const int wireLevel = 63 * set_[P_SYMBOL_LIGHT] / 100, bright = 63 * set_[P_LIGHT] / 100;
  const int below = 63 * set_[P_BELOW] / 100, dark = below < wireLevel ? below : wireLevel;
  const int glow = bright * set_[P_GLOW] / 100;

  if (original()) {
    drawOriginal(buf);
    if (introOn_) drawIntro(buf);
    return;
  }

  for (int pass = set_[P_BLOOM] ? 0 : 1; pass < 2; pass++)   // erst alle Leuchtscheine, dann die Zeichen
  for (int c = 0; c < cols_; c++) {
    if (introOn_ && !introReveal(c)) continue;
    const int x0 = c * w_ / cols_ + (w_ / cols_ - CELL_W) / 2;
    if (falling()) {                            // pixelweise verschoben, Kopf weiß
      const int pitch = h_ / rows_, tail = set_[P_TAIL];
      const int off = int(columns_[c].due * uint32_t(pitch) / columns_[c].stepMs) - pitch;
      for (int r = 0; r < usedRows(); r++) {
        const Cell& cell = cells_[c][r];
        int level = bright;
        if (cell.token.wire >= 0) {
          if (!wireLevel || (cell.token.wire == 0 && !set_[P_WIRE])) continue;
          level = cell.dist > tail ? dark : dark + (wireLevel - dark) * (tail + 1 - cell.dist) / tail;
        }
        if (level) drawCell(buf, cell.token, x0, off + r * pitch, off + (r + 1) * pitch, level, cell.token.white ? 7 : 0, !pass);
      }
      continue;
    }
    for (int r = 0; r < rows_; r++) {
      const Cell& cell = cells_[c][r];
      if (!cell.lit) continue;
      const uint32_t age = time_ - cell.since;
      int white = age < 420 ? 7 - int(age / 60) : 0;   // Kopf leuchtet weiß

      int level = dropLevel(c, r, bright, glow, wireLevel, dark);
      if (cell.token.wire >= 0) {
        if (!wireLevel || (cell.token.wire == 0 && !set_[P_WIRE])) continue;
        white = 0;                              // blitzt nur kurz auf
        if (age < 300) {
          const int rest = 300 - int(age);
          level += (63 - level) * rest / 300 * rest / 300;
          white = 7 * rest / 300;
        }
        if (!level) continue;
      } else if (cell.token.white) {
        white = 7;
      }
      drawCell(buf, cell.token, x0, r * h_ / rows_, (r + 1) * h_ / rows_, level, white, !pass);
    }
  }

  if (introOn_) drawIntro(buf);
  if (const int m = momentLevel()) drawMoment(buf, m);
}
