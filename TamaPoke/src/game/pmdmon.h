#pragma once
#include <stdint.h>

// Animated sprites (TPK2). No board code here: the desktop strip uses it too.

// actions of the PMD sprites (TPK2 format)
enum : uint8_t {
  PMD_IDLE = 0,
  PMD_WALKL,
  PMD_WALKR,
  PMD_SLEEP,
  PMD_EAT,
  PMD_HURT,
  PMD_ATTACK,
  PMD_POSE,
  PMD_HOP,
  PMD_NOD,
  PMD_BREATH,
  PMD_SIT,
  PMD_NACTS
};

struct PmdAct {
  uint8_t w = 0, h = 0, frames = 0;
  uint8_t base = 0;  // row+1 of the lowest pixel (anchor by the feet, not the canvas)
  uint16_t ms[24] = {};
  const uint8_t *data = nullptr;  // frames * w * h in the blob
};

// multi-action PMD sprite loaded from SD into PSRAM
struct PmdMon {
  bool loaded = false;
  uint16_t palCount = 0;
  uint16_t pal[256] = {};
  uint8_t *blob = nullptr;
  PmdAct acts[PMD_NACTS] = {};

  PmdMon() = default;
  PmdMon(const PmdMon &) = delete;  // it owns blob
  PmdMon &operator=(const PmdMon &) = delete;
  ~PmdMon() { unload(); }
  bool load(uint16_t dexNum, bool shiny = false);  // board only, see sdmon.cpp
  bool parse(uint8_t *data, uint32_t size);        // takes ownership of data (from malloc)
  void unload();
  bool has(uint8_t a) const { return loaded && a < PMD_NACTS && acts[a].frames > 0; }
};

uint32_t pmdActTotalMs(const PmdAct &a);
uint8_t pmdFrameAt(const PmdAct &a, uint32_t t, bool loop);
