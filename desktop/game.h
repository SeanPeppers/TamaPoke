#pragma once
#include <stdint.h>
#include <string>

// The board's whole game, running on the computer. game.ino connects it to the desktop program.

#define GAME_SIZE 466  // the board's round screen, in pixels

struct GamePet {
  int16_t dex;  // 0 = egg
  bool shiny, asleep;
  std::string name;
  std::string need;  // what it wants from you, like "is hungry"; empty = nothing
};

struct GameSettings {  // of the desktop version only; see settings.ino
  uint8_t size;        // of the Pokemon: 0 small, 1 normal, 2 large
  bool alerts;         // notifications
};

void gameBegin();
void gameTick();  // call it often, about every 20 ms while the screen is open
void gameSetOpen(bool open);
bool gameIsNew();  // no starter chosen yet
GamePet gamePet();
GameSettings gameSettings();
bool gameWantsToQuit();        // "Quit" in the settings
const uint16_t *gamePixels();  // RGB565, GAME_SIZE x GAME_SIZE
uint32_t gameFrames();         // +1 each time the picture changes

// From host.cpp: the mouse as a finger, and the save.
void hostTouch(bool down, int x, int y);
bool hostLoadSave();    // false: there is a save that it can neither read nor move away
void hostSaveBackup();  // copies the save, before a new version uses it
bool hostSaveFlush();   // writes the save if something changed; false if it could not
