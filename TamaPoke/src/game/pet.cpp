#include "pet.h"
#include "dex.h"
#include "../board/audio.h"

void Pet::begin() {
  prefs.begin("tamapoke", false);
  if (!prefs.getBool("init", false)) {
    prefs.putBool("init", true);
    newEgg();
  } else {
    load();
  }
  lastTick = millis();
  syncAnchorEpoch = prefs.getUInt("seen", 0);
  syncAnchorMs = lastTick;
  syncAnchorReady = true;
}

bool Pet::rollShiny() const {
  int shinyBase = (lastEnd == CER_FAREWELL ? 24 : 48) - careBonus();
  if (shinyBase < 8) shinyBase = 8;
  return random(shinyBase) == 0;
}

void Pet::newEgg() {
  ceremony = CER_NONE;
  neglectTicks = 0;
  weight = 0;
  speciesId = -1;
  prevSpeciesId = -1;
  eggTarget = pickEggSpecies();            // hidden species chosen by rarity and pokedex
  starterPick = (registeredCount() == 0);  // first game: the player picks a starter
  // shiny roll: 1/48 base, better with farewell and with high streak/bond
  eggShiny = rollShiny();
  eggTaps = 0;
  fullness = 80;
  joy = 80;
  energy = 80;
  hygiene = 100;
  poops = 0;
  ageMinutes = 0;
  careMistakes = 0;
  mistakeCooldown = 0;
  sleeping = false;
  save();
}

// offline progression: time passed even while off, but gently: the
// bars drop with a floor at 15 (comes back hungry, not dead),
// with no neglect or runaways while away
static uint8_t dropTo(uint8_t v, uint8_t d, uint8_t fl) {
  if (v <= fl) return v;
  return (v - fl > d) ? v - d : fl;
}

void Pet::setClock(uint32_t nowEpoch) {
  syncAnchorEpoch = nowEpoch;
  syncAnchorMs = millis();
  syncAnchorReady = true;
  lastSeenEpoch = nowEpoch;
  if (nowEpoch) save();  // persist now: a power cut does not lose the reference
}

void Pet::syncClock(uint32_t nowEpoch) {
  uint32_t seen = syncAnchorReady ? syncAnchorEpoch : prefs.getUInt("seen", 0);
  uint32_t liveMs = syncAnchorReady ? millis() - syncAnchorMs : 0;
  lastSeenEpoch = nowEpoch;
  if (nowEpoch == 0) return;
  uint32_t mins = clockOfflineMinutes(seen, nowEpoch, liveMs);
  syncAnchorEpoch = nowEpoch;
  syncAnchorMs = millis();
  syncAnchorReady = true;
  if (mins < 2 || ceremony != CER_NONE || starterPick) {
    save();  // first time, no time to apply, or still choosing a starter
    return;
  }
  if (mins > 14UL * 24 * 60) mins = 14UL * 24 * 60;  // tope: 2 semanas

  for (uint32_t i = 0; i < mins; i++) {
    ageMinutes++;
    if (isEgg()) {
      if (ageMinutes >= 3) hatch();  // hatches while you were away
      continue;
    }
    if (sleeping) {  // rest: drops slowly and with a floor, same as live
      energy = clamp100(energy + 6);
      if (ageMinutes % 2 == 0) {
        fullness = dropTo(fullness, 1, 30);
        joy = dropTo(joy, 1, 35);
      }
      if (ageMinutes % 3 == 0) hygiene = dropTo(hygiene, 1, 45);
      continue;
    }
    fullness = dropTo(fullness, 2, 15);
    energy = dropTo(energy, 1, 15);
    hygiene = dropTo(hygiene, 1, 15);
    joy = dropTo(joy, 1, 15);
  }
  if (!isEgg()) {
    if (!sleeping) {  // durmiendo no ensucia
      uint8_t p = poops + mins / 240;
      poops = p > 3 ? 3 : p;
    }
    // evolution is NOT applied offline: it is left ready and the user triggers it
    // by tapping the pet on return (so they see the transformation)
  }
  Serial.printf("offline: %lu min applied (level %u)\n", (unsigned long)mins, level());
  save();
}

