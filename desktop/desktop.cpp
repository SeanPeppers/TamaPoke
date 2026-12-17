#include "desktop.h"
#include <math.h>
#include <stdlib.h>
#include <algorithm>
#include "src/game/species.h"
#include "platform.h"

namespace {
const int RING = 22;  // dark edge around the game's round screen, to move it
const uint32_t RING_ARGB = 0xFF20242F, RIM_ARGB = 0xFF444E70, CLOSE_ARGB = 0xFFE8503A,
               CROSS_ARGB = 0xFFFFFFFF;
const int BUTTON_RADIUS = 15;
const uint32_t HOLD_MS = 250;  // a longer press, or one that moves, is not a click
const int CLICK_SLACK = 6;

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

std::unique_ptr<PmdMon> sprite(const GamePet &m) {
  if (m.dex < 1) return eggSprite();
  auto mon = std::make_unique<PmdMon>();
  return mon->load((uint16_t)m.dex, m.shiny) ? std::move(mon) : eggSprite();
}
}  // namespace

bool Desktop::begin() {
  if (!hostLoadSave()) return false;
  gameBegin();
  updatePet();
  if (gameIsNew())
    setOpen(true);
  else
    gameSetOpen(false);
  return walker_.ready();
}

void Desktop::end() {
  gameSetOpen(false);
  hostSaveFlush();
  updateHoldOff();
  if (wantsToRestart()) hostSaveBackup();
}

void Desktop::updatePet() {
  GamePet pet = gamePet();
  if (pet.dex != shown_.dex || pet.shiny != shown_.shiny) walker_.set(sprite(pet));
  shown_ = pet;
  walker_.setAsleep(pet.asleep);
  walker_.setCalling(gameIsNew() || !pet.need.empty());
  if (!open_ && width() && gameSettings().alerts && alerts_.due(pet.need, now_))
    notify(pet.name + " " + pet.need, "Click it to help.");
  if (!toldUpdate_ && updateState() == UPDATE_AVAILABLE) {
    toldUpdate_ = true;
    if (gameSettings().alerts)
      notify("TamaPoke has an update", "Swipe down in the game to install it. Your save stays.");
  }
  if (gameSettings().size != size_) applySize();
}

void Desktop::resize(int width, int height, int zoom, int gameZoom) {
  walker_.resize(width, zoom);
  height_ = height;
  zoom_ = zoom;
  gameZoom_ = std::max(1, gameZoom);
  applySize();
  if (open_ && panelX_ < 0) {  // the first time, it opened before the screen's size was known
    panelX_ = width / 2;
    panelY_ = height_ - walker_.height();
  }
}

void Desktop::applySize() {
  static const int THIRDS[] = {2, 3, 5};  // small, normal, large
  size_ = gameSettings().size;
  walker_.resize(width(), std::max(1, zoom_ * THIRDS[size_] / 3));
}

int Desktop::panelSize() const { return (GAME_SIZE + 2 * RING) * gameZoom_; }

// Always whole on the screen, wherever it was left.
Rect Desktop::panel() const {
  int size = panelSize();
  return {std::max(0, std::min(panelX_ - size / 2, width() - size)),
          std::max(0, std::min(panelY_, height_) - size), size, size};
}

Rect Desktop::button(int side) const {
  Rect p = panel();
  int away = (int)((GAME_SIZE / 2 + RING / 2) * gameZoom_ * M_SQRT1_2), r = BUTTON_RADIUS * gameZoom_;
  return {p.x + p.w / 2 + side * away - r, p.y + p.h / 2 - away - r, 2 * r, 2 * r};
}

void Desktop::setOpen(bool open) {
  if (open && !moved_) {  // over the Pokemon
    panelX_ = width() ? walker_.centre() : -1;
    panelY_ = height_ - walker_.height();
  }
  if (!open) {  // it falls out of the game
    Rect p = panel();
    walker_.hold(p.x + p.w / 2, height_ - p.y - p.h);
    walker_.drop();
  }
  open_ = open;
  walker_.setHidden(open);
  gameSetOpen(open);
}

// Called for each move and on release too: a quick drag can end before the next step().
void Desktop::drag(uint32_t now) {
  if (grab_ != POKEMON && grab_ != EDGE) return;
  int slack = CLICK_SLACK * gameZoom_;
  if (abs(mouseX_ - pressX_) > slack || abs(mouseY_ - pressY_) > slack || now - pressedAt_ > HOLD_MS)
    dragging_ = true;
  if (!dragging_) return;
  int x = mouseX_ + grabX_, y = mouseY_ + grabY_;
  if (grab_ == POKEMON) {
    walker_.hold(x, height_ - y);
  } else if (panelX_ != x || panelY_ != y) {
    panelX_ = std::max(0, x);
    panelY_ = y;
    moved_ = panelMoved_ = true;
  }
}

bool Desktop::step(uint32_t now) {
  now_ = now;
  gameTick();
  hostSaveFlush();
  if (!petAt_ || now - petAt_ > 500) {
    petAt_ = now | 1;
    updatePet();
  }
  drag(now);
  bool changed = panelMoved_;
  panelMoved_ = false;
  if (walker_.step(now)) changed = true;
  if (open_ && gameFrames() != framesSeen_) changed = true;
  framesSeen_ = gameFrames();
  return changed;
}

