// The Pokemon that walk along the bottom of the computer's screen (desktop/strip.cpp).
#include <stdlib.h>
#include "framework.h"
#include "../desktop/strip.h"

// A 6x5 sprite with an empty border of one pixel, for standing and walking.
static std::unique_ptr<PmdMon> block() {
  std::vector<uint8_t> f = {'T', 'P', 'K', '2', 3, 1, 0, 0x00, 0xF8};  // one colour: red
  for (uint8_t act : {PMD_IDLE, PMD_WALKL, PMD_WALKR}) {
    f.insert(f.end(), {act, 6, 5, 1, 100, 0});
    for (int r = 0; r < 5; r++)
      for (int c = 0; c < 6; c++) f.push_back(r > 0 && r < 4 && c > 0 && c < 5 ? 0 : 0xFF);
  }
  uint8_t *data = (uint8_t *)malloc(f.size());
  memcpy(data, f.data(), f.size());
  std::unique_ptr<PmdMon> mon(new PmdMon);
  CHECK(mon->parse(data, (uint32_t)f.size()));
  return mon;
}

TEST(strip, rejects_a_broken_sprite) {
  PmdMon mon;
  CHECK(!mon.parse((uint8_t *)calloc(1, 20), 20));
  Strip s(1);
  CHECK(!s.set(0, std::unique_ptr<PmdMon>(new PmdMon)));
  CHECK(!s.set(3, block()));  // only the next free place
  CHECK_EQ((int)s.count(), 0);
}

TEST(strip, the_team_can_grow_change_and_shrink) {
  Strip s(1);
  s.resize(900, 2);
  CHECK(s.set(0, block()));
  CHECK(s.set(1, block()));
  int x = s.bounds()[0].x;
  CHECK(s.set(0, block()));  // another species, in the same spot
  CHECK_EQ(s.bounds()[0].x, x);
  s.keepOnly(1);
  CHECK_EQ((int)s.count(), 1);
}

TEST(strip, stays_on_the_screen_and_paints_only_its_bounds) {
  Strip s(7);
  CHECK(s.set(0, block()));
  s.resize(60, 3);
  s.step(0);
  std::vector<uint32_t> px((size_t)s.width() * s.height());
  bool moved = false;
  int startX = s.bounds()[0].x;
  for (uint32_t t = 0; t < 300000; t += 50) {
    s.step(t);
    Rect b = s.bounds()[0];
    moved |= b.x != startX;
    CHECK(b.x >= 0 && b.x + b.w <= s.width() && b.y >= 0 && b.y + b.h == s.height());
    if (t % 5000) continue;
    std::fill(px.begin(), px.end(), 0);
    s.draw({px.data(), s.width(), s.height()}, 0);
    for (int y = 0; y < s.height(); y++)
      for (int x = 0; x < s.width(); x++)
        CHECK_EQ(px[(size_t)y * s.width() + x], b.contains(x, y) ? 0xFFFF0000u : 0u);
  }
  CHECK(moved);
}

TEST(strip, finds_the_pokemon_and_shows_signs_over_it) {
  Strip s(3);
  CHECK(s.set(0, block()));
  s.resize(200, 2);
  s.step(1000);
  auto somethingAbove = [&s] {
    std::vector<uint32_t> px((size_t)s.width() * s.height());
    s.draw({px.data(), s.width(), s.height()}, 0);
    bool any = false;
    for (int i = 0; i < s.width() * s.bounds()[0].y; i++) any |= px[i] != 0;
    return any;
  };
  Rect b = s.bounds()[0];
  CHECK_EQ(s.find(b.x - 1, b.y), -1);
  CHECK_EQ(s.find(b.x, b.y), 0);
  CHECK(!somethingAbove());
  s.setCalling(0, true);
  CHECK(s.step(1010));
  CHECK(somethingAbove());
  s.setCalling(0, false);
  s.pet(0);
  CHECK(s.step(1020));
  CHECK(somethingAbove());
}

TEST(strip, asleep_means_no_walking) {
  Strip s(5);
  CHECK(s.set(0, block()));
  s.resize(400, 2);
  s.setAsleep(0, true);
  s.step(50);
  int x = s.bounds()[0].x;
  for (uint32_t t = 100; t < 200000; t += 50) s.step(t);
  CHECK_EQ(s.bounds()[0].x, x);
}

TEST(strip, a_larger_screen_scale_keeps_them_inside) {
  Strip s(5);
  CHECK(s.set(0, block()));
  s.resize(1000, 1);
  s.resize(200, 4);
  s.step(50);
  Rect b = s.bounds()[0];
  CHECK(b.x >= 0 && b.x + b.w <= 200);
}
