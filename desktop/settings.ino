// The settings screen of the desktop version, in place of the board's clock.ino. The computer
// already knows the time and has its own brightness and battery.

static const char *const SIZE_NAMES[] = {"SMALL", "NORMAL", "LARGE"};
static const char *const VOLUME_NAMES[] = {"LOUD", "MEDIUM", "QUIET"};  // in the order of audioVolume()
static GameSettings desktopSettings = {1, true};
static bool quitAsked = false;

enum DesktopRow { ROW_SOUND, ROW_ALERTS, ROW_SIZE, ROW_LANGUAGE, ROWS };
static const int ROW_X = 93, ROW_W = 280, ROW_Y = 96, ROW_H = 48, ROW_STEP = 56;
static const int QUIT_W = 132, QUIT_Y = 336;

static void loadDesktopSettings() {
  Preferences p;
  p.begin("desktop", true);
  desktopSettings = {(uint8_t)(p.getUChar("size", 1) % 3), p.getBool("alerts", true)};
}

static void saveDesktopSettings() {
  Preferences p;
  p.begin("desktop", false);
  p.putUChar("size", desktopSettings.size);
  p.putBool("alerts", desktopSettings.alerts);
}

GameSettings gameSettings() { return desktopSettings; }
bool gameWantsToQuit() { return quitAsked; }

// "Quit" is in the middle, or on the right when there is an update.
static int quitX() { return updateState() == UPDATE_NONE ? CX - QUIT_W / 2 : ROW_X + ROW_W - QUIT_W; }

static const char *updateLabel() {
  switch (updateState()) {
    case UPDATE_AVAILABLE: return "UPDATE";
    case UPDATE_FAILED: return "TRY AGAIN";
    default: return "WAIT...";
  }
}

static void drawSettingsButton(int x, const char *label, uint16_t colour) {
  gfx->drawRoundRect(x, QUIT_Y, QUIT_W, ROW_H, 12, colour);
  setSize(2);
  gfx->setTextColor(MENU_INK);
  setCur(x + (QUIT_W - textW(label, 2)) / 2, QUIT_Y + 17);
  printT(label);
}

void openClock() { clockOpen = true; }

static void drawSettingsRow(int row, const char *label, const char *value) {
  int y = ROW_Y + row * ROW_STEP;
  gfx->fillRoundRect(ROW_X, y, ROW_W, ROW_H, 12, MENU_PANEL);
  gfx->drawRoundRect(ROW_X, y, ROW_W, ROW_H, 12, MENU_LINE);
  setSize(2);
  gfx->setTextColor(MENU_DIM);
  setCur(ROW_X + 18, y + 17);
  printT(label);
  gfx->setTextColor(MENU_INK);
  setCur(ROW_X + ROW_W - 18 - textW(value, 2), y + 17);
  printT(value);
}

void renderClock() {
  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(MENU_BG);
  gfx->setTextColor(MENU_INK);
  setSize(3);
  setCur(centerX("SETTINGS", 3), 52);
  printT("SETTINGS");
  drawSettingsRow(ROW_SOUND, "SOUND", audioEnabled() ? VOLUME_NAMES[audioVolume()] : "OFF");
  drawSettingsRow(ROW_ALERTS, "ALERTS", desktopSettings.alerts ? "ON" : "OFF");
  drawSettingsRow(ROW_SIZE, "SIZE", SIZE_NAMES[desktopSettings.size]);
  drawSettingsRow(ROW_LANGUAGE, "LANGUAGE", LANG_CODES[gLang]);
  drawSettingsButton(quitX(), "QUIT", UI_BAR_BAD);
  if (updateState() != UPDATE_NONE) drawSettingsButton(ROW_X, updateLabel(), UI_BAR_OK);
  const char *const about[] = {"TamaPoke " DESKTOP_VERSION, "Original game: Quique Tortosa",
                               "Sprites: PMD SpriteCollab, CC BY-NC"};
  gfx->setTextColor(MENU_DIM);
  setSize(1);
  for (int i = 0; i < 3; i++) {
    setCur(centerX(about[i], 1), 396 + i * 14);
    printT(about[i]);
  }
  flushUI();
}

void clockTap(int16_t x, int16_t y) {
  if (y >= QUIT_Y && y < QUIT_Y + ROW_H) {
    if (x >= quitX() && x < quitX() + QUIT_W)
      quitAsked = true;
    else if (updateState() != UPDATE_NONE && x >= ROW_X && x < ROW_X + QUIT_W)
      updateInstall();
    return;
  }
  if (x < ROW_X || x >= ROW_X + ROW_W || y < ROW_Y || (y - ROW_Y) % ROW_STEP >= ROW_H) return;
  switch ((y - ROW_Y) / ROW_STEP) {
    case ROW_SOUND: cycleSound(); break;
    case ROW_ALERTS: desktopSettings.alerts = !desktopSettings.alerts; break;
    case ROW_SIZE: desktopSettings.size = (desktopSettings.size + 1) % 3; break;
    case ROW_LANGUAGE:
      setLang((Lang)((gLang + 1) % LANG_COUNT));
      applyLangFont();
      break;
    default: return;
  }
  saveDesktopSettings();
  sfxPlay(SFX_TAP);
  screenKeyValid = false;
}