void Pet::update(uint32_t nowMs) {
  // end of ceremony: the creature goes to the box (or runs away) and a new egg remains
  if (ceremony != CER_NONE && !timeLeft(ceremonyUntil)) {
    if (ceremony != CER_RUNAWAY && !boxCurrent()) {
      if (ceremony == CER_FAREWELL) saidBye = false;
      ceremony = CER_NONE;  // could not store it: keep it
      return;
    }
    newEgg();
    return;
  }
  while (nowMs - lastTick >= PET_TICK_MS) {
    lastTick += PET_TICK_MS;
    tick();
  }
}

void Pet::tick() {
  if (ceremony != CER_NONE) return;  // time stops during the farewell
  if (starterPick) return;           // the game does not start until a starter is chosen: if
                                     // time ran here, the egg would hatch by itself at
                                     // 3 min with the rolled species and the player's
                                     // choice would be lost
  ageMinutes++;

  if (isEgg()) {
    if (ageMinutes >= 3) hatch();  // if you do not touch it, it hatches by itself at 3 min
    return;
  }

  // sleep is rest: energy recovers and needs drop MUCH slower than awake,
  // with a floor (wakes up asking for some affection, not at zero, with no
  // neglect or runaways). awake: food -2/min, hyg/joy -1/min.
  // Weight is still burned; the good-care streak (goodTicks) is paused.
  if (sleeping) {
    energy = clamp100(energy + 6);
    if (weight > 0 && ageMinutes % 3 == 0) weight--;
    if (ageMinutes % 2 == 0) {  // ~4x slower than awake
      fullness = dropTo(fullness, 1, 30);
      joy = dropTo(joy, 1, 35);
    }
    if (ageMinutes % 3 == 0) hygiene = dropTo(hygiene, 1, 45);
    checkMedals();  // can still cross an age level while sleeping
    if (++ticksSinceSave >= 5) pendingSave = true;
    return;
  }

  if (ageMinutes % MINUTES_PER_LEVEL == 0) sfxPlay(SFX_LEVEL);  // leveled up (awake)

  fullness = clamp100(fullness - 2);
  energy = clamp100(energy - 1);
  if (fullness > 40 && poops < 3 && random(100) < 15) poops++;

  hygiene = clamp100(hygiene - 1 - 4 * poops);
  // overweight causes laziness: energy drops twice as fast
  if (weight > 50) energy = clamp100(energy - 1);
  if (weight > 0 && ageMinutes % 3 == 0) weight--;

  // discipline forges defense: 12 h in a row well cared for = +1 DEF
  if (lowestStat() >= 40) {
    if (++goodTicks >= 720) {
      goodTicks = 0;
      if (trDef < 100) trDef++;
    }
  } else {
    goodTicks = 0;
  }

  int dJoy = -1;
  if (fullness < 30) dJoy -= 2;
  if (hygiene < 30) dJoy -= 2;
  joy = clamp100(joy + dJoy);

  // Neglect: letting a stat bottom out counts as a care mistake
  // (with a cooldown so the same neglect is not counted every minute)
  if (mistakeCooldown > 0) mistakeCooldown--;
  if (lowestStat() <= 10 && mistakeCooldown == 0) {
    if (careMistakes < 255) careMistakes++;  // uint8_t: capped so it does not wrap to 0 (as in #48)
    mistakeCooldown = 60;
    if (bond > 1) bond--;  // neglect cools the bond, but without wiping it out:
                           // at -3 every 30 min, far more was lost than could be
                           // gained in a whole day and the bond got stuck
  }

  checkMedals();  // evolution is triggered by the user (canEvolveNow + tap), not the tick

  // total abandonment: with EVERYTHING at zero for an hour it becomes ready to run away;
  // it does NOT leave on its own, the user triggers it with the button (sad ending, witnessed)
  if (fullness == 0 && joy == 0 && energy == 0 && hygiene == 0) {
    if (neglectTicks < RUNAWAY_TICKS) neglectTicks++;
  } else {
    neglectTicks = 0;  // a single act of care saves it
  }

  // full cycle (final form + 7 days): the farewell does NOT fire by itself; it becomes
  // ready (canFarewellNow) and the user triggers it with the button, so they see it

  // periodic autosave: do NOT write to flash here (runs inside the loop, while
  // animating); only flag it and let the loop flush it when dimmed
  if (++ticksSinceSave >= 5) pendingSave = true;
}

