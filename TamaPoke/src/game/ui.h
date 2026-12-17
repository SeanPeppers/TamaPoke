#pragma once

// Declarations shared by the screens (*.ino).
// Included once, by TamaPoke.ino, after its own globals.

// ---------- power ----------
static TrainingCapture trainingCapture;
static bool trainingCaptureReady = false;
uint32_t lastRender = 0;
uint32_t sdEpoch = 0;  // +1 each time the SD is reloaded (thumbnails change)
// AMOLED protection: dimming on inactivity
uint32_t lastInteract = 0;
uint8_t dimStage = 0;    // 0 awake, 1 dimmed (90 s), 2 almost off (5 min)
uint8_t choiceKind = 0;  // decision dialog: 0 none, 1 evolution, 2 farewell
// BOOT controls and small overlay; all UI/pet changes stay on the loop task.
BootButton bootButton;
PwrButton pwrButton;
ScreenLock screenLock;        // locked: the board is about to turn off
bool untouchedStart = false;  // PWR started the board and nobody has touched it yet
uint32_t offSeconds = 0;      // console "OFF <seconds>": it starts again by itself

// ---------- timesync ----------
// Everything is optional: with no Wi-Fi credentials or paired phone no radio
// is turned on and the clock works as usual.
enum ManualSyncState { SYNC_IDLE, SYNC_WAIT_BT_STOP, SYNC_NTP, SYNC_BLE };
static ManualSyncState manualSyncState = SYNC_IDLE;
static Weather weather;
static uint32_t weatherAt = 0, weatherTried = 0;
static int testMonth = -1;  // WX serial command
static bool pairingFeedback = false;

// ---------- scene ----------
bool gNight = false;  // real night (by hour) or sleeping: set by render()
#define C565(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))

// ---------- menu colours: always dark, which also saves power on the AMOLED ----------
#define MENU_BG UI_BG_NIGHT
#define MENU_PANEL C565(0x2a, 0x32, 0x4e)  // buttons, fields and dialogs
#define MENU_LINE C565(0x44, 0x4e, 0x70)   // borders and empty bars
#define MENU_INK UI_INK_NIGHT
#define MENU_DIM C565(0x9a, 0xa4, 0xc4)  // secondary text

// ---------- functions the Arduino builder does not declare by itself ----------
void drawGameScene();
void startTimePairing();
void cycleSound();
void drawLangPill(int x, int y, int w = LANG_PILL_W, int h = LANG_PILL_H);
