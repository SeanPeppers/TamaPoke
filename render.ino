// Screens that change only on a tap (or on data that rarely changes):
// while their "key" is unchanged they are not repainted or pushed over QSPI.
static bool staticScreen() {
  if (pet.awaitingStarter()) return true;
  if (galleryOpen || gameOpen || sackOpen) return false;  // the gallery handles its own repainting
  if (kbOpen || clockOpen) return true;
  return cardOpen && cardPage != 0;  // page 0 has the animated portrait
}
static uint32_t mixKey(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }
static uint32_t screenKey() {
  uint32_t h = 2166136261u;
  h = mixKey(h, pet.awaitingStarter() ? 1 : kbOpen ? 2 : clockOpen ? 3 : 4 + cardPage);
  h = mixKey(h, sdEpoch);
  if (pet.awaitingStarter()) h = mixKey(h, gLang);  // the language pill changes the screen
  if (kbOpen) {
    h = mixKey(h, nameLen);
    for (int i = 0; i < nameLen; i++) h = mixKey(h, (uint8_t)nameBuf[i]);
  } else if (clockOpen) {
    h = mixKey(h, clockH * 60 + clockM);
    h = mixKey(h, audioEnabled());
    h = mixKey(h, audioVolume());
    h = mixKey(h, userDim);
    h = mixKey(h, gLang);
    h = mixKey(h, batGaugeKey(batPercent(), batCharging()));  // repaint when the gauge changes
  } else if (cardOpen) {
    for (uint32_t v : {(uint32_t)pet.speciesId, (uint32_t)pet.shiny,      (uint32_t)pet.ageMinutes,
                       (uint32_t)pet.streak,    (uint32_t)pet.bestStreak, (uint32_t)pet.bond,
                       (uint32_t)pet.medals,    (uint32_t)pet.weight,     (uint32_t)pet.trAtk,
                       (uint32_t)pet.trDef,     (uint32_t)pet.trSpe,      (uint32_t)pet.geneAtk,
                       (uint32_t)pet.geneDef,   (uint32_t)pet.geneSpe,    (uint32_t)pet.careMistakes,
                       (uint32_t)pet.fullness,  (uint32_t)pet.joy,        (uint32_t)pet.energy,
                       (uint32_t)pet.hygiene,   (uint32_t)pet.berryKnown, (uint32_t)pet.strHi,
                       (uint32_t)gLang})
      h = mixKey(h, v);
    for (const char *c = pet.nick; *c; c++) h = mixKey(h, (uint8_t)*c);
  }
  return h;
}
bool screenKeyValid = false;  // (the host renderer invalidates it between scenes)
uint32_t lastScreenKey = 0;

