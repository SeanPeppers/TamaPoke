#pragma once
// The real graphics library draws into memory; only the screen at the end is replaced.
#include "Arduino_GFX.h"
#include "canvas/Arduino_Canvas.h"

struct Arduino_ESP32QSPI {
  Arduino_ESP32QSPI(int, int, int, int, int, int) {}
};
#define Arduino_DataBus Arduino_ESP32QSPI

struct Arduino_CO5300 : Arduino_G {
  Arduino_CO5300(Arduino_DataBus *, int, int, int w, int h, int, int, int, int) : Arduino_G(w, h) {}
  bool begin(int32_t) override { return true; }
  void drawBitmap(int16_t, int16_t, uint8_t *, int16_t, int16_t, uint16_t, uint16_t) override {}
  void drawIndexedBitmap(int16_t, int16_t, uint8_t *, uint16_t *, int16_t, int16_t, int16_t) override {}
  void draw3bitRGBBitmap(int16_t, int16_t, uint8_t *, int16_t, int16_t) override {}
  void draw16bitRGBBitmap(int16_t, int16_t, uint16_t *, int16_t, int16_t) override { frames++; }
  void draw24bitRGBBitmap(int16_t, int16_t, uint8_t *, int16_t, int16_t) override {}
  void setBrightness(uint8_t) {}
  void displayOn() {}
  void displayOff() {}
  uint32_t frames = 0;  // +1 each time the game shows a new picture
};
