// Formelregen: Animation und Zeichnen, ohne Bezug zu Arduino oder Display.
// Derselbe Code läuft auf dem Board und (als WebAssembly) auf der Projektseite.
#pragma once
#include <stdint.h>
#include "settings.h"

// Ein Feld einer Spalte: großes Zeichen mit Tief-/Hochstellung, bis zu drei kleine Zeichen
// (Indizes in die Schrift, font.h) oder ein Stück Leiterbahn. -1 = nichts.
struct Token {
  int8_t base = -1, sub = -1, sup = -1;
  int8_t small[3] = {-1, -1, -1};
  int8_t wire = -1;   // 0 = Leitung, ab 1 = Schaltzeichen (symbols.h)
  bool   white = false;     // bleibt weiß: Formelzeichen bzw. Kopf des Tropfens
  uint8_t clock = 0;       // gehört zur Uhrzeit und läuft mit: 1..8 Stelle in "17:42:05", 9 AM/PM (nach "05:42")
  bool blank() const { return base < 0 && small[0] < 0 && wire < 0; }
};

class FormulaRain {
public:
  static constexpr int CELL_W = 17, CELL_H = 20;
  static constexpr int MAX_COLS = 18, MAX_ROWS = 16;

  // swapBytes: Farben mit vertauschten Bytes ablegen (so erwartet sie das Display)
  void begin(int width, int height, uint32_t seed, bool swapBytes);
  void resize(int width, int height);   // nach dem Drehen, beginnt von vorn
  void update(uint32_t nowMs);
  void render(uint16_t* rgb565) const;  // schreibt width * height Pixel

  void set(int param, long value);      // wirkt sofort; Drehung und Beleuchtung macht der Aufrufer
  void setPaused(bool p) { paused_ = p; }
  int  get(int param) const { return set_[param]; }
  bool paused() const { return paused_; }
  void showMoment();                    // Formel des Augenblicks sofort zeigen (auch wenn abgeschaltet)
  bool momentOn() const { return momentOn_; }
  void seed(uint32_t s) { rng_ = s ? s : 1; }
  void playIntro();                     // Einschalt-Animation von vorn
  bool introOn() const { return introOn_; }
  void setTime(int hour, int minute, int second);   // für die Uhrzeit im Regen, hour -1 = unbekannt

  // Zuletzt erschienene Formeln, k = 0 ist die neueste
  static constexpr int RECENT = 20;
  uint32_t recentSeq() const { return recentSeq_; }      // Anzahl seit dem Start
  int  recentCount() const { return recentSeq_ < RECENT ? int(recentSeq_) : RECENT; }
  int  recentFormula(int k) const { return recent_[(recentSeq_ - 1 - k) % RECENT].formula; }
  uint32_t recentAgeMs(int k) const { return real_ - recent_[(recentSeq_ - 1 - k) % RECENT].at; }

  // Formel des Augenblicks, umgebrochen für die aktuelle Bildbreite. false = passt nicht ins Bild
  struct Layout {
    static constexpr int MAX_LINES = 5;
    Token token[MAX_ROWS];
    int   n = 0, lines = 0, textLines = 0, height = 0;
    int   lineEnd[MAX_LINES] = {}, lineWidth[MAX_LINES] = {}, textChars[MAX_LINES] = {};
    const char* name = "";
    const char* text[MAX_LINES] = {};
    const char* textEnd[MAX_LINES] = {};
  };
  bool layoutMoment(int formula, Layout& l) const;
  int  cols() const { return cols_; }
  int  rows() const { return rows_; }
  const Token& tokenAt(int col, int row) const { return cells_[col][row].token; }
  int  wireAt(int col, int row) const { return cells_[col][row].token.wire; }   // siehe Token
  uint32_t stepMs(int col) const { return columns_[col].stepMs; }   // Zeit pro Feld
  int  formulasIn(int col) const;       // Formeln, die gerade in der Spalte stehen

