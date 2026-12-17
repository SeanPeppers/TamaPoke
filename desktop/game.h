#pragma once
#include <stdint.h>
#include <string>
#include <vector>

// The board's whole game, running on the computer. game.ino connects it to the desktop program.

#define GAME_SIZE 466  // the board's round screen, in pixels

struct TeamMember {
  int16_t dex;  // 0 = egg
  bool shiny;
  bool operator==(const TeamMember &o) const { return dex == o.dex && shiny == o.shiny; }
};

void gameBegin();
void gameTick();  // call it often, about every 20 ms while the screen is open
void gameSetOpen(bool open);
bool gameIsNew();  // no starter chosen yet
bool gamePetAsleep();
bool gamePetNeedsYou();              // hungry, sad, dirty, or ready for something
std::vector<TeamMember> gameTeam();  // the pet, then the last ones put in the box
const uint16_t *gamePixels();        // RGB565, GAME_SIZE x GAME_SIZE
uint32_t gameFrames();               // +1 each time the picture changes

// From host.cpp: the mouse as a finger, and the save.
void hostTouch(bool down, int x, int y);
bool hostLoadSave();   // false: there is a save that it can neither read nor move away
void hostSaveFlush();  // writes the save if something changed
