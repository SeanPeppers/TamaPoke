// Power policy (power.h).
#include "framework.h"
#include "src/board/power.h"
#include "src/board/audio.h"

static PowerCtx ctx(uint32_t idle) {
  PowerCtx c = {};
  c.idleMs = idle;
  c.usb = false;
  c.batPct = 80;
  return c;
}

TEST(power, idleSince_does_not_underflow_if_the_touch_is_after_the_clock_read) {
  CHECK_EQ((int)idleSince(1000, 400), 600);
  CHECK_EQ((int)idleSince(1000, 1000), 0);
  CHECK_EQ((int)idleSince(1000, 1002), 0);               // the touch was handled 2 ms after the clock was read
  CHECK_EQ((int)dimStageFor(idleSince(1000, 1002)), (int)DIM_AWAKE);
  CHECK_EQ((int)idleSince(5, 0xFFFFFFF0u), 21);
  CHECK(idleSince(0x90000000u, 0) == 0x90000000u);       // 28 days untouched: not mistaken for a future touch          // 49-day clock wrap
}

TEST(power, dimming_stages_are_the_usual_ones) {
  CHECK_EQ((int)dimStageFor(0), (int)DIM_AWAKE);
  CHECK_EQ((int)dimStageFor(90000), (int)DIM_AWAKE);
  CHECK_EQ((int)dimStageFor(90001), (int)DIM_LOW);
  CHECK_EQ((int)dimStageFor(300000), (int)DIM_LOW);
  CHECK_EQ((int)dimStageFor(300001), (int)DIM_OFF);
}

TEST(power, brightness_is_unchanged_with_a_normal_battery) {
  PowerCtx c = ctx(0);
  CHECK_EQ((int)brightnessFor(c), 145);       // battery
  c.usb = true;
  CHECK_EQ((int)brightnessFor(c), 180);       // USB
  c = ctx(100000);
  CHECK_EQ((int)brightnessFor(c), 60);        // dimmed
  c.sleeping = true;
  CHECK_EQ((int)brightnessFor(c), 10);
  c = ctx(400000);
  CHECK_EQ((int)brightnessFor(c), 8);
  c = ctx(0);
  c.screenOff = true;
  CHECK_EQ((int)brightnessFor(c), 0);
}

TEST(power, with_a_low_battery_brightness_is_capped_and_never_raised) {
  PowerCtx c = ctx(0);
  c.batPct = 15;
  CHECK_EQ((int)brightnessFor(c), 100);
  c.batPct = 5;
  CHECK_EQ((int)brightnessFor(c), 60);
  c.charging = true;                           // charging: no restrictions
  CHECK_EQ((int)brightnessFor(c), 145);
  c = ctx(100000);
  c.batPct = 5;
  CHECK_EQ((int)brightnessFor(c), 60);         // the cap does not raise an already lower brightness
  c = ctx(400000);
  c.batPct = 5;
  CHECK_EQ((int)brightnessFor(c), 8);
}

TEST(power, frame_period_grows_with_inactivity_and_is_never_zero_with_the_screen_on) {
  uint32_t prev = 0;
  for (uint32_t idle = 0; idle <= 600000; idle += 1000) {
    PowerCtx c = ctx(idle);
    uint32_t ms = frameIntervalMs(c);
    CHECK(ms >= 100);
    CHECK(ms >= prev);
    prev = ms;
  }
  CHECK_EQ((int)frameIntervalMs(ctx(0)), 100);        // active: 10 fps as always
  CHECK_EQ((int)frameIntervalMs(ctx(70000)), 150);
  CHECK_EQ((int)frameIntervalMs(ctx(100000)), 250);
  CHECK_EQ((int)frameIntervalMs(ctx(400000)), 1000);
}

TEST(power, the_game_and_the_screen_off_override_the_rest) {
  PowerCtx g = ctx(200000);
  g.gameOpen = true;
  CHECK_EQ((int)frameIntervalMs(g), 85);               // the physics is tuned to 85 ms
  g.batPct = 5;
  CHECK_EQ((int)frameIntervalMs(g), 85);
  PowerCtx off = ctx(0);
  off.screenOff = true;
  CHECK_EQ((int)frameIntervalMs(off), 0);
}

TEST(power, asleep_and_low_battery_draw_less) {
  PowerCtx c = ctx(0);
  c.sleeping = true;
  CHECK_EQ((int)frameIntervalMs(c), 100);              // asleep but in use: smooth
  c.idleMs = 70000;
  CHECK_EQ((int)frameIntervalMs(c), 500);              // asleep and untouched: almost nothing moves
  c = ctx(0);
  c.batPct = 15;
  CHECK_EQ((int)frameIntervalMs(c), 200);
  c.usb = true;                                        // on USB there is no battery saving
  CHECK_EQ((int)frameIntervalMs(c), 100);
}

