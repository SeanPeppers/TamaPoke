#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "clockzone.h"
#include "dex.h"

// 1 tick = 1 game minute. Lower this value to test faster
// (e.g. 5000UL = stats drop 12x faster).
#define PET_TICK_MS 60000UL
// Game minutes per level. With 60, CHARMANDER evolves after ~16 h
// of play with perfect care. Lower to 1 to see evolutions instantly.
#define MINUTES_PER_LEVEL 60
#define EAT_ANIM_MS 2500UL
#define HEART_MS 1500UL
#define EVOLVE_ANIM_MS 5200UL             // evolution animation (longer = more epic)
#define CEREMONY_MS 10000UL               // on-screen duration of the farewell
#define FAREWELL_AGE_MIN (3UL * 24 * 60)  // says goodbye after 3 game days (in final form)
#define RUNAWAY_TICKS 60                  // runs away after 1 h with EVERYTHING at zero

// milliseconds left until `deadline` (0 if already passed, or if deadline==0:
// "timer inactive"). All game timers (dialogs, animations) are stored as an
// absolute instant "deadline = millis() + duration" and were compared with
// millis() < deadline / millis() > deadline; that breaks when millis()
// wraps at ~49.7 days of uptime. Unsigned subtraction reinterpreted as signed
// is safe across that wrap as long as the real interval is far below ~24.8
// days (here the longest timer is ~12 s), without changing how the deadline is stored.
static inline uint32_t timeLeft(uint32_t deadline) {
  if (!deadline) return 0;
  int32_t left = (int32_t)(deadline - millis());
  return left > 0 ? (uint32_t)left : 0;
}

// end-of-cycle ceremonies
enum : uint8_t { CER_NONE = 0, CER_FAREWELL, CER_RUNAWAY, CER_RELEASE };

enum PetMood : uint8_t { MOOD_HAPPY, MOOD_SAD, MOOD_EATING, MOOD_SLEEPING };

// individual's medals (bitmask)
enum : uint16_t {
  MED_LV10 = 1 << 0,
  MED_LV25 = 1 << 1,
  MED_LV50 = 1 << 2,
  MED_BERRY = 1 << 3,
  MED_STREAK7 = 1 << 4,
  MED_BOND = 1 << 5,
  MED_FINAL = 1 << 6,
  MED_FIT = 1 << 7,
};
#define MED_COUNT 8

// A Pokemon stored in the box. It is written to NVS as is, so a new layout needs a new key prefix.
struct __attribute__((packed)) BoxMon {
  int16_t species;  // 0 = empty slot
  uint32_t age;
  char nick[12];
  uint8_t fullness, joy, energy, hygiene, weight;
  uint8_t geneAtk, geneDef, geneSpe, trAtk, trDef, trSpe;
  uint8_t flags, mistakes, bond;
  uint16_t medals;
};
enum : uint8_t { BOX_SHINY = 1, BOX_BERRY = 2, BOX_SAID_BYE = 4 };
#define BOX_SLOTS 301  // one slot always stays free: taking a Pokemon out stores the current one first

class Pet {
 public:
  // Estadisticas 0..100
  uint8_t fullness = 80;  // food
  uint8_t joy = 80;       // felicidad
  uint8_t energy = 80;    // energia
  uint8_t hygiene = 100;  // limpieza
  uint8_t poops = 0;      // poops on screen (max 3)
  uint8_t weight = 0;     // 0-100: treats fatten, the minigame burns
  // genes (90-110%, rolled at hatching) and training (0-100)
  uint8_t geneAtk = 100, geneDef = 100, geneSpe = 100;
  uint8_t trAtk = 0, trDef = 0, trSpe = 0;
  bool berryKnown = false;  // already discovered its favorite berry
  bool shiny = false;       // rare color variant (rolled in the egg)
  uint32_t ageMinutes = 0;
  int16_t speciesId = -1;      // Pokedex number (1 to DEX_COUNT), -1 = egg
  int16_t prevSpeciesId = -1;  // for the evolution animation
  uint8_t careMistakes = 0;    // neglects: each delays evolution by 1 level
  bool sleeping = false;
  uint32_t lastSeenEpoch = 0;                      // last RTC time seen (for offline progression)
  uint8_t ceremony = CER_NONE;                     // farewell/runaway/release in progress
  uint8_t lastEnd = CER_NONE;                      // how the previous one ended (affects the egg)
  uint8_t dexReg[(DEX_COUNT + 7) / 8] = {0};       // pokedex of bred creatures (one bit per species)
  uint8_t dexShinyReg[(DEX_COUNT + 7) / 8] = {0};  // bred in shiny version
  // daily care streak (the player's: persists across breedings)
  uint16_t streak = 0, bestStreak = 0;
  uint32_t lastCareDay = 0;
  // bond (the pet's: rises slowly with care, resets when another is born)
  uint8_t bond = 0;
  char nick[12] = "";  // nickname (empty = species name)
  // medals: the individual's + running count across all breedings
  uint16_t medals = 0, totalMedals = 0;
  uint16_t newMedal = 0;       // just earned, to celebrate
  uint16_t lastMilestone = 0;  // streak milestone already celebrated
  uint16_t gameHi = 0;         // minigame record (the player's)
  uint16_t strHi = 0;          // punching bag hit record

