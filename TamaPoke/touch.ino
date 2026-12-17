bool inPetZone(int16_t x, int16_t y) { return x > 110 && x < 356 && y > 95 && y < 310; }

// Retain the legacy EMPTY -> no-contact behaviour and 20 ms
// cadence. The 5 ms/strict-release experiment merged taps on real hardware.
// Wire errors are still errors; no I2C or serial printing inside the ISR.
TrainingReport readTrainingTouch() {
  bool irq = takeTouchIrq();
  if (!irq && !trainingCapture.down() && digitalRead(TP_INT) != LOW) return {};
  TrainingReport failed;
  failed.attempted = true;
  failed.irq = irq;
  Wire.beginTransmission(TOUCH_ADDR);
  if (Wire.endTransmission() != 0) return failed;
  Wire.beginTransmission(TOUCH_ADDR);
  Wire.write(0xD0);
  Wire.write(0x00);
  if (Wire.endTransmission() != 0) return failed;
  uint8_t b[15] = {};
  size_t n = Wire.requestFrom((uint8_t)TOUCH_ADDR, (size_t)sizeof(b));
  size_t got = Wire.readBytes(b, n > sizeof(b) ? sizeof(b) : n);
  Wire.beginTransmission(TOUCH_ADDR);
  Wire.write(0xD0);
  Wire.write(0x00);
  Wire.write(0xAB);
  bool ackOk = Wire.endTransmission() == 0;
  TrainingReport report = decodeTrainingReport(b, got);
  report.irq = irq;
  if (!ackOk || got != sizeof(b)) {
    report.valid = false;
    report.kind = TrainingReport::ERROR;
  }
  return report;
}

// Optional bounded raw trace. Default OFF. Only the loop prints, after the
// worker has joined. Serial TX already has timeout zero; logging cannot block.
void drainTrainingTrace() {
  TrainingTrace trace;
  while (trainingCapture.nextTrace(trace)) {
    const auto &r = trace.report;
    Serial.printf(
        "TRAINRAW ms=%lu irq=%u len=%u kind=%u press=%u xy=%d,%d action=%u raw=", (unsigned long)trace.at,
        r.irq, r.bytes, (unsigned)r.kind, r.pressed, r.x, r.y, (unsigned)trace.action);
    for (uint8_t byte : r.raw) Serial.printf("%02X", byte);
    Serial.println();
  }
}

void leaveSack() {
  bool held = trainingCapture.down();
  sackOpen = false;
  trainingCapture.reset(held);
  wasPressed = false;
  trainingNeedsRelease = held;
  touchNeedsRelease = held;  // never leak an exit hold into the pet/menus
  gTouchIrq = true;
}

void drainTrainingTouch() {
  drainTrainingTrace();
  TrainingEvent event;
  while (trainingCapture.next(event)) {
    wakeUI();
    if (event.action == TrainingTouch::EXIT && !sackOverUntil &&
        trainingBeforeDeadline(sackUntil, event.at)) {
      leaveSack();
      return;
    }
    // Use capture time, not render/drain time: don't lose a last-moment tap,
    // or credit a tap that happened after the ten-second deadline.
    if (event.action == TrainingTouch::HIT && !sackOverUntil && trainingBeforeDeadline(sackUntil, event.at)) {
      ++sackHits;
      sackShake = 16;
    }
  }
  wasPressed = trainingCapture.down();
}

