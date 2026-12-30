// Text in Raleway (font_text.h): Zeichen verschieden breit, UTF-8. Ohne Bezug zu Arduino oder Display.
#pragma once
#include <stdint.h>
#include "utf8.h"

struct TextGlyph { uint16_t cp; uint8_t w, h; int8_t x, y; uint16_t advance; uint32_t at; };   // y ab Oberkante der Zeile, advance in 1/16 Pixel
struct TextFont  { const TextGlyph* glyphs; int count; const uint8_t* bits; };

// Zeichen, die es nicht gibt, erscheinen als Fragezeichen
const TextGlyph& textGlyph(const TextFont& font, uint32_t cp);
int  textWidth(const TextFont& font, const char* p, const char* end);
// colors: 16 Stufen von dunkel bis hell; gezeichnet wird nur, was ins Bild passt
void drawText(uint16_t* buf, int width, int height, const TextFont& font, int x, int y, const char* p, const char* end, const uint16_t* colors);

// WLAN-Info: Titel, darunter Zeilen (durch \n getrennt, auch am Ende); mit > davor sind es Werte (grün).
// Ergebnis: Höhe des Texts in Pixeln
int drawInfo(uint16_t* buf, int width, int height, const char* title, const char* lines, bool swapBytes);
