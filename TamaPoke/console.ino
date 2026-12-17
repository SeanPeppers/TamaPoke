void handleSerial() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line.length() == 0) return;
  if (line == "LOCK?") {
    Serial.printf("LOCK locked=%d panel_sleep=%d pwr=%d\n", screenLock.locked() ? 1 : 0,
                  panelSleeping ? 1 : 0, digitalRead(PWR_SENSE_PIN) == PWR_SENSE_PRESSED ? 1 : 0);
    return;
  }
  if (sdSerialCommand(line)) return;
  if (clockZoneSerialCommand(line)) return;
  if (netSerialCommand(line)) return;
  if ((line == "BTPAIR" || line == "BTSYNC" || line == "BTCLR" || line.startsWith("BTHEAP")) &&
      manualSyncState == SYNC_NTP) {
    Serial.println("ERR Wi-Fi time sync running, try again in a moment");  // Wi-Fi and BLE never overlap
    return;
  }
  if (line == "BTPAIR") {
    startTimePairing();
    return;
  }
  if (line == "BTSYNC" || line == "BTCLR") {
    manualSyncState = SYNC_IDLE;
    pairingFeedback = false;
  }
  if (btSerialCommand(line)) return;

  if (line == "HATCH") {
    pet.eggTap();
    pet.eggTap();
    pet.eggTap();
    Serial.println("DONE");
  } else if (line.startsWith("SPEC ")) {
    int n = line.substring(5).toInt();
    if (n >= 1 && n <= DEX_COUNT) {
      pet.prevSpeciesId = pet.speciesId;
      pet.speciesId = n;
      Serial.printf("species #%d %s\n", n, DEX_TBL[n].name);
    }
    Serial.println("DONE");
  } else if (line.startsWith("LVL ")) {
    pet.ageMinutes = (uint32_t)line.substring(4).toInt() * MINUTES_PER_LEVEL;
    Serial.println("DONE");
  } else if (line.startsWith("TIME ")) {
    uint32_t e = (uint32_t)line.substring(5).toInt();
    rtcSetEpoch(e);
    pet.setClock(e);
    Serial.printf("rtc=%lu\n", (unsigned long)rtcEpoch());
    Serial.println("DONE");
  } else if (line.startsWith("RTCSET ")) {  // RTC only (simulate power-offs in tests)
    rtcSetEpoch((uint32_t)line.substring(7).toInt());
    Serial.printf("rtc=%lu\n", (unsigned long)rtcEpoch());
    Serial.println("DONE");
  } else if (line == "TIME") {
    uint32_t epoch = rtcEpoch();
    struct tm local = {};
    char stamp[32] = "invalid";
    if (clockLocalTime(epoch, local)) strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", &local);
    Serial.printf("rtc=%lu local=%s tz=%s scene_hour=%d age_min=%lu clock_selftest=%s fw=%s\n",
                  (unsigned long)epoch, stamp, clockZoneName()[0] ? clockZoneName() : "none", sceneHour(),
                  (unsigned long)pet.ageMinutes, clockZoneSelfTest() ? "PASS" : "FAIL", FW_VERSION);
    Serial.println("DONE");
  } else if (line.startsWith("WILD")) {  // battle, with a given species or a random one
    int n = line.substring(4).toInt();
    if (n >= 0 && n <= DEX_COUNT) startGame(n);
    Serial.println("DONE");
  } else if (line.startsWith("TAP ") || line.startsWith("SWIPE ")) {  // touch without a finger
    int sp = line.indexOf(' '), sp2 = line.indexOf(' ', sp + 1);
    int a = line.substring(sp + 1, sp2).toInt(), b = line.substring(sp2 + 1).toInt();
    wakeUI();
    if (line[0] == 'T') {
      if (gameOpen)
        gamePress(a, b);
      else
        onTap(a, b);
    } else if (gameOpen)
      gameFlick(a, b);
    else if (abs(a) > abs(b))
      onSwipe(a > 0 ? 1 : -1);
    else
      onSwipeV(b > 0 ? 1 : -1);
    Serial.println("DONE");
  } else if (line.startsWith("WX ")) {  // WX <kind 0..5, 9 = none> <month 1..12, 0 = real>
    int kind = line.substring(3, 4).toInt();
    weather.valid = kind <= WX_STORM;
    weather.kind = (WeatherKind)(weather.valid ? kind : 0);
    weatherAt = millis();
    testMonth = line.substring(5).toInt() - 1;
    Serial.println("DONE");
  } else if (line == "BOX") {
    Serial.printf("box %u:", pet.boxCount());
    for (int i = 0; i < BOX_SLOTS; i++)
      if (pet.boxSlot(i).species) Serial.printf(" %d:#%d", i, pet.boxSlot(i).species);
    Serial.println();
    Serial.println("DONE");
  } else if (line == "SHOT") {  // screen contents, RGB565 little endian
    Serial.printf("SHOT %d %d\n", LCD_WIDTH, LCD_HEIGHT);
    Serial.setTxTimeoutMs(1000);
    Serial.write((const uint8_t *)gfx->getFramebuffer(), (size_t)LCD_WIDTH * LCD_HEIGHT * 2);
    Serial.setTxTimeoutMs(0);
    Serial.println("DONE");
  } else if (line == "GAL") {
    galleryOpen = !galleryOpen;
    galleryDetail = 0;
    galleryDirty = true;
    if (!galleryOpen) galleryPmd.unload();
    Serial.println("DONE");
  } else if (line == "EGGS") {
    // simulates 20 egg rolls (does not change the game state)
    for (int i = 0; i < 20; i++) {
      int16_t d = pet.pickEggSpecies();
      Serial.printf("%d:%s(r%u) ", d, DEX_TBL[d].name, DEX_TBL[d].rarity);
    }
    Serial.println();
    Serial.println("DONE");
  } else if (line == "SHINY") {  // toggles shiny on the current one (tests)
    pet.shiny = !pet.shiny;
    Serial.printf("shiny=%d\n", pet.shiny);
    Serial.println("DONE");
  } else if (line.startsWith("NICK ")) {
    pet.rename(line.substring(5).c_str());
    Serial.printf("nick=%s\n", pet.nick);
    Serial.println("DONE");
  } else if (line == "CAREDAY") {  // simulates a new cared-for day (tests)
    pet.setClock(pet.lastSeenEpoch + 86400);
    pet.caress();
    Serial.printf("streak=%u bond=%u medals=0x%X\n", pet.streak, pet.bond, pet.medals);
    Serial.println("DONE");
  } else if (line == "BYE") {
    pet.startFarewell();
    Serial.println("DONE");
  } else if (line == "RUN") {
    pet.startRunaway();
    Serial.println("DONE");
  } else if (line == "BEEP") {
    sfxPlay(SFX_HATCH);  // audio test
    Serial.println("DONE");
  } else if (line == "ABANDON") {
    pet.dbgRunawayReady();  // forces the "ready to run away" state (button test)
    Serial.println("DONE");
  } else if (line == "WIPE") {
    pet.factoryReset();  // erases NVS and reboots -> new game (starter choice)
    Serial.println("DONE");
    delay(100);
    ESP.restart();
  } else if (line == "REG") {
    Serial.printf("pokedex %u/%d:", pet.registeredCount(), DEX_COUNT);
    for (int i = 1; i <= DEX_COUNT; i++)
      if (pet.isRegistered(i)) Serial.printf(" %d", i);
    Serial.println();
    Serial.println("DONE");
  } else if (line == "TRAINTRACE ON" || line == "TRAINTRACE OFF" || line == "TRAINTRACE?") {
    if (line != "TRAINTRACE?") trainingCapture.setTracing(line == "TRAINTRACE ON");
    Serial.printf(
        "TRAINTRACE %s poll=20ms trace_drops=%lu kind=0:error,1:contact,2:release,3:empty,4:cover\n",
        trainingCapture.tracing() ? "ON" : "OFF", (unsigned long)trainingCapture.traceDropped());
    Serial.println("DONE");
  } else if (line == "HEALTH") {
    Serial.printf("up=%lus heap=%lu min=%lu sd=%d mon=%d\n", (unsigned long)(millis() / 1000),
                  (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMinFreeHeap(), sdReady,
                  pmd.loaded || mon.loaded);
    Serial.println("DONE");
  } else if (line == "STATS") {
    Serial.printf(
        "species=%d level=%u food=%u joy=%u energy=%u hygiene=%u neglect=%u sprites=%d mon=%d bat=%d usb=%d "
        "sleep=%d rtc=%lu\n",
        pet.speciesId, pet.level(), pet.fullness, pet.joy, pet.energy, pet.hygiene, pet.careMistakes, sdReady,
        mon.loaded, batPercent(), usbPresent(), pet.sleeping, (unsigned long)rtcEpoch());
    Serial.printf("weight=%u atk=%u def=%u spe=%u genes=%u/%u/%u training=%u/%u/%u berry=%d\n", pet.weight,
                  pet.atkStat(), pet.defStat(), pet.speStat(), pet.geneAtk, pet.geneDef, pet.geneSpe,
                  pet.trAtk, pet.trDef, pet.trSpe, pet.berryKnown);
    Serial.printf("shiny=%d streak=%u/%u bond=%u medals=0x%X(%u) nick=%s\n", pet.shiny, pet.streak,
                  pet.bestStreak, pet.bond, pet.medals, pet.totalMedals, pet.nick);
    Serial.println("DONE");
  }
}
