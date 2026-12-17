// Added after the board's .ino files on the desktop (see gather.py): what the desktop program
// needs from the game. The "screen" is off while the game's window is closed.

static bool desktopOpen = false;

void gameBegin() {
  setup();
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

  loop();
  if (desktopOpen && millis() - lastRender >= 33) {  // smoother than the board can draw
    lastRender = millis();
    render();
  }
}

bool gameIsNew() { return pet.awaitingStarter(); }
bool gamePetAsleep() { return pet.sleeping; }

bool gamePetNeedsYou() {
  if (pet.isEgg() || pet.sleeping || pet.ceremony) return false;
  return pet.mood() == MOOD_SAD || pet.poops || pet.wantEvolveButton() || pet.canRunawayNow() ||
         pet.wantFarewellButton();
}

std::vector<TeamMember> gameTeam() {
  const size_t MAX_TEAM = 6;
  std::vector<TeamMember> team = {{pet.isEgg() ? (int16_t)0 : pet.speciesId, pet.shiny}};
  for (int n = pet.boxCount() - 1; n >= 0 && team.size() < MAX_TEAM; n--) {
    const BoxMon &m = pet.boxSlot(pet.boxNth(n));
    team.push_back({m.species, (m.flags & BOX_SHINY) != 0});
  }
  return team;
}

const uint16_t *gamePixels() { return gfx->getFramebuffer(); }
uint32_t gameFrames() { return panel->frames; }
