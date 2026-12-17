// first game: choose a starter among Bulbasaur / Charmander / Squirtle
// full-screen menu background: disc on the round AMOLED, rectangle on a square panel
static inline void fillBackdrop(uint16_t colour) { gfx->fillCircle(CX, CY, 231, colour); }

// language pill: cycles the languages on tap (settings and starter choice)
void drawLangPill(int x, int y, int w, int h) {
  gfx->fillRoundRect(x, y, w, h, 8, MENU_PANEL);
  gfx->drawRoundRect(x, y, w, h, 8, MENU_LINE);
  char lp[10];
  snprintf(lp, sizeof(lp), "%s >", LANG_CODES[gLang]);
  gfx->setTextColor(MENU_INK);
  setSize(2);
  setCur(x + (w - textW(lp, 2)) / 2, y + (h - 14) / 2);
  printT(lp);
}

void renderStarterSelect() {
  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(MENU_BG);
  const char *t = T(S_CHOOSE_STARTER);
  gfx->setTextColor(MENU_INK);
  setSize(2);
  setCur(centerX(t, 2), 68);
  printT(t);
  for (int i = 0; i < 3; i++) {
    int16_t d = STARTER_DEX[i];
    const DexEntry &de = DEX_TBL[d];
    int ry = STARTER_ROW_Y + i * (STARTER_ROW_H + STARTER_ROW_GAP);
    gfx->fillRoundRect(70, ry, 326, STARTER_ROW_H, 14, lerp565(de.accent, MENU_PANEL, 6, 8));
    gfx->drawRoundRect(70, ry, 326, STARTER_ROW_H, 14, de.accent);
    const uint8_t *th = thumbs.get(d);  // starter thumbnail (if the SD is ready)
    if (th) drawThumb(th, 76, ry - 5, 3, false);
    gfx->setTextColor(MENU_INK);
    setSize(3);
    setCur(178, ry + 24);
    printT(dexName(d));
  }
  drawLangPill(STARTER_LANG_X, STARTER_LANG_Y, STARTER_LANG_W, STARTER_LANG_H);
  flushUI();
}