// flushes the pending periodic save (called by the loop at a moment with no
// animation so the stall from the flash write is not visible)
void Pet::flushSave() {
  if (pendingSave) save();
}

// are there unregistered members left in this base's evolution line?
bool Pet::lineHasUnregistered(int16_t base) const {
  if (!isRegistered(base)) return true;
  if (DEX_TBL[base].evolvesTo == 0) return false;
  for (int16_t d = 1; d <= DEX_COUNT; d++)
    if (DEX_TBL[d].evolvesFrom == base && lineHasUnregistered(d)) return true;
  return false;
}

uint8_t Pet::eggRarity() const {
  return (eggTarget >= 1 && eggTarget <= DEX_COUNT) ? DEX_TBL[eggTarget].rarity : (uint8_t)R_COMUN;
}

// picks the egg species: rarity roll (improved by a full farewell,
// penalized by a runaway) and a bias toward incomplete lines
int16_t Pet::pickEggSpecies() {
  // primera partida: inicial clasico
  if (registeredCount() == 0) {
    return CLASSIC_DEX[random(NUM_CLASSIC_DEX)];
  }

  uint8_t tier = R_COMUN;
  if (lastEnd != CER_RUNAWAY) {
    bool blessed = (lastEnd == CER_FAREWELL);
    int rare = (blessed ? 45 : 27) + careBonus();
    int leg = (registeredCount() >= 25) ? (blessed ? 10 : 3) + careBonus() / 3 : 0;
    int r = random(100);
    if (r < leg)
      tier = R_LEGENDARIO;
    else if (r < leg + rare)
      tier = R_RARO;
  }

  // tier candidates with an incomplete line; if none, drop a tier;
  // if the tier's pokedex is complete, any of the tier is valid
  for (int pass = 0; pass < 2; pass++) {
    for (int t = tier; t >= R_COMUN; t--) {
      int16_t pick = 0;
      int n = 0;
      for (int16_t d = 1; d <= DEX_COUNT; d++) {
        if (DEX_TBL[d].rarity != t) continue;
        if (pass == 0 && !lineHasUnregistered(d)) continue;
        if (random(++n) == 0) pick = d;  // each candidate ends up equally likely
      }
      if (pick) return pick;
    }
  }
  return CLASSIC_DEX[random(NUM_CLASSIC_DEX)];  // unreachable, just in case
}

void Pet::registerSpecies(int16_t dex, bool isShiny) {
  if (dex < 1 || dex > DEX_COUNT) return;
  dexReg[(dex - 1) >> 3] |= (1 << ((dex - 1) & 7));
  if (isShiny) dexShinyReg[(dex - 1) >> 3] |= (1 << ((dex - 1) & 7));
}

// streak and bond improve the egg roll (0..~14)
int Pet::careBonus() const {
  int s = streak > 30 ? 30 : streak;
  return s / 3 + bond / 25;
}

// first care of the day: advances the streak and strengthens the bond
void Pet::registerCare() {
  if (isEgg() || ceremony != CER_NONE) return;
  uint32_t d = today();
  // no clock, or already counted today. One day earlier too: the clock was ahead, midnight
  // passed and
  // setting the time made it yesterday again; that day was already counted (without this the
  // streak reset to 1)
  if (d == 0 || d == lastCareDay || d + 1 == lastCareDay) return;
  if (lastCareDay == 0 || d == lastCareDay + 1) {
    streak++;
  } else {
    streak = 1;  // there was a gap of days
    lastMilestone = 0;
  }
  lastCareDay = d;
  bondToday = 0;
  if (streak > bestStreak) bestStreak = streak;
  bond = clamp100(bond + 4);
  uint16_t ms = (streak >= 100) ? 100 : (streak >= 30) ? 30 : (streak >= 7) ? 7 : (streak >= 3) ? 3 : 0;
  if (ms > lastMilestone) {
    lastMilestone = ms;
    milestoneUntil = millis() + 4500;
  }
  checkMedals();
  save();
}

void Pet::addBond(uint8_t amt) {
  if (bondToday >= 20) return;  // daily cap: bond cannot be farmed
  bond = clamp100(bond + amt);
  bondToday += amt;
}

