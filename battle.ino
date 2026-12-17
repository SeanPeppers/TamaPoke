enum : uint8_t { BT_INTRO, BT_ATTACK, BT_HIT, BT_DODGE, BT_HURT, BT_AIM, BT_THROW, BT_SHAKE, BT_END };
#define GAME_EXIT_Y 40  // touching above this leaves the game
#define BALL_X CX
#define BALL_Y 385
#define THROW_MS 450UL
#define SHAKE_MS 1900UL
#define WILD_AIM_Y 190  // height at which a thrown ball reaches the wild Pokemon
#define WILD_HIT_RADIUS 60

struct {
  uint8_t phase;
  uint32_t t0;  // start of the current phase
  int16_t dex;
  bool shiny, isNew, holds, caught, stored;
  uint16_t lvl;
  int hp, hpMax, myHp, myHpMax;
  uint8_t balls, quality;
  int throwX;  // where the ball crosses WILD_AIM_Y
} bt;

void setPhase(uint8_t phase) {
  bt.phase = phase;
  bt.t0 = millis();
}

void startGame(int16_t dex) {
  if (pet.isEgg() || pet.sleeping || pet.ceremony) return;
  bt = {};
  int lvl = (int)pet.level() + random(-3, 3);
  bt.lvl = lvl < 2 ? 2 : lvl;
  bt.dex = dex ? dex : pet.pickWild(bt.lvl);
  bt.shiny = pet.rollShiny();
  bt.isNew = !pet.isRegistered(bt.dex);
  bt.hp = bt.hpMax = battleHp(DEX_TBL[bt.dex].bHp);
  bt.myHp = bt.myHpMax = battleHp(DEX_TBL[pet.speciesId].bHp);
  bt.balls = BALLS_PER_WILD;
  galleryPmd.load(bt.dex, bt.shiny);  // the gallery cannot be open during the game
  gameOpen = true;
  setPhase(BT_INTRO);
}

void leaveGame() {
  gameOpen = false;
  galleryPmd.unload();
}

void endGame(bool caught) {
  bt.caught = caught;
  if (caught) bt.stored = pet.catchWild(bt.dex, bt.shiny, bt.lvl);
  pet.playResult((bt.hp <= 0 ? 10 : 4) + (caught ? 5 : 0));
  sfxPlay(caught ? SFX_MEDAL : SFX_DENY);
  setPhase(BT_END);
}

uint32_t dodgeSweepMs() {
  int ms = 900 + ((int)pet.speStat() - (DEX_TBL[bt.dex].bSpe + bt.lvl)) * 4;
  return ms < 600 ? 600 : ms > 1400 ? 1400 : ms;
}

int wildX(uint32_t now) {
  return CX + (int)(95 * sinf((now - bt.t0) * (0.0016f + DEX_TBL[bt.dex].bSpe * 0.00001f)));
}

void resolveDodge(uint8_t quality) {
  bt.quality = quality;
  bt.myHp -= dodgeDamage(quality, DEX_TBL[bt.dex].bAtk + bt.lvl, pet.defStat());
  sfxPlay(quality == 2 ? SFX_PLAY : SFX_DENY);
  setPhase(BT_HURT);
}

// Attacks count when the finger lands, not when it lifts, so the timing feels right.
void gamePress(int16_t x, int16_t y) {
  if (y < GAME_EXIT_Y) {
    leaveGame();
    return;
  }
  uint32_t el = millis() - bt.t0;
  if (bt.phase == BT_ATTACK) {
    bt.quality = timingQuality(timingPos(el, TIMING_SWEEP_MS));
    bt.hp -= attackDamage(bt.quality, pet.atkStat(), DEX_TBL[bt.dex].bDef + bt.lvl);
    sfxPlay(bt.quality == 2 ? SFX_HEART : SFX_PLAY);
    setPhase(BT_HIT);
  } else if (bt.phase == BT_DODGE && el > 250) {  // ignores a late second tap of the attack
    resolveDodge(timingQuality(timingPos(el, dodgeSweepMs())));
  } else if (bt.phase == BT_END && el > 800) {
    leaveGame();
  }
}

uint32_t wildT0 = 0;  // start of its movement, kept while the ball flies

void gameFlick(int dx, int dy) {
  if (bt.phase != BT_AIM || dy > -40) return;
  bt.throwX = BALL_X + dx * (BALL_Y - WILD_AIM_Y) / -dy;
  wildT0 = bt.t0;
  sfxPlay(SFX_TAP);
  setPhase(BT_THROW);
}

void aimAgain() {
  bt.balls--;
  if (bt.balls)
    setPhase(BT_AIM);
  else
    endGame(false);
}