std::vector<Rect> Desktop::draw(uint32_t *px) const {
  Picture to = {px, width(), height_};
  if (open_) {
    Rect p = panel();
    const uint16_t *game = gamePixels();
    const int middle = GAME_SIZE / 2 + RING, inside = GAME_SIZE / 2;
    for (int y = 0; y < 2 * middle; y++)
      for (int x = 0; x < 2 * middle; x++) {
        int away = (x - middle) * (x - middle) + (y - middle) * (y - middle);
        if (away > middle * middle) continue;
        uint32_t colour = away > (middle - 2) * (middle - 2) ? RIM_ARGB
                          : away >= inside * inside          ? RING_ARGB
                                                    : argbFrom565(game[(y - RING) * GAME_SIZE + x - RING]);
        to.fill({p.x + x * gameZoom_, p.y + y * gameZoom_, gameZoom_, gameZoom_}, colour);
      }
    auto drawButton = [&](Rect b, uint32_t colour, auto isMark) {
      const int r = BUTTON_RADIUS;
      for (int y = -r; y < r; y++)
        for (int x = -r; x < r; x++)
          if (x * x + y * y < r * r)
            to.fill({b.x + (x + r) * gameZoom_, b.y + (y + r) * gameZoom_, gameZoom_, gameZoom_},
                    isMark(x, y) ? CROSS_ARGB : colour);
    };
    drawButton(closeButton(), CLOSE_ARGB,
               [](int x, int y) { return abs(x) <= 6 && abs(abs(x) - abs(y)) <= 1; });
    drawButton(quitButton(), RIM_ARGB, [](int x, int y) {  // the usual sign of a power button
      int away = x * x + y * y;
      return (abs(x) <= 1 && y >= -9 && y <= 0) || (away >= 36 && away <= 72 && (y > -3 || abs(x) > 4));
    });
  }
  walker_.draw(to, height_);
  std::vector<Rect> drawn = {walker_.painted(height_)};
  if (open_) drawn.push_back(panel());
  return drawn;
}

std::vector<Rect> Desktop::solid() const {
  std::vector<Rect> all = {walker_.bounds(height_)};
  if (!open_) return all;
  all.push_back(closeButton());
  all.push_back(quitButton());
  Rect p = panel();  // the circle, in bands
  const int BAND = 12, radius = p.h / 2;
  for (int y = 0; y < p.h; y += BAND) {
    int dy = std::min(abs(y - radius), abs(y + BAND - radius));
    int half = (int)sqrt((double)(radius * radius - dy * dy));
    all.push_back({p.x + radius - half, p.y + y, half * 2, std::min(BAND, p.h - y)});
  }
  return all;
}

Desktop::Grab Desktop::partAt(int x, int y) const {
  if (walker_.bounds(height_).contains(x, y)) return POKEMON;
  if (!open_) return NOTHING;
  if (closeButton().contains(x, y)) return CLOSE;
  if (quitButton().contains(x, y)) return QUIT;
  Rect p = panel();
  double away = hypot(x - p.x - p.w / 2.0, y - p.y - p.h / 2.0);
  return away < GAME_SIZE * gameZoom_ / 2.0 ? GAME : away <= p.w / 2.0 ? EDGE : NOTHING;
}

void Desktop::touch(bool down, int x, int y) {
  Rect p = panel();
  hostTouch(down, (x - p.x) / gameZoom_ - RING, (y - p.y) / gameZoom_ - RING);
}

void Desktop::press(int x, int y) {
  grab_ = partAt(x, y);
  dragging_ = false;
  pressX_ = mouseX_ = x;
  pressY_ = mouseY_ = y;
  pressedAt_ = now_;
  if (grab_ == GAME) {
    touch(true, x, y);
  } else if (grab_ == EDGE) {
    Rect p = panel();
    grabX_ = p.x + p.w / 2 - x;
    grabY_ = p.y + p.h - y;
  } else if (grab_ == POKEMON) {
    grabX_ = walker_.centre() - x;
    grabY_ = height_ - walker_.lift() - y;
  }
}

void Desktop::move(int x, int y) {
  mouseX_ = x;
  mouseY_ = y;
  if (grab_ == GAME) touch(true, x, y);
  drag(now_);
}

void Desktop::release() {
  Grab was = grab_;
  grab_ = NOTHING;
  if (was == GAME) touch(false, 0, 0);
  if (was == CLOSE && partAt(mouseX_, mouseY_) == CLOSE) setOpen(false);
  if (was == QUIT && partAt(mouseX_, mouseY_) == QUIT) quit_ = true;
  if (was != POKEMON) return;
  if (dragging_)
    walker_.drop();
  else
    setOpen(true);
}

void Desktop::rightClick(int x, int y) {
  Grab part = partAt(x, y);
  if (part == POKEMON)
    quit_ = true;
  else if (part != NOTHING)
    setOpen(false);
}
