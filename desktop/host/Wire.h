#pragma once
#include <stddef.h>
#include <stdint.h>

// The only thing on this bus is the touch chip, and only the training screen reads it here.
struct HostWire {
  void begin(int, int) {}
  void setTimeOut(int) {}
  void setTimeout(int) {}
  void beginTransmission(int) {}
  void write(int) {}
  int endTransmission() { return 0; }
  size_t requestFrom(uint8_t, size_t n) { return n; }
  size_t readBytes(uint8_t *out, size_t n);  // a report from the CST9217, made from the mouse
};
extern HostWire Wire;
