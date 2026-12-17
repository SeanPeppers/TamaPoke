#include "walker.h"
#include <algorithm>

namespace {
const float WALK_SPEED = 14;  // sprite pixels a second
const float GRAVITY = 700;    // sprite pixels a second, each second
const int SIGN_W = 7, SIGN_H = 6, SIGN_ROOM = SIGN_H + 3;
const char *const CALL[SIGN_H] = {"..###..", "..###..", "..###..", "...#...", ".......", "...#..."};
const uint32_t CALL_ARGB = 0xFFFFC830;

bool isWalk(uint8_t act) { return act == PMD_WALKL || act == PMD_WALKR; }
}  // namespace

uint32_t argbFrom565(uint16_t c) {
  uint32_t r = c >> 11, g = (c >> 5) & 63, b = c & 31;
  return 0xFF000000u | (r * 255 / 31) << 16 | (g * 255 / 63) << 8 | b * 255 / 31;
}

void Picture::fill(Rect r, uint32_t colour) const {
  int left = std::max(r.x, 0), right = std::min(r.x + r.w, w);
  for (int y = std::max(r.y, 0); y < std::min(r.y + r.h, h); y++)
    for (int x = left; x < right; x++) px[(size_t)y * w + x] = colour;
}

bool Walker::set(std::unique_ptr<PmdMon> mon) {
  if (!mon || !mon->has(PMD_IDLE)) return false;
  mon_ = std::move(mon);
  act_ = PMD_IDLE;
  until_ = now_;
  rows_ = 0;
  for (const PmdAct &a : mon_->acts) rows_ = std::max(rows_, a.base + SIGN_ROOM);
  lastLook_ = 0;
  return true;
}

void Walker::resize(int width, int zoom) {
  float before = x_ * (float)zoom_;
  width_ = width;
  zoom_ = std::max(1, zoom);
  int columns = width_ / zoom_;
  x_ = x_ < 0 ? (float)(columns / 10 + roll(std::max(1, columns * 8 / 10))) : before / (float)zoom_;
  lastLook_ = 0;
}

void Walker::start(uint8_t act, uint32_t ms) {
  act_ = mon_->has(act) ? act : (uint8_t)PMD_IDLE;
  actT0_ = now_;
  until_ = now_ + ms;
}

void Walker::setAsleep(bool asleep) {
  if (asleep_ == asleep) return;
  asleep_ = asleep;
  until_ = now_;
}

void Walker::choose() {
  int r = roll(100);
  if (asleep_)
    start(PMD_SLEEP, 60000);
  else if (r < 45)
    start(roll(2) ? PMD_WALKL : PMD_WALKR, 2500 + roll(6000));
  else if (r < 85)
    start(PMD_IDLE, 2000 + roll(4000));
  else {
    static const uint8_t FUN[] = {PMD_POSE, PMD_NOD, PMD_HOP, PMD_SIT};
    start(FUN[roll(4)], 0);
    until_ = now_ + pmdActTotalMs(pose()) * 2;
  }
}

bool Walker::step(uint32_t now) {
  // After the computer sleeps, it carries on from where it was.
  float dt = (float)std::min<uint32_t>(now - now_, 200) / 1000;
  now_ = now;
  if (inTheAir()) {
    if (isWalk(act_)) start(PMD_IDLE, 0);
    if (!held_) {
      fallSpeed_ += GRAVITY * dt;
      lift_ = std::max(0.0f, lift_ - fallSpeed_ * dt);
    }
    if (!inTheAir() || held_) fallSpeed_ = 0;
  } else if ((int32_t)(now_ - until_) >= 0) {
    choose();
  }
  if (isWalk(act_)) x_ += (act_ == PMD_WALKL ? -1 : 1) * WALK_SPEED * dt;
  float half = pose().w / 2.0f, right = (float)width_ / (float)zoom_ - half;
  if (right < half) {
    x_ = half;  // it does not fit
  } else if (x_ < half || x_ > right) {
    x_ = std::max(half, std::min(x_, right));
    if (isWalk(act_)) start(act_ == PMD_WALKL ? PMD_WALKR : PMD_WALKL, 2500 + roll(6000));
  }

  uint64_t look = 1469598103934665603ull;
  for (int v :
       {centre(), lift(), (int)act_, (int)pmdFrameAt(pose(), now_ - actT0_, true), (int)hidden_, (int)calls_})
    look = (look ^ (uint32_t)v) * 1099511628211ull;
  bool changed = look != lastLook_;
  lastLook_ = look;
  return changed;
}

const uint8_t *Walker::frame() const {
  const PmdAct &a = pose();
  return a.data + (size_t)pmdFrameAt(a, now_ - actT0_, true) * a.w * a.h;
}

Rect Walker::canvas(int ground) const {
  const PmdAct &a = pose();
  return {centre() - a.w * zoom_ / 2, ground - a.base * zoom_ - lift(), a.w * zoom_, a.base * zoom_};
}

// Without the empty edges of the canvas, which would steal clicks from the window below.
Rect Walker::bounds(int ground) const {
  const PmdAct &a = pose();
  const uint8_t *px = frame();
  int left = a.w, right = 0, top = a.base, bottom = 0;
  for (int r = 0; r < a.base; r++)
    for (int c = 0; c < a.w; c++)
      if (px[r * a.w + c] != 0xFF) {
        left = std::min(left, c);
        right = std::max(right, c + 1);
        top = std::min(top, r);
        bottom = r + 1;
      }
  Rect b = canvas(ground);
  if (hidden_ || right == 0) return {b.x, b.y, 0, 0};
  return {b.x + left * zoom_, b.y + top * zoom_, (right - left) * zoom_, (bottom - top) * zoom_};
}

Rect Walker::painted(int ground) const {
  Rect b = canvas(ground);
  if (hidden_) return {b.x, b.y, 0, 0};
  return {b.x - SIGN_W * zoom_, b.y - SIGN_ROOM * zoom_, b.w + 2 * SIGN_W * zoom_, b.h + SIGN_ROOM * zoom_};
}

void Walker::hold(int x, int lift) {
  held_ = true;
  x_ = (float)x / (float)zoom_;
  lift_ = std::max(0.0f, (float)lift / (float)zoom_);
}

void Walker::draw(const Picture &to, int ground) const {
  if (hidden_) return;
  const PmdAct &a = pose();
  const uint8_t *art = frame();
  Rect b = canvas(ground);
  for (int r = 0; r < a.base; r++)
    for (int c = 0; c < a.w; c++) {
      uint8_t k = art[r * a.w + c];
      if (k != 0xFF) to.fill({b.x + c * zoom_, b.y + r * zoom_, zoom_, zoom_}, argbFrom565(mon_->pal[k]));
    }
  if (!calls_) return;
  int top = bounds(ground).y - (SIGN_H + 1) * zoom_;
  for (int r = 0; r < SIGN_H; r++)
    for (int c = 0; c < SIGN_W; c++)
      if (CALL[r][c] == '#')
        to.fill({b.x + b.w / 2 + (c - SIGN_W / 2) * zoom_, top + r * zoom_, zoom_, zoom_}, CALL_ARGB);
}
