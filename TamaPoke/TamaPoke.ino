// TamaPoke: a virtual Pokemon pet for the Waveshare ESP32-S3-Touch-AMOLED-1.75C.
//
// This file has the globals, setup() and loop(). Each screen has its own .ino file,
// the rules of the pet are in pet.cpp, and declarations shared by the screens are in
// ui.h. The Arduino builder joins all .ino files, this one first.
// See README.md for the map of the code, and how to build, test and flash.

#include <Arduino.h>
#include <Wire.h>
#include "Arduino_GFX_Library.h"
#include "src/board/pin_config.h"
#include "TouchDrvCSTXXX.hpp"
#include <U8g2lib.h>  // fuentes CJK (japones); ver applyLangFont()
#include <esp_sleep.h>
#include <driver/gpio.h>
#include "src/game/species.h"
#include "src/game/dex.h"
#include "src/game/pet.h"
#include "src/game/battle.h"
#include "src/game/sdmon.h"
#include "src/board/rtcbat.h"
#include "src/board/batcurve.h"
#include "src/board/nettime.h"
#include "src/board/bttime.h"
#include "src/game/clockzone.h"
#include "src/game/i18n.h"
#include "src/board/audio.h"
#include "src/game/blit.h"
#include "src/board/power.h"
#include "src/board/bootbutton.h"
#include "src/board/screenlock.h"
#include "src/board/trainingcapture.h"
#include <Preferences.h>

// Firmware version. Bump on every release (and manifest.json for the web installer). Shown
// on the settings screen and over serial at boot.
#define FW_VERSION "1.25"

Arduino_DataBus *bus = new Arduino_ESP32QSPI(LCD_CS, LCD_SCLK, LCD_SDIO0, LCD_SDIO1, LCD_SDIO2, LCD_SDIO3);
Arduino_CO5300 *panel = new Arduino_CO5300(bus, LCD_RESET, 0 /*rotation*/, LCD_WIDTH, LCD_HEIGHT, 6, 0, 0, 0);
void displaySetBrightness(uint8_t v) { panel->setBrightness(v); }
// Full framebuffer in PSRAM: draw everything, then flush() (no flicker)
Arduino_Canvas *gfx = new Arduino_Canvas(LCD_WIDTH, LCD_HEIGHT, panel);

TouchDrvCST92xx touch;
// CJK font active: always false for now, loading will arrive with Japanese/Korean/Chinese
// support (see PR #13)
bool gCjkFont = false;
Pet pet;

// animated SD sprite for the current species (if the file exists)
SdMon mon;      // B/W sprite (fallback, and minigame when there is no PMD)
PmdMon pmd;     // multi-action PMD sprite (main screen)
PmdMon evoPmd;  // previous form, only during the evolution blink
int16_t monFor = -2;
bool monShinyFor = false;

// on-screen pet behavior
struct {
  uint8_t mode = 0;  // 0 idle, 1 paseo, 2 gesto one-shot
  uint8_t act = PMD_IDLE;
  uint32_t t0 = 0;     // start of the current animation
  uint32_t until = 0;  // end of the current state
  float x = LCD_WIDTH / 2, targetX = LCD_WIDTH / 2;
} beh;
uint32_t walkLast = 0;  // time of the last walk step (0 = none yet)
#define PET_GROUND 304  // pet ground line
SceneArt sceneArt;      // habitat behind the pet
PmdMon galleryPmd;      // large sprite for the gallery detail view (PMD/TPK2, legal)

// galeria pokedex
bool galleryOpen = false;
bool galleryDirty = false;
int galleryPage = 0;        // pages of 16
bool galleryBox = false;    // showing the box instead of the pokedex
int boxSel = -1;            // box slot in the detail view
bool boxAskFree = false;    // RELEASE was tapped once
int16_t galleryDetail = 0;  // dex number in detail view, 0 = grid