void Pet::checkMedals() {
  if (isEgg()) return;
  uint16_t before = medals;
  if (level() >= 10) medals |= MED_LV10;
  if (level() >= 25) medals |= MED_LV25;
  if (level() >= 50) medals |= MED_LV50;
  if (berryKnown) medals |= MED_BERRY;
  if (streak >= 7) medals |= MED_STREAK7;
  if (bond >= 100) medals |= MED_BOND;
  if (DEX_TBL[speciesId].evolvesTo == 0) medals |= MED_FINAL;
  if (weight == 0 && level() >= 5 && careMistakes == 0) medals |= MED_FIT;
  uint16_t gained = medals & ~before;
  if (gained) {
    for (uint16_t m = gained; m; m &= (m - 1)) totalMedals++;
    newMedal = gained;
    medalUntil = millis() + 4000;
    if (!sleeping) sfxPlay(SFX_MEDAL);
    save();
  }
}

void Pet::rename(const char *name) {
  strncpy(nick, name, sizeof(nick) - 1);
  nick[sizeof(nick) - 1] = 0;
  save();
}

static uint16_t calcStat(uint8_t base, uint8_t gene, uint16_t lvl, uint8_t tr) {
  return (uint16_t)base * gene / 100 + lvl + tr;
}

uint16_t Pet::atkStat() const {
  return isEgg() ? 0 : calcStat(DEX_TBL[speciesId].bAtk, geneAtk, level(), trAtk);
}
uint16_t Pet::defStat() const {
  return isEgg() ? 0 : calcStat(DEX_TBL[speciesId].bDef, geneDef, level(), trDef);
}
uint16_t Pet::speStat() const {
  return isEgg() ? 0 : calcStat(DEX_TBL[speciesId].bSpe, geneSpe, level(), trSpe);
}

uint16_t Pet::registeredCount() const {
  uint16_t n = 0;
  for (int i = 1; i <= DEX_COUNT; i++)
    if (isRegistered(i)) n++;
  return n;
}

// final form that completed its cycle (3 days): ready to say goodbye. The
// farewell is triggered by the user with the button (does not fire by itself, so they see
// it)
bool Pet::canFarewellNow() const {
  return !isEgg() && !sleeping && !saidBye && ceremony == CER_NONE && DEX_TBL[speciesId].evolvesTo == 0 &&
         ageMinutes >= FAREWELL_AGE_MIN;
}

// total abandonment for 1h: ready to run away. The user triggers it with the
// button (sad ending); caring for it for a single tick saves it (neglectTicks resets)
bool Pet::canRunawayNow() const {
  return !isEgg() && !sleeping && ceremony == CER_NONE && neglectTicks >= RUNAWAY_TICKS;
}

void Pet::startFarewell() {
  if (isEgg() || ceremony != CER_NONE || boxFull()) return;
  saidBye = true;
  lastEnd = CER_FAREWELL;
  ceremony = CER_FAREWELL;
  ceremonyUntil = millis() + CEREMONY_MS;
  heartUntil = ceremonyUntil;  // hearts throughout the whole farewell
  sfxPlay(SFX_BYE);
  save();
}

void Pet::startRunaway() {
  if (isEgg() || ceremony != CER_NONE) return;
  lastEnd = CER_RUNAWAY;
  ceremony = CER_RUNAWAY;
  ceremonyUntil = millis() + CEREMONY_MS;
  sfxPlay(SFX_BYE);
  save();
}

void Pet::release() {
  if (isEgg() || ceremony != CER_NONE || boxFull()) return;
  lastEnd = CER_RELEASE;
  ceremony = CER_RELEASE;
  ceremonyUntil = millis() + CEREMONY_MS;
  heartUntil = ceremonyUntil;
  sfxPlay(SFX_BYE);
  save();
}

