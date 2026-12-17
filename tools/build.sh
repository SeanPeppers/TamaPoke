#!/usr/bin/env bash
# Build the firmware and the sprite image into out/ (or the folder given).
#   tools/build.sh [folder]
set -euo pipefail
cd "$(dirname "$0")/.."
out="$(realpath -m "${1:-out}")"
mkdir -p "$out"

arduino-cli compile --warnings=all \
  --fqbn esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=32M,PSRAM=opi,PartitionScheme=custom \
  --output-dir "$out" .

# The sprites take 139 MB raw, so they go compressed into the LittleFS partition.
mklittlefs="$(compgen -G "$HOME/.arduino15/packages/esp32/tools/mklittlefs/*/mklittlefs" | head -n1)"
size="$(awk -F, '$1 == "storage" { gsub(/ /, ""); print $5 }' partitions.csv)"
staging="$(mktemp -d)"
trap 'rm -rf "$staging"' EXIT
python3 tools/compress_sprites.py tools/sdcard/mons "$staging/mons"
"$mklittlefs" -c "$staging" -b 4096 -p 256 -s "$((size))" "$out/sprites.bin" >/dev/null
echo "Built in $out"
