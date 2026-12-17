#pragma once
#include "../board/audio.h"

// The notes of each sound effect, shared by the board and the desktop program.

#define SAMPLE_RATE 16000

struct Note {
  uint16_t f, ms;
};

static const Note N_TAP[] = {{880, 35}};
static const Note N_EAT[] = {{660, 45}, {0, 12}, {660, 45}};
static const Note N_PLAY[] = {{784, 45}, {988, 60}};
static const Note N_HEART[] = {{1047, 55}, {1319, 90}};
static const Note N_HATCH[] = {{523, 80}, {659, 80}, {784, 110}, {1047, 170}};
static const Note N_EVOLVE[] = {{523, 80}, {659, 80}, {784, 80}, {1047, 90}, {1319, 230}};
static const Note N_MEDAL[] = {{784, 70}, {0, 25}, {784, 70}, {0, 25}, {1047, 200}};
static const Note N_DENY[] = {{300, 110}, {200, 170}};
static const Note N_BYE[] = {{784, 150}, {659, 150}, {523, 280}};
static const Note N_LEVEL[] = {{784, 70}, {1047, 130}};

struct SfxDef {
  const Note *n;
  uint8_t len;
};
static const SfxDef SFX[SFX_COUNT] = {
    {N_TAP, 1},    {N_EAT, 3},   {N_PLAY, 2}, {N_HEART, 2}, {N_HATCH, 4},
    {N_EVOLVE, 5}, {N_MEDAL, 5}, {N_DENY, 2}, {N_BYE, 3},   {N_LEVEL, 2},
};

// plays a tone (or silence if f==0) with an anti-click attack/decay ramp
template <class Out>
void playTone(uint16_t f, uint16_t ms, int16_t amp, Out out) {
  int total = SAMPLE_RATE * ms / 1000;
  int half = f ? (SAMPLE_RATE / (2 * f)) : 0;  // half period in samples
  int phase = 0;
  bool high = true;
  for (int i = 0; i < total; i++) {
    int16_t s = 0;
    if (f) {
      s = high ? amp : -amp;
      if (i < 64)
        s = (int16_t)(s * i / 64);  // attack
      else if (i > total - 96)
        s = (int16_t)(s * (total - i) / 96);  // decay
      if (++phase >= half) {
        phase = 0;
        high = !high;
      }
    }
    out(s);
  }
}
