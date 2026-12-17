#pragma once
#include <stdint.h>

// Game sound effects (queue, non-blocking). The order matches the SFX table in audio.cpp.
enum Sfx : uint8_t {
  SFX_TAP = 0,  // touch / button
  SFX_EAT,      // eat
  SFX_PLAY,     // minigame point / hit
  SFX_HEART,    // le gusta / mimo
  SFX_HATCH,    // eclosion
  SFX_EVOLVE,   // evolucion
  SFX_MEDAL,    // medalla / hito
  SFX_DENY,     // accion no permitida
  SFX_BYE,      // despedida
  SFX_LEVEL,    // level up
  SFX_COUNT
};

void audioBegin();         // init ES8311 + I2S + amplifier + audio task
void sfxPlay(uint8_t id);  // queues an effect (does not block the loop)
void audioEnd();           // codec off, before the board goes to deep sleep
void audioSetEnabled(bool on);
bool audioEnabled();
// settings volume levels (#21): 0 = high (the original one), 1 = medium, 2 = low
#define VOL_LEVELS 3
void audioSetVolume(uint8_t level);  // saves the level in NVS
uint8_t audioVolume();
// square-wave amplitude for each level: about -8 dB and -17 dB relative to high
inline int16_t sfxAmp(uint8_t level) { return level == 1 ? 2000 : level >= 2 ? 700 : 5000; }
void audioSetSleeping(bool sleeping);  // asleep: amplifier off
bool audioBusy();              // an effect requested while idle may still be playing: do not sleep the CPU
void audioSetIdle(bool idle);  // no recent use: amplifier off (an effect turns it on for 4 s)