// the touch is resolved on finger LIFT to tell a tap from a swipe
void handleTouch() {
  if (screenIsLocked()) return;  // no touch I2C transactions or actions while locked
  if (trainingNeedsRelease && trainingCaptureReady) {
    // Swallow the exit contact until the legacy reader reports no point.
    trainingCapture.poll();
    wasPressed = trainingCapture.down();
    if (!trainingCapture.waitingRelease()) {
      trainingNeedsRelease = false;
      touchNeedsRelease = false;
      wasPressed = false;
    }
    return;
  }
  if (sackOpen) {
    trainingCapture.poll();  // legacy 20 ms; also serviced during QSPI rendering
    if (!trainingCapture.waitingRelease()) touchNeedsRelease = false;
    drainTrainingTouch();
    return;
  }
  static uint32_t lastPoll = 0;
  if (millis() - lastPoll < 20) return;  // 50 Hz is plenty for a finger
  lastPoll = millis();
  // Screen turned off with PWR (original 1.75): only PWR turns it on. A brush in
  // a pocket used to turn it on and drain the battery (#43). The normal inactivity
  // dimming (dimStage) does wake on touch.
  if (screenOff) {
    gTouchIrq = false;
    wasPressed = false;
    return;
  }
  // we only touch the bus if the chip signaled via INT or the finger is still down (we
  // must detect the lift). Reading a sleeping CST9217 hung ~1s and
  // froze the whole loop; SensorLib does not honor the Wire timeout.
  if (!takeTouchIrq() && !wasPressed) return;
  // An address-only cycle before reading. Without it, the read hung for
  // exactly 1000 ms (the default I2C driver timeout, which SensorLib does not
  // bound) and froze the whole loop: this is what was perceived as "the minigame
  // freezes 2-3 seconds when touching the ball" (issue #16), because there touches
  // are fast and consecutive.
  //
  // Measured on board, playing the same thing (~470 reads, score ~50):
  // without this line: 5 stalls of 1000 ms in 60 s
  // with it:           0
  // The rejection counter was 0 in both cases, so it does NOT work by
  // skipping reads when the chip does not answer: it wakes the chip,
  // so the next read does not find the CST9217 asleep.
  Wire.beginTransmission(TOUCH_ADDR);
  if (Wire.endTransmission() != 0) return;  // no response: retried in 20 ms
  const TouchPoints &points = touch.getTouchPoints();
  bool pressed = points.hasPoints();
  int16_t x = pressed ? points.getPoint(0).x : 0, y = pressed ? points.getPoint(0).y : 0;
  if (touchNeedsRelease) {
    wasPressed = pressed;
    if (!pressed) touchNeedsRelease = false;
    return;
  }

  if (pressed && !wasPressed) {  // gesture starts
    untouchedStart = false;
    tX0 = tXl = x;
    tY0 = tYl = y;
    tStart = millis();
    holdFired = false;
    swallowGesture = (dimStage > 0) || screenOff;  // if it was dark, it only wakes up
    screenOff = false;
    wakeUI();
    if (gameOpen && !swallowGesture) {
      gamePress(x, y);
      if (!gameOpen) swallowGesture = true;  // the lift must not touch the screen underneath
    }
  } else if (pressed) {  // sigue apoyado
    tXl = x;
    tYl = y;
    // long press without moving on the pet -> release dialog
    if (!holdFired && !swallowGesture && !galleryOpen && !cardOpen && !kbOpen && !clockOpen && !gameOpen &&
        millis() - tStart > 3000 && abs(tXl - tX0) < 30 && abs(tYl - tY0) < 30 && inPetZone(tX0, tY0) &&
        !pet.isEgg() && !confirmUntil && !pet.ceremony) {
      confirmUntil = millis() + 10000;
      holdFired = true;
    }
  } else if (wasPressed) {  // finger lifts: resolve the gesture
    wakeUI();
    int dx = tXl - tX0, dy = tYl - tY0;
    uint32_t dt = millis() - tStart;
    if (gameOpen) {
      if (!swallowGesture) gameFlick(dx, dy);
    } else if (!holdFired && !swallowGesture) {
      if (abs(dx) > 80 && abs(dy) < 70 && dt < 800)
        onSwipe(dx > 0 ? 1 : -1);
      else if (abs(dy) > 80 && abs(dx) < 70 && dt < 800)
        onSwipeV(dy > 0 ? 1 : -1);
      else if (dt < 1500 && abs(dx) < 40 && abs(dy) < 40)
        onTap(tX0, tY0);
    }
  }
  wasPressed = pressed;
}

