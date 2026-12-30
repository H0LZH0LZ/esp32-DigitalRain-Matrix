#include "text.h"
#include "font_text.h"

const TextGlyph& textGlyph(const TextFont& font, uint32_t cp) {
  const TextGlyph* unknown = font.glyphs;
  for (int i = 0; i < font.count; i++) {
    if (font.glyphs[i].cp == cp) return font.glyphs[i];
    if (font.glyphs[i].cp == '?') unknown = &font.glyphs[i];
  }
  return *unknown;
}

int textWidth(const TextFont& font, const char* p, const char* end) {
  int width = 0;
  while (p < end) width += textGlyph(font, nextCodepoint(p)).advance;
  return (width + 15) / 16;
}

void drawText(uint16_t* buf, int width, int height, const TextFont& font, int x, int y, const char* p, const char* end, const uint16_t* colors) {
  int pen = x * 16 + 8;
  while (p < end) {
    const TextGlyph& g = textGlyph(font, nextCodepoint(p));
    const int x0 = pen / 16 + g.x, y0 = y + g.y;
    for (int i = 0, yy = y0; yy < y0 + g.h; yy++)
      for (int xx = x0; xx < x0 + g.w; xx++, i++) {
        const uint8_t two = font.bits[g.at + i / 2];
        const int a = i & 1 ? two & 15 : two >> 4;
        if (a && xx >= 0 && xx < width && yy >= 0 && yy < height) buf[yy * width + xx] = colors[a];
      }
    pen += g.advance;
  }
}

namespace {
constexpr int MARGIN = 4, TITLE_LINE = 24, INFO_LINE = 16;

void shades(uint16_t* out, int r, int g, int b, bool swapBytes) {
  for (int a = 0; a < 16; a++) {
    const uint16_t c = uint16_t((r * a / 15 >> 3) << 11 | (g * a / 15 >> 2) << 5 | b * a / 15 >> 3);
    out[a] = swapBytes ? uint16_t(c << 8 | c >> 8) : c;
  }
}

// Ende dessen, was in die Breite passt: möglichst nach einem Leerzeichen, sonst mitten im Wort
const char* fit(const TextFont& font, const char* p, const char* end, int width) {
  const char* space = nullptr;
  for (const char* q = p; q < end;) {
    const char* before = q;
    nextCodepoint(q);
    if (textWidth(font, p, q) > width) return space ? space : before > p ? before : q;
    if (*before == ' ') space = q;
  }
  return end;
}
const char* lineEnd(const char* p) { while (*p && *p != '\n') p++; return p; }

// Zeichnet p bis end ab Höhe y (buf nullptr: nur messen), Ergebnis: Höhe danach
int block(uint16_t* buf, int width, int height, const TextFont& font, int x, int y, int column, const char* p, const char* end,
          const uint16_t* colors, int pitch) {
  for (; p < end; y += pitch) {
    const char* stop = fit(font, p, end, column);
    if (buf) drawText(buf, width, height, font, x, y, p, stop, colors);
    p = stop;
  }
  return y;
}
}  // namespace

int drawInfo(uint16_t* buf, int width, int height, const char* title, const char* lines, bool swapBytes) {
  uint16_t white[16], green[16];
  shades(white, 255, 255, 255, swapBytes);
  shades(green, 0, 255, 80, swapBytes);
  for (int i = 0; i < width * height; i++) buf[i] = 0;

  const int full = width - 2 * MARGIN;
  const int top = block(buf, width, height, TEXT_TITLE, MARGIN, MARGIN, full, title, lineEnd(title), white, TITLE_LINE);
  const auto part = [&](uint16_t* out, int x, int column, const char* p, const char* stop) {
    int y = top;
    while (p < stop) {
      const char* end = lineEnd(p);
      const bool value = *p == '>';
      y = block(out, width, height, TEXT_SMALL, x, y, column, p + value, end, value ? green : white, INFO_LINE);
      p = *end ? end + 1 : end;
    }
    return y;
  };

  const char* end = lines;
  int count = 0, line = 0;
  for (; *end; end++) count += *end == '\n';
  const int height1 = part(nullptr, MARGIN, full, lines, end);
  if (height1 <= height || width < height) return part(buf, MARGIN, full, lines, end);

  // Quer und zu hoch: zwei Spalten, geteilt an der Überschrift, die der Mitte am nächsten ist
  const char* split = end;
  int best = count;
  for (const char* p = lines; p < end; line++) {
    const int away = 2 * line > count ? 2 * line - count : count - 2 * line;
    if (line && *p != '>' && away < best) { best = away; split = p; }
    p = lineEnd(p);
    if (*p) p++;
  }
  const int half = width / 2, left = part(buf, MARGIN, half - 2 * MARGIN, lines, split);
  const int right = part(buf, half + MARGIN, half - 2 * MARGIN, split, end);
  return left > right ? left : right;
}
