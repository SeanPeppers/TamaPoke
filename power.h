#pragma once
#include <stdint.h>

// Power policy. Everything that decides how hard the board works lives here as
// pure functions (no hardware), so they can be tested on the PC (test/test_power.cpp).
//
// Where the battery goes: the AMOLED screen (brightness and content), the CPU while
// drawing and flushing the canvas over QSPI (~70 ms of every 100 at 10 fps), the
// speaker amplifier if left on without sound, and main loop wakeups.

// Idle steps (ms since the last touch or visible event)
#define POWER_CALM_MS 60000UL   // after this time, drawing is somewhat reduced
#define POWER_DIM1_MS 90000UL   // screen dimmed
#define POWER_DIM2_MS 300000UL  // screen almost off

enum DimStage : uint8_t { DIM_AWAKE = 0, DIM_LOW = 1, DIM_OFF = 2 };

struct PowerCtx {
  uint32_t idleMs;  // ms without interaction
  bool screenOff;   // turned off with the PWR button
  bool sleeping;    // the pet is sleeping
  bool gameOpen;    // minigame or punching bag: physics tuned to 85 ms per frame
  bool usb;         // alimentacion externa
  bool charging;
  int batPct;       // 0-100, -1 if there is no battery
  uint8_t userDim;  // brightness level chosen in settings: 0 = high (as always), 1 = medium, 2 = low
};

// settings brightness levels (#34): percentage applied to all brightnesses below
#define BRIGHT_LEVELS 3
inline uint8_t userBrightPct(uint8_t userDim) { return userDim == 1 ? 60 : userDim >= 2 ? 30 : 100; }

// ms since `last`, without overflow if `last` is later than `now` (a touch handled after
// reading the clock at the start of the loop): it was taken as 49 days idle and the panel
// dropped to brightness 8 for an instant on every touch
inline uint32_t idleSince(uint32_t now, uint32_t last) {
  int32_t d = (int32_t)(now - last);
  return d < 0 && d > -1000
             ? 0
             : now -
                   last;  // only a lead of a few ms counts as "now"; 25 days without a touch is still 25 days
}

inline uint8_t dimStageFor(uint32_t idleMs) {
  return idleMs > POWER_DIM2_MS ? DIM_OFF : idleMs > POWER_DIM1_MS ? DIM_LOW : DIM_AWAKE;
}

// low battery: saves more (only if it really depends on the battery)
inline bool batteryLow(const PowerCtx &c) { return c.batPct >= 0 && c.batPct < 20 && !c.charging && !c.usb; }
inline bool batteryCritical(const PowerCtx &c) {
  return c.batPct >= 0 && c.batPct < 10 && !c.charging && !c.usb;
}

#ifndef BRIGHTNESS_FLOOR
#define BRIGHTNESS_FLOOR 0
#endif

// brightness without floor: the usual one, capped when the battery is low and scaled by
// the level chosen in settings (for a given dimming step and sleep state)
inline uint8_t brightnessBase(const PowerCtx &c, uint8_t stage, bool sleeping) {
  uint8_t t = sleeping ? 25 : (c.usb ? 180 : 145);
  if (stage == DIM_LOW)
    t = sleeping ? 10 : 60;
  else if (stage == DIM_OFF)
    t = 8;
  if (batteryCritical(c) && t > 60)
    t = 60;
  else if (batteryLow(c) && t > 100)
    t = 100;
  if (c.userDim) {  // the chosen level scales everything, but not below 2 (0 would be screen off)
    t = (uint8_t)((uint16_t)t * userBrightPct(c.userDim) / 100);
    if (t < 2) t = 2;
  }
  return t;
}

// panel brightness (0-255); off is still 0. The floor only raises the sleeping or
// dimmed screen, capped at the awake brightness of that same settings level and battery
inline uint8_t brightnessForFloor(const PowerCtx &c, uint8_t floor) {
  if (c.screenOff) return 0;
  uint8_t stage = dimStageFor(c.idleMs);
  uint8_t t = brightnessBase(c, stage, c.sleeping);
  if (floor > 0 && (c.sleeping || stage != DIM_AWAKE)) {
    uint8_t awake = brightnessBase(c, DIM_AWAKE, false);
    if (floor > awake) floor = awake;
    if (t < floor) t = floor;
  }
  return t;
}
inline uint8_t brightnessFor(const PowerCtx &c) { return brightnessForFloor(c, BRIGHTNESS_FLOOR); }

// ms between frames; 0 = not drawn (screen off). Each frame costs a full render
// and the canvas flush over QSPI, and the panel only changes if it is redrawn.
inline uint32_t frameIntervalMs(const PowerCtx &c) {
  if (c.screenOff) return 0;
  if (c.gameOpen) return 85;  // the game rules: its physics is tuned to this period
  uint32_t ms;
  uint8_t stage = dimStageFor(c.idleMs);
  if (stage == DIM_OFF)
    ms = 1000;
  else if (c.sleeping && c.idleMs > POWER_CALM_MS)
    ms = 500;  // asleep and untouched: almost nothing moves
  else if (stage == DIM_LOW)
    ms = 250;
  else
    ms = c.idleMs > POWER_CALM_MS ? 150 : 100;
  if (batteryLow(c)) ms *= 2;
  return ms;
}

// the speaker amplifier draws power at idle: it is only kept on while
// someone may be playing
inline bool amplifierWanted(const PowerCtx &c) {
  return !c.screenOff && !c.sleeping && dimStageFor(c.idleMs) == DIM_AWAKE;
}

// main loop pause in a pass that does not draw
inline uint32_t idleDelayMs(const PowerCtx &c) { return c.screenOff ? 20 : 1; }

// with the screen off, or almost off (5 min without touch), and no USB, the CPU sleeps
// (light
// sleep) between frames and polls; with USB it does not: the SD card serial port would be
// lost
inline bool lightSleepAllowed(const PowerCtx &c) {
  return !c.usb && (c.screenOff || dimStageFor(c.idleMs) == DIM_OFF);
}
#define POWER_SLEEP_MS 200  // duration of each sleep; a touch wakes it earlier

// how often the battery is read over I2C
inline uint32_t powerCacheMs(const PowerCtx &c) {
  return (c.screenOff || dimStageFor(c.idleMs) == DIM_OFF) ? 10000 : 2000;
}
