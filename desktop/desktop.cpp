#include "desktop.h"
#include <math.h>
#include <stdlib.h>
#include <algorithm>
#include "../species.h"

namespace {
const int RING = 5;  // dark edge around the game's round screen
const uint32_t RING_ARGB = 0xFF20242F;
const int GAP = 4;  // between the game and the Pokemon

// The egg is a drawing made of letters; this turns it into a sprite with one action.
std::unique_ptr<PmdMon> eggSprite() {
  std::vector<uint16_t> colours;
  std::vector<uint8_t> pixels;
  for (int r = 0; r < SPRITE_H; r++)
    for (int c = 0; c < SPRITE_W; c++) {
      char ch = SPR_EGG[r][c];
      if (ch == '.') {
        pixels.push_back(0xFF);
        continue;
      }
      auto at = std::find(colours.begin(), colours.end(), spriteColor(ch));
      pixels.push_back((uint8_t)(at - colours.begin()));
      if (at == colours.end()) colours.push_back(spriteColor(ch));
    }
  std::vector<uint8_t> file = {'T', 'P', 'K', '2', 1, (uint8_t)colours.size(), 0};
  for (uint16_t c : colours) file.insert(file.end(), {(uint8_t)c, (uint8_t)(c >> 8)});
  file.insert(file.end(), {PMD_IDLE, SPRITE_W, SPRITE_H, 1, 100, 0});
  file.insert(file.end(), pixels.begin(), pixels.end());
  uint8_t *data = (uint8_t *)malloc(file.size());
  auto mon = std::make_unique<PmdMon>();
  if (!data) return nullptr;
  std::copy(file.begin(), file.end(), data);
  return mon->parse(data, (uint32_t)file.size()) ? std::move(mon) : nullptr;
}

std::unique_ptr<PmdMon> sprite(const TeamMember &m) {
  if (m.dex < 1) return eggSprite();
  auto mon = std::make_unique<PmdMon>();
  return mon->load((uint16_t)m.dex, m.shiny) ? std::move(mon) : eggSprite();
}
}  // namespace

bool Desktop::begin() {
  if (!hostLoadSave()) return false;
  gameBegin();
  updateTeam();
  if (gameIsNew())
    setOpen(true, -1);
  else
    gameSetOpen(false);
  return strip_.count() > 0;
}

void Desktop::end() {
  gameSetOpen(false);
  hostSaveFlush();
}

void Desktop::updateTeam() {
  std::vector<TeamMember> now = gameTeam();
  for (size_t i = 0; i < now.size(); i++)
    if (i >= team_.size() || !(now[i] == team_[i])) strip_.set(i, sprite(now[i]));
  strip_.keepOnly(now.size());
  team_ = now;
  if (!strip_.count()) return;
  strip_.setAsleep(0, gamePetAsleep());
  strip_.setCalling(0, !open_ && (gameIsNew() || gamePetNeedsYou()));
}

void Desktop::resize(int width, int zoom, int gameZoom) {
  strip_.resize(width, zoom);
  gameZoom_ = std::max(1, gameZoom);
}

int Desktop::panelSize() const { return (GAME_SIZE + 2 * RING) * gameZoom_; }
int Desktop::height() const { return strip_.height() + (open_ ? panelSize() + GAP : 0); }
Rect Desktop::panel() const {
  int middle = panelMiddle_ < 0 ? width() / 2 : panelMiddle_;
  return {std::max(0, std::min(middle - panelSize() / 2, width() - panelSize())), 0, panelSize(),
          panelSize()};
}

void Desktop::setOpen(bool open, int x) {
  if (touching_) release();
  open_ = open;
  panelMiddle_ = x;
  gameSetOpen(open);
  teamAt_ = 0;
}

bool Desktop::step(uint32_t now) {
  gameTick();
  hostSaveFlush();
  if (!teamAt_ || now - teamAt_ > 500) {
    teamAt_ = now | 1;
    updateTeam();
  }
  bool changed = strip_.step(now);
  if (open_ && gameFrames() != framesSeen_) changed = true;
  framesSeen_ = gameFrames();
  return changed;
}

void Desktop::draw(uint32_t *px) const {
  Picture to = {px, width(), height()};
  std::fill(px, px + (size_t)to.w * to.h, 0);
  strip_.draw(to, to.h - strip_.height());
  if (!open_) return;
  Rect p = panel();
  const uint16_t *game = gamePixels();
  const int middle = GAME_SIZE / 2 + RING;
  for (int y = 0; y < p.h / gameZoom_; y++)
    for (int x = 0; x < p.w / gameZoom_; x++) {
      int away = (x - middle) * (x - middle) + (y - middle) * (y - middle);
      if (away > middle * middle) continue;
      bool edge = away >= (middle - RING) * (middle - RING);
      uint32_t colour = edge ? RING_ARGB : argbFrom565(game[(y - RING) * GAME_SIZE + x - RING]);
      to.fill({p.x + x * gameZoom_, p.y + y * gameZoom_, gameZoom_, gameZoom_}, colour);
    }
}

std::vector<Rect> Desktop::solid() const {
  std::vector<Rect> all = strip_.bounds();
  int top = height() - strip_.height();
  for (Rect &r : all) r.y += top;
  if (open_) {  // the circle, in bands
    Rect p = panel();
    const int BAND = 12, radius = p.h / 2;
    for (int y = 0; y < p.h; y += BAND) {
      int dy = std::min(abs(y - radius), abs(y + BAND - radius));
      int half = (int)sqrt((double)(radius * radius - dy * dy));
      all.push_back({p.x + radius - half, p.y + y, half * 2, std::min(BAND, p.h - y)});
    }
  }
  return all;
}

void Desktop::touch(bool down, int x, int y) {
  Rect p = panel();
  hostTouch(down, (x - p.x) / gameZoom_ - RING, (y - p.y) / gameZoom_ - RING);
}

void Desktop::press(int x, int y) {
  if (open_ && panel().contains(x, y)) {
    touching_ = true;
    touch(true, x, y);
    return;
  }
  int i = strip_.find(x, y - (height() - strip_.height()));
  if (i == 0)
    setOpen(!open_, x);
  else if (i > 0)
    strip_.pet((size_t)i);
}

void Desktop::move(int x, int y) {
  if (touching_) touch(true, x, y);
}

void Desktop::release() {
  if (touching_) touch(false, 0, 0);
  touching_ = false;
}

void Desktop::rightClick(int x, int y) {
  if (open_ && panel().contains(x, y))
    setOpen(false, 0);
  else if (strip_.find(x, y - (height() - strip_.height())) >= 0)
    quit_ = true;
}