void Pet::hatch() {
  speciesId = eggTarget;
  shiny = eggShiny;
  // individual's genes: 90-110% per stat (each breeding is unique)
  geneAtk = 90 + random(21);
  geneDef = 90 + random(21);
  geneSpe = 90 + random(21);
  trAtk = trDef = trSpe = 0;
  berryKnown = false;
  bond = 0;  // bond, medals and name belong to the individual
  bondToday = 0;
  medals = 0;
  saidBye = false;
  evoDeclinedLv = 0;
  farDeclinedAge = 0;
  newMedal = 0;
  nick[0] = 0;
  registerSpecies(speciesId, shiny);  // bred = registered in the pokedex
  checkMedals();                      // in case it is born already in final form (legendary)
  sfxPlay(SFX_HATCH);
  save();
}

// are the conditions for evolving met? Each neglect delays
// evolution by 1 level, and it must also be well cared for at that moment
// (no stat below 40). It does NOT evolve by itself: the user triggers it
// by tapping the pet (evolve()), so they see the transformation.
bool Pet::canEvolveNow() const {
  if (isEgg() || sleeping || ceremony != CER_NONE) return false;
  const DexEntry &d = DEX_TBL[speciesId];
  if (d.evolvesTo == 0) return false;
  return level() >= (uint16_t)d.evolveLevel + careMistakes && lowestStat() >= 40;
}

void Pet::evolve() {
  if (!canEvolveNow()) return;
  const DexEntry &d = DEX_TBL[speciesId];
  prevSpeciesId = speciesId;
  int16_t next = d.evolvesTo;
  // with several branches (Eevee, Wurmple...) it prefers one missing from the pokedex
  int n = 0;
  bool missing = false;
  for (int16_t b = 1; b <= DEX_COUNT; b++) {
    if (DEX_TBL[b].evolvesFrom != speciesId) continue;
    bool isNew = !isRegistered(b);
    if (isNew && !missing) {
      missing = true;
      n = 0;
    }
    if (isNew == missing && random(++n) == 0) next = b;
  }
  speciesId = next;
  registerSpecies(speciesId, shiny);
  sfxPlay(SFX_EVOLVE);
  evolveUntil = millis() + EVOLVE_ANIM_MS;
  save();
}

void Pet::feed() { feedBerry(0); }

void Pet::feedBerry(uint8_t color) {
  if (ceremony != CER_NONE) return;
  if (isEgg() || sleeping) return;
  if (lovesBerry(color)) {
    fullness = clamp100(fullness + 35);
    joy = clamp100(joy + 10);
    heartUntil = millis() + HEART_MS;  // "le encanta!"
    berryKnown = true;                 // discovered: shown on the info card
    addBond(2);
  } else {
    fullness = clamp100(fullness + 25);
  }
  eatUntil = millis() + EAT_ANIM_MS;
  registerCare();
  save();
}

void Pet::feedCandy() {
  if (ceremony != CER_NONE) return;
  if (isEgg() || sleeping) return;
  fullness = clamp100(fullness + 10);
  joy = clamp100(joy + 12);
  weight = clamp100(weight + 12);  // treats take their toll
  eatUntil = millis() + EAT_ANIM_MS;
  registerCare();
  save();
}

void Pet::playResult(uint16_t fullScore) {
  if (ceremony != CER_NONE || isEgg()) return;
  // the record keeps the full score; rewards are capped at 255 as before (#48)
  uint8_t score = fullScore > 255 ? 255 : (uint8_t)fullScore;
  uint8_t v = trSpe + score / 5;  // playing trains speed
  trSpe = v > 100 ? 100 : v;
  joy = clamp100(joy + 5 + (score > 15 ? 30 : score * 2));
  energy = dropTo(energy, 10 + score / 2, 5);
  fullness = dropTo(fullness, 5, 5);
  int burn = (int)weight - score * 2;  // exercise burns weight
  weight = burn > 0 ? burn : 0;
  if (score >= 5) heartUntil = millis() + HEART_MS;
  if (fullScore > gameHi) gameHi = fullScore;  // new record
  addBond(2);
  registerCare();
  save();
}