TEST(power, the_amplifier_is_only_on_with_the_pet_awake_and_active) {
  PowerCtx c = ctx(1000);
  CHECK(amplifierWanted(c));
  c.sleeping = true;
  CHECK(!amplifierWanted(c));
  c = ctx(100000);
  CHECK(!amplifierWanted(c));
  c = ctx(0);
  c.screenOff = true;
  CHECK(!amplifierWanted(c));
}

TEST(power, light_sleep_with_the_screen_off_or_nearly_off_and_no_usb) {
  PowerCtx c = ctx(0);
  CHECK(!lightSleepAllowed(c));                        // in use: no
  c.idleMs = 100000;
  CHECK(!lightSleepAllowed(c));                        // dimmed: not yet
  c.idleMs = 400000;
  CHECK(lightSleepAllowed(c));                         // nearly off: yes
  c.usb = true;
  CHECK(!lightSleepAllowed(c));                        // never on USB
  c = ctx(0);
  c.screenOff = true;
  CHECK(lightSleepAllowed(c));
  c.usb = true;
  CHECK(!lightSleepAllowed(c));
  CHECK_EQ((int)idleDelayMs(c), 20);
  c.screenOff = false;
  CHECK_EQ((int)idleDelayMs(c), 1);
}

TEST(power, the_battery_is_read_less_often_with_the_screen_off) {
  CHECK_EQ((int)powerCacheMs(ctx(0)), 2000);
  CHECK_EQ((int)powerCacheMs(ctx(400000)), 10000);
  PowerCtx off = ctx(0);
  off.screenOff = true;
  CHECK_EQ((int)powerCacheMs(off), 10000);
}

// Scenario: the pet is touched and then left alone for 10 minutes. We count the frames pushed
// (each one is 466*466*2 bytes over QSPI) under the old policy (always 10 fps, 1 ms pause)
// and under the new one.
TEST(power, ten_minutes_untouched_push_much_less_than_before) {
  const uint32_t frameBytes = 466u * 466u * 2u;
  uint64_t before = 0, after = 0;
  uint32_t lastAfter = 0;
  for (uint32_t t = 0; t < 600000; t += 10) {
    if (t % 100 == 0) before += frameBytes;           // before: one frame every 100 ms
    uint32_t iv = frameIntervalMs(ctx(t));
    if (iv && t - lastAfter >= iv) { after += frameBytes; lastAfter = t; }
  }
  double ratio = (double)after / (double)before;
  CHECK(ratio < 0.35);                                 // at least 65 % less QSPI data (comes out ~0.32)
}

TEST(power, with_the_screen_off_and_no_usb_the_loop_wakes_five_times_a_second) {
  PowerCtx c = ctx(0);
  c.screenOff = true;
  CHECK(lightSleepAllowed(c));
  CHECK_EQ(1000 / POWER_SLEEP_MS, 5);                  // before: 1000 wakeups per second
}

TEST(power, the_default_brightness_floor_is_zero_and_changes_nothing) {
  CHECK_EQ((int)BRIGHTNESS_FLOOR, 0);
  PowerCtx c = ctx(0);
  c.sleeping = true;
  CHECK_EQ((int)brightnessFor(c), 25);
  c = ctx(400000);
  CHECK_EQ((int)brightnessFor(c), 8);
}

TEST(power, a_nonzero_floor_raises_the_dark_levels_but_not_the_screen_off) {
  PowerCtx c = ctx(0);
  c.sleeping = true;
  CHECK_EQ((int)brightnessForFloor(c, 80), 80);    // asleep
  c.idleMs = 100000;
  CHECK_EQ((int)brightnessForFloor(c, 80), 80);    // dimmed and asleep (10)
  c = ctx(400000);
  CHECK_EQ((int)brightnessForFloor(c, 80), 80);    // nearly off (8)
  c = ctx(0);
  CHECK_EQ((int)brightnessForFloor(c, 80), 145);   // awake: the floor does not apply
  c = ctx(100000);
  c.batPct = 5;
  CHECK_EQ((int)brightnessForFloor(c, 80), 60);    // dimmed: the floor never exceeds the awake brightness with the battery cap (60)
  c.batPct = 15;
  CHECK_EQ((int)brightnessForFloor(c, 80), 80);    // with a low battery (cap 100) the floor does apply
  c.screenOff = true;
  CHECK_EQ((int)brightnessForFloor(c, 80), 0);     // off is still 0
}

