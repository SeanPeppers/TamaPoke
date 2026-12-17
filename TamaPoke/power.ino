static bool trainingNeedsRelease = false;
bool swallowGesture = false;  // the touch that wakes it triggers nothing
uint32_t holdStart = 0;       // long press on the pet
uint32_t confirmUntil = 0;    // the "release?" dialog is active until this millis
uint32_t choiceUntil = 0;     // closes by itself at this millis
int16_t tX0, tY0, tXl, tYl;   // gesture in progress (start and last position)
uint32_t tStart = 0;
bool holdFired = false;
static bool touchNeedsRelease = false;
static uint8_t panelBrightness = 255;  // last brightness sent to the panel (255 = force the first)
static char controlToast[48] = "";
static uint32_t controlToastUntil = 0;
static bool controlToastVisible = false;
static const uint32_t UNTOUCHED_START_MS = 60000;

bool screenIsLocked() { return screenLock.locked(); }

void showControlToast(const char *text, uint32_t duration = 1200) {
  if (screenIsLocked()) return;  // sync/pet/serial feedback cannot wake a pocketed device
  snprintf(controlToast, sizeof(controlToast), "%s", text);
  controlToastUntil = millis() + duration;
  controlToastVisible = true;
  galleryDirty = true;
  screenOff = false;
  wakeUI();
}

// Every renderer flushes through this so hints work on settings/gallery too.
void flushUI() {
  if (screenLock.blank(millis())) return;  // no QSPI frames after the lock hint
  bool lockHint = screenIsLocked();
  const char *hint = lockHint ? "Turning off" : controlToast;
  if (lockHint || (controlToastVisible && (int32_t)(controlToastUntil - millis()) > 0)) {
    gfx->fillRoundRect(43, 272, 380, 56, 10, RGB565_BLACK);
    gfx->drawRoundRect(43, 272, 380, 56, 10, RGB565_WHITE);
    gfx->setTextColor(RGB565_WHITE);
    setSize(2);
    setCur(centerX(hint, 2), 284);
    printT(hint);
  }
  gfx->flush();
  screenLock.frameShown(millis());
}

void startTimePairing();  // 1.75C BOOT long press uses this; defined with the time-sync helpers

// BOOT double / long press. Double is still free (a resync hook can go here later).
// Long press is the physical equivalent of serial BTPAIR.
void bootDoublePress() { Serial.println("BOOT double: no action in this build"); }
void bootLongPress() { startTimePairing(); }

void pollBootButton() {
  if (screenLock.locked()) return;
  BootButton::Action action = bootButton.update(digitalRead(BOOT_BUTTON_PIN) == LOW, millis());
  if (bootButton.active()) {
    untouchedStart = false;
    screenOff = false;
    wakeUI();
  }
  if (action == BootButton::SINGLE) {
    audioSetEnabled(!audioEnabled());  // existing NVS tamapoke/snd setting
    Serial.printf("BOOT single: sound %s (saved)\n", audioEnabled() ? "on" : "muted");
    showControlToast(audioEnabled() ? "Sound on" : "Muted");
    if (audioEnabled()) sfxPlay(SFX_TAP);
  } else if (action == BootButton::DOUBLE) {
    bootDoublePress();
  } else if (action == BootButton::LONG) {
    bootLongPress();
  }
}

// Saves, shows a note for a moment and then switches the board off.
void turnOff() {
  if (screenIsLocked()) return;
  screenLock.toggle();  // from here on, touch and BOOT do nothing
  trainingCapture.reset(true);
  trainingNeedsRelease = false;
  detachInterrupt(digitalPinToInterrupt(TP_INT));
  controlToastVisible = false;
  screenOff = false;
  galleryDirty = true;
  lastInteract = millis();
  Serial.println("Turning off; PWR starts it again");
}

// Changes of the PWR button, noted by an interrupt: drawing a frame takes 70 ms, and quick
// clicks got lost in it.
static const uint8_t PWR_EDGES = 32;  // divides 256, so the counters can wrap
static volatile uint32_t pwrEdgeAt[PWR_EDGES];
static volatile bool pwrEdgeDown[PWR_EDGES];
static volatile uint8_t pwrEdgesSeen = 0;

void IRAM_ATTR pwrIsr() {
  uint8_t i = pwrEdgesSeen;
  pwrEdgeAt[i % PWR_EDGES] = millis();
  pwrEdgeDown[i % PWR_EDGES] = digitalRead(PWR_SENSE_PIN) == PWR_SENSE_PRESSED;
  pwrEdgesSeen = i + 1;
}

void beginPwrButton() {
  pwrButton.begin(digitalRead(PWR_SENSE_PIN) == PWR_SENSE_PRESSED, millis());
  attachInterrupt(digitalPinToInterrupt(PWR_SENSE_PIN), pwrIsr, CHANGE);
}

void pollPwrButton() {
  static uint8_t taken = 0;
  bool fired = false;
  for (; taken != pwrEdgesSeen; taken++)
    if (pwrButton.edge(pwrEdgeDown[taken % PWR_EDGES], pwrEdgeAt[taken % PWR_EDGES])) fired = true;
  if (pwrButton.poll(millis())) fired = true;
  if (fired) turnOff();
  // Started by a press in a pocket: nobody touches it, so off again. Not with USB, which powers it.
  if (untouchedStart && millis() > UNTOUCHED_START_MS && !usbPresent()) turnOff();
}

