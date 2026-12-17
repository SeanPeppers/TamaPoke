#define GAL_X (73)
#define GAL_Y 84
#define GAL_CELL 80

// draws a thumbnail centered in its cell; sil=true paints only its outline shape
void drawThumb(const uint8_t *b, int x, int y, int s, bool sil) {
  uint8_t w = b[0], h = b[1], n = b[2];
  const uint8_t *pal = b + 3;
  const uint8_t *d = pal + n * 2;
  int ox = x + (GAL_CELL - w * s) / 2;
  int oy = y + (GAL_CELL - h * s) / 2;
  for (int r = 0; r < h; r++) {
    const uint8_t *row = d + r * w;
    forRuns(
        w, [&](int c) { return indexedKey(row[c], sil); },
        [&](int c0, int len, int k) {
          uint16_t col = sil ? MENU_LINE : (uint16_t)(pal[k * 2] | (pal[k * 2 + 1] << 8));
          gfx->fillRect(ox + c0 * s, oy + r * s, len * s, s, col);
        });
  }
}

// Two buttons side by side in the box detail view.
#define BOX_BTN_L (63)
#define BOX_BTN_R (238)
#define BOX_BTN_W 165
#define BOX_BTN_Y 330
#define BOX_BTN_H 52
// Pill under the grid that changes between pokedex and box.
#define BOX_PILL_W 130
#define BOX_PILL_Y 410

void drawBoxButton(int x, const char *label, uint16_t bg, uint16_t fg) {
  gfx->fillRoundRect(x, BOX_BTN_Y, BOX_BTN_W, BOX_BTN_H, 12, bg);
  gfx->setTextColor(fg);
  setSize(2);
  setCur(x + (BOX_BTN_W - textW(label, 2)) / 2, BOX_BTN_Y + 18);
  printT(label);
}

void renderGallery() {
  if (galleryDetail) {  // detail view: always redrawn (animated)
    gfx->fillScreen(RGB565_BLACK);
    fillBackdrop(MENU_BG);
    const DexEntry &d = DEX_TBL[galleryDetail];
    bool reg = galleryBox || pet.isRegistered(galleryDetail);
    char head[40];
    if (galleryBox) {
      const BoxMon &m = pet.boxSlot(boxSel);
      snprintf(head, sizeof(head), T(S_NAME_FMT), (m.flags & BOX_SHINY) ? "*" : "",
               m.nick[0] ? m.nick : dexName(m.species), (unsigned)(1 + m.age / MINUTES_PER_LEVEL));
    } else
      snprintf(head, sizeof(head), "N.%03d %s%s", galleryDetail,
               pet.isShinyRegistered(galleryDetail) ? "*" : "", reg ? dexName(galleryDetail) : "???");
    gfx->setTextColor(reg ? onDark(d.accent) : MENU_INK);
    // auto-shrinks long names (they do not fit at size 3), measuring instead of counting
    // bytes; 13 characters at size 3 are the 234 px from before.
    setSize(3);
    int gts = (textW(head, 3) <= 234) ? 3 : 2;
    setSize(gts);
    setCur(centerX(head, gts), gts == 3 ? 56 : 60);
    printT(head);
    if (galleryPmd.loaded) {
      // animated and in color if registered; static silhouette if not ("?" style)
      drawPmdActM(galleryPmd, PMD_IDLE, CX, 300, reg ? millis() : 0, true, !reg, 6);
    } else {
      const uint8_t *t = thumbs.get(galleryDetail);
      if (t) drawThumb(t, CX - GAL_CELL, 135, 4, !reg);
    }
    if (galleryBox) {
      bool egg = pet.isEgg();
      drawBoxButton(BOX_BTN_L, egg ? "HATCH EGG 1ST" : "TAKE OUT", egg ? MENU_LINE : UI_BAR_OK, UI_WHITE);
      drawBoxButton(BOX_BTN_R, boxAskFree ? "SURE?" : "RELEASE", UI_BAR_BAD, UI_WHITE);
    }
    gfx->setTextColor(MENU_INK);
    setSize(2);
    setCur(centerX(T(S_DETAIL_BACK), 2), 408);
    printT(T(S_DETAIL_BACK));
    flushUI();
    return;
  }

  if (!galleryDirty) return;  // the grid is static
  galleryDirty = false;

  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(MENU_BG);
  char head[24];
  if (galleryBox)
    snprintf(head, sizeof(head), "BOX %u/%d", pet.boxCount(), BOX_SLOTS - 1);
  else
    snprintf(head, sizeof(head), T(S_POKEDEX_FMT), pet.registeredCount());
  gfx->setTextColor(MENU_INK);
  setSize(3);
  setCur(centerX(head, 3), 34);
  printT(head);
  snprintf(head, sizeof(head), "%d/%d", galleryPage + 1, galleryPages());
  setSize(2);
  setCur(centerX(head, 2), 64);
  printT(head);
  if (galleryBox && !pet.boxCount()) {
    setCur(centerX("Nobody here yet", 2), CY - 8);
    printT("Nobody here yet");
  }

  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      int n = galleryPage * 16 + r * 4 + c;
      int slot = galleryBox ? pet.boxNth(n) : -1;
      if (galleryBox ? slot < 0 : n >= DEX_COUNT) break;
      int16_t dex = galleryBox ? pet.boxSlot(slot).species : n + 1;
      int x = GAL_X + c * GAL_CELL, y = GAL_Y + r * GAL_CELL;
      const uint8_t *t = thumbs.get(dex);
      if (t) {
        drawThumb(t, x, y, 2, !galleryBox && !pet.isRegistered(dex));
        if (galleryBox ? (pet.boxSlot(slot).flags & BOX_SHINY) != 0 : pet.isShinyRegistered(dex)) {
          gfx->setTextColor(UI_BAR_WARN);
          setSize(2);
          setCur(x + 62, y + 4);
          printT("*");
        }
      } else {
        char num[8];
        snprintf(num, sizeof(num), "%d", dex);
        gfx->setTextColor(MENU_DIM);
        setSize(2);
        setCur(x + 24, y + 32);
        printT(num);
      }
    }
  }
  gfx->fillRoundRect(CX - BOX_PILL_W / 2, BOX_PILL_Y, BOX_PILL_W, 34, 12, UI_BAR_OK);
  if (galleryBox)
    snprintf(head, sizeof(head), "POKEDEX");
  else
    snprintf(head, sizeof(head), "BOX %u", pet.boxCount());
  gfx->setTextColor(UI_WHITE);
  setSize(2);
  setCur(centerX(head, 2), BOX_PILL_Y + 10);
  printT(head);
  flushUI();
}