// punching bag: hits train strength. Returns the gain.
uint8_t Pet::trainStrength(uint16_t hits) {
  if (ceremony != CER_NONE || isEgg()) return 0;
  uint8_t gain = hits / 4;   // ~4 hits = 1 training point
  if (gain > 18) gain = 18;  // cap per session: STR is forged slowly
  uint8_t antes = trAtk;
  uint16_t v = (uint16_t)trAtk + gain;
  trAtk = v > 100 ? 100 : (uint8_t)v;
  gain = trAtk - antes;            // what actually went in: when capped at 100 the
                                   // screen announced +18 even if less fit
  energy = dropTo(energy, 12, 5);  // cansa
  fullness = dropTo(fullness, 5, 5);
  int burn = (int)weight - hits / 3;  // it burns weight too
  weight = burn > 0 ? burn : 0;
  joy = clamp100(joy + 6);
  if (hits >= 20) heartUntil = millis() + HEART_MS;
  if (hits > strHi) strHi = hits;  // hit record
  addBond(2);
  registerCare();
  save();
  return gain;
}

void Pet::play() {
  if (ceremony != CER_NONE) return;
  if (isEgg() || sleeping) return;
  joy = clamp100(joy + 25);
  energy = clamp100(energy - 10);
  fullness = clamp100(fullness - 5);
  heartUntil = millis() + HEART_MS;
  addBond(2);
  registerCare();
  save();
}

void Pet::toggleLight() {
  if (ceremony != CER_NONE) return;
  if (isEgg()) return;
  sleeping = !sleeping;
  save();
}

void Pet::clean() {
  if (ceremony != CER_NONE) return;
  poops = 0;
  hygiene = 100;
  addBond(1);
  registerCare();
  save();
}

void Pet::caress() {
  if (ceremony != CER_NONE) return;
  if (isEgg() || sleeping) return;
  joy = clamp100(joy + 5);
  heartUntil = millis() + HEART_MS;
  addBond(1);
  registerCare();
}

void Pet::eggTap() {
  if (!isEgg()) return;
  if (++eggTaps >= 3)
    hatch();
  else
    save();
}

PetMood Pet::mood() const {
  if (sleeping) return MOOD_SLEEPING;
  if (eating()) return MOOD_EATING;
  if (lowestStat() < 25) return MOOD_SAD;
  return MOOD_HAPPY;
}

void Pet::save() {
  ticksSinceSave = 0;
  pendingSave = false;
  prefs.putUChar("full", fullness);
  prefs.putUChar("joy", joy);
  prefs.putUChar("ene", energy);
  prefs.putUChar("hyg", hygiene);
  prefs.putUChar("poop", poops);
  prefs.putUChar("wgt", weight);
  prefs.putUChar("gatk", geneAtk);
  prefs.putUChar("gdef", geneDef);
  prefs.putUChar("gspe", geneSpe);
  prefs.putUChar("tatk", trAtk);
  prefs.putUChar("tdef", trDef);
  prefs.putUChar("tspe", trSpe);
  prefs.putBool("bk", berryKnown);
  prefs.putBool("shy", shiny);
  prefs.putBool("eshy", eggShiny);
  prefs.putBool("stpk", starterPick);
  prefs.putBytes("dexsh", dexShinyReg, sizeof(dexShinyReg));
  prefs.putUInt("age", ageMinutes);
  prefs.putShort("dexn", speciesId);
  prefs.putShort("eggT2", eggTarget);
  prefs.putUChar("crack", eggTaps);
  prefs.putUChar("mist", careMistakes);
  prefs.putBool("sleep", sleeping);
  prefs.putUChar("lend", lastEnd);
  if (lastSeenEpoch) prefs.putUInt("seen", lastSeenEpoch);
  prefs.putBytes("dexreg", dexReg, sizeof(dexReg));
  prefs.putUShort("strk", streak);
  prefs.putUShort("bstrk", bestStreak);
  prefs.putUInt("cday", lastCareDay);
  prefs.putUChar("bond", bond);
  prefs.putUShort("medal", medals);
  prefs.putUShort("tmedal", totalMedals);
  prefs.putUShort("mstone", lastMilestone);
  prefs.putUShort("ghi", gameHi);
  prefs.putUShort("shi", strHi);
  prefs.putString("nick", nick);
  prefs.putBool("bye", saidBye);
}

