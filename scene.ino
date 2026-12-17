uint16_t inkColor() { return gNight ? UI_INK_NIGHT : UI_INK; }
#define HORIZON (LCD_HEIGHT / 2 - 1)  // line where the sky meets the ground

uint16_t lerp565(uint16_t a, uint16_t b, int i, int n) {
  if (n <= 0) return a;
  int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
  int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
  return (uint16_t)((((ar + (br - ar) * i / n) << 11)) | (((ag + (bg - ag) * i / n) << 5)) |
                    (ab + (bb - ab) * i / n));
}

// hour of day 0-23 (from the real time cached every 30s; 13 if there is no clock)
int sceneHour() {
  uint32_t e = pet.lastSeenEpoch;
  struct tm local = {};
  return clockLocalTime(e, local) ? local.tm_hour : 13;  // local time (no time zone: the usual one)
}

Season sceneSeason() {
  if (testMonth >= 0) return seasonOf(testMonth, false);
  struct tm local = {};
  if (!clockLocalTime(pet.lastSeenEpoch, local)) return SEASON_SUMMER;
  return seasonOf(local.tm_mon, weather.valid && weather.south);
}

WeatherKind sceneWeather() { return weather.valid ? weather.kind : WX_CLEAR; }

// A species colour made light enough to read on the dark menus.
uint16_t onDark(uint16_t c) {
  int luma = ((c >> 11) * 2 * 3 + ((c >> 5) & 63) * 6 + (c & 31) * 2) / 11;  // 0..63
  return luma < 34 ? lerp565(c, UI_WHITE, 34 - luma, 40) : c;
}

// Sky for the hour, the weather and the habitat.
void skyColors(uint8_t biome, int h, bool night, uint16_t &top, uint16_t &bot) {
  if (night) {
    top = C565(0x0c, 0x12, 0x24);
    bot = C565(0x1e, 0x26, 0x46);
  } else if (h < 8) {
    top = C565(0xd1, 0x6a, 0x86);
    bot = C565(0xf3, 0xb8, 0x7c);
  }  // amanecer
  else if (h < 18) {
    top = C565(0x8f, 0xc8, 0xea);
    bot = C565(0xdc, 0xee, 0xe6);
  }  // day
  else {
    top = C565(0xc7, 0x5a, 0x4a);
    bot = C565(0xf0, 0xae, 0x64);
  }  // atardecer
  if (biome == 3) {  // ash over the volcano
    top = lerp565(top, C565(0x5a, 0x30, 0x40), 9, 16);
    bot = lerp565(bot, C565(0xf0, 0x90, 0x58), 9, 16);
  } else if (biome == 6) {  // haunted purple
    top = lerp565(top, C565(0x38, 0x28, 0x60), 11, 16);
    bot = lerp565(bot, C565(0xa0, 0x78, 0xb8), 10, 16);
  } else if (biome == 8) {
    top = lerp565(top, C565(0x50, 0x40, 0xa0), 8, 16);
    bot = lerp565(bot, C565(0xe0, 0xb8, 0xf0), 8, 16);
  }
  WeatherKind wx = sceneWeather();
  if (wx != WX_CLEAR) {
    int mix = wx == WX_STORM ? 13 : wx == WX_CLOUDY ? 8 : 11;
    top = lerp565(top,
                  night            ? C565(0x1a, 0x1e, 0x28)
                  : wx == WX_STORM ? C565(0x48, 0x50, 0x60)
                                   : C565(0x8c, 0x98, 0xa6),
                  mix, 16);
    bot = lerp565(bot,
                  night            ? C565(0x2a, 0x30, 0x3c)
                  : wx == WX_STORM ? C565(0x78, 0x80, 0x8c)
                                   : C565(0xc4, 0xcc, 0xd2),
                  mix, 16);
  }
}

#define CAVE_SCENE 4  // indoors: no sky and no weather

static inline bool hasPlants(uint8_t biome) { return biome == 0 || biome == 2 || biome == 7; }

