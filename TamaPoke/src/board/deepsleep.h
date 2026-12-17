#pragma once
#include <stdint.h>

// "Off": the ESP32 stops and only its own clock and the PWR button go on. This board has no
// clock chip, so cutting the power for real would lose the time, and the pet needs it to catch
// up. Pressing PWR starts the program from the beginning.
void deepSleep(uint32_t seconds = 0);  // never returns; also starts again after these seconds, if any
bool startedByButton();                // this start came from PWR after deepSleep()