TEST(power, the_floor_only_applies_asleep_or_dimmed_and_is_capped_at_the_awake_level) {
  const uint8_t F = 170;
  for (uint8_t u = 0; u < 3; u++) {
    PowerCtx c = ctx(0);
    c.userDim = u;
    uint8_t awake = brightnessForFloor(c, 0);
    CHECK_EQ((int)brightnessForFloor(c, F), (int)awake);       // awake: the level rules, no floor
    uint8_t cap = awake < F ? awake : F;                        // cap: what it would shine awake
    c.sleeping = true;
    CHECK_EQ((int)brightnessForFloor(c, F), (int)cap);          // asleep
    c.idleMs = 100000;
    CHECK_EQ((int)brightnessForFloor(c, F), (int)cap);          // DIM_LOW asleep
    c.sleeping = false;
    CHECK_EQ((int)brightnessForFloor(c, F), (int)cap);          // DIM_LOW
    c.idleMs = 400000;
    CHECK_EQ((int)brightnessForFloor(c, F), (int)cap);          // DIM_OFF
    c.screenOff = true;
    CHECK_EQ((int)brightnessForFloor(c, F), 0);                 // off: 0
  }
  // high (145 on battery): asleep rises to 145; medium 87 and low 43: dimmed never above awake
  PowerCtx c = ctx(100000);
  c.usb = true;
  CHECK_EQ((int)brightnessForFloor(c, F), 170);               // 180 awake, floor 170
  c.userDim = 1;
  CHECK_EQ((int)brightnessForFloor(c, F), 108);               // 180 at 60 %
  c.userDim = 2;
  CHECK_EQ((int)brightnessForFloor(c, F), 54);                // 180 at 30 %
  c.idleMs = 0;
  CHECK_EQ((int)brightnessForFloor(c, F), 54);                // awake: the level rules
}

// reference: the logic from before the floor, written separately, so Waveshare (floor 0) does not change
static uint8_t brightnessReference(const PowerCtx &c) {
  if (c.screenOff) return 0;
  uint8_t stage = c.idleMs > POWER_DIM2_MS ? DIM_OFF : c.idleMs > POWER_DIM1_MS ? DIM_LOW : DIM_AWAKE;
  uint8_t t = c.sleeping ? 25 : (c.usb ? 180 : 145);
  if (stage == DIM_LOW) t = c.sleeping ? 10 : 60;
  else if (stage == DIM_OFF) t = 8;
  bool nobat = c.batPct >= 0 && !c.charging && !c.usb;
  if (nobat && c.batPct < 10 && t > 60) t = 60;
  else if (nobat && c.batPct < 20 && t > 100) t = 100;
  if (c.userDim) {
    t = (uint8_t)((uint16_t)t * (c.userDim == 1 ? 60 : c.userDim >= 2 ? 30 : 100) / 100);
    if (t < 2) t = 2;
  }
  return t;
}

TEST(power, with_a_zero_floor_brightness_is_identical_to_before_in_every_combination) {
  const uint32_t idles[] = {0, 90000, 100000, 300000, 400000};
  const int bats[] = {-1, 0, 5, 9, 10, 15, 19, 20, 80, 100};
  int n = 0;
  for (int sl = 0; sl < 2; sl++)
    for (uint32_t idle : idles)
      for (int usb = 0; usb < 2; usb++)
        for (int bat : bats)
          for (int ch = 0; ch < 2; ch++)
            for (uint8_t u = 0; u < 3; u++)
              for (int off = 0; off < 2; off++) {
                PowerCtx c = {};
                c.sleeping = sl;
                c.idleMs = idle;
                c.usb = usb;
                c.batPct = bat;
                c.charging = ch;
                c.userDim = u;
                c.screenOff = off;
                CHECK_EQ((int)brightnessForFloor(c, 0), (int)brightnessReference(c));
                n++;
              }
  CHECK_EQ(n, 2 * 5 * 2 * 10 * 2 * 3 * 2);
}

TEST(power, the_settings_level_scales_brightness_and_keeps_the_order) {
  PowerCtx c = ctx(0);
  c.userDim = 1;
  CHECK_EQ((int)brightnessFor(c), 87);         // 145 at 60 %
  c.userDim = 2;
  CHECK_EQ((int)brightnessFor(c), 43);         // 145 at 30 %
  c.usb = true;
  CHECK_EQ((int)brightnessFor(c), 54);
  // at low, each step stays below the previous one and never reaches 0
  c = ctx(0);
  c.userDim = 2;
  uint8_t awake = brightnessFor(c);
  c.idleMs = 100000;
  uint8_t low = brightnessFor(c);
  c.sleeping = true;
  uint8_t lowSleep = brightnessFor(c);
  c.idleMs = 400000;
  uint8_t off = brightnessFor(c);
  CHECK(awake > low);
  CHECK(low > lowSleep);
  CHECK(lowSleep >= 2);
  CHECK(off >= 2);
  c.screenOff = true;
  CHECK_EQ((int)brightnessFor(c), 0);          // off with PWR is still 0
  c = ctx(0);
  c.batPct = 5;
  c.userDim = 2;
  CHECK_EQ((int)brightnessFor(c), 18);         // critical-battery cap first, then the level
}

TEST(power, volume_levels_go_down_and_high_is_the_usual_one) {
  CHECK_EQ((int)sfxAmp(0), 5000);
  CHECK(sfxAmp(1) < sfxAmp(0));
  CHECK(sfxAmp(2) < sfxAmp(1));
  CHECK(sfxAmp(2) > 0);
  CHECK_EQ((int)sfxAmp(7), (int)sfxAmp(2));   // a stray saved value does not raise the volume
}