  void begin();                 // loads state from NVS (or creates the first egg)
  void update(uint32_t nowMs);  // call every loop()

  // Acciones (botones tactiles)
  void feed();                    // baya roja (compatibilidad)
  void feedBerry(uint8_t color);  // 0 roja, 1 azul, 2 verde
  void feedCandy();
  bool lovesBerry(uint8_t color) const {
    return !isEgg() && (speciesId % 3) == color;  // hidden taste per species
  }
  void playResult(uint16_t fullScore);   // minigame reward (trains SPD)
  uint8_t trainStrength(uint16_t hits);  // punching bag (trains STR)

  // combat stats: real gen 1 base x genes + level + training
  uint16_t atkStat() const;
  uint16_t defStat() const;
  uint16_t speStat() const;
  void play();
  void toggleLight();  // dormir / despertar
  void clean();
  void caress();  // touch the pet
  void eggTap();  // touch the egg: 3 taps and it hatches
  // Box: goodbye and release store the Pokemon instead of losing it.
  uint16_t boxCount() const;
  bool boxFull() const { return boxCount() >= BOX_SLOTS - 1; }
  const BoxMon &boxSlot(int i) const { return box[i]; }
  int boxNth(int n) const;     // slot of the nth stored Pokemon, -1 if there is none
  bool takeOut(int slot);      // swaps it with the current Pokemon
  void freeFromBox(int slot);  // lets it go for good
  bool catchWild(int16_t dex, bool isShiny, uint16_t lvl);  // false: box full, only registered
  int16_t pickWild(uint16_t lvl) const;
  bool rollShiny() const;
  void newEgg();                      // start over with a random starter
  void release();                     // soltar (pulsacion larga + confirmar)
  void syncClock(uint32_t nowEpoch);  // applies the time elapsed while off
  void setClock(uint32_t nowEpoch);   // sets the time without applying progression
  void startFarewell();               // also usable from the serial console (BYE)
  void startRunaway();                // also usable from the serial console (RUN)

