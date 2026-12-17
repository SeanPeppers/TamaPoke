#pragma once
#include <stdint.h>
#include <vector>
#include "alerts.h"
#include "game.h"
#include "update.h"
#include "walker.h"

// The whole desktop program except for the window: your Pokemon at the bottom of the
// screen and, after a click on it, the game's round screen with it inside.
// The window covers the whole screen, so that everything can be moved anywhere.
class Desktop {
 public:
  explicit Desktop(uint32_t seed) : walker_(seed) {}
  bool begin();  // false: there is a save that cannot be used
  void end();

  // zoom: screen pixels for one sprite pixel at normal size. gameZoom: the same, for the game's screen.
  void resize(int width, int height, int zoom, int gameZoom);
  int width() const { return walker_.width(); }
  int height() const { return height_; }
  bool isBusy() const { return open_ || walker_.inTheAir(); }  // needs more frames a second

  bool step(uint32_t now);  // true if it has to be drawn again
  // Draws on a transparent picture of width() x height(). Returns the parts it drew on.
  std::vector<Rect> draw(uint32_t *px) const;
  std::vector<Rect> solid() const;  // what takes clicks; the rest go to the window below

  void press(int x, int y);
  void move(int x, int y);
  void release();
  void openGame() {
    if (!open_) setOpen(true);
  }
  void rightClick(int x, int y);  // closes the game, or the program from a Pokemon
  bool wantsToQuit() const { return quit_ || gameWantsToQuit() || wantsToRestart(); }
  bool wantsToRestart() const {
    return updateState() == UPDATE_READY && hostSaveFlush();
  }  // into the new version

 private:
  enum Grab { NOTHING, GAME, CLOSE, QUIT, EDGE, POKEMON };
  void updatePet();
  void drag(uint32_t now);
  void setOpen(bool open);
  int panelSize() const;
  Rect panel() const;
  Rect closeButton() const { return button(1); }
  Rect quitButton() const { return button(-1); }
  Rect button(int side) const;  // on the edge, up and to the left (-1) or right (1)
  void applySize();
  Grab partAt(int x, int y) const;
  void touch(bool down, int x, int y);

  Walker walker_;
  Alerts alerts_;
  GamePet shown_ = {-1, false, false, "", ""};
  int height_ = 0, zoom_ = 1, size_ = 1, gameZoom_ = 1;
  // Middle of the game's bottom edge; x is -1 until it has a place.
  int panelX_ = -1, panelY_ = 0;
  uint32_t petAt_ = 0, framesSeen_ = 0, now_ = 0;
  bool open_ = false, moved_ = false, toldUpdate_ = false, panelMoved_ = false, quit_ = false;

  Grab grab_ = NOTHING;
  size_t grabbed_ = 0;  // which Pokemon
  int pressX_ = 0, pressY_ = 0, mouseX_ = 0, mouseY_ = 0;
  int grabX_ = 0, grabY_ = 0;  // from the mouse to what it holds
  uint32_t pressedAt_ = 0;
  bool dragging_ = false;
};
