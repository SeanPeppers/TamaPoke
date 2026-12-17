#pragma once
#include <stdint.h>
#include "Wire.h"

struct TouchPoint {
  int16_t x, y;
};
struct TouchPoints {
  bool pressed = false;
  TouchPoint point = {};
  bool hasPoints() const { return pressed; }
  const TouchPoint &getPoint(int) const { return point; }
};
// The mouse as a finger.
struct TouchDrvCST92xx {
  void setPins(int, int) {}
  bool begin(HostWire &, int, int, int) { return true; }
  void reset() {}
  void sleep() {}
  void setMaxCoordinates(int, int) {}
  void setMirrorXY(bool, bool) {}
  const TouchPoints &getTouchPoints();
};