bool screenOff = false;  // original 1.75: single PWR; 1.75C: triple-press lock
uint8_t userDim = 0;     // settings brightness level (power.h): 0 high, 1 medium, 2 low
bool cardOpen = false;   // pet info card (vertical swipe)
bool kbOpen = false;     // keyboard to rename the pet
char nameBuf[12] = "";
uint8_t nameLen = 0;
uint8_t cardPage = 0;         // 0 perfil, 1 stats+medallas
bool clockOpen = false;       // clock-setting screen (swipe down)
int clockH = 12, clockM = 0;  // time being edited

// bath scene: foam over the pet, cleaned when the bubbles pop
uint32_t bathUntil = 0;
bool bathPending = false;
struct {
  int16_t x, y;
  uint8_t r, ph;
} bubbles[14];
uint32_t feedMenuUntil = 0;  // food selector open until this millis

// minigame: battle and catch (battle.h)
bool gameOpen = false;
void startGame(int16_t dex);
void gamePress(int16_t x, int16_t y);
void gameFlick(int dx, int dy);

// punching bag (trains strength)
bool sackOpen = false;
uint32_t sackUntil = 0, sackOverUntil = 0;
uint16_t sackHits = 0;
float sackShake = 0;
uint8_t sackGain = 0;
bool sackNewHi = false;

// the 9 species with their own sprite in flash (fallback without SD): dex -> index
int flashIdxForDex(int16_t dex) {
  static const int8_t IDX[10] = {-1, 3, 4, 5, 0, 1, 2, 6, 7, 8};
  return (dex >= 1 && dex <= 9) ? IDX[dex] : -1;
}

#define CX (LCD_WIDTH / 2)  // center of the round screen
#define CY (LCD_HEIGHT / 2)
#define PET_CY 202  // vertical center of the sprite

static const uint16_t INK_K = 0x18C4;  // spriteColor('k')

// icon buttons following the bottom arc of the round screen
// (the outer ones sit higher so they stay inside the circle)
struct Btn {
  int16_t cx, cy;
  const char *const *icon;
};
Btn buttons[4] = {
    {140, 390, SPR_ICON_FOOD},   // eat
    {202, 404, SPR_ICON_PLAY},   // play
    {264, 404, SPR_ICON_LIGHT},  // light
    {326, 390, SPR_ICON_CLEAN},  // bath
};
#define BTN_HALF 26  // 52x52 button
#define BTN_HIT 36   // touch radius (a bit more generous)

// egg cracks ('k' pixels over the sprite)
static const uint8_t CRACK1[][2] = {{15, 8}, {16, 9}, {15, 10}};
static const uint8_t CRACK2[][2] = {{11, 13}, {12, 14}, {11, 15}, {20, 12}, {19, 13}, {20, 14}};
// night mode stars
static const uint16_t STARS[][2] = {{120, 140}, {330, 120}, {370, 210}, {95, 230}, {280, 90}, {160, 95}};

bool wasPressed = false;
// starter choice (first game): Bulbasaur / Charmander / Squirtle, 3 rows
static const int16_t STARTER_DEX[3] = {1, 4, 7};
#define STARTER_ROW_Y 110
#define STARTER_ROW_H 70
#define STARTER_ROW_GAP 8

// language pills centered on y; fills the active one
#define LANG_PILL_Y 296
#define LANG_PILL_H 30
#define LANG_PILL_X (336)  // language pill (cycles LANG_COUNT on tap)
#define LANG_PILL_W 96
#define SND_PILL_X (34)  // sound pill (cycles high, medium, low and off)
#define SND_PILL_W 96
#define BRI_PILL_X (183)  // brightness pill, centered (cycles the levels on tap)
#define BRI_PILL_W 100
static const char *const LANG_CODES[LANG_COUNT] = {"ES", "EN", "FR", "DE", "IT", "PT", "JA", "KO", "NL"};

#include "src/game/ui.h"

