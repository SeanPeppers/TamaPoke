// Added after the board's .ino files on the desktop (see gather.py): what the desktop program
// needs from the game. The "screen" is off while the game's window is closed.

static bool desktopOpen = false;

void gameBegin() {
  setup();
  loadDesktopSettings();
  quietSync = true;  // no "Time OK" message: here it only looks up the weather
}

void gameSetOpen(bool open) {
  desktopOpen = open;
  screenOff = !open;
  if (!open) {
    pet.flushSave();
    return;
  }
  screenKeyValid = false;
  galleryDirty = true;
  wakeUI();
}

void gameTick() {
  uint32_t now = millis();
  screenOff = !desktopOpen;
  if (desktopOpen) lastInteract = now;  // a computer screen does not dim

  // After the computer wakes up, the pet lives the time that passed, as after a power-off.
  static uint32_t checkedAt = 0, checkedEpoch = 0;
  uint32_t epoch = rtcEpoch();
  if (checkedEpoch && (int32_t)(epoch - checkedEpoch) > (int32_t)((now - checkedAt) / 1000 + 120))
    pet.syncClock(epoch);
  checkedAt = now;
  checkedEpoch = epoch;

  static UpdateState shownUpdate = UPDATE_NONE;
  updateTick();
  if (updateState() != shownUpdate) {
    shownUpdate = updateState();
    screenKeyValid = false;  // the settings have a button for it
  }

  loop();
  if (desktopOpen && millis() - lastRender >= 33) {  // smoother than the board can draw
    lastRender = millis();
    render();
  }
}

bool gameIsNew() { return pet.awaitingStarter(); }

static const char *petNeed() {
  if (pet.isEgg() || pet.sleeping || pet.ceremony) return "";
  if (pet.canRunawayNow()) return "is about to run away";
  if (pet.fullness < 25) return "is hungry";
  if (pet.poops) return "made a mess";
  if (pet.hygiene < 25) return "needs a bath";
  if (pet.energy < 25) return "is exhausted";
  if (pet.joy < 25) return "is sad";
  if (pet.wantEvolveButton()) return "is ready to evolve";
  if (pet.wantFarewellButton()) return "wants to say goodbye";
  return "";
}

GamePet gamePet() {
  bool egg = pet.isEgg();
  return {egg ? (int16_t)0 : pet.speciesId, pet.shiny, pet.sleeping,
          egg           ? "Egg"
          : pet.nick[0] ? pet.nick
                        : dexName(pet.speciesId),
          petNeed()};
}

const uint16_t *gamePixels() { return gfx->getFramebuffer(); }
uint32_t gameFrames() { return panel->frames; }
