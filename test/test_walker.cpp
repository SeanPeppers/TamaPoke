// The Pokemon at the bottom of the computer's screen and its notifications (desktop/).
#include <stdlib.h>
#include "framework.h"
#include "../desktop/alerts.h"
#include "../desktop/walker.h"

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

TEST(walker, rejects_a_broken_sprite) {
  PmdMon mon;
  CHECK(!mon.parse((uint8_t *)calloc(1, 20), 20));
  Walker w(1);
  CHECK(!w.set(std::unique_ptr<PmdMon>(new PmdMon)));
}

TEST(walker, keeps_its_place_when_it_evolves_or_changes_size) {
  Walker w(1);
  CHECK(w.set(block()));
  w.resize(900, 2);
  w.step(10);
  w.hold(400, 0);
  w.drop();
  CHECK(w.set(block()));
  CHECK_EQ(w.centre(), 400);
  w.resize(900, 4);
  CHECK_EQ(w.centre(), 400);
}

TEST(walker, stays_on_the_screen_and_paints_only_its_bounds) {
  Walker w(7);
  CHECK(w.set(block()));
  w.resize(60, 3);
  w.step(0);
  const int H = w.height();
  std::vector<uint32_t> px((size_t)w.width() * H);
  bool moved = false;
  int startX = w.bounds(H).x;
  for (uint32_t t = 0; t < 300000; t += 50) {
    w.step(t);
    Rect b = w.bounds(H);
    moved |= b.x != startX;
    CHECK(b.x >= 0 && b.x + b.w <= w.width() && b.y >= 0 && b.y + b.h == H);
    if (t % 5000) continue;
    std::fill(px.begin(), px.end(), 0);
    w.draw({px.data(), w.width(), H}, H);
    for (int y = 0; y < H; y++)
      for (int x = 0; x < w.width(); x++)
        CHECK_EQ(px[(size_t)y * w.width() + x], b.contains(x, y) ? 0xFFFF0000u : 0u);
  }
  CHECK(moved);
}

TEST(walker, shows_a_sign_inside_of_what_it_says_it_paints) {
  Walker w(3);
  CHECK(w.set(block()));
  w.resize(200, 2);
  w.step(1000);
  w.setCalling(true);
  CHECK(w.step(1010));
  const int H = w.height();
  std::vector<uint32_t> px((size_t)w.width() * H);
  w.draw({px.data(), w.width(), H}, H);
  bool sign = false;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < w.width(); x++) {
      if (!px[(size_t)y * w.width() + x]) continue;
      CHECK(w.painted(H).contains(x, y));
      sign |= y < w.bounds(H).y;
    }
  CHECK(sign);
}

TEST(walker, asleep_means_no_walking) {
  Walker w(5);
  CHECK(w.set(block()));
  w.resize(400, 2);
  w.setAsleep(true);
  w.step(50);
  int x = w.centre();
  for (uint32_t t = 100; t < 200000; t += 50) w.step(t);
  CHECK_EQ(w.centre(), x);
}

TEST(walker, a_smaller_screen_keeps_it_inside) {
  Walker w(5);
  CHECK(w.set(block()));
  w.resize(1000, 1);
  w.resize(50, 4);
  w.step(50);
  Rect b = w.bounds(w.height());
  CHECK(b.x >= 0 && b.x + b.w <= 50);
}

TEST(walker, falls_back_to_the_ground_when_dropped) {
  Walker w(5);
  CHECK(w.set(block()));
  w.resize(400, 2);
  w.step(50);
  w.hold(100, 300);
  w.step(100);
  CHECK(w.inTheAir());
  CHECK_EQ(w.centre(), 100);
  Rect b = w.bounds(500);
  CHECK_EQ(b.y + b.h, 200);
  w.step(5000);  // it stays in the hand
  CHECK_EQ(w.lift(), 300);
  w.drop();
  for (uint32_t t = 5020; t < 7000; t += 20) w.step(t);
  CHECK(!w.inTheAir());
  CHECK_EQ(w.lift(), 0);
}

TEST(walker, takes_no_clicks_while_hidden) {
  Walker w(5);
  CHECK(w.set(block()));
  w.resize(200, 2);
  w.step(50);
  w.setHidden(true);
  CHECK(w.step(51));
  CHECK_EQ(w.bounds(w.height()).w, 0);
  CHECK_EQ(w.painted(w.height()).w, 0);
}

TEST(alerts, once_for_each_need_and_again_after_an_hour) {
  const uint32_t MIN = 60000;
  Alerts a;
  CHECK(!a.due("", 0));
  CHECK(a.due("is hungry", MIN));
  CHECK(!a.due("is hungry", 2 * MIN));
  CHECK(!a.due("is sad", 3 * MIN));  // too soon after the other
  CHECK(a.due("is sad", 7 * MIN));
  CHECK(!a.due("", 20 * MIN));
  CHECK(!a.due("is sad", 66 * MIN));
  CHECK(a.due("is sad", 67 * MIN));
}