void stepGame() {
  uint32_t el = millis() - bt.t0;
  switch (bt.phase) {
    case BT_INTRO:
      if (el > 1800) setPhase(BT_ATTACK);
      break;
    case BT_HIT:
      if (el > 900) setPhase(bt.hp <= 0 ? BT_AIM : BT_DODGE);
      break;
    case BT_DODGE:
      if (el > 4000) resolveDodge(0);
      break;
    case BT_HURT:
      if (el > 900) {
        if (bt.myHp <= 0)
          endGame(false);
        else
          setPhase(BT_ATTACK);
      }
      break;
    case BT_ATTACK:
    case BT_AIM:
      if (el > 30000) endGame(false);
      break;  // nobody is playing: it leaves
    case BT_THROW:
      if (el > THROW_MS) {
        uint32_t thrownAt = bt.t0;
        bt.t0 = wildT0;
        int offset = abs(bt.throwX - wildX(millis()));
        bt.t0 = thrownAt;
        if (offset > WILD_HIT_RADIUS) {
          sfxPlay(SFX_DENY);
          aimAgain();
          break;
        }
        bt.holds = random(100) < catchChance(DEX_TBL[bt.dex].rarity, offset);
        sfxPlay(SFX_PLAY);
        setPhase(BT_SHAKE);
      }
      break;
    case BT_SHAKE:
      if (el > SHAKE_MS) {
        if (bt.holds)
          endGame(true);
        else {
          sfxPlay(SFX_DENY);
          aimAgain();
        }
      }
      break;
    case BT_END:
      if (el > 5000) leaveGame();
      break;
  }
}

void gameText(const char *t, int y, uint8_t size, uint16_t color) {
  setSize(size);
  outlinedText(t, centerX(t, size), y, color, UI_INK);
}

void drawFighterInfo(int x, int y, int16_t dex, const char *name, uint16_t lvl, int hp, int hpMax) {
  gfx->fillRoundRect(x, y, 164, 46, 8, UI_WHITE);
  gfx->drawRoundRect(x, y, 164, 46, 8, UI_INK);
  gfx->setTextColor(UI_INK);
  setSize(1);
  setCur(x + 10, y + 8);
  printT(name);
  char lv[10];
  snprintf(lv, sizeof(lv), T(S_LVL_FMT), lvl);
  setCur(x + 154 - textW(lv, 1), y + 8);
  printT(lv);
  if (hp < 0) hp = 0;
  int w = 144 * hp / hpMax;
  gfx->fillRoundRect(x + 10, y + 24, 144, 12, 4, UI_TRACK);
  if (w > 3)
    gfx->fillRoundRect(x + 10, y + 24, w, 12, 4,
                       hp * 2 > hpMax   ? UI_BAR_OK
                       : hp * 5 > hpMax ? UI_BAR_WARN
                                        : UI_BAR_BAD);
}

void drawFighter(PmdMon &m, uint8_t act, int x, int ground, uint32_t t) {
  uint16_t shade = C565(0x30, 0x40, 0x44);
  gfx->fillRect(x - 40, ground - 8, 80, 12, shade);
  gfx->fillRect(x - 56, ground - 4, 112, 4, shade);
  drawPmdActM(m, m.has(act) ? act : (uint8_t)PMD_IDLE, x, ground, t, true, false, 3);
}

void drawTimingBar(const char *label, uint16_t color, int pos) {
  const int w = 250, x = CX - w / 2, y = 378, h = 24;
  gameText(label, 354, 2, UI_WHITE);
  gfx->fillRoundRect(x, y, w, h, 6, color);
  gfx->fillRect(x + w * 28 / 100, y, w * 44 / 100, h, UI_BAR_WARN);
  gfx->fillRect(x + w * 43 / 100, y, w * 14 / 100, h, UI_BAR_OK);
  gfx->drawRoundRect(x, y, w, h, 6, UI_INK);
  gfx->fillRect(x + w * pos / 100 - 4, y - 6, 8, h + 12, UI_INK);
  gfx->fillRect(x + w * pos / 100 - 2, y - 4, 4, h + 8, UI_WHITE);
}

void drawBall(int x, int y, int scale) {
  drawMap(SPR_ICON_PLAY, 16, x - 8 * scale, y - 8 * scale, scale, false);
}