#define STARTER_LANG_W 140
#define STARTER_LANG_H 44
#define STARTER_LANG_X (163)  // language pill of the starter choice, centered
#define STARTER_LANG_Y 342
// evolution CTA button (centered, half the screen)
#define EVO_BTN_W 256
#define EVO_BTN_H 64
#define EVO_BTN_X (CX - EVO_BTN_W / 2)
#define EVO_BTN_Y 172
// farewell CTA button (wider: holds the name + phrase)
#define FAR_BTN_W 408
#define FAR_BTN_H 58
#define FAR_BTN_X (CX - FAR_BTN_W / 2)
#define FAR_BTN_Y 176
// the CST9217 signals touch data on the INT pin; used to avoid reading the I2C bus while
// the chip sleeps (that read hung for ~1s)
volatile bool gTouchIrq = false;
static portMUX_TYPE touchIrqMux = portMUX_INITIALIZER_UNLOCKED;
void IRAM_ATTR touchIsr() {
  portENTER_CRITICAL_ISR(&touchIrqMux);
  gTouchIrq = true;
  portEXIT_CRITICAL_ISR(&touchIrqMux);
}
static bool takeTouchIrq() {
  portENTER_CRITICAL(&touchIrqMux);
  bool pending = gTouchIrq;
  gTouchIrq = false;
  portEXIT_CRITICAL(&touchIrqMux);
  return pending;
}

void setup() {
  clockZoneBegin();              // before RTC, NTP, BLE, pet dates, or any civil-time use
  Serial.setRxBufferSize(8192);  // the SD transfer arrives in 2 KB blocks
  Serial.begin(115200);
  // CRITICAL: without this, Serial.print BLOCKS the game when no serial monitor is open on
  // the host (the USB CDC TX buffer fills and nobody drains it) -> with timeout 0 messages
  // are dropped
  Serial.setTxTimeoutMs(0);
  Serial.printf("TamaPoke fw v%s (%s)\n", FW_VERSION, BOARD_NAME);
  Serial.printf("Timezone %s, selftest=%s\n",
                clockZoneName()[0] ? clockZoneName() : "(none, UTC pass-through)",
                clockZoneSelfTest() ? "PASS" : "FAIL");
  loadLang();  // saved language (ES by default)
  Wire.begin(IIC_SDA, IIC_SCL);
  // CST9217 (touch), AXP2101 (PMU) and PCF85063 (RTC) share this I2C bus. Safety net for
  // PMU/RTC (SensorLib does NOT honor this timeout on the touch chip; the hang of the
  // sleeping touch chip is solved by gating on INT, see handleTouch).
  Wire.setTimeOut(50);
  // That is the bus timeout. SensorLib reads with requestFrom() + readBytes(), and
  // readBytes() uses the Stream timeout (setTimeout, lowercase "o"), 1000 ms by default: if
  // the sleeping chip returns fewer bytes, the loop froze for 1 s (#46). requestFrom() is
  // synchronous, so the bytes are either already there or will never arrive.
  Wire.setTimeout(20);
  Wire.setTimeout(20);  // the SpotPear has the touch chip on Wire1

  // CRITICAL: power the panel supply (BLDO1 = OLED VDD 3.3V) BEFORE initializing the
  // display. If the PMU was reset (fully drained), this rail stays OFF and the screen is
  // black even though the rest of the board works.
  pmuEnablePanel();

  // QSPI at 80MHz on the Waveshare (default 40): the framebuffer flush is the fps bottleneck
  // (~56ms at 40MHz). The RGB panel uses the rgbpanel prefer_speed (RGB_PCLK_HZ). If it
  // shows garbage, lower it.
  if (!gfx->begin(DISPLAY_BEGIN_HZ)) Serial.println("gfx->begin() failed");
  {  // saved brightness level (settings)
    Preferences p;
    p.begin("tamapoke", true);
    userDim = p.getUChar("bri", 0) % BRIGHT_LEVELS;
    p.end();
  }
  displaySetBrightness(180);
  applyLangFont();  // font for the saved language (classic except CJK)

  touch.setPins(TP_RESET, TP_INT);
  bool touchOk = false;
  for (int i = 0; i < 3 && !touchOk; i++) {  // sometimes fails on the first try
    touchOk = touch.begin(Wire, TOUCH_ADDR, IIC_SDA, IIC_SCL);
    if (!touchOk) delay(150);
  }
  if (!touchOk) Serial.println("CST9217 not found");
  // begin() leaves the chip in command mode (it reads the identity and does not exit); a
  // hardware reset is needed for it to report touches again
  touch.reset();
  touch.setMaxCoordinates(LCD_WIDTH, LCD_HEIGHT);
  touch.setMirrorXY(true, true);  // panel montado 180 deg; same on official 1.75C widgets demo
  // INT is active-low: fires when data is ready. Gates the I2C reads (see loop)
  pinMode(TP_INT, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(TP_INT), touchIsr, FALLING);

  pet.begin();
  sdBegin();  // must come after gfx->begin(): on Guition the SD shares SCK/MOSI with the display
  thumbs.load();

  // real-time clock: applies the time the device was off
  rtcBegin();
  batBegin();
  pwrSetup();
  uint32_t e = rtcEpoch();
  if (e == 0) {
    // Without a backup battery, the PCF85063 loses the time when power is cut. Always seeding
    // a fixed date would move game time BACKWARDS relative to what is saved, breaking the
    // streak, the age and the scene time. It is seeded with the last time seen, if later, so
    // time never goes backwards. The minutes spent off are lost anyway (without an RTC there
    // is no way to know them), but nothing gets out of sync.
    uint32_t seed = 1767225600UL;      // truly blank RTC
    uint32_t seen = pet.savedEpoch();  // uses the NVS that pet already has open
    if (seen > seed) seed = seen;
    rtcSetEpoch(seed);
    e = rtcEpoch();
    Serial.printf("RTC has no time: starting from %lu%s\n", (unsigned long)seed,
                  seen > 1767225600UL ? " (desde la ultima hora guardada)" : "");
  }
  // Network time, only if configured: boot no longer waits. The pet starts with the saved
  // clock; with Wi-Fi credentials in NVS, NTP is tried in the background, and if it fails
  // and a phone is already paired over Bluetooth (BTPAIR), it advertises for 45 s so the
  // phone can set the time. Without any of that, no radio is turned on.
  pet.syncClock(e);
  startBootTimeSync();  // background: Wi-Fi NTP, else the paired phone over BLE

  audioBegin();  // ES8311 + I2S + amplifier (plays a boot jingle)

  pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);
  bootButton.begin(digitalRead(BOOT_BUTTON_PIN) == LOW, millis());
  pwrButton.begin(digitalRead(PWR_SENSE_PIN) == PWR_SENSE_PRESSED, millis());
  Serial.println(
      "PWR GPIO3 active high: triple=lock/unlock gap=350ms tap<600ms debounce=25ms; hold 4s=hardware off");
  Serial.println("BOOT GPIO0 ready: debounce=25ms single=mute");
  trainingCaptureReady = touchOk && trainingCapture.begin(readTrainingTouch);
  if (!trainingCaptureReady) Serial.println("Strength training: touch capture unavailable");
  lastInteract = millis();
}

