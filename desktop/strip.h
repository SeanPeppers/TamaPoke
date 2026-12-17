#pragma once
#include <stdint.h>
#include <memory>
#include <random>
#include <vector>
#include "../pmdmon.h"

// The Pokemon that walk along the bottom of the screen: what they do and how they look.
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

struct Walker {
  std::unique_ptr<PmdMon> mon;
  float x = -1;  // centre, in sprite pixels; -1 = not placed yet
  uint8_t act = PMD_IDLE;
  uint32_t actT0 = 0, until = 0, heartUntil = 0;
  bool asleep = false, calls = false;
  ~Walker() {
    if (mon) mon->unload();
  }
};

class Strip {
 public:
  explicit Strip(uint32_t seed) : rng_(seed) {}
  // Changes who walks in a place (the first free one is count()). False if it cannot be drawn.
  bool set(size_t i, std::unique_ptr<PmdMon> mon);
  void keepOnly(size_t n);
  size_t count() const { return walkers_.size(); }
  void setAsleep(size_t i, bool asleep);
  void setCalling(size_t i, bool calls) { walkers_[i]->calls = calls; }  // "!" over its head

  // Width in screen pixels (0 if not known yet), and how many of them make one sprite pixel.
  void resize(int width, int zoom);
  int width() const { return width_; }
  int height() const { return rows_ * zoom_; }
  // Moves everyone. True if the picture changed and has to be drawn again.
  bool step(uint32_t now);
  void draw(const Picture &to, int top) const;  // top: row where the strip starts
  std::vector<Rect> bounds() const;             // where each Pokemon is
  int find(int px, int py) const;               // which one is there, or -1
  void pet(size_t i);                           // it hops, with a heart

 private:
  const uint8_t *frame(const Walker &w) const;
  Rect canvas(const Walker &w) const;
  Rect visible(const Walker &w) const;
  void choose(Walker &w);
  void start(Walker &w, uint8_t act, uint32_t ms);
  void place();
  int roll(int n) { return (int)(rng_() % (unsigned)n); }

  std::vector<std::unique_ptr<Walker>> walkers_;
  std::minstd_rand rng_;
  int width_ = 0, zoom_ = 1, rows_ = 0;
  uint32_t now_ = 0;
  uint64_t lastLook_ = 0;
};
