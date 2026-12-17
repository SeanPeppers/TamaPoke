// Box (pet.cpp) and wild battles (battle.h).
#include "framework.h"
#include "shim/Arduino.h"
#include "src/game/pet.h"
#include "src/game/battle.h"

static void makePet(Pet &p, int16_t dex) {
  mockNvsReset();
  mockSetMillis(0);
  p.begin();
  if (p.awaitingStarter()) p.chooseStarter(dex);
  for (int i = 0; i < 3; i++) p.eggTap();
}

static void finishCeremony(Pet &p) {
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
}

TEST(box, goodbye_stores_and_take_out_restores_everything) {
  Pet p;
  makePet(p, 6);
  p.ageMinutes = FAREWELL_AGE_MIN;
  p.shiny = true;
  p.trAtk = 33;
  p.geneDef = 107;
  p.rename("ZARD");
  p.startFarewell();
  finishCeremony(p);
  CHECK(p.isEgg());
  CHECK_EQ(p.boxCount(), (uint16_t)1);
  CHECK_MSG(!p.takeOut(p.boxNth(0)), "an egg has to hatch first");
  for (int i = 0; i < 3; i++) p.eggTap();
  int16_t hatched = p.speciesId;
  CHECK(p.takeOut(p.boxNth(0)));

  Pet q;  // after a restart
  q.begin();
  CHECK_EQ(q.speciesId, (int16_t)6);
  CHECK(q.shiny);
  CHECK_EQ(q.trAtk, (uint8_t)33);
  CHECK_EQ(q.geneDef, (uint8_t)107);
  CHECK_EQ(q.ageMinutes, (uint32_t)FAREWELL_AGE_MIN);
  CHECK_STREQ(q.nick, "ZARD");
  CHECK_MSG(!q.canFarewellNow(), "one goodbye per Pokemon");
  CHECK_EQ(q.boxCount(), (uint16_t)1);
  CHECK_EQ(q.boxSlot(q.boxNth(0)).species, hatched);
}

TEST(box, runaway_is_not_stored) {
  Pet p;
  makePet(p, 4);
  p.startRunaway();
  finishCeremony(p);
  CHECK(p.isEgg());
  CHECK_EQ(p.boxCount(), (uint16_t)0);
}

TEST(box, full_box_never_loses_the_current_pokemon) {
  Pet p;
  makePet(p, 4);
  while (p.catchWild(393, false, 5)) {}
  CHECK_EQ(p.boxCount(), (uint16_t)(BOX_SLOTS - 1));
  CHECK(p.isRegistered(393));
  CHECK(!p.isShinyRegistered(393));
  p.release();
  CHECK_EQ(p.ceremony, (uint8_t)CER_NONE);
  CHECK_EQ(p.speciesId, (int16_t)4);
  CHECK_MSG(p.takeOut(p.boxNth(0)), "swapping still works when full");
  CHECK_EQ(p.speciesId, (int16_t)393);
  CHECK_EQ(p.level(), (uint16_t)5);
  CHECK_EQ(p.boxCount(), (uint16_t)(BOX_SLOTS - 1));
}

TEST(box, old_save_with_151_species_still_loads) {
  mockNvsReset();
  Preferences old;
  old.begin("tamapoke", false);
  uint8_t reg[19] = { 0x09 };  // 1 and 4
  old.putBool("init", true);
  old.putBytes("dexreg", reg, sizeof(reg));
  old.putShort("dexn", 1);
  old.putUInt("age", 600);
  Pet p;
  p.begin();
  CHECK_EQ(p.registeredCount(), (uint16_t)2);
  CHECK_EQ(p.speciesId, (int16_t)1);
  CHECK_EQ(p.level(), (uint16_t)11);
  CHECK_EQ(p.boxCount(), (uint16_t)0);
}

TEST(battle, wild_pokemon_fit_the_level) {
  Pet p;
  makePet(p, 4);
  int newer = 0;
  for (int i = 0; i < 3000; i++) {
    int16_t d = p.pickWild(5);
    CHECK_RANGE(d, (int16_t)1, (int16_t)DEX_COUNT);
    CHECK_MSG(DEX_TBL[d].rarity != R_LEGENDARIO, "legendaries need 25 registered");
    if (DEX_TBL[d].rarity == R_EVO) CHECK(DEX_TBL[DEX_TBL[d].evolvesFrom].evolveLevel <= 5);
    if (d > 151) newer++;
  }
  CHECK(newer > 1000);
}

TEST(battle, rules) {
  CHECK_EQ(timingPos(0, 1000), 0);
  CHECK_EQ(timingPos(500, 1000), 50);
  CHECK_EQ(timingPos(1000, 1000), 100);
  CHECK_EQ(timingPos(1500, 1000), 50);
  CHECK_EQ((int)timingQuality(50), 2);
  CHECK_EQ((int)timingQuality(70), 1);
  CHECK_EQ((int)timingQuality(95), 0);
  CHECK_EQ(dodgeDamage(2, 300, 1), 0);
  CHECK(attackDamage(2, 60, 60) > attackDamage(1, 60, 60));
  CHECK_EQ(catchChance(R_COMUN, 0), 95);
  CHECK_EQ(catchChance(R_LEGENDARIO, 60), 25);
}
