# TamaPoke, Gen 4 edition

A virtual Pokemon pet that lives on your desktop, or on a small round touchscreen (the
Waveshare ESP32-S3-Touch-AMOLED-1.75C). Raise any of the 493 Pokemon of generations 1 to 4,
battle and catch wild ones, and keep them in a box.

## Download

### [Download for Windows](https://github.com/SeanPeppers/TamaPoke/releases/latest/download/TamaPoke.exe)

Double-click `TamaPoke.exe` and the game starts. The first time, Windows may warn you because
the file isn't signed. Press *More info*, then *Run anyway*.

### [Download for Linux](https://github.com/SeanPeppers/TamaPoke/releases/latest/download/TamaPoke-linux.tar.gz)

Extract it and run `TamaPoke`. It works on Wayland desktops that allow overlays, like Hyprland,
KDE and Sway, but not on GNOME.

For the touchscreen, see [Build, check and flash](#build-check-and-flash).

## About

This is a modified version of [TamaPoke](https://github.com/socquique/TamaPoke) by Quique
Tortosa and contributors, based on commit `5dd2fbb` (v1.25).

> Personal, non-commercial fan project. Code is CC BY-NC-SA 4.0 (no selling it or devices that
> run it); the sprites are from PMD SpriteCollab (CC BY-NC, Pokémon © Nintendo/Game Freak).
> See [License](#license) and [Credits](CREDITS.md).

## What is different from the original

- 493 Pokemon instead of 151, all with shinies, compressed from 139 MB to 4 MB.
- The ball game is now a quick battle, then a catch.
- Saying goodbye puts the Pokemon in a box (up to 300). Take it back any time.
- Pixel-art habitats for each type, with seasons, time of day and real weather.
- Dark menus.
- It runs on Windows and Linux too. The only board it supports is the 1.75C.
- The code is split by screen, formatted and linted.

## How to play

| Do this | To |
|---|---|
| Tap the four buttons | feed, battle, sleep or wake, bathe (also cleans poop) |
| Tap the Pokemon | pet it |
| Swipe left or right | open the Pokedex and the box |
| Swipe up | see stats, medals and progress, rename, train |
| Swipe down | set the clock, sound, brightness and language |
| Hold the Pokemon | put it in the box and get a new egg |
| Triple-press PWR | lock or unlock the screen |

**Battle:** tap while the marker is on green to attack, and again to dodge. When the wild
Pokemon is worn out, flick a ball up at it. You have three.

**Energy** drops 1 a minute awake and rises 6 a minute asleep, so a full rest takes about
15 minutes.

**Weather** needs Wi-Fi: the board looks up its rough location from its IP address
(ipwho.is) and asks open-meteo.com for the weather every hour. Set it up with
`tools/wifi.py` while the board is plugged in. Without Wi-Fi you still get
seasons and the time of day.

## On your computer

Your Pokemon walks along the bottom of the screen, over your other windows, while you work.
It's the same game as on the board.

| Do this | To |
|---|---|
| Click your Pokemon | open the game, with it inside; the mouse works like a finger |
| Hold your Pokemon | carry it somewhere else |
| Hold the dark edge of the game | move the game |
| Press the red cross, or right-click the game | close it |
| Swipe down in the game | settings: sound, alerts, size, language, quit |
| Right-click your Pokemon | quit (the game saves by itself) |

When your Pokemon needs you, a yellow `!` appears over it and you get a notification. Clicks
anywhere else go to the window below.

Time keeps passing while the game is closed. The computer and the board have separate saves;
the computer's is in `%APPDATA%\TamaPoke` on Windows and `~/.local/share/tamapoke` on Linux.
The weather works without any setup. The game looks it up the same way as the board, when it
starts and then at most once an hour.

Build both with `nix-shell desktop/shell.nix --run desktop/build.sh`, after installing the
libraries below. They go into `out/desktop/`.

## Board and computer versions

Both versions share the pet, the battles, the box and the drawings, so a change there reaches
both. These parts are separate:

| | Board | Computer |
|---|---|---|
| Settings screen | `clock.ino` | `desktop/settings.ino` |
| Hardware, or what replaces it | `power.h`, `rtcbat.cpp`, `audio.cpp`, `nettime.cpp`, `bttime.cpp` | `desktop/host.cpp`, `desktop/overlay_*.cpp` |
| Publish an update | `git tag board-1 && git push origin board-1` | `git tag desktop-3 && git push origin desktop-3` |

Use the next free number for each. GitHub then builds the files and adds them to the releases.
It tries the computer version on a real Windows machine first (`desktop/test_windows.ps1`)
and doesn't publish it if that fails.

## Map of the code

| File | What it has |
|---|---|
| `TamaPoke.ino` | globals, `setup()`, `loop()` |
| `ui.h` | declarations and colours shared by the screens |
| `render.ino`, `hud.ino`, `text.ino` | choosing what to draw, bars and buttons, text |
| `scene.ino` | sky, habitats, weather |
| `petview.ino`, `bath.ino`, `ceremony.ino` | the Pokemon on screen, bath, evolution and goodbyes |
| `battle.ino`, `battle.h` | battle and catch game, and its rules |
| `gallery.ino`, `card.ino`, `clock.ino`, `keyboard.ino`, `starter.ino`, `training.ino` | one screen each |
| `touch.ino`, `power.ino`, `timesync.ino`, `console.ino` | touch, screen power, clock and weather, USB commands |
| `pet.cpp` | the rules of the pet, the box and the save |
| `sdmon.cpp` | loading sprites and habitats |
| `audio.cpp`, `sfx.h` | speaker, and the notes of each sound |
| `nettime.cpp`, `bttime.cpp`, `weather.h` | Wi-Fi time and weather, Bluetooth time |
| `dex.h`, `species.h` | generated, do not edit |
| `pmdmon.cpp` | reading animated sprites, shared with the desktop game |
| `desktop/` | the desktop game: `desktop.cpp` joins the walking Pokemon (`walker.cpp`) with the board's game (`game.ino`); `host.cpp` and `host/` stand in for the hardware; `overlay_*.cpp` are the windows |
| `tools/` | generators for the Pokedex, sprites and habitats |
| `test/` | tests that run on a PC |

## Build, check and flash

```
nix-shell                # all the tools (or install what shell.nix lists)
tools/check.sh           # formatting, linters, tests; --fix formats
tools/build.sh           # firmware and sprites into out/
tools/flash.sh           # write both to the board; --app for only the program
```

The first build needs the ESP32 core and four libraries:

```
arduino-cli core install esp32:esp32@3.3.10 --additional-urls https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
arduino-cli lib install "GFX Library for Arduino" SensorLib XPowersLib U8g2
```

How the clock is set is in [TIMESYNC.md](TIMESYNC.md).

## License

Code: [CC BY-NC-SA 4.0](LICENSE), same as the original: no commercial use, and copies keep
this license. Sprites: [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab)
(CC BY-NC 4.0). Pokemon is (c) Nintendo, Game Freak and The Pokemon Company; this fan project
is not affiliated with them. Everyone else is in [CREDITS.md](CREDITS.md).
