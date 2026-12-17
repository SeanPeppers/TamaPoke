#pragma once
#include <Arduino.h>
#include "dex.h"

// Rules of the wild battle and catch game. Drawing and touch are in TamaPoke.ino.

#define TIMING_SWEEP_MS 1100  // time the marker takes to cross the bar once
#define BALLS_PER_WILD 3

// Position of the timing marker, 0..100, going back and forth.
static inline int timingPos(uint32_t elapsed, uint32_t sweepMs) {
  uint32_t t = elapsed % (2 * sweepMs);
  return (int)((t < sweepMs ? t : 2 * sweepMs - t) * 100 / sweepMs);
}

// 2 = perfect, 1 = good, 0 = weak
static inline uint8_t timingQuality(int pos) {
  int off = abs(pos - 50);
  return off <= 7 ? 2 : off <= 22 ? 1 : 0;
}

static inline int battleHp(uint8_t baseHp) { return 60 + baseHp / 2; }

// The stat ratio is limited so that a weak pet can still win and a strong one still has to play.
static inline int battleDamage(int base, uint16_t atk, uint16_t def) {
  int pct = def ? (int)atk * 100 / def : 200;
  pct = pct < 60 ? 60 : pct > 180 ? 180 : pct;
  int d = base * pct / 100;
  return d < 1 ? 1 : d;
}
static inline int attackDamage(uint8_t quality, uint16_t atk, uint16_t def) {
  static const uint8_t BASE[3] = { 14, 26, 38 };
  return battleDamage(BASE[quality], atk, def);
}
// A perfect dodge takes no damage.
static inline int dodgeDamage(uint8_t quality, uint16_t atk, uint16_t def) {
  static const uint8_t BASE[3] = { 24, 11, 0 };
  return quality == 2 ? 0 : battleDamage(BASE[quality], atk, def);
}

// Chance (%) that a ball which hit the Pokemon holds. offset: distance to its centre, 0..60 px.
static inline int catchChance(uint8_t rarity, int offset) {
  int base = rarity == R_LEGENDARIO ? 25 : rarity == R_RARO ? 45 : rarity == R_EVO ? 55 : 70;
  int bonus = 25 - offset * 25 / 60;
  return base + (bonus > 0 ? bonus : 0);
}
