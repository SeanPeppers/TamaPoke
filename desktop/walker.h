#pragma once
#include <stdint.h>
#include <memory>
#include <random>
#include "src/game/pmdmon.h"

// The Pokemon that walks along the bottom of the screen: what it does and how it looks.
// Nothing here depends on the system or on the game.

struct Rect {
  int x, y, w, h;
  bool contains(int px, int py) const { return px >= x && py >= y && px < x + w && py < y + h; }
};

// A picture with premultiplied ARGB pixels. Drawing outside of it is ignored.
struct Picture {
  uint32_t *px;
  int w, h;
  void fill(Rect r, uint32_t colour) const;
};

uint32_t argbFrom565(uint16_t c);

// Positions are in screen pixels. "ground" is the row where it stands, just below its feet.
class Walker {
 public:
  explicit Walker(uint32_t seed) : rng_(seed) {}
  bool set(std::unique_ptr<PmdMon> mon);          // who it is; false if it cannot be drawn
  bool ready() const { return mon_ != nullptr; }  // nothing else may be used before
  void setAsleep(bool asleep);
  void setCalling(bool calls) { calls_ = calls; }  // "!" over its head
  void setHidden(bool hidden) { hidden_ = hidden; }
  // Width of the screen (0 if not known yet), and how many pixels make one sprite pixel.
  void resize(int width, int zoom);

  bool step(uint32_t now);  // true if the picture changed and has to be drawn again
  void draw(const Picture &to, int ground) const;
  Rect bounds(int ground) const;   // what can be seen and clicked; empty if hidden
  Rect painted(int ground) const;  // the same, with room for the "!"

  // Picks it up: x is its centre and lift how far its feet are from the ground.
  void hold(int x, int lift);
  void drop() { held_ = false; }  // it falls
  bool inTheAir() const { return held_ || lift_ > 0; }
  int centre() const { return (int)(x_ * (float)zoom_); }
  int lift() const { return (int)(lift_ * (float)zoom_); }
  int width() const { return width_; }
  int height() const { return rows_ * zoom_; }  // of its tallest pose, with the "!"

 private:
  const PmdAct &pose() const { return mon_->acts[act_]; }
  const uint8_t *frame() const;
  Rect canvas(int ground) const;
  void choose();
  void start(uint8_t act, uint32_t ms);
  int roll(int n) { return (int)(rng_() % (unsigned)n); }

  std::unique_ptr<PmdMon> mon_;
  std::minstd_rand rng_;
  int width_ = 0, zoom_ = 1, rows_ = 0;
  float x_ = -1, lift_ = 0, fallSpeed_ = 0;  // in sprite pixels; x is -1 until it has a place
  uint8_t act_ = PMD_IDLE;
  uint32_t now_ = 0, actT0_ = 0, until_ = 0;
  bool asleep_ = false, calls_ = false, hidden_ = false, held_ = false;
  uint64_t lastLook_ = 0;
};