// Draws a frame and returns true if it was flushed to the panel.
bool render() {
  if (controlToastVisible || screenIsLocked()) {
    screenKeyValid = false;
    galleryDirty = true;
    // Also invalidate on the first frame after expiry to erase the overlay.
    if ((int32_t)(controlToastUntil - millis()) <= 0) controlToastVisible = false;
  }
  if (staticScreen()) {
    uint32_t k = screenKey();
    if (screenKeyValid && k == lastScreenKey) return false;
    lastScreenKey = k;
    screenKeyValid = true;
  } else {
    screenKeyValid = false;
  }
  if (pet.awaitingStarter()) {  // primera partida: elegir inicial (prioridad total)
    renderStarterSelect();
    return true;
  }
  if (galleryOpen) {
    renderGallery();
    return true;
  }
  if (gameOpen) {
    renderGame();
    return true;
  }
  if (sackOpen) {
    renderSack();
    return true;
  }
  if (kbOpen) {
    renderKeyboard();
    return true;
  }
  if (clockOpen) {
    renderClock();
    return true;
  }
  if (cardOpen) {
    renderCard();
    return true;
  }
  int h = sceneHour();
  gNight = pet.sleeping || h < 6 || h >= 20;
  // drawScene covers the whole screen (LCD_WIDTH x LCD_HEIGHT): no fillScreen(BLACK) first, so
  // an overlapping DMA flush never captures a half-black frame (anti-flicker)
  drawScene(pet.isEgg() ? 0 : DEX_TBL[pet.speciesId].biome, millis(), gNight);

  if (pet.ceremony) {
    const DexEntry &d = DEX_TBL[pet.speciesId];
    const char *msg = (pet.ceremony == CER_FAREWELL)  ? T(S_FAREWELL)
                      : (pet.ceremony == CER_RUNAWAY) ? T(S_RUNAWAY)
                                                      : T(S_GOODBYE);
    drawHeader(dexName(pet.speciesId), d.accent, msg);
    drawCeremony();
    flushUI();
    return true;
  }

  if (pet.isEgg()) {
    drawHeader(T(S_EGG_HDR), inkColor(), eggMsg());
    int s = 5, x = CX - 16 * s, y = PET_CY - 16 * s;
    drawMap(SPR_EGG, SPRITE_H, x, y, s, false);
    if (pet.eggCracks() >= 1)
      for (auto &c : CRACK1) gfx->fillRect(x + c[0] * s, y + c[1] * s, s, s, INK_K);
    if (pet.eggCracks() >= 2)
      for (auto &c : CRACK2) gfx->fillRect(x + c[0] * s, y + c[1] * s, s, s, INK_K);
    if (pet.eggRarity() >= R_RARO) {
      const char *rar = (pet.eggRarity() == R_LEGENDARIO) ? T(S_EGG_LEGEND) : T(S_EGG_RARE);
      gfx->setTextColor(pet.eggRarity() == R_LEGENDARIO ? UI_BAR_WARN : 0x4C98);
      setSize(2);
      setCur(centerX(rar, 2), 316);
      printT(rar);
    }
    char reg[24];
    snprintf(reg, sizeof(reg), T(S_POKEDEX_FMT), pet.registeredCount());
    gfx->fillRect(0, 312, LCD_WIDTH, LCD_HEIGHT - 312, MENU_BG);
    gfx->setTextColor(MENU_INK);
    setSize(2);
    setCur(centerX(reg, 2), 348);
    printT(reg);
  } else {
    const DexEntry &d = DEX_TBL[pet.speciesId];
    char name[28];
    const char *base = pet.nick[0] ? pet.nick : dexName(pet.speciesId);
    snprintf(name, sizeof(name), T(S_NAME_FMT), pet.shiny ? "*" : "", base, pet.level());
    drawHeader(name, gNight ? UI_INK_NIGHT : d.accent, statusMsg());
    drawStreakBadge();
    drawPet();
    drawBath();
    drawPoops();
    // bottom panel: clean base for bars and buttons over the landscape
    gfx->fillRect(0, 312, LCD_WIDTH, LCD_HEIGHT - 312, MENU_BG);
    drawBars();
    drawButtons();
    drawCelebration();
    if (pet.wantEvolveButton())
      drawEvolveButton();  // red: evolve
    else if (pet.canRunawayNow())
      drawRunawayButton();  // dark: runs away (neglect)
    else if (pet.wantFarewellButton())
      drawFarewellButton();  // gold: farewell
  }

  if (pet.sleeping) {
    gfx->setTextColor(UI_INK_NIGHT);
    setSize(3);
    setCur(320, 130);
    printT("Zz");
  }

  // food selector
  if (feedMenuUntil) {
    if (!timeLeft(feedMenuUntil)) {
      feedMenuUntil = 0;
    } else {
      gfx->fillRoundRect(101, 288, 264, 64, 14, MENU_PANEL);
      gfx->drawRoundRect(101, 288, 264, 64, 14, MENU_LINE);
      drawMap(SPR_ICON_FOOD, 16, 110, 296, 3, false);
      drawMap(SPR_ICON_BERRY_B, 16, 176, 296, 3, false);
      drawMap(SPR_ICON_BERRY_G, 16, 242, 296, 3, false);
      drawMap(SPR_ICON_CANDY, 16, 308, 296, 3, false);
    }
  }

  // "release?" dialog (long press on the pet)
  if (confirmUntil) {
    if (!timeLeft(confirmUntil)) {
      confirmUntil = 0;
    } else {
      gfx->fillRoundRect(94, 168, 278, 152, 16, MENU_PANEL);
      gfx->drawRoundRect(94, 168, 278, 152, 16, MENU_LINE);
      // 48 and not 28: the buffer was sized when every string was one byte per
      // character. With a UTF-8 row, "%s <Korean 'release?' text>" plus the name
      // exceeds 28 and snprintf cuts in the middle of a 3-byte sequence, which the
      // font can no longer draw.
      char q[48];
      if (pet.boxFull())
        snprintf(q, sizeof(q), "Your box is full");
      else
        snprintf(q, sizeof(q), "Put %s in the box?", dexName(pet.speciesId));
      gfx->setTextColor(MENU_INK);
      setSize(2);
      setCur(centerX(q, 2), 196);
      printT(q);
      gfx->fillRoundRect(118, 252, 100, 52, 12, UI_BAR_OK);
      gfx->setTextColor(UI_WHITE);
      setCur(118 + (100 - textW(T(S_YES), 2)) / 2, 270);
      printT(T(S_YES));
      gfx->fillRoundRect(248, 252, 100, 52, 12, UI_BAR_BAD);
      setCur(248 + (100 - textW(T(S_NO), 2)) / 2, 270);
      printT(T(S_NO));
    }
  }

  // decision dialog (evolve/keep, farewell/stay)
  if (choiceKind) {
    if (!timeLeft(choiceUntil))
      choiceKind = 0;
    else
      drawChoiceDialog();
  }

  flushUI();
  return true;
}
