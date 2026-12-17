#include "strip.h"
#include <algorithm>

namespace {
const float WALK_SPEED = 14;  // sprite pixels a second
const uint32_t HEART_MS = 1400;
const int SIGN_W = 7, SIGN_H = 6, SIGN_ROOM = SIGN_H + 3;
const char *const HEART[SIGN_H] = {".##.##.", "#######", "#######", ".#####.", "..###..", "...#..."};
const char *const CALL[SIGN_H] = {"..###..", "..###..", "..###..", "...#...", ".......", "...#..."};
const uint32_t HEART_ARGB = 0xFFE84860, CALL_ARGB = 0xFFFFC830;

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

bool Strip::set(size_t i, std::unique_ptr<PmdMon> mon) {
  if (!mon || !mon->has(PMD_IDLE) || i > walkers_.size()) return false;
  if (i == walkers_.size()) walkers_.push_back(std::make_unique<Walker>());
  Walker &w = *walkers_[i];
  if (w.mon) w.mon->unload();
  w.mon = std::move(mon);
  w.act = PMD_IDLE;
  w.until = now_;
  rows_ = 0;
  for (auto &p : walkers_)
    for (const PmdAct &a : p->mon->acts) rows_ = std::max(rows_, a.base + SIGN_ROOM);
  place();
  return true;
}

void Strip::keepOnly(size_t n) {
  if (n < walkers_.size()) walkers_.resize(n);
}

// New ones appear anywhere; they spread out by walking.
void Strip::place() {
  if (!width_) return;
  int columns = width_ / zoom_;
  for (auto &w : walkers_)
    if (w->x < 0) w->x = (float)(columns / 10 + roll(std::max(1, columns * 8 / 10)));
}

void Strip::resize(int width, int zoom) {
  width_ = width;
  zoom_ = std::max(1, zoom);
  place();
  lastLook_ = 0;
}

void Strip::start(Walker &w, uint8_t act, uint32_t ms) {
  w.act = w.mon->has(act) ? act : (uint8_t)PMD_IDLE;
  w.actT0 = now_;
  w.until = now_ + ms;
}

void Strip::setAsleep(size_t i, bool asleep) {
  Walker &w = *walkers_[i];
  if (w.asleep == asleep) return;
  w.asleep = asleep;
  w.until = now_;
}

void Strip::choose(Walker &w) {
  int r = roll(100);
  if (w.asleep)
    start(w, PMD_SLEEP, 60000);
  else if (r < 45)
    start(w, roll(2) ? PMD_WALKL : PMD_WALKR, 2500 + roll(6000));
  else if (r < 85)
    start(w, PMD_IDLE, 2000 + roll(4000));
  else {
    static const uint8_t FUN[] = {PMD_POSE, PMD_NOD, PMD_HOP, PMD_SIT};
    start(w, FUN[roll(4)], 0);
    w.until = now_ + pmdActTotalMs(w.mon->acts[w.act]) * 2;
  }
}

bool Strip::step(uint32_t now) {
  // After the computer sleeps, they carry on from where they were.
  float dt = (float)std::min<uint32_t>(now - now_, 200) / 1000;
  now_ = now;
  uint64_t look = 1469598103934665603ull;
  auto mix = [&look](uint64_t v) { look = (look ^ v) * 1099511628211ull; };
  for (auto &p : walkers_) {
    Walker &w = *p;
    if ((int32_t)(now_ - w.until) >= 0) choose(w);
    if (isWalk(w.act)) w.x += (w.act == PMD_WALKL ? -1 : 1) * WALK_SPEED * dt;
    float half = w.mon->acts[w.act].w / 2.0f, right = (float)width_ / (float)zoom_ - half;
    if (right < half) {
      w.x = half;  // it does not fit
    } else if (w.x < half || w.x > right) {
      w.x = std::max(half, std::min(w.x, right));
      if (isWalk(w.act)) start(w, w.act == PMD_WALKL ? PMD_WALKR : PMD_WALKL, 2500 + roll(6000));
    }
    mix((uint64_t)(int)(w.x * (float)zoom_));
    mix(w.act);
    mix(pmdFrameAt(w.mon->acts[w.act], now_ - w.actT0, true));
    mix(now_ < w.heartUntil ? 1 : w.calls ? 2 : 0);
    mix((uint64_t)(uintptr_t)w.mon.get());
  }
  bool changed = look != lastLook_;
  lastLook_ = look;
  return changed;
}

const uint8_t *Strip::frame(const Walker &w) const {
  const PmdAct &a = w.mon->acts[w.act];
  return a.data + (size_t)pmdFrameAt(a, now_ - w.actT0, true) * a.w * a.h;
}

Rect Strip::canvas(const Walker &w) const {
  const PmdAct &a = w.mon->acts[w.act];
  return {(int)(w.x * (float)zoom_) - a.w * zoom_ / 2, (rows_ - a.base) * zoom_, a.w * zoom_, a.base * zoom_};
}

// Without the empty edges of the canvas, which would steal clicks from the window below.
Rect Strip::visible(const Walker &w) const {
  const PmdAct &a = w.mon->acts[w.act];
  const uint8_t *px = frame(w);
  int left = a.w, right = 0, top = a.base, bottom = 0;
  for (int r = 0; r < a.base; r++)
    for (int c = 0; c < a.w; c++)
      if (px[r * a.w + c] != 0xFF) {
        left = std::min(left, c);
        right = std::max(right, c + 1);
        top = std::min(top, r);
        bottom = r + 1;
      }
  Rect b = canvas(w);
  if (right == 0) return {b.x, b.y, 0, 0};
  return {b.x + left * zoom_, b.y + top * zoom_, (right - left) * zoom_, (bottom - top) * zoom_};
}

std::vector<Rect> Strip::bounds() const {
  std::vector<Rect> r;
  for (auto &w : walkers_) r.push_back(visible(*w));
  return r;
}

void Strip::draw(const Picture &to, int top) const {
  for (size_t i = walkers_.size(); i-- > 0;) {  // the first one, your pet, goes in front
    const Walker &w = *walkers_[i];
    const PmdAct &a = w.mon->acts[w.act];
    const uint8_t *art = frame(w);
    Rect b = canvas(w);
    for (int r = 0; r < a.base; r++)
      for (int c = 0; c < a.w; c++) {
        uint8_t k = art[r * a.w + c];
        if (k != 0xFF)
          to.fill({b.x + c * zoom_, top + b.y + r * zoom_, zoom_, zoom_}, argbFrom565(w.mon->pal[k]));
      }
    bool heart = now_ < w.heartUntil;
    if (!heart && !w.calls) continue;
    int signTop = top + visible(w).y - (SIGN_H + 1) * zoom_;
    for (int r = 0; r < SIGN_H; r++)
      for (int c = 0; c < SIGN_W; c++)
        if ((heart ? HEART : CALL)[r][c] == '#')
          to.fill({b.x + b.w / 2 + (c - SIGN_W / 2) * zoom_, signTop + r * zoom_, zoom_, zoom_},
                  heart ? HEART_ARGB : CALL_ARGB);
  }
}

int Strip::find(int px, int py) const {
  for (size_t i = 0; i < walkers_.size(); i++)
    if (visible(*walkers_[i]).contains(px, py)) return (int)i;
  return -1;
}

void Strip::pet(size_t i) {
  Walker &w = *walkers_[i];
  if (!w.asleep) start(w, w.mon->has(PMD_HOP) ? PMD_HOP : PMD_POSE, HEART_MS);
  w.heartUntil = now_ + HEART_MS;
}
