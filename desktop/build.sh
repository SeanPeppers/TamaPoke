#!/usr/bin/env bash
# Build the desktop game into out/desktop/: one file for Windows and one for Linux.
#   nix-shell desktop/shell.nix --run desktop/build.sh
# VERSION is what the settings screen shows.
set -euo pipefail
cd "$(dirname "$0")/.."
out="$PWD/out/desktop"
gen="$out/build"
libraries="${ARDUINO_LIBRARIES:-$HOME/Arduino/libraries}"  # the same ones as for the board
GFX="$libraries/GFX_Library_for_Arduino"
U8G2="$libraries/U8g2"
rm -rf "$out"
mkdir -p "$gen"

# ---------- things made from other files ----------
python3 tools/sprites/compress_sprites.py assets/sprites "$gen/sprites"
python3 desktop/pack.py "$gen/sprites" "$gen/files.pack"
python3 desktop/gather.py "$gen/game.cpp"
echo '#define MINIZ_EXPORT' >"$gen/miniz_export.h"  # miniz's own build makes this file
{
  echo '#include <stdint.h>'
  for font in japanese3 korean2; do  # the whole file has 30 MB of fonts
    sed -n "/^const uint8_t u8g2_font_unifont_t_$font\[/,/;\$/p" "$U8G2/src/clib/u8g2_fonts.c" |
      sed '1s/ U8G2_FONT_SECTION([^)]*)//'
  done
} >"$gen/fonts.c"

protocol() {  # name, xml file
  wayland-scanner client-header "$2" "$gen/$1.h"
  wayland-scanner private-code "$2" "$gen/wayland-$1.c"
}
protocol wlr-layer-shell "$WLR_PROTOCOLS/unstable/wlr-layer-shell-unstable-v1.xml"
sed -i 's/\bnamespace\b/name_space/g' "$gen/wlr-layer-shell.h"  # a reserved word in C++
protocol viewporter "$WAYLAND_PROTOCOLS/stable/viewporter/viewporter.xml"
protocol fractional-scale-v1 "$WAYLAND_PROTOCOLS/staging/fractional-scale/fractional-scale-v1.xml"
protocol xdg-shell "$WAYLAND_PROTOCOLS/stable/xdg-shell/xdg-shell.xml"  # wlr-layer-shell refers to it

# ---------- the programs ----------
ours=("$gen/game.cpp" desktop/{desktop,walker,host,update}.cpp
  TamaPoke/src/game/{pet,pmdmon,sdmon,i18n,clockzone,trainingtouch}.cpp
  TamaPoke/src/board/{screenlock,bootbutton,trainingcapture}.cpp)
theirs=("$MINIZ/miniz_tinfl.c" "$gen/fonts.c" "$GFX"/src/{Arduino_GFX,Arduino_G,Arduino_DataBus}.cpp
  "$GFX/src/canvas/Arduino_Canvas.cpp")
include=(-I desktop/host -I desktop -I TamaPoke -I "$gen" -isystem "$MINIZ" -isystem "$GFX/src")
flags=(-O2 -ffunction-sections -fdata-sections -DARDUINO=10800 -DUNUSED\(x\)=\(void\)\(x\)
  -D_POSIX_THREAD_SAFE_FUNCTIONS "-DDESKTOP_VERSION=\"${VERSION:-dev}\"")
read -ra wayland <<<"$WAYLAND_FLAGS"
read -ra mcf <<<"$MCF_FLAGS"

build() {  # compiler prefix, result, then the system's own sources and flags
  local tools="$1" result="$2" objects file
  objects="$gen/$(basename "$2").objects"
  shift 2
  mkdir -p "$objects"
  compile() {  # file, more flags
    local compiler=g++ standard=-std=gnu++20
    [[ "$1" == *.c || "$1" == *.S ]] && compiler=gcc standard=-std=gnu17
    echo "${tools}$compiler $standard ${flags[*]@Q} ${include[*]@Q} ${*:2} ${extra[*]@Q} -c '$1' -o '$objects/$(basename "$1").o'"
  }
  local extra=() sources=()
  for file in "$@"; do
    if [[ "$file" == *.c || "$file" == *.cpp ]]; then sources+=("$file"); else extra+=("$file"); fi
  done
  {
    for file in "${ours[@]}" "${sources[@]}"; do compile "$file" -Wall -Wextra; done
    for file in "${theirs[@]}" desktop/pack.S; do compile "$file" -w; done
  } | xargs -P "$(nproc)" -d '\n' -n 1 bash -c
  "${tools}g++" -static -s -Wl,--gc-sections -o "$result" "$objects"/*.o "${extra[@]}"
}

build "$LINUX" "$out/TamaPoke" desktop/overlay_wayland.cpp "$gen"/wayland-*.c "${wayland[@]}"
build "$WINDOWS" "$out/TamaPoke.exe" desktop/overlay_win32.cpp "${mcf[@]}" \
  -mwindows -lgdi32 -lwinmm -lwininet

# A download loses the permission to run; inside a tar it does not.
tar -czf "$out/TamaPoke-linux.tar.gz" -C "$out" TamaPoke -C "$PWD" LICENSE CREDITS.md
cp "$out/TamaPoke" "$out/TamaPoke-linux"  # what the program downloads to update itself
ls -l "$out"
