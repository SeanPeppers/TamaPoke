#pragma once
#include <stdint.h>
#include <vector>
#include "game.h"
#include "strip.h"

// The whole desktop program except for the window: your Pokemon along the bottom of the
// screen and, after a click on your pet, the game's round screen above it.
class Desktop {
 public:
  explicit Desktop(uint32_t seed) : strip_(seed) {}
  bool begin();  // false: there is a save that cannot be used
  void end();

  // zoom: screen pixels for one sprite pixel. gameZoom: the same, for the game's screen.
  void resize(int width, int zoom, int gameZoom);
  int width() const { return strip_.width(); }
  int height() const;  // it changes when the game opens or closes
  bool gameOpen() const { return open_; }

  bool step(uint32_t now);          // true if it has to be drawn again
  void draw(uint32_t *px) const;    // width() x height(), transparent where there is nothing
  std::vector<Rect> solid() const;  // what takes clicks; the rest go to the window below

  void press(int x, int y);
  void move(int x, int y);
  void release();
  void rightClick(int x, int y);  // closes the game, or the program from a Pokemon
  bool wantsToQuit() const { return quit_; }

 private:
  void updateTeam();
  void setOpen(bool open, int x);
  int panelSize() const;
  Rect panel() const;
  void touch(bool down, int x, int y);

  Strip strip_;
  std::vector<TeamMember> team_;
  int gameZoom_ = 1;
  int panelMiddle_ = -1;  // -1 = middle of the screen
  uint32_t teamAt_ = 0, framesSeen_ = 0;
  bool open_ = false, touching_ = false, quit_ = false;
};