void renderGame() {
  stepGame();
  if (!gameOpen) return;
  drawGameScene();
  uint32_t now = millis(), el = now - bt.t0;
  const char *wildName = dexName(bt.dex);
  char buf[48];
  gameText("x", 14, 2, UI_WHITE);

  if (bt.phase <= BT_HURT) {
    bool hitNow = bt.phase == BT_HIT, hurtNow = bt.phase == BT_HURT;
    int shake = el < 400 ? (int)(6 * sinf(el * 0.06f)) : 0;
    drawFighter(galleryPmd,
                (uint8_t)(hitNow    ? PMD_HURT
                          : hurtNow ? PMD_ATTACK
                                    : PMD_IDLE),
                320 + (hitNow ? shake : 0), 222, hitNow || hurtNow ? el : now);
    drawFighter(pmd,
                hitNow                      ? PMD_ATTACK
                : hurtNow && bt.quality < 2 ? PMD_HURT
                                            : PMD_IDLE,
                140 + (hurtNow && bt.quality < 2 ? shake : 0), 344, hitNow || hurtNow ? el : now);
    drawFighterInfo(64, 104, bt.dex, wildName, bt.lvl, bt.hp, bt.hpMax);
    drawFighterInfo(244, 270, pet.speciesId, pet.nick[0] ? pet.nick : dexName(pet.speciesId), pet.level(),
                    bt.myHp, bt.myHpMax);

    if (bt.phase == BT_INTRO) {
      snprintf(buf, sizeof(buf), "%s%s appeared!", bt.shiny ? "*" : "", wildName);
      gameText(buf, 62, 2, UI_WHITE);
      if (bt.isNew) gameText("NEW!", 366, 3, UI_BAR_BAD);
    } else if (bt.phase == BT_ATTACK) {
      drawTimingBar("Tap on green to ATTACK", UI_TRACK, timingPos(el, TIMING_SWEEP_MS));
    } else if (bt.phase == BT_DODGE) {
      drawTimingBar("Tap on green to DODGE!", UI_BAR_BAD, timingPos(el, dodgeSweepMs()));
    } else if (hitNow) {
      gameText(bt.quality == 2 ? "PERFECT!" : bt.quality == 1 ? "Good hit!" : "Weak hit", 366, 3, UI_WHITE);
    } else {
      gameText(bt.quality == 2 ? "DODGED!" : bt.quality == 1 ? "Grazed" : "Ouch!", 366, 3, UI_WHITE);
    }
  } else if (bt.phase == BT_END) {
    if (bt.caught) {
      drawPmdActM(galleryPmd, PMD_IDLE, CX, 290, now, true, false, 4);
      gameText("GOTCHA!", 56, 4, UI_BAR_WARN);
      snprintf(buf, sizeof(buf), "%s%s", bt.shiny ? "*" : "", wildName);
      gameText(buf, 310, 3, UI_WHITE);
      gameText(bt.stored ? "Sent to your box" : "Box full: Pokedex only", 346, 2, UI_WHITE);
      if (bt.isNew) gameText("New in your Pokedex!", 374, 2, UI_BAR_BAD);
    } else {
      drawPmdAct(pmd.has(PMD_HURT) && bt.hp > 0 ? PMD_HURT : PMD_IDLE, CX, 290, now, true, false, 4);
      snprintf(buf, sizeof(buf), "%s got away", wildName);
      gameText(buf, 320, 2, UI_WHITE);
    }
  } else {  // aiming, throwing, shaking
    uint32_t phaseT0 = bt.t0;
    if (bt.phase == BT_THROW) bt.t0 = wildT0;
    int wx = wildX(now);
    bt.t0 = phaseT0;
    if (bt.phase == BT_SHAKE) {
      int wobble = el < 300 ? 0 : (int)(9 * sinf((el - 300) * 0.0118f));
      drawBall(bt.throwX + wobble, 226, 3);
      gameText(". . .", 90, 3, UI_WHITE);
    } else {
      drawFighter(galleryPmd, PMD_IDLE, wx, 250, now);
      if (bt.phase == BT_AIM) {
        snprintf(buf, sizeof(buf), "%s is worn out", wildName);
        gameText(buf, 62, 2, UI_WHITE);
        gameText("Flick the ball at it!", 300, 2, UI_WHITE);
        drawBall(BALL_X, BALL_Y, 4);
      } else {
        float t = (float)el / THROW_MS;
        if (t > 1) t = 1;
        int x = BALL_X + (int)((bt.throwX - BALL_X) * t);
        int y = BALL_Y + (int)((WILD_AIM_Y - BALL_Y) * t) - (int)(60 * sinf(t * PI));
        drawBall(x, y, t < 0.5f ? 4 : 3);
      }
    }
    for (int i = 0; i < bt.balls; i++) drawBall(CX - (bt.balls - 1) * 11 + i * 22, 440, 1);
  }
  flushUI();
}