  bool isEgg() const { return speciesId < 0; }
  uint8_t eggCracks() const { return eggTaps; }
  bool eating() const { return timeLeft(eatUntil) > 0; }
  bool showHeart() const { return timeLeft(heartUntil) > 0; }
  bool evolving() const { return timeLeft(evolveUntil) > 0; }
  float evolveT() const {  // evolution animation progress 0..1
    return 1.0f - (float)timeLeft(evolveUntil) / (float)EVOLVE_ANIM_MS;
  }
  bool canEvolveNow() const;    // evolution conditions met (ready)
  void evolve();                // triggers the transformation (called by a user tap)
  bool canFarewellNow() const;  // final form + 3 days: ready to say goodbye (button)
  bool canRunawayNow() const;   // total abandonment 1h: ready to run away (sad button)
  // the user decides in a dialog; "keep/stay together" postpones and re-offers later
  bool wantEvolveButton() const { return canEvolveNow() && level() > evoDeclinedLv; }
  bool wantFarewellButton() const { return canFarewellNow() && ageMinutes >= farDeclinedAge; }
  void declineEvolve() { evoDeclinedLv = level(); }               // re-offers on level up
  void declineFarewell() { farDeclinedAge = ageMinutes + 1440; }  // re-offers within 1 day
  // first game: the player picks a starter (Bulbasaur/Charmander/Squirtle)
  bool awaitingStarter() const { return starterPick; }
  void chooseStarter(int16_t dex) {
    eggTarget = dex;
    starterPick = false;
    save();
  }
  void factoryReset() { prefs.clear(); }  // wipes the NVS (test: serial command WIPE)
  void dbgRunawayReady() {
    fullness = joy = energy = hygiene = 0;
    neglectTicks = RUNAWAY_TICKS;
  }  // test
  // uint16_t, not uint8_t: with MINUTES_PER_LEVEL=60 the level is hours, so
  // a uint8_t wraps to 0 at level 256, after ~10.6 days. And that is reached in
  // normal play, because "stay together" lets the farewell be postponed
  // indefinitely. It is capped at 999 instead of overflowing.
  uint16_t level() const {
    uint32_t lv = 1 + ageMinutes / MINUTES_PER_LEVEL;
    return lv > 999 ? 999 : (uint16_t)lv;
  }
  bool isRegistered(int16_t dex) const {
    return dex >= 1 && dex <= DEX_COUNT && (dexReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  bool isShinyRegistered(int16_t dex) const {
    return dex >= 1 && dex <= DEX_COUNT && (dexShinyReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  uint16_t registeredCount() const;
  bool lineHasUnregistered(int16_t base) const;
  uint8_t eggRarity() const;  // rarity of the current egg (without revealing the species)
  int16_t pickEggSpecies();   // public so rolls can be simulated (EGGS)
  uint8_t lowestStat() const { return min(min(fullness, joy), min(energy, hygiene)); }
  PetMood mood() const;
  // progress of the farewell/runaway ceremony, 0..1 (to animate it)
  float ceremonyT() const {
    if (ceremony == CER_NONE) return 0.0f;
    return 1.0f - (float)timeLeft(ceremonyUntil) / (float)CEREMONY_MS;
  }

  // streak / bond / medals / name
  void rename(const char *name);
  bool hasMedal(uint16_t m) const { return medals & m; }
  bool showMedal() const { return timeLeft(medalUntil) > 0; }
  bool showMilestone() const { return timeLeft(milestoneUntil) > 0; }
  int careBonus() const;  // egg improvement from streak + bond

  // deferred periodic save: tick() flags it as pending and the loop flushes it
  // when the screen is dimmed/off (the flash write freezes both cores for
  // ~1s: this way it is not seen and does not cut off touch)
  bool savePending() const { return pendingSave; }
  // last real time persisted; used to reseed an RTC that lost the time
  uint32_t savedEpoch() { return prefs.getUInt("seen", 0); }
  void flushSave();

 private:
  Preferences prefs;
  BoxMon box[BOX_SLOTS] = {};
  bool saidBye = false;  // already had its goodbye, which blesses an egg only once
  bool boxCurrent();
  void writeSlot(int i);
  int freeSlot() const;
  uint32_t lastTick = 0;
  uint32_t syncAnchorEpoch = 0, syncAnchorMs = 0;
  bool syncAnchorReady = false;
  uint32_t eatUntil = 0;
  uint32_t heartUntil = 0;
  uint32_t evolveUntil = 0;
  int16_t eggTarget = 1;  // hidden dex number that will hatch from the egg
  bool eggShiny = false;  // surprise rolled when the egg is created
  uint8_t eggTaps = 0;
  uint8_t mistakeCooldown = 0;
  uint8_t ticksSinceSave = 0;
  bool pendingSave = false;     // periodic save pending flush
  uint16_t evoDeclinedLv = 0;   // "keep form": do not offer evolution until the next level up
  uint32_t farDeclinedAge = 0;  // "quedaros juntos": no ofrecer despedida hasta esta edad
  bool starterPick = false;     // first game: waiting for the player to pick a starter
  uint8_t neglectTicks = 0;
  uint16_t goodTicks = 0;  // well-cared-for streak: forges DEF
  uint32_t ceremonyUntil = 0;
  uint8_t bondToday = 0;        // daily cap on bond gain
  uint32_t medalUntil = 0;      // medal celebration on screen
  uint32_t milestoneUntil = 0;  // streak milestone celebration

  uint32_t today() const { return clockLocalDay(lastSeenEpoch); }
  void registerCare();  // first care of the day: streak + bond
  void addBond(uint8_t amt);
  void checkMedals();
  void tick();
  void hatch();
  void registerSpecies(int16_t dex, bool isShiny);
  void save();
  void load();
  static uint8_t clamp100(int v) { return v < 0 ? 0 : (v > 100 ? 100 : v); }
};
