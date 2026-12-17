void drawBattery(uint16_t ink) {
  int pc = batPercent();
  if (pc < 0) return;  // no battery connected
  int w = 24, h = 11, nub = 3, y = 12;
  bool charging = batCharging();
  uint16_t col = charging ? UI_BAR_OK : (pc >= 40) ? ink : (pc >= 15) ? UI_BAR_WARN : UI_BAR_BAD;
  uint8_t shown = (uint8_t)(pc > 100 ? 100 : pc);
  char label[8];
  snprintf(label, sizeof(label), "%u%%", shown);
  setSize(2);
  int tw = textW(label, 2);
  const int gap = 4, iconW = w + nub;
  int x = CX - (iconW + gap + tw) / 2;
  gfx->fillRoundRect(x - 8, y - 5, iconW + gap + tw + 16, 22, 8, ink == UI_INK ? UI_BG_DAY : UI_BG_NIGHT);
  gfx->drawRoundRect(x, y, w, h, 2, col);
  gfx->fillRect(x + w, y + 3, nub, 5, col);  // borne
  if (charging) {
    // charging bolt (zigzag) instead of the level bar; the percentage stays next to it
    uint16_t bolt = C565(0xff, 0xd9, 0x4a);
    int bx = x + w / 2;
    gfx->fillTriangle(bx + 3, y + 1, bx - 4, y + 6, bx + 1, y + 6, bolt);
    gfx->fillTriangle(bx - 1, y + 5, bx + 4, y + 5, bx - 3, y + 10, bolt);
  } else {
    int fw = (w - 4) * pc / 100;
    if (fw > 0) gfx->fillRect(x + 2, y + 2, fw, h - 4, col);
  }
  // number next to the icon (size 2, like the streak): readable at a glance
  gfx->setTextColor(col);
  setCur(x + iconW + gap, y - 2);  // 16 px text, 11 px icon: centers aligned
  printT(label);
}

void drawHeader(const char *name, uint16_t nameColor, const char *msg) {
  drawBattery(inkColor());
  setSize(3);
  outlinedText(name, centerX(name, 3), 52, nameColor, outlineColor());
  setSize(2);
  outlinedText(msg, centerX(msg, 2), 90, inkColor(), outlineColor());
}

void drawPoops() {
  for (int i = 0; i < pet.poops; i++) {
    drawMap(SPR_POOP, 32, 36 + i * 46, 244, 2, false);
  }
}

void drawBars() {
  drawBar(78, 318, T(S_BAR_FOOD), pet.fullness);
  drawBar(244, 318, T(S_BAR_JOY), pet.joy);
  drawBar(78, 346, T(S_BAR_ENE), pet.energy);
  drawBar(244, 346, T(S_BAR_HYG), pet.hygiene);
}

// Gap between the label and its bar in the needs row. It was fixed at 48 px, exactly what
// 4 Latin letters take at scale 2, with no margin. Japanese labels are wider (the 4-kana
// mood label is ~64 px) and ran into the bar. It is derived from the longest label, with
// 48 as a floor so nothing changes in Latin languages.
// Requires text size 2 already set, because textW() needs it.
static int barLabelGap() {
  const StrId ids[] = {S_BAR_FOOD, S_BAR_JOY, S_BAR_ENE, S_BAR_HYG};
  int ancho = 0;
  for (StrId id : ids) {
    int w = textW(T(id), 2);
    if (w > ancho) ancho = w;
  }
  // below the original threshold it stays EXACTLY 48, so nothing moves in the
  // Latin languages; above it, extra space is added so the label can breathe
  return ancho <= 48 ? 48 : ancho + 8;
}

void drawBar(int x, int y, const char *label, uint8_t val) {
  gfx->setTextColor(MENU_INK);
  setSize(2);
  setCur(x, y);
  printT(label);
  int gap = barLabelGap();
  // both columns start at 78 and 244: the first bar must end before the second
  // column's label, and both are drawn the same width
  int bw = 232 - (78 + gap);
  if (bw > 100) bw = 100;  // with Latin labels this gives 100, as before
  int bx = x + gap, bh = 15;
  uint16_t fill = (val >= 50) ? UI_BAR_OK : (val >= 25) ? UI_BAR_WARN : UI_BAR_BAD;
  gfx->fillRoundRect(bx, y, bw, bh, 4, MENU_LINE);
  int fw = (bw - 4) * val / 100;
  if (fw > 0) gfx->fillRoundRect(bx + 2, y + 2, fw, bh - 4, 3, fill);
}

void drawButtons() {
  for (int i = 0; i < 4; i++) {
    bool off = pet.sleeping && i != 2;  // while sleeping only LIGHT works
    int bx = buttons[i].cx - BTN_HALF, by = buttons[i].cy - BTN_HALF;
    if (!off) gfx->fillRoundRect(bx, by, 2 * BTN_HALF, 2 * BTN_HALF, 14, MENU_PANEL);
    gfx->drawRoundRect(bx, by, 2 * BTN_HALF, 2 * BTN_HALF, 14, MENU_LINE);
    if (!off) drawMap(buttons[i].icon, 16, buttons[i].cx - 16, buttons[i].cy - 16, 2, false);
  }
}

const char *eggMsg() {
  switch (pet.eggCracks()) {
    case 0: return T(S_EGG_TOUCH);
    case 1: return T(S_EGG_MOVES);
    default: return T(S_EGG_ALMOST);
  }
}

const char *statusMsg() {
  if (pet.evolving()) return T(S_EVOLVING);
  if (bathUntil) return "Splish splash!";  // onomatopeya universal
  if (pet.sleeping) return "Zzz...";
  if (pet.eating()) return T(S_EATING);
  if (pet.showHeart()) return T(S_LIKES);
  if (pet.fullness < 25) return T(S_HUNGRY);
  if (pet.hygiene < 25) return T(S_NEEDS_BATH);
  if (pet.energy < 25) return T(S_EXHAUSTED);
  if (pet.joy < 25) return T(S_SAD);
  if (pet.weight > 60) return T(S_CHUBBY);
  if (pet.shiny && pet.ageMinutes < 15) return T(S_IS_SHINY);
  return T(S_HAPPY);
}

// draws an n x n pixel map, scaled; silhouette=true paints it in ink
void drawMap(const char *const *map, int n, int x, int y, int s, bool silhouette) {
  for (int r = 0; r < n; r++) {
    const char *row = map[r];
    forRuns(
        n, [&](int c) { return charKey(row[c], silhouette); },
        [&](int c0, int len, int k) {
          gfx->fillRect(x + c0 * s, y + r * s, len * s, s, silhouette ? INK_K : spriteColor((char)k));
        });
  }
}