// vertical swipe: opens/closes the pet's info card
void openClock();  // prototype

// The sound button of the settings: loud, medium, quiet, off.
void cycleSound() {
  if (!audioEnabled()) {
    audioSetVolume(0);
    audioSetEnabled(true);
  } else if (audioVolume() + 1 < VOL_LEVELS) {
    audioSetVolume(audioVolume() + 1);
  } else {
    audioSetEnabled(false);
  }
}

int galleryPages() {
  int n = galleryBox ? pet.boxCount() : DEX_COUNT;
  return n ? (n + 15) / 16 : 1;
}

void onSwipeV(int dir) {
  if (pet.awaitingStarter()) return;                   // blocked during starter choice
  if (galleryOpen && !galleryDetail && !galleryBox) {  // up and down jump between generations
    static const int16_t GEN_START[] = {1, 152, 252, 387};
    int target = -1;
    for (int i = 0; i < 4; i++) {
      int pg = (GEN_START[i] - 1) / 16;
      if (dir < 0 && pg > galleryPage) {
        target = pg;
        break;
      }
      if (dir > 0 && pg < galleryPage) target = pg;
    }
    if (target >= 0) {
      galleryPage = target;
      galleryDirty = true;
    }
    return;
  }
  if (gameOpen || galleryOpen || kbOpen || sackOpen || pet.ceremony) return;
  if (clockOpen) {
    clockOpen = false;
    return;
  }
  if (cardOpen) {
    if (dir < 0) cardOpen = false;  // up closes the card
    return;
  }
  if (dir > 0) {  // swipe down: set the time
    if (!confirmUntil && !feedMenuUntil) openClock();
  } else if (!pet.isEgg() && !confirmUntil && !feedMenuUntil) {
    cardOpen = true;  // deslizar arriba: ficha
    cardPage = 0;
  }
}

// swipe: dir +1 = to the right
void onSwipe(int dir) {
  if (pet.awaitingStarter()) return;  // blocked during starter choice
  if (gameOpen || kbOpen || clockOpen) return;
  if (cardOpen) {                                // inside the card: switch between the 4 pages
    int p = (int)cardPage + (dir > 0 ? -1 : 1);  // left goes forward
    cardPage = p < 0 ? 0 : (p > 3 ? 3 : p);
    return;
  }
  if (!galleryOpen) {
    if (!pet.ceremony && !confirmUntil) {
      galleryOpen = true;
      galleryBox = false;
      galleryPage = 0;
      galleryDetail = 0;
      galleryDirty = true;
    }
    return;
  }
  if (galleryDetail) {  // in detail view: back to the grid
    galleryDetail = 0;
    galleryPmd.unload();
    galleryDirty = true;
    return;
  }
  int np = galleryPage - dir;  // swiping left advances a page
  if (np < 0) {                // going back from the first = exit
    galleryOpen = false;
    galleryPmd.unload();
    return;
  }
  if (np >= galleryPages()) np = galleryPages() - 1;
  if (np != galleryPage) {
    galleryPage = np;
    galleryDirty = true;
  }
}