// loads/unloads the SD sprite when the species changes
void ensureMon() {
  if (pet.speciesId == monFor && monShinyFor == pet.shiny && !sdDirty) return;
  // newly received files may include a new thumbs.bin, which was loaded only in setup():
  // without this it did not show in the gallery until reboot
  if (sdDirty) {
    thumbs.unload();
    thumbs.load();
    sdEpoch++;
  }
  sdDirty = false;
  monFor = pet.speciesId;
  monShinyFor = pet.shiny;
  mon.unload();
  pmd.unload();
  beh.x = beh.targetX = LCD_WIDTH / 2;
  beh.mode = 0;
  beh.until = 0;
  if (pet.speciesId >= 1 && pet.speciesId <= DEX_COUNT) {
    pmd.load(pet.speciesId, pet.shiny);                   // principal: PMD
    if (!pmd.loaded) mon.load(pet.speciesId, pet.shiny);  // respaldo: B/N
  }
}

void loop() {
  uint32_t now = millis();
  pet.update(now);

  // the amplifier follows the sleep state (the call returns early if nothing changed). Here
  // it covers every path: the light button, night sleep, and the one applied from offline
  // progression.
  audioSetSleeping(pet.sleeping);

  // plays a sound when the pet becomes ready to evolve (includes the case of becoming ready
  // on wake-up). canEvolveNow is false while sleeping.
  static bool wasEvoReady = false;
  bool evoReady = pet.wantEvolveButton();
  if (evoReady && !wasEvoReady) sfxPlay(SFX_MEDAL);
  wasEvoReady = evoReady;
  // somber alert when the pet is about to run away from neglect
  static bool wasRunReady = false;
  bool runReady = pet.canRunawayNow();
  if (runReady && !wasRunReady) sfxPlay(SFX_DENY);
  wasRunReady = runReady;

  pollPwrButton();  // lock input before handling touch/BOOT in this pass
  handleTouch();
  handleSerial();
  pollBootButton();
  btTimePoll();
  pollManualTimeSync();
  now = millis();  // a manual NTP may have waited (with bounded timeouts)
  ensureMon();
  updateScreenLock(now);
  now = millis();  // panel sleep/wake commands include controller settling delays

  updateBrightness(now);

  // battery at the safe limit (no USB): save the game and power off the PMU before the cell
  // drops further; the RTC keeps the time
  if (batShouldShutdown() && !usbPresent()) {
    pet.flushSave();
    displaySetBrightness(0);
    batPowerOff();
  }

  // flush the periodic autosave ONLY with the screen dimmed/off or sleeping: the NVS write
  // freezes both cores for ~1s (flash cache off), and here there is no animation to cut and
  // no finger waiting for a response. After 90s of inactivity the screen already dims, so it
  // is flushed right away; active use is persisted anyway by the saves of each action
  // (eat/play/...).
  bool lockBlank = false;
  lockBlank = screenLock.blank(millis());
  if (pet.savePending() && (screenOff || lockBlank || dimStage >= 1 || pet.sleeping)) {
    pet.flushSave();
  }

  // records the real time every 30 s (persisted on every game save)
  static uint32_t lastClock = 0;
  if (now - lastClock > 30000) {
    lastClock = now;
    uint32_t e = rtcEpoch();
    if (e) pet.lastSeenEpoch = e;
  }

  // health heartbeat every 5 min (for the soak test; dropped if there is no monitor)
  static uint32_t lastHealth = 0;
  if (now - lastHealth > 300000) {
    lastHealth = now;
    Serial.printf("HEALTH up=%lus heap=%lu min=%lu bat=%d%% mv=%d chg=%d usb=%d dim=%u off=%d locked=%d\n",
                  (unsigned long)(now / 1000), (unsigned long)ESP.getFreeHeap(),
                  (unsigned long)ESP.getMinFreeHeap(), batPercent(), batMillivolts(), batCharging() ? 1 : 0,
                  usbPresent() ? 1 : 0, dimStage, screenOff ? 1 : 0, screenIsLocked() ? 1 : 0);
  }

  // Draw rate (power.h): 10 fps while the pet is in use, less the longer it goes untouched,
  // 85 ms in game/punching bag (safe margin so the redraw does not overlap the DMA send of
  // the previous frame: at 40-65 ms it overlapped and caused black flashes). With the screen
  // off nothing is drawn: at brightness 0 nothing is visible, but the redraw and the DMA
  // flush of the canvas framebuffer kept running at 10 fps, and measured that is 70 ms of
  // work per 100 (46 of them just the flush). Each render repaints the whole scene, so
  // nothing is left half-done; and since lastRender stays frozen, the first frame after
  // waking is drawn immediately.
  PowerCtx pc = powerCtx(millis());
  audioSetIdle(!amplifierWanted(pc));  // the amplifier draws power while idle
  batSetPollMs(powerCacheMs(pc));
  uint32_t interval = frameIntervalMs(pc);
  bool drewFrame = false;
  if (interval && now - lastRender >= interval) {
    lastRender = now;
    drewFrame = render();
    // renderSack's capture worker has joined: only the loop changes hits/UI.
    if (sackOpen && !screenIsLocked()) drainTrainingTouch();
  }
  // yields the CPU on passes that do not draw: without this the loop spins at full speed
  // between frames; 1 ms is not noticeable for touch (read every 20 ms) and the frame is not
  // delayed
  if (!drewFrame) idleWait(pc);
}