void finishTurningOff(uint32_t now) {
  // Leave time for the preceding canvas QSPI DMA to finish before sending commands.
  if (!screenLock.blank(now) || now - lastRender < 100) return;
  pet.syncClock(rtcEpoch());  // saves, with the time from which the pet catches up later
  panel->setBrightness(0);
  panel->displayOff();  // CO5300 DISPOFF (0x28), SLPIN (0x10); NOT shared DCDC1
  touch.sleep();
  audioEnd();
  deepSleep(offSeconds);
}

// current power state (see power.h)
PowerCtx powerCtx(uint32_t now) {
  PowerCtx c;
  c.idleMs = idleSince(now, lastInteract);
  c.screenOff = screenOff;
  c.screenOff = c.screenOff || screenLock.blank(now);
  c.sleeping = pet.sleeping;
  c.gameOpen = gameOpen || sackOpen;
  c.usb = usbPresent();
  c.charging = batCharging();
  c.batPct = batPercent();
  c.userDim = userDim;
  return c;
}

// the user interacted: normal draw rate returns (without waiting for the next
// frame of a slow rate) and the amplifier turns on before anything sounds
void wakeUI() {
  if (screenIsLocked()) return;
  uint32_t now = millis();
  uint32_t iv = frameIntervalMs(powerCtx(now));
  bool slow = !iv || iv > 100;  // screen off or slow rate: draw now, without waiting for the frame
  lastInteract = now;
  // the forced frame respects the 85 ms between redraws (otherwise it overlaps the previous
  // DMA)
  if (slow) lastRender = (now - lastRender >= 85) ? 0 : lastRender - 15;
  audioSetIdle(false);
}

// brightness by sleep + inactivity (AMOLED protection) and battery
void updateBrightness(uint32_t now) {
  // visible events wake the screen by themselves
  if (!screenOff && (pet.evolving() || pet.ceremony || pet.eating() || pet.showHeart())) {
    if (dimStageFor(idleSince(now, lastInteract)) != DIM_AWAKE)
      wakeUI();
    else
      lastInteract = now;
  }
  PowerCtx c = powerCtx(now);
  dimStage = dimStageFor(c.idleMs);
  uint8_t target = brightnessFor(c);
  if (target != panelBrightness) {
    panelBrightness = target;
    displaySetBrightness(target);
  }
}

// Pause of a loop pass that did not draw. With the screen off, or on but almost off
// (5 min without touch), and no USB, the CPU sleeps (light sleep) until the next frame or
// 200 ms: it wakes on the timer or on a touch (the touch INT goes low). Not with USB, so
// as not to lose the SD card serial port: checked uncached, in case it was just plugged in.
void idleWait(PowerCtx c) {
  // no sleep during a gesture/radio operation or while QSPI DMA is in flight
  bool locked = screenIsLocked();
  // with the screen off via PWR, touch does not wake the CPU (#43)
  bool touchWake = !locked && !screenOff;
  bool controlsBusy = false;
  // PWR must wake at its FIRST edge, then stay awake through
  // debounce/releases/the next-click window.
  controlsBusy = pwrButton.active() || (!locked && bootButton.active());
  bool syncBusy = manualSyncState != SYNC_IDLE || btTimeBusy();
  if (!controlsBusy && !syncBusy && lightSleepAllowed(c) && millis() - lastRender >= 100 && !audioBusy()) {
    c.usb = usbPresentNow();
    if (!lightSleepAllowed(c)) {
      delay(idleDelayMs(c));
      return;
    }
    if (touchWake && digitalRead(TP_INT) == LOW) {
      gTouchIrq = true;
      delay(1);
      return;
    }
    if (digitalRead(PWR_SENSE_PIN) == PWR_SENSE_PRESSED || (!locked && digitalRead(BOOT_BUTTON_PIN) == LOW)) {
      delay(1);
      return;
    }
    uint32_t ms = POWER_SLEEP_MS;
    uint32_t iv = frameIntervalMs(c);
    if (iv) {
      uint32_t due = lastRender + iv - millis();
      if ((int32_t)due < (int32_t)ms) ms = (int32_t)due > 1 ? due : 1;
    }
    esp_sleep_enable_timer_wakeup((uint64_t)ms * 1000);
    if (touchWake) gpio_wakeup_enable((gpio_num_t)TP_INT, GPIO_INTR_LOW_LEVEL);
    gpio_intr_disable((gpio_num_t)PWR_SENSE_PIN);  // the wake-up changes when it fires
    gpio_wakeup_enable((gpio_num_t)PWR_SENSE_PIN, GPIO_INTR_HIGH_LEVEL);
    if (!locked) gpio_wakeup_enable((gpio_num_t)BOOT_BUTTON_PIN, GPIO_INTR_LOW_LEVEL);
    esp_sleep_enable_gpio_wakeup();
    esp_light_sleep_start();
    gpio_wakeup_disable((gpio_num_t)PWR_SENSE_PIN);
    gpio_set_intr_type((gpio_num_t)PWR_SENSE_PIN, GPIO_INTR_ANYEDGE);
    gpio_intr_enable((gpio_num_t)PWR_SENSE_PIN);
    noInterrupts();
    pwrIsr();  // how it is now: it may be the press that woke it
    interrupts();
    if (!locked) gpio_wakeup_disable((gpio_num_t)BOOT_BUTTON_PIN);
    if (touchWake) {
      gpio_wakeup_disable((gpio_num_t)TP_INT);
      gpio_set_intr_type((gpio_num_t)TP_INT, GPIO_INTR_NEGEDGE);
      if (digitalRead(TP_INT) == LOW) gTouchIrq = true;
    }
    return;
  }
  delay(idleDelayMs(c));
}
