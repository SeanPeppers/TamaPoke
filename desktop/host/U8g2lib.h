#pragma once
#include <stdint.h>

// Only the two fonts for Japanese and Korean; build.sh takes them out of U8g2.
#define U8G2_FONT_SECTION(name)
#define U8X8_PROGMEM
#define U8G2_USE_LARGE_FONTS
extern "C" const uint8_t u8g2_font_unifont_t_japanese3[];
extern "C" const uint8_t u8g2_font_unifont_t_korean2[];
