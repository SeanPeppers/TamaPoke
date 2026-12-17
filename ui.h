#pragma once

// Declarations shared by the screens (*.ino).
// Included once, by TamaPoke.ino, after its own globals.

// ---------- power ----------
static TrainingCapture trainingCapture;
static bool trainingCaptureReady = false;
uint32_t lastRender = 0;
uint32_t sdEpoch = 0;  // +1 cada vez que se recarga la SD (las miniaturas cambian)
// proteccion del AMOLED: atenuado por inactividad
uint32_t lastInteract = 0;
uint8_t dimStage = 0;        // 0 despierto, 1 atenuado (90s), 2 casi apagado (5min)
uint8_t choiceKind = 0;     // dialogo de decision: 0 ninguno, 1 evolucion, 2 despedida
// BOOT controls and small overlay; all UI/pet changes stay on the loop task.
BootButton bootButton;
PwrButton pwrButton;
ScreenLock screenLock;
static bool panelSleeping = false;

// ---------- timesync ----------
// Todo es opcional: sin credenciales Wi-Fi ni movil emparejado no se enciende
// ninguna radio y el reloj funciona como siempre.
enum ManualSyncState { SYNC_IDLE, SYNC_WAIT_BT_STOP, SYNC_NTP, SYNC_BLE };
static ManualSyncState manualSyncState = SYNC_IDLE;
static Weather weather;
static uint32_t weatherAt = 0, weatherTried = 0;
static int testMonth = -1;  // WX serial command
static bool pairingFeedback = false;

// ---------- scene ----------
bool gNight = false;  // noche real (por hora) o durmiendo: lo fija render()
#define C565(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))

// ---------- functions the Arduino builder does not declare by itself ----------
void drawGameScene();
void startTimePairing();
void drawLangPill(int x, int y, int w = LANG_PILL_W, int h = LANG_PILL_H);