void onTap(int16_t x, int16_t y) {
  // Serial.printf("TOUCH %d %d\n", x, y);  // diagnostic (silenced: floods the log)
  if (pet.awaitingStarter()) {  // primera partida: elegir inicial
    if (y >= STARTER_LANG_Y - 4 && y <= STARTER_LANG_Y + STARTER_LANG_H + 24 && x >= STARTER_LANG_X - 24 &&
        x < STARTER_LANG_X + STARTER_LANG_W +
                24) {  // touch area wider than the drawing  // language pill under the three rows
      setLang((Lang)((gLang + 1) % LANG_COUNT));
      applyLangFont();
      sfxPlay(SFX_TAP);
      return;
    }
    for (int i = 0; i < 3; i++) {
      int ry = STARTER_ROW_Y + i * (STARTER_ROW_H + STARTER_ROW_GAP);
      if (x >= 70 && x <= 396 && y >= ry && y <= ry + STARTER_ROW_H) {
        pet.chooseStarter(STARTER_DEX[i]);
        sfxPlay(SFX_TAP);
        break;
      }
    }
    return;
  }
  if (galleryOpen) {
    galleryTap(x, y);
    return;
  }
  if (kbOpen) {
    keyboardTap(x, y);
    return;
  }
  if (clockOpen) {
    clockTap(x, y);
    return;
  }
  if (pet.ceremony) return;  // no buttons during the farewell
  if (cardOpen) {
    if (cardPage == 0 && y < 84)
      openKeyboard();  // tap the name = rename
    else if (cardPage == 1 && y >= 300 && y <= 340 && x >= 96 && x <= 370) {
      cardOpen = false;  // TRAIN STRENGTH button
      startSack();
    } else {
      cardOpen = false;
    }
    return;
  }
  if (choiceKind) {  // decision dialog: action button (top) / keep (bottom)
    bool b1 = (x >= 93 && x <= 373 && y >= 206 && y <= 258);  // accion
    bool b2 = (x >= 93 && x <= 373 && y >= 268 && y <= 320);  // mantener / quedaros
    if (choiceKind == 1) {                                    // evolucion
      if (b1) {
        int16_t old = pet.speciesId;
        pet.evolve();
        evoPmd.load(old, pet.shiny);
      } else if (b2)
        pet.declineEvolve();
    } else if (choiceKind == 2) {  // despedida
      if (b1)
        pet.startFarewell();
      else if (b2)
        pet.declineFarewell();
    }
    choiceKind = 0;
    return;
  }
  if (confirmUntil) {  // "release?" dialog: YES / NO
    if (timeLeft(confirmUntil) && x >= 118 && x <= 218 && y >= 252 && y <= 304) {
      pet.release();
    }
    confirmUntil = 0;
    return;
  }
  if (feedMenuUntil) {  // food selector
    if (timeLeft(feedMenuUntil) && y >= 288 && y <= 352 && x >= 101 && x < 365) {
      int item = (x - 101) / 66;
      if (item == 3)
        pet.feedCandy();
      else
        pet.feedBerry(item);
      sfxPlay(SFX_EAT);
    }
    feedMenuUntil = 0;
    return;
  }
  if (pet.isEgg()) {
    pet.eggTap();
    sfxPlay(SFX_TAP);
    return;
  }
  // evolution button: opens the evolve/keep dialog
  if (pet.wantEvolveButton() && x >= EVO_BTN_X && x <= EVO_BTN_X + EVO_BTN_W && y >= EVO_BTN_Y &&
      y <= EVO_BTN_Y + EVO_BTN_H) {
    choiceKind = 1;
    choiceUntil = millis() + 12000;
    return;
  }
  // ending buttons (same box): direct escape; farewell opens a dialog
  if (x >= FAR_BTN_X && x <= FAR_BTN_X + FAR_BTN_W && y >= FAR_BTN_Y && y <= FAR_BTN_Y + FAR_BTN_H) {
    if (pet.canRunawayNow()) {
      pet.startRunaway();
      return;
    }
    if (pet.wantFarewellButton()) {
      choiceKind = 2;
      choiceUntil = millis() + 12000;
      return;
    }
  }
  for (int i = 0; i < 4; i++) {
    int dx = x - buttons[i].cx, dy = y - buttons[i].cy;
    if (dx * dx + dy * dy <= BTN_HIT * BTN_HIT) {
      Serial.printf("BTN %d\n", i);
      sfxPlay(SFX_TAP);
      if (i == 0) {
        if (!pet.sleeping) feedMenuUntil = millis() + 6000;
      } else if (i == 1) {
        startGame(0);
      } else if (i == 2) {
        pet.toggleLight();
      } else {
        startBath();
      }
      return;
    }
  }
  // tap the pet = pat
  if (inPetZone(x, y)) {
    Serial.println("PET");
    pet.caress();
    if (!pet.sleeping) sfxPlay(SFX_HEART);
  }
}
