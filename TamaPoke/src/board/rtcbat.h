#pragma once
#include <Arduino.h>

// RTC PCF85063: time persists while the board has power.
// 1.75C (BOARD_AMOLED_175C): no PCF85063, software clock (time()/settimeofday).
bool rtcBegin();
uint32_t rtcEpoch();  // unix seconds; 0 if the RTC is not valid
void rtcSetEpoch(uint32_t e);

// Compile-date floor used by NTP and BLE: __DATE__/__TIME__ treated as UTC,
// minus two days so a TZ skew cannot reject a valid stamp. An epoch at or
// above this is "real" (the 2026-01-01 boot seed is below it).
uint32_t rtcCompileFloorEpoch();
bool rtcEpochIsPlausible(uint32_t e);
// Civil date-time as UTC Unix seconds (Howard Hinnant days_from_civil).
uint32_t rtcCivilToEpoch(int year, int mon, int day, int hour, int min, int sec);

// PMU AXP2101: battery state
bool batBegin();
void pmuEnablePanel();           // turns on BLDO1 (OLED VDD 3.3V); call before gfx->begin()
void batSetPollMs(uint32_t ms);  // how often the PMU is read over I2C (lengthened while the screen is off)
int batPercent();                // 0-100, -1 if no battery is connected
bool batCharging();
int batMillivolts();       // battery voltage in mV, 0 if no reading
bool batShouldShutdown();  // discharged to the safe limit (batcurve.h): save and power off
void batPowerOff();        // physical power-off of the PMU
bool usbPresent();
bool usbPresentNow();  // uncached (one I2C read): to decide whether it is safe to sleep

// AXP2101 PWR button: long press 4s = physical power-off (RTC stays alive);
// the firmware captures the short press (screen on/off)
void pwrSetup();
bool pwrShortPressed();  // poll in the loop (1.75C: always false, triple press in screenlock.h)
