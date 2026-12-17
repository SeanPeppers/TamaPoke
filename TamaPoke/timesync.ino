static uint32_t manualSyncStarted = 0, manualSyncBleCount = 0;
// After a failed Wi-Fi attempt: a manual sync always falls back to BLE, boot only
// when a phone is already paired.
static bool syncBleFallback = true;
static bool quietSync = false;  // hourly weather refresh: no messages and no Bluetooth

// Weather shown in the background. Without Wi-Fi it stays invalid and the scene
// only follows the hour and the season.
#define WEATHER_REFRESH_MS (60UL * 60 * 1000)
#define WEATHER_MAX_AGE_MS (3UL * 60 * 60 * 1000)
static uint32_t pairingBleCount = 0;

// Progress of a manual sync (WIFISYNC / BTPAIR / 1.75C BOOT long press): a
// short status plus detail. On the 1.75C the status is also shown as a toast
// for `ms` milliseconds.
void timeSyncNotice(const char *status, const char *detail, uint32_t ms) {
  Serial.printf("Time sync: %s (%s)\n", status, detail);
  showControlToast(status, ms);  // "Pairing: phone Bluetooth", busy, Time OK, ...
}

void requestTimeResync() {
  if (manualSyncState != SYNC_IDLE) {
    timeSyncNotice("Already syncing time", "already running", 1200);
    return;
  }
  pairingFeedback = false;
  syncBleFallback = true;
  manualSyncBleCount = btTimeAppliedCount();
  manualSyncStarted = millis();
  quietSync = false;
  manualSyncState = SYNC_WAIT_BT_STOP;
  btTimeStop();  // never run Wi-Fi concurrently with an existing BLE session
  timeSyncNotice("Syncing time...", "queued Wi-Fi NTP, then BLE CTS if needed", 30000);
}

// BTPAIR: 120 s pairing window, existing bonds kept.
void startTimePairing() {
  if (netTimeBusy()) {  // Wi-Fi and BLE never run together
    timeSyncNotice("Busy", "Wi-Fi time sync running, try again in a moment", 1500);
    return;
  }
  manualSyncState = SYNC_IDLE;
  pairingFeedback = true;
  pairingBleCount = btTimeAppliedCount();
  timeSyncNotice("Pairing: phone Bluetooth", "open Settings > Bluetooth on the phone", 5000);
  btSerialCommand("BTPAIR");  // exactly the serial pairing path; preserves bonds
}

// Wi-Fi did not give a time (or there are no credentials): optionally try BLE.
static void startSyncBleFallback() {
  if (syncBleFallback || btTimeHasBond()) {
    manualSyncBleCount = btTimeAppliedCount();
    btTimeStart(45000, false);
    manualSyncState = SYNC_BLE;
    if (syncBleFallback) {
      timeSyncNotice("Syncing time: Bluetooth", "Wi-Fi unavailable; BLE CTS fallback 45s", 60000);
    } else {
      Serial.println("BLE time: advertising 45s for the paired phone (BTSYNC to retry)");
    }
  } else {
    manualSyncState = SYNC_IDLE;
  }
}

// Boot: never waits for the network. The pet starts from the stored clock; a
// Wi-Fi time (if credentials exist) or a paired phone corrects it a moment later,
// and Pet::syncClock() counts only the real gap, never the same minutes twice.
static void startBootTimeSync() {
  syncBleFallback = false;
  manualSyncStarted = millis();
  manualSyncBleCount = btTimeAppliedCount();
  if (netTimeStartAsync()) {
    manualSyncState = SYNC_NTP;
  } else {
    startSyncBleFallback();
  }
}

// Once an hour, while the screen is in use, switch Wi-Fi on for a few seconds.
static void pollWeather() {
  uint32_t now = millis();
  if (weather.valid && now - weatherAt > WEATHER_MAX_AGE_MS) weather.valid = false;
  if (now - weatherTried < WEATHER_REFRESH_MS || manualSyncState != SYNC_IDLE || pairingFeedback) return;
  if (screenOff || screenIsLocked() || gameOpen || sackOpen || btTimeBusy()) return;
  weatherTried = now;
  if (!netTimeHasCreds() || !netTimeStartAsync()) return;
  quietSync = true;
  manualSyncState = SYNC_NTP;
}

void pollManualTimeSync() {
  pollWeather();
  if (manualSyncState == SYNC_WAIT_BT_STOP) {
    // Let at least one UI frame (including DMA) complete before bounded NTP.
    if (millis() - manualSyncStarted < 200) return;
    if (btTimeBusy()) {
      if (millis() - manualSyncStarted > 15000) {
        manualSyncState = SYNC_IDLE;
        timeSyncNotice("Sync failed", "BLE did not stop", 1500);
      }
      return;
    }
    bool started = netTimeStartAsync();  // returns at once; the attempt runs on its own task
    if (started) {
      manualSyncState = SYNC_NTP;
    } else {
      startSyncBleFallback();
    }
  } else if (manualSyncState == SYNC_NTP) {
    uint32_t e = 0;
    NetTimeAsync r = netTimeAsyncTake(&e);
    if (r == NT_OK) {
      rtcSetEpoch(e);  // on this task: the RTC shares the I2C bus with touch and the PMU
      pet.syncClock(rtcEpoch());
      manualSyncState = SYNC_IDLE;
      weatherTried = millis();
      Weather w = netWeather();
      if (w.valid) {
        weather = w;
        weatherAt = millis();
      }
      if (!quietSync) timeSyncNotice("Time OK", "Wi-Fi NTP", 1500);
    } else if (r == NT_FAIL || r == NT_IDLE) {
      if (quietSync)
        manualSyncState = SYNC_IDLE;
      else
        startSyncBleFallback();
    }
  } else if (manualSyncState == SYNC_BLE) {
    if (btTimeAppliedCount() != manualSyncBleCount) {
      manualSyncState = SYNC_IDLE;
      timeSyncNotice("Time OK", "BLE", 1500);
    } else if (!btTimeBusy()) {
      manualSyncState = SYNC_IDLE;
      timeSyncNotice("Sync failed", "Wi-Fi and BLE", 1500);
    }
  }
  if (pairingFeedback) {
    if (btTimeAppliedCount() != pairingBleCount) {
      pairingFeedback = false;
      timeSyncNotice("Bluetooth time OK", "paired phone", 1500);
    } else if (!btTimeBusy()) {
      pairingFeedback = false;
      timeSyncNotice("Pairing window ended", "no time received", 1500);
    }
  }
}
