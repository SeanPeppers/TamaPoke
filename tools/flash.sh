#!/usr/bin/env bash
# Write what tools/build.sh made to the board. The save (nvs) is not touched.
#   tools/flash.sh [--app] [port]      --app writes only the program, not the sprites
set -euo pipefail
cd "$(dirname "$0")/.."
app_only=""
if [[ "${1:-}" == --app ]]; then
  app_only=1
  shift
fi
port="${1:-/dev/ttyACM0}"
offset() { awk -F, -v name="$1" '$1 == name { gsub(/ /, ""); print $4 }' TamaPoke/partitions.csv; }

files=(0x0 out/TamaPoke.ino.bootloader.bin 0x8000 out/TamaPoke.ino.partitions.bin
  "$(offset app0)" out/TamaPoke.ino.bin)
[[ -n "$app_only" ]] || files+=("$(offset storage)" out/sprites.bin)
esptool --chip esp32s3 --port "$port" write-flash \
  --flash-mode dio --flash-freq 80m --flash-size 32MB "${files[@]}"