  // Zerlegt eine Formel in Felder. Ergebnis: Anzahl, -1 = Zeichen fehlt in der Schrift
  // oder Schreibweise falsch, -2 = mehr als maxTokens Felder.
  static int parse(const char* text, Token* out, int maxTokens);

private:
  struct Cell {
    Token    token;
    bool     lit = false;
    uint32_t since = 0;
    uint8_t  dist = 0;             // nur beim Hinunterlaufen: Abstand zur Formel darunter
  };
  struct Column {
    Token    next[MAX_ROWS];       // Inhalt des laufenden Durchgangs
    int      head = 0;             // nächste Zeile, die geschrieben wird
    int      swapLuck = 0;         // ebenso für den Wechsel der Schaltzeichen
    int      luck = 0;             // ausgewürfeltes Tempo, -100 schnell .. 100 langsam
    uint32_t stepMs = 100, due = 0;
    int      left = 0, gap = 0, dist = 0;   // nur beim Hinunterlaufen: was oben als Nächstes kommt
    uint32_t lastText = 0;         // wann zuletzt ein Formelzeichen geschrieben wurde
  };

  struct Recent { uint8_t formula; uint32_t at; };
  void note(int formula);          // für die Liste der zuletzt erschienenen Formeln
  uint32_t random(uint32_t n);     // 0 .. n-1
  void fill(Column& c);
  uint32_t dropMs() const;
  void setStep(Column& c) const;
  float spread(int luck) const;
  void rollWire(Token& t);
  int  pick(int maxLen);
  void measureFormulas();
  bool falling() const { return set_[P_FALL] != 0; }
  int  usedRows() const { return falling() ? rows_ + 2 : rows_; }
  void feed(int c);
  int  place(int formula, Token* out, int maxTokens) const;
  void updateFall(uint32_t dt);
  void drawCell(uint16_t* buf, const Token& t, int x0, int y0, int y1, int level, int white, bool halo) const;
  void buildPalette();
  void updateMoment(uint32_t dt);
  void updateIntro(uint32_t dt);
  bool original() const { return set_[P_ORIGINAL] != 0; }
  uint8_t originalChar();
  void resetOriginal();
  void updateOriginal(uint32_t dt);
  void originalClock(int line);
  void drawOriginal(uint16_t* buf) const;
  int  introReveal(int c) const;
  void drawIntro(uint16_t* buf) const;
  void drawHalo(uint16_t* buf, const Token& t, int x0, int y0, int y1, int level) const;
  int  momentLevel() const;
  void drawMoment(uint16_t* buf, int m) const;
  int  placeClock(Token* out, int maxTokens);
  int  clockText(char* out) const;           // "17:42:05" bzw. "05:42PM", Ergebnis: Länge
  void setClockToken(Token& t) const;
  int  dropLevel(int c, int r, int bright, int glow, int peak, int dark) const;
  void drawWire(uint16_t* buf, int x, int y0, int y1, int wire, const uint16_t* pal, int level) const;
  static void drawGlyph(uint16_t* buf, int stride, int height, const uint8_t* bits, int gw, int gh,
                        int x, int y, int level, const uint16_t* pal, int least = 0);

  int      w_ = 0, h_ = 0, cols_ = 0, rows_ = 0;
  bool     swap_ = false, paused_ = false, prefill_ = false, momentOn_ = false, introOn_ = false;
  uint32_t introAge_ = 0;
  static constexpr int ORIG_COLS = 27;       // 320 / 12, aufgerundet
  struct OrigLine { int next = 0, pos = 0, speed = 0, len = 0, y = 0; uint8_t ch[21] = {}; bool withClock = false, nextClock = false; };
  OrigLine orig_[ORIG_COLS];
  int      origCols_ = 0;
  uint32_t origWait_ = 0;
  int      momentFormula_ = -1;
  uint32_t momentAge_ = 0, momentWait_ = 0, clockWait_ = 0;
  int8_t   hour_ = -1, minute_ = 0, second_ = 0;
  Recent   recent_[RECENT] = {};
  uint32_t recentSeq_ = 0, real_ = 0;        // real_: ms seit dem Start, unabhängig vom Tempo
  uint8_t  lastSymbol_ = 0;
  Settings set_;
  uint32_t rng_ = 1, lastNow_ = 0, time_ = 0, useCounter_ = 0;
  bool     started_ = false;
  Cell     cells_[MAX_COLS][MAX_ROWS + 2];   // beim Hinunterlaufen je ein Feld über und unter dem Bild
  Column   columns_[MAX_COLS];
  uint16_t palette_[8][64];  // Grün: [Weißanteil][Helligkeit]
};