void galleryTap(int16_t x, int16_t y) {
  if (galleryDetail && galleryBox && y >= BOX_BTN_Y && y <= BOX_BTN_Y + BOX_BTN_H) {
    if (x >= BOX_BTN_L && x <= BOX_BTN_L + BOX_BTN_W) {
      if (pet.takeOut(boxSel)) {
        sfxPlay(SFX_HATCH);
        galleryOpen = false;
        galleryDetail = 0;
        galleryPmd.unload();
      } else
        sfxPlay(SFX_DENY);
      return;
    }
    if (x >= BOX_BTN_R && x <= BOX_BTN_R + BOX_BTN_W) {
      if (!boxAskFree) {
        boxAskFree = true;
        return;
      }
      pet.freeFromBox(boxSel);
      sfxPlay(SFX_BYE);
      if (galleryPage >= galleryPages()) galleryPage = galleryPages() - 1;
    }
  }
  if (galleryDetail) {  // back to the grid
    galleryDetail = 0;
    galleryPmd.unload();
    galleryDirty = true;
    return;
  }
  if (y < 72) {  // tap the header = exit
    galleryOpen = false;
    galleryPmd.unload();
    return;
  }
  if (y >= BOX_PILL_Y - 4) {
    galleryBox = !galleryBox;
    galleryPage = 0;
    galleryDirty = true;
    sfxPlay(SFX_TAP);
    return;
  }
  // same reason as in the keyboard: filter before dividing
  if (x < GAL_X || y < GAL_Y) return;
  int c = (x - GAL_X) / GAL_CELL, r = (y - GAL_Y) / GAL_CELL;
  if (c > 3 || r > 3) return;
  int n = galleryPage * 16 + r * 4 + c;
  if (galleryBox) {
    boxSel = pet.boxNth(n);
    if (boxSel < 0) return;
    boxAskFree = false;
    galleryDetail = pet.boxSlot(boxSel).species;
    galleryPmd.load(galleryDetail, pet.boxSlot(boxSel).flags & BOX_SHINY);
    return;
  }
  if (n >= DEX_COUNT) return;
  int16_t dex = n + 1;
  galleryDetail = dex;
  galleryPmd.load(dex, pet.isShinyRegistered(dex));
}
