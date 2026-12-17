#include "batcurve.h"
#include "rtcbat.h"
#include "../game/clockzone.h"
#include "pin_config.h"  // defines XPOWERS_CHIP_AXP2101 and capabilities (HAS_RTC/HAS_PMU)
#include <Wire.h>
#include <time.h>
#include <stdio.h>
#include <string.h>

#include <XPowersLib.h>
static XPowersPMU pmu;
static bool pmuOk = false;

uint32_t rtcCivilToEpoch(int year, int mon, int day, int hour, int min, int sec) {
  return clockCivilEpoch(year, mon, day, hour, min, sec);
}

uint32_t rtcCompileFloorEpoch() {
  static uint32_t cached = 0;
  if (cached) return cached;
  const char *months = "JanFebMarAprMayJunJulAugSepOctNovDec";
  char mon[4] = {0};
  int d = 0, y = 0, H = 0, M = 0, S = 0;
  if (sscanf(__DATE__, "%3s %d %d", mon, &d, &y) != 3) {
    cached = 1767225600UL + 30UL * 86400UL;  // fallback: a month after the seed
    return cached;
  }
  sscanf(__TIME__, "%d:%d:%d", &H, &M, &S);
  const char *p = strstr(months, mon);
  int mon1 = p ? (int)(p - months) / 3 + 1 : 1;
  int64_t sec = (int64_t)rtcCivilToEpoch(y, mon1, d, H, M, S);
  // __DATE__/__TIME__ are the build machine's local clock; treat as UTC and
  // subtract two days so a TZ skew cannot reject a valid stamp.
  sec -= (int64_t)2 * 86400;
  if (sec < 0) sec = 0;
  cached = (uint32_t)sec;
  return cached;
}

bool rtcEpochIsPlausible(uint32_t e) { return clockEpochInWindow(e, rtcCompileFloorEpoch()); }

// The 1.75C has no PCF85063. Keep a software clock (time()/settimeofday) so the
// clock screen and the scene hour still work; it is lost when the AXP cuts
// power, like the original board when its RTC loses backup power.
#include <sys/time.h>
static const uint32_t kSoftMinEpoch = 1735689600UL;  // 2025-01-01: below = no time
bool rtcBegin() { return false; }                    // no PCF85063 on this board: software clock only
uint32_t rtcEpoch() {
  time_t now = time(nullptr);
  return now < (time_t)kSoftMinEpoch ? 0 : (uint32_t)now;
}
void rtcSetEpoch(uint32_t e) {
  if (e < kSoftMinEpoch) return;
  struct timeval tv = {(time_t)e, 0};
  settimeofday(&tv, nullptr);
}

bool batBegin() {
  pmuOk = pmu.begin(Wire, AXP2101_SLAVE_ADDRESS, IIC_SDA, IIC_SCL);
  if (!pmuOk) {
    Serial.println("AXP2101 not found");
    return false;
  }
  pmu.enableBattVoltageMeasure();
  pmu.enableBattDetection();  // as in the Waveshare example: if left off, isBatteryConnect() is false and there is no icon
  pmu.setSysPowerDownVoltage(
      BAT_HW_CUTOFF_MV);  // backup: the PMU cuts power itself if the firmware does not get there in time
  return true;
}

// Powers the AMOLED. Must be called BEFORE gfx->begin().
// 1.75: the panel (OLED VDD) hangs off the AXP2101 BLDO1 rail at 3.3V. If the PMU
// resets (fully drained), BLDO1 stays OFF and the screen looks black.
// 1.75C: the panel connector J3 is powered from VCC3V3 (AXP DCDC1), which is already
// on when the ESP32 boots. BLDO1 on that board is 1.2V and BLDO2 is 2.8V
// - they must not be reprogrammed to 3.3V.
void pmuEnablePanel() {
  if (!pmu.begin(Wire, AXP2101_SLAVE_ADDRESS, IIC_SDA, IIC_SCL)) {
    Serial.println("AXP2101 not found (pmuEnablePanel)");
    return;
  }
  // Panel on VCC3V3 (DCDC1). Leave the AXP LDO voltages at board defaults.
  (void)0;
}

// the power state (I2C) is cached for ~2 s: reading it every loop frame
// added useless I2C traffic and could oscillate (brightness flicker)
static uint32_t powerCacheT = 0;
static int cachedPct = -1;
static bool cachedCharging = false, cachedUsb = true;

static BatMonitor mon;
static bool monDischarging = false;
static uint32_t pollMs = 2000;
void batSetPollMs(uint32_t ms) { pollMs = ms; }

static void refreshPower() {
  uint32_t now = millis();
  if (powerCacheT && now - powerCacheT < pollMs) return;
  powerCacheT = now ? now : 1;
  if (!pmuOk) {
    cachedPct = -1;
    cachedCharging = false;
    cachedUsb = true;
    return;
  }
  bool conn = pmu.isBatteryConnect();
  cachedCharging = pmu.isCharging();
  cachedUsb = pmu.isVbusIn();
  // On battery the percentage comes from a single LiPo cell curve (batcurve.h); with USB or charging
  // the voltage is raised by the charge and is not valid, so the PMU value is used.
  bool discharging = conn && !cachedUsb && !cachedCharging;
  if (discharging != monDischarging) {
    mon.reset();
    mon.seed(cachedPct);  // on unplug the percentage must not rise (voltage is still inflated by the charge)
    monDischarging = discharging;
  }
  if (discharging)
    cachedPct = mon.sample((int)pmu.getBattVoltage(), now);
  else
    cachedPct = conn ? pmu.getBatteryPercent() : -1;
  if (cachedPct < 0 && conn) cachedPct = pmu.getBatteryPercent();  // no voltage reading
}

int batPercent() {
  refreshPower();
  return cachedPct;
}
bool batCharging() {
  refreshPower();
  return cachedCharging;
}
bool batShouldShutdown() {
  refreshPower();
  return monDischarging && mon.shutdownNeeded(millis());
}
void batPowerOff() {
  if (pmuOk) pmu.shutdown();
  mon.reset();  // if still alive (e.g. USB was just plugged in) the whole condition must hold again for the full time
}
int batMillivolts() { return pmuOk ? (int)pmu.getBattVoltage() : 0; }
bool usbPresent() {
  refreshPower();
  return cachedUsb;
}
bool usbPresentNow() { return pmuOk ? pmu.isVbusIn() : true; }

void pwrSetup() {
  if (pmuOk) {
    // AXP2101 register 0x27 bits [3:2] = 00: keep the 4 s hardware power-off.
    // No PEK IRQ here: the triple press is read raw from GPIO3 (screenlock.h).
    if (!pmu.setPowerKeyPressOffTime(XPOWERS_POWEROFF_4S))
      Serial.println("PWR: could not set AXP 4s shutdown; check PMU");
    pmu.disableIRQ(XPOWERS_AXP2101_ALL_IRQ);
    pmu.clearIrqStatus();
  }
  // SYS_OUT is already pulled up on the board (R9). High = PWR held.
  pinMode(PWR_SENSE_PIN, INPUT);
}

bool pwrShortPressed() {
  return false;  // raw GPIO3 goes to PwrButton in the sketch (triple press)
}
