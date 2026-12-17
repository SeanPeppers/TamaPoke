#pragma once
#include <stddef.h>
#include <stdint.h>
#include <filesystem>
#include <string>
#include <vector>

// What differs between systems, besides the window. In overlay_wayland.cpp and overlay_win32.cpp.

std::filesystem::path saveFolder();
// Plays a WAV file held in memory, without waiting for it to end.
void playWav(const std::vector<uint8_t> &wav);
// Shows a notification of the system.
void notify(const std::string &title, const std::string &text);
// False unless the whole answer fits. Called from a second thread.
bool httpsGet(const char *url, char *buf, size_t cap);
// Seconds that the computer's local time is ahead of UTC.
long localTimeOffset();
