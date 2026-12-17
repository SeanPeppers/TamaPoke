// primera partida: elige inicial entre Bulbasaur / Charmander / Squirtle
// fondo de los menus a pantalla completa: disco en el AMOLED redondo, rectangulo en panel cuadrado
static inline void fillBackdrop(uint16_t colour) {
  gfx->fillCircle(CX, CY, 231, colour);
}

// pildora de idioma: cicla los idiomas al tocar (ajustes y eleccion de inicial)
void drawLangPill(int x, int y, int w, int h) {
  gfx->fillRoundRect(x, y, w, h, 8, UI_WHITE);
  gfx->drawRoundRect(x, y, w, h, 8, UI_INK);
  char lp[10];
  snprintf(lp, sizeof(lp), "%s >", LANG_CODES[gLang]);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(x + (w - textW(lp, 2)) / 2, y + (h - 14) / 2);
  printT(lp);
}

void renderStarterSelect() {
  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(UI_BG_DAY);
  const char *t = T(S_CHOOSE_STARTER);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(t, 2), 68);
  printT(t);
  for (int i = 0; i < 3; i++) {
    int16_t d = STARTER_DEX[i];
    const DexEntry &de = DEX_TBL[d];
    int ry = STARTER_ROW_Y + i * (STARTER_ROW_H + STARTER_ROW_GAP);
    gfx->fillRoundRect(70, ry, 326, STARTER_ROW_H, 14, lerp565(de.accent, UI_WHITE, 6, 8));
    gfx->drawRoundRect(70, ry, 326, STARTER_ROW_H, 14, de.accent);
    const uint8_t *th = thumbs.get(d);     // miniatura del inicial (si la SD esta lista)
    if (th) drawThumb(th, 76, ry - 5, 3, false);
    gfx->setTextColor(UI_INK);
    setSize(3);
    setCur(178, ry + 24);
    printT(dexName(d));
  }
  drawLangPill(STARTER_LANG_X, STARTER_LANG_Y, STARTER_LANG_W, STARTER_LANG_H);
  flushUI();
}
