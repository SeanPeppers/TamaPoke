// The classic font anchors the cursor at the TOP CORNER of the text, and the 74
// Y coordinates in the code are written that way. U8g2 fonts anchor at the
// BASELINE (drawChar does curY = y - baseline*size), so changing font would move
// all text up. setCur() compensates for this difference in one place, so Y keeps
// meaning "top" with any font.
//
// setSize() exists only because the library has textsize_x protected and setCur()
// needs to know the active scale to multiply the ascent.
//
// With the classic font gFontAscent is 0, so setCur(x,y) is exactly
// setCur(x,y): this does not move a pixel in the six current languages.
uint8_t gTextSize = 1;
int gFontAscent = 0;  // px from the top edge to the baseline, 0 = classic font

// --- CJK font tuning (the two values go together) ---
// The classic font is 8 px tall at scale 1. If the CJK font is taller, the scale
// must be divided so sizes match... but dividing THINS the stroke: at scale 1
// unifont draws 1 px lines while Latin at scale 2 draws 2 px lines, and Japanese
// looks faint even at equal height.
//
// So a small BOLD base font (_b_) is preferable, allowing the SAME scale as
// Latin: the thickness then matches and no division is needed.
//
// A truly bold font (b10_b) was tried and does NOT work at this size: the
// strokes merge and the kana lose detail, unreadable even for a native reader.
// We went back to unifont, the most legible, and the thin stroke is
// compensated in printT() by repainting shifted 1 px (pseudo-bold).
// japanese3 and not japanese1: subsets 1 and 2 have kana and kanji but NO CJK
// punctuation, and Arduino_GFX draws nothing when a glyph is missing (and does
// not advance the cursor), so the 25 full-width ! and ? marks in the strings
// disappeared. It is the same unifont family: identical metrics header and a
// strict superset, checked glyph by glyph over the 226 codepoints the firmware
// uses. It costs 102 KB more flash and does not move a pixel.
// Korean needs a font with hangul, and CJK_FONT was a single #define.
// Instead of assuming one subset serves both scripts, the font is chosen per
// language. korean2 and not korean1: the Korean here uses 296 distinct
// syllables and all are in KS X 1001, the 2350-character set that is the size
// measured for korean2; korean1 has 478. The check tests membership in
// KS X 1001, it does not walk the font table, so it relies on the korean2 set
// being that one; ASCII is assumed present.
// Not tested on board: whether CJK_SIZE_DIV 2 suits korean2 as it does the
// Japanese one. The ascent IS measured at runtime in applyLangFont().
#define CJK_FONT_JA u8g2_font_unifont_t_japanese3
#define CJK_FONT_KO u8g2_font_unifont_t_korean2
#define CJK_SIZE_DIV 2

void setSize(uint8_t n) {
  // gTextSize stores the scale ACTUALLY applied, not the requested one: setCur()
  // multiplies the ascent by it and it must match what is drawn.
  gTextSize = gCjkFont ? (n >= CJK_SIZE_DIV ? n / CJK_SIZE_DIV : 1) : n;
  gfx->setTextSize(gTextSize);
}

void setCur(int x, int y) { gfx->setCursor(x, y + gFontAscent * gTextSize); }

// Sets the font of the active language. It is the ONLY place that touches it: the rest
// of the code draws the same for all languages thanks to textW()/setCur().
//
// The ascent is measured instead of hardcoded: getTextBounds() returns y1 as the
// offset of the top edge from the cursor, negative with U8g2 fonts (which anchor
// at the baseline). So setCur() can keep treating Y as "top" whatever the
// font, with no magic constants per font.
void applyLangFont() {
  gCjkFont = LANG_IS_CJK(gLang);
  if (!gCjkFont) {
    gfx->setFont();  // classic 5x7, CP437: Y is already the top edge
    gfx->setUTF8Print(false);
    gFontAscent = 0;
    return;
  }
  gfx->setFont((gLang == LANG_KO) ? CJK_FONT_KO : CJK_FONT_JA);
  gfx->setUTF8Print(true);  // CJK strings are multibyte UTF-8
  int16_t x1, y1;
  uint16_t w, h;
  uint8_t antes = gTextSize;
  gfx->setTextSize(1);
  gfx->getTextBounds("A", 0, 0, &x1, &y1, &w, &h);
  gFontAscent = -y1;  // y1 is negative: go up from the baseline
  gfx->setTextSize(antes);
}

// The classic Arduino_GFX font advances 6 px per character at size 1, and the UI
// centered with a bare strlen(s)*6*n. That only holds for one byte per character
// and fixed width: with a U8g2 font for Japanese/Korean/Chinese, strlen() does not
// count characters (UTF-8 is multibyte) and not all glyphs have the same width.
// Centralizing it here will let us add those languages without touching every
// drawing point.
//
// For the classic font it returns EXACTLY the same count as before, so this
// change does not move a pixel in the six current languages.
uint16_t textW(const char *s, uint8_t size) {
  if (!gCjkFont) return (uint16_t)strlen(s) * 6 * size;
  int16_t x1, y1;
  uint16_t w, h;
  gfx->getTextBounds(s, 0, 0, &x1, &y1, &w, &h);
  return w;
}

// cursor x that leaves the text centered on CX
int centerX(const char *s, uint8_t size) { return CX - textW(s, size) / 2; }

// Prints respecting the active font. With CJK it repaints the text shifted
// 1 px: unifont at reduced scale leaves 1 px strokes and looks faint, and a truly
// bold font at this size merges the strokes and ruins the kana.
// Repainting thickens the stroke without deforming the glyph. Tested on board by
// usakomint, who compared both options in Japanese.
// The nickname keyboard is alphabet only (deliberately left that way), so
// there is never CJK here and nothing needs thickening.
void printT(char c) { gfx->print(c); }

void printT(const char *s) {
  if (gCjkFont) {
    int16_t x = gfx->getCursorX(), y = gfx->getCursorY();
    gfx->print(s);
    gfx->setCursor(x + 1, y);
  }
  gfx->print(s);
}

// `ink` is the colour for a healthy, not-charging battery. The pet screen follows
// the day/night ink; the clock/settings screen always has the light day backdrop
// and passes UI_INK, otherwise the gauge is almost invisible there at night.
// Text with a 2 px outline, readable over any background. Set the size first.
void outlinedText(const char *t, int x, int y, uint16_t color, uint16_t outline) {
  gfx->setTextColor(outline);
  for (int dy = -2; dy <= 2; dy += 2)
    for (int dx = -2; dx <= 2; dx += 2)
      if (dx || dy) {
        setCur(x + dx, y + dy);
        printT(t);
      }
  gfx->setTextColor(color);
  setCur(x, y);
  printT(t);
}

uint16_t outlineColor() { return gNight ? UI_BG_NIGHT : UI_WHITE; }