void Pet::load() {
  fullness = prefs.getUChar("full", 80);
  joy = prefs.getUChar("joy", 80);
  energy = prefs.getUChar("ene", 80);
  hygiene = prefs.getUChar("hyg", 100);
  poops = prefs.getUChar("poop", 0);
  weight = prefs.getUChar("wgt", 0);
  geneAtk = prefs.getUChar("gatk", 0);
  geneDef = prefs.getUChar("gdef", 0);
  geneSpe = prefs.getUChar("gspe", 0);
  if (geneAtk == 0) {  // pet predates genes: single roll now
    geneAtk = 90 + random(21);
    geneDef = 90 + random(21);
    geneSpe = 90 + random(21);
  }
  trAtk = prefs.getUChar("tatk", 0);
  trDef = prefs.getUChar("tdef", 0);
  trSpe = prefs.getUChar("tspe", 0);
  berryKnown = prefs.getBool("bk", false);
  shiny = prefs.getBool("shy", false);
  eggShiny = prefs.getBool("eshy", false);
  starterPick = prefs.getBool("stpk", false);
  prefs.getBytes("dexsh", dexShinyReg, sizeof(dexShinyReg));
  ageMinutes = prefs.getUInt("age", 0);
  if (prefs.isKey("dexn")) {
    speciesId = prefs.getShort("dexn", -1);
    eggTarget = prefs.getShort("eggT2", 4);
  } else {
    // migration from the version with flash indices (0-8)
    static const uint8_t OLD2DEX[9] = {4, 5, 6, 1, 2, 3, 7, 8, 9};
    int8_t old = prefs.getChar("spec", -1);
    speciesId = (old >= 0 && old < 9) ? OLD2DEX[old] : -1;
    int8_t oldT = prefs.getChar("eggT", 0);
    eggTarget = (oldT >= 0 && oldT < 9) ? OLD2DEX[oldT] : 4;
  }
  eggTaps = prefs.getUChar("crack", 0);
  careMistakes = prefs.getUChar("mist", 0);
  sleeping = prefs.getBool("sleep", false);
  lastEnd = prefs.getUChar("lend", CER_NONE);
  prefs.getBytes("dexreg", dexReg, sizeof(dexReg));
  streak = prefs.getUShort("strk", 0);
  bestStreak = prefs.getUShort("bstrk", 0);
  lastCareDay = prefs.getUInt("cday", 0);
  bond = prefs.getUChar("bond", 0);
  medals = prefs.getUShort("medal", 0);
  totalMedals = prefs.getUShort("tmedal", 0);
  lastMilestone = prefs.getUShort("mstone", 0);
  gameHi = prefs.getUShort("ghi", 0);
  strHi = prefs.getUShort("shi", 0);
  prefs.getString("nick", nick, sizeof(nick));
  saidBye = prefs.getBool("bye", false);
  char key[8];
  for (int i = 0; i < BOX_SLOTS; i++) {
    snprintf(key, sizeof(key), "b%d", i);
    if (!prefs.isKey(key)) continue;
    BoxMon m;
    if (prefs.getBytes(key, &m, sizeof(m)) != sizeof(m) || m.species < 1 || m.species > DEX_COUNT) continue;
    m.nick[sizeof(m.nick) - 1] = 0;
    box[i] = m;
  }
  // seed: the current pet counts as bred (old saves)
  if (speciesId >= 1) registerSpecies(speciesId, shiny);
}

// ---------- box ----------

uint16_t Pet::boxCount() const {
  uint16_t n = 0;
  for (auto &m : box)
    if (m.species) n++;
  return n;
}

int Pet::boxNth(int n) const {
  for (int i = 0; i < BOX_SLOTS; i++)
    if (box[i].species && n-- == 0) return i;
  return -1;
}

int Pet::freeSlot() const {
  for (int i = 0; i < BOX_SLOTS; i++)
    if (!box[i].species) return i;
  return -1;
}

void Pet::writeSlot(int i) {
  char key[8];
  snprintf(key, sizeof(key), "b%d", i);
  if (!box[i].species)
    prefs.remove(key);
  else if (prefs.putBytes(key, &box[i], sizeof(BoxMon)) != sizeof(BoxMon))
    box[i].species = 0;
}

