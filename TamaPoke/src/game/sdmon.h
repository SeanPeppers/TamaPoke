#pragma once
#include <Arduino.h>
#include "pmdmon.h"

// Animated sprite TPK1 (legacy format, fallback path). The project uses
// PMD/TPK2 (PmdMon) for everything; this path is inactive if there is no NNN.bin on the SD.
// Indexed data lives in PSRAM; the palette is RGB565.
struct SdMon {
  bool loaded = false;
  uint16_t w = 0, h = 0, frames = 0, frameMs = 100;
  uint8_t scale = 2;  // integer zoom factor when drawing
  uint16_t palCount = 0;
  uint16_t pal[256];
  uint8_t *data = nullptr;  // frames * w * h indices (0xFF = transparente)

  bool load(uint16_t dexNum, bool shiny = false);
  void unload();
};

// gallery thumbnails (whole thumbs.bin in PSRAM)
struct SdThumbs {
  bool loaded = false;
  uint8_t *data = nullptr;
  uint16_t count = 0;
  uint32_t size = 0;  // bytes read: bounds the file offsets
  bool load();
  void unload();                          // frees the blob: reload after receiving a new thumbs.bin
  const uint8_t *get(int16_t dex) const;  // blob: w,h,palCount,pal[],idx[]
};
extern SdThumbs thumbs;

// Pixel-art habitat (bgN.bin, made by tools/sprites/make_scenes.py), shown at double size
enum : uint8_t { SCENE_FIXED = 0, SCENE_LEAF, SCENE_GROUND, SCENE_GLOW };
struct SceneArt {
  int8_t biome = -1;  // last one asked for, also when its file is missing
  uint8_t w = 0, h = 0, colours = 0;
  uint8_t *blob = nullptr;
  bool load(uint8_t b);
  uint16_t colour(uint8_t i) const { return blob[7 + i * 3] | (blob[8 + i * 3] << 8); }
  uint8_t kind(uint8_t i) const { return blob[9 + i * 3]; }
  const uint8_t *row(uint8_t y) const { return blob + 7 + colours * 3 + (uint32_t)y * w; }
};

bool sdBegin();  // mounts the SD (SDMMC 1-bit or SPI depending on board) or LittleFS in flash (1.75C), true if storage exists
bool sdSerialCommand(const String &line);  // PUT/LS over USB; true if it handles the command
extern bool sdReady;
extern bool sdDirty;  // true tras recibir archivos: recargar sprite
