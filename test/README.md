# Tests

A test suite that runs **on the PC, no board needed**. It compiles the pure
firmware logic (`pet.cpp`, `i18n.cpp`, `dex.h`, ...) against small Arduino
shims and runs it with a fake clock and a fake `random()`, so results are
deterministic and take under a second.

Run everything (formatting, linters, all tests) from the repo root:

```bash
tools/check.sh
```

Or the test parts only:

```bash
./test/run_tests.sh           # firmware logic + tools tests
./test/run_tests.sh --asan    # also under AddressSanitizer + UBSan
cd test && make               # firmware logic only
cd test && make FILTER=evolve # only tests with "evolve" in the name
cd test && make asan          # with sanitizers
python3 test/test_tools.py    # only the tools/ tests
python3 tools/test_i18n_formats.py   # translation format check
```

## What is covered

| File | What it checks |
|---|---|
| `test_pet.cpp` | egg and starter choice, feeding, stat ticks, sleep, mistakes, levels, evolution (including the Eevee branch), battle stats, training and minigame, streak and bond, medals, ceremonies, offline progression and NVS saving |
| `test_dex.cpp` | Pokedex integrity: ASCII names, evolution chains without loops, every species reachable, no line impossible to complete, UI buffer limits |
| `test_i18n.cpp` | all 9 languages complete, accents as single bytes (the GFX font is CP437), and the same `%u`/`%s` specifiers the sketch passes in each call |
| `test_boxbattle.cpp` | the box (stored Pokemon), taking one out, runaway, old saves, wild battle levels and rules |
| `test_weather.cpp` | weather codes, seasons by month and hemisphere, the JSON number reader |
| `test_walker.cpp` | the desktop Pokemon at the bottom of the screen (`desktop/`): sprite checks, staying on screen, sleeping, dropping, notifications |
| `test_blit.cpp` | painting sprites by runs gives the same pixels as pixel by pixel |
| `test_batcurve.cpp` | battery percentage curve, low-voltage shutdown rules, gauge key |
| `test_power.cpp` | power policy: brightness, dimming stages, frame rate, light sleep, volume |
| `test_screenlock.cpp` | PWR triple-press, lock hint timing, unlocked reboot, BOOT gesture reset, render/brightness/sleep policy and rollover |
| `test_bootbutton.cpp` | BOOT button: debounce, single/double/long press timing and edge cases |
| `test_trainingtouch.cpp` | strength training: tap target, hold-to-exit button, CST9217 report decoding |
| `test_clockzone.cpp` | timezone: unset = UTC pass-through, NVS setting and restart, bad strings, phone offset applied once, local midnight, no double-counted ageing on resync |
| `test_btpolicy.cpp` | Bluetooth time rules: new bonds only in the pairing window, time only over an encrypted bonded link |
| `test_btheap.cpp` | Bluetooth session heap bookkeeping and leak measurement |
| `test_tools.py` | the `tools/` scripts compile, the Pokedex data is consistent, `dex.h` matches what `tools/pokedex/gen_dex.py` generates, and text buffers in the sketch fit every language |

## How it is built

- `shim/Arduino.h` + `shim/Preferences.h` + `shim/shim.cpp`: the minimum of
  Arduino that the firmware logic uses. The clock (`millis()`) and `random()`
  are fake and controllable; `Preferences` is an in-memory map that mimics the
  NVS, so a restart can be simulated by creating another `Pet` and calling
  `begin()`.
- `framework.h` + `main.cpp`: a tiny test framework with no dependencies.
- Tests marked `TEST_KNOWN_ISSUE` describe the **correct** behaviour of
  something that fails today: they do not fail the suite, they are listed
  separately, and they warn when they start passing (so the mark can be removed).
- The Makefile compiles `TamaPoke/src/` and `desktop/walker.cpp` with
  `-I ../TamaPoke`, so headers are included as `src/game/...` and `src/board/...`.

## What is NOT covered

Everything that needs the board: display and touch (the `.ino` files), audio
(`audio.cpp`), SD card (`sdmon.cpp`) and RTC/battery hardware (`rtcbat.cpp`).
The `.ino` sketch is not compiled here either: that needs `arduino-cli` with
the ESP32 core.