// Stores the current Pokemon; false if it could not be written.
bool Pet::boxCurrent() {
  int i = freeSlot();
  if (isEgg() || i < 0) return false;
  BoxMon &m = box[i];
  m = {};
  m.species = speciesId;
  m.age = ageMinutes;
  memcpy(m.nick, nick, sizeof(m.nick));
  m.fullness = fullness;
  m.joy = joy;
  m.energy = energy;
  m.hygiene = hygiene;
  m.weight = weight;
  m.geneAtk = geneAtk;
  m.geneDef = geneDef;
  m.geneSpe = geneSpe;
  m.trAtk = trAtk;
  m.trDef = trDef;
  m.trSpe = trSpe;
  m.flags = (shiny ? BOX_SHINY : 0) | (berryKnown ? BOX_BERRY : 0) | (saidBye ? BOX_SAID_BYE : 0);
  m.mistakes = careMistakes;
  m.bond = bond;
  m.medals = medals;
  writeSlot(i);
  return m.species != 0;
}

// The current Pokemon is stored before the other one leaves its slot, so losing
// power halfway can leave a duplicate but never lose one.
bool Pet::takeOut(int slot) {
  if (slot < 0 || slot >= BOX_SLOTS || !box[slot].species) return false;
  if (isEgg() || ceremony != CER_NONE || !boxCurrent()) return false;
  const BoxMon m = box[slot];
  speciesId = m.species;
  prevSpeciesId = -1;
  ageMinutes = m.age;
  memcpy(nick, m.nick, sizeof(nick));
  fullness = m.fullness;
  joy = m.joy;
  energy = m.energy;
  hygiene = m.hygiene;
  weight = m.weight;
  geneAtk = m.geneAtk;
  geneDef = m.geneDef;
  geneSpe = m.geneSpe;
  trAtk = m.trAtk;
  trDef = m.trDef;
  trSpe = m.trSpe;
  shiny = m.flags & BOX_SHINY;
  berryKnown = m.flags & BOX_BERRY;
  saidBye = m.flags & BOX_SAID_BYE;
  careMistakes = m.mistakes;
  bond = m.bond;
  medals = m.medals;
  poops = 0;
  sleeping = false;
  neglectTicks = 0;
  goodTicks = 0;
  mistakeCooldown = 0;
  evoDeclinedLv = 0;
  farDeclinedAge = 0;
  eatUntil = evolveUntil = 0;
  save();
  freeFromBox(slot);
  return true;
}

void Pet::freeFromBox(int slot) {
  if (slot < 0 || slot >= BOX_SLOTS) return;
  box[slot].species = 0;
  writeSlot(slot);
}

bool Pet::catchWild(int16_t dex, bool isShiny, uint16_t lvl) {
  if (dex < 1 || dex > DEX_COUNT) return false;
  registerSpecies(dex, isShiny);
  bool stored = false;
  if (!boxFull()) {
    int i = freeSlot();
    BoxMon &m = box[i];
    m = {};
    m.species = dex;
    m.age = (uint32_t)(lvl > 1 ? lvl - 1 : 0) * MINUTES_PER_LEVEL;
    m.fullness = m.joy = m.energy = 80;
    m.hygiene = 100;
    m.geneAtk = 90 + random(21);
    m.geneDef = 90 + random(21);
    m.geneSpe = 90 + random(21);
    m.flags = isShiny ? BOX_SHINY : 0;
    writeSlot(i);
    stored = m.species != 0;
  }
  save();
  return stored;
}

// Legendaries follow the egg rule (25 registered first). Evolved forms only show
// up at a level they could have evolved at. Missing species are 3 times as likely.
int16_t Pet::pickWild(uint16_t lvl) const {
  int r = random(100);
  uint8_t tier = R_COMUN;
  if (r < 3 && registeredCount() >= 25)
    tier = R_LEGENDARIO;
  else if (r < 25)
    tier = R_RARO;
  else if (r < 50)
    tier = R_EVO;
  for (;;) {
    int16_t pick = 0;
    int total = 0;
    for (int16_t d = 1; d <= DEX_COUNT; d++) {
      const DexEntry &e = DEX_TBL[d];
      if (e.rarity != tier || (tier == R_EVO && DEX_TBL[e.evolvesFrom].evolveLevel > lvl)) continue;
      int w = isRegistered(d) ? 1 : 3;
      total += w;
      if (random(total) < w) pick = d;
    }
    if (pick) return pick;
    tier = R_COMUN;  // no evolved form fits this level
  }
}