uint16_t sceneTint(uint16_t c, uint8_t kind, uint8_t biome, bool night) {
  if (kind == SCENE_GLOW) return c;
  if (hasPlants(biome) && (kind == SCENE_LEAF || kind == SCENE_GROUND)) {
    Season se = sceneSeason();
    if (se == SEASON_SPRING)
      c = lerp565(c, C565(0xa8, 0xf0, 0x78), 4, 16);
    else if (se == SEASON_AUTUMN)
      c = lerp565(c, kind == SCENE_LEAF ? C565(0xe8, 0x6a, 0x18) : C565(0xd8, 0xa0, 0x48), 9, 16);
    else if (se == SEASON_WINTER)
      c = lerp565(c, C565(0xb0, 0xb4, 0xb0), 8, 16);
  }
  WeatherKind wx = biome == CAVE_SCENE ? WX_CLEAR : sceneWeather();
  if (wx == WX_SNOW && kind != SCENE_FIXED)
    c = lerp565(c, C565(0xf4, 0xf8, 0xff), kind == SCENE_GROUND ? 13 : 7, 16);
  if (night) return lerp565(c, C565(0x10, 0x16, 0x34), 9, 16);
  if (wx != WX_CLEAR) c = lerp565(c, C565(0x50, 0x5c, 0x70), wx == WX_STORM ? 6 : 3, 16);
  return c;
}

// Copies the habitat straight into the frame buffer. Each art pixel covers 4x4
// screen pixels, about the size of the pixels of the Pokemon. Returns the colour
// of the closest ground, to fill whatever is below it.
#define SCENE_PX 4
uint16_t drawHabitat(uint8_t biome, bool night) {
  if (!sceneArt.load(biome)) {
    uint16_t soil = sceneTint(C565(0x7e, 0xc0, 0x7f), SCENE_GROUND, biome, night);
    gfx->fillRect(0, HORIZON, LCD_WIDTH, LCD_HEIGHT - HORIZON, soil);
    return soil;
  }
  static uint16_t pal[256];
  for (int i = 0; i < sceneArt.colours; i++)
    pal[i] = sceneTint(sceneArt.colour(i), sceneArt.kind(i), biome, night);
  uint16_t *fb = gfx->getFramebuffer();
  for (int y = 0; y < sceneArt.h * SCENE_PX && y < LCD_HEIGHT; y++) {
    const uint8_t *src = sceneArt.row(y / SCENE_PX);
    uint16_t *dst = fb + (uint32_t)y * LCD_WIDTH;
    for (int x = 0; x < LCD_WIDTH; x++) {
      int c = x / SCENE_PX;
      uint8_t v = src[c < sceneArt.w ? c : sceneArt.w - 1];
      if (v < sceneArt.colours) dst[x] = pal[v];
    }
  }
  uint8_t last = sceneArt.row(sceneArt.h - 1)[0];
  return last < sceneArt.colours ? pal[last] : 0;
}

// Disc made of 4x4 blocks, so the sun, moon and clouds match the pixel art.
void pixelDisc(int cx, int cy, int r, uint16_t col) {
  cx &= ~3;
  cy &= ~3;
  for (int y = -r; y < r; y += 4) {
    int half = (int)sqrtf((float)(r * r - (y + 2) * (y + 2))) & ~3;
    if (half > 0) gfx->fillRect(cx - half, cy + y, half * 2, 4, col);
  }
}

void drawClouds(uint32_t now, uint16_t light, uint16_t shade) {
  for (int k = 0; k < 2; k++) {
    int cx = (int)((now / 50 + k * 290) % 620) - 70, cy = 78 + k * 38;
    pixelDisc(cx - 24, cy + 6, 14, shade);
    pixelDisc(cx, cy, 22, shade);
    pixelDisc(cx + 26, cy + 4, 16, shade);
    gfx->fillRect((cx & ~3) - 36, (cy + 12) & ~3, 72, 8, shade);
    pixelDisc(cx - 24, cy + 2, 12, light);
    pixelDisc(cx - 2, cy - 4, 18, light);
    pixelDisc(cx + 24, cy, 12, light);
    gfx->fillRect((cx & ~3) - 32, (cy + 4) & ~3, 64, 8, light);
  }
}

