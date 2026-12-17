#pragma once

// New versions of the desktop program, from the releases on GitHub. It looks for one when it
// starts and once a day, and installs it only when the user asks. The save is in another
// folder, so it stays.

enum UpdateState { UPDATE_NONE, UPDATE_AVAILABLE, UPDATE_DOWNLOADING, UPDATE_READY, UPDATE_FAILED };

void updateTick();  // looks for a new version when it is time
UpdateState updateState();
void updateInstall();  // then updateState() becomes READY (restart to use it) or FAILED
bool updateBusy();     // a thread is using the network
void updateHoldOff();  // before closing: no program is replaced halfway