// Falling things down to y = bottom: at most 46 small rectangles a frame.
void drawWeather(uint8_t biome, uint32_t now, bool night, int bottom) {
  if (biome == CAVE_SCENE) return;
  WeatherKind wx = sceneWeather();
  if (wx == WX_RAIN || wx == WX_STORM) {
    uint16_t c = night ? C565(0x5a, 0x74, 0x9c) : C565(0x58, 0x84, 0xb8);
    for (int i = 0; i < 46; i++)
      gfx->fillRect(((i * 79 + 13) % LCD_WIDTH) & ~3, ((i * 97 + now / 2) % bottom) & ~3, 4, i % 3 ? 12 : 8,
                    c);
    if (wx == WX_STORM && now % 7000 < 160) {  // lightning
      static const int16_t BOLT[][4] = {
          {152, 56, 12, 24}, {140, 80, 12, 16}, {128, 96, 32, 8}, {144, 104, 12, 16}, {132, 120, 12, 20}};
      for (auto &b : BOLT) gfx->fillRect(b[0], b[1], b[2], b[3], C565(0xff, 0xf0, 0x80));
    }
  } else if (wx == WX_SNOW) {
    for (int i = 0; i < 40; i++)
      gfx->fillRect(((i * 61 + now / 45) % LCD_WIDTH) & ~3, ((i * 83 + now / (16 + i % 5)) % bottom) & ~3,
                    i % 4 ? 4 : 8, 4, UI_WHITE);
  } else if (wx == WX_FOG) {
    uint16_t c = night ? C565(0x3a, 0x42, 0x50) : C565(0xd8, 0xde, 0xe2);
    for (int i = 0; i < 5; i++)
      for (int k = 0; k < 2; k++)
        gfx->fillRect(((int)((now / 60 + i * 170) % 760) - 260 + k * 20) & ~3, 96 + i * 36 + k * 8,
                      250 - k * 60, 8, c);
  } else if (hasPlants(biome)) {  // dry weather: petals in spring, leaves in autumn
    Season se = sceneSeason();
    if (se != SEASON_SPRING && se != SEASON_AUTUMN) return;
    for (int i = 0; i < 9; i++) {
      int y = (i * 71 + now / 28) % bottom;
      int x = (int)((i * 57 + now / 50 + (int)(14 + 14 * sinf(y * 0.05f + i))) % LCD_WIDTH);
      uint16_t c = se == SEASON_SPRING ? C565(0xff, 0xb8, 0xd0)
                   : i % 2             ? C565(0xd8, 0x6a, 0x2a)
                                       : C565(0xe0, 0xa0, 0x30);
      gfx->fillRect(x & ~3, y & ~3, (i + y / 24) % 2 ? 8 : 4, 4, c);
    }
  }
}

// Sky, sun or moon, clouds, habitat and weather. Returns the colour of the closest ground.
uint16_t drawScene(uint8_t biome, uint32_t now, bool night) {
  int h = sceneHour();
  if (biome != CAVE_SCENE) {
    uint16_t top, bot;
    skyColors(biome, h, night, top, bot);
    for (int y = 0; y < HORIZON; y += 8) gfx->fillRect(0, y, LCD_WIDTH, 8, lerp565(top, bot, y, HORIZON));
    if (sceneWeather() != WX_CLEAR) {
      uint16_t shade = lerp565(bot, C565(0x50, 0x58, 0x66), night ? 5 : 8, 16);
      drawClouds(now, lerp565(shade, bot, 8, 16), shade);
      drawClouds(now + 7000, lerp565(shade, night ? bot : UI_WHITE, 8, 16), shade);
    } else if (night) {
      pixelDisc(392, 140, 26, C565(0xf4, 0xf0, 0xd0));
      pixelDisc(404, 132, 22, lerp565(top, bot, 136, HORIZON));  // crescent
      for (auto &st : STARS) {
        if ((now / 700 + st[0]) % 5 == 0) continue;  // twinkle
        gfx->fillRect(st[0] & ~3, st[1] & ~3, 4, 4, UI_WHITE);
      }
    } else if (h < 18) {
      pixelDisc(388, 144, 30, C565(0xff, 0xf4, 0xb8));
      pixelDisc(388, 144, 22, h < 8 ? C565(0xff, 0xb8, 0x60) : C565(0xff, 0xd8, 0x50));
      drawClouds(now, UI_WHITE, C565(0xc4, 0xdc, 0xec));
    } else {
      pixelDisc(CX, HORIZON - 46, 42, C565(0xff, 0xc8, 0x78));  // setting sun
      pixelDisc(CX, HORIZON - 46, 32, C565(0xff, 0xec, 0xb0));
    }
  }
  uint16_t soil = drawHabitat(biome, night);
  drawWeather(biome, now, night, 312);
  return soil;
}

// The minigames use the same habitat, with its ground continued to the bottom.
void drawGameScene() {
  int hh = sceneHour();
  uint16_t soil = drawScene(pet.isEgg() ? 0 : DEX_TBL[pet.speciesId].biome, millis(), hh < 6 || hh >= 20);
  gfx->fillRect(0, 312, LCD_WIDTH, LCD_HEIGHT - 312, soil);
}
