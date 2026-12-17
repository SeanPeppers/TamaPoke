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
// False unless the whole answer fits, with a zero after it. Called from a second thread.
bool httpsGet(const char *url, char *buf, size_t cap, int seconds, size_t *got = nullptr);
// Seconds that the computer's local time is ahead of UTC.
long localTimeOffset();

// ---------- updates ----------
extern const std::string RELEASE_FILE;   // this system's file in a release
extern const std::string RELEASE_MAGIC;  // how a program of this system starts
std::filesystem::path programPath();     // the file that is running
// Moves a new program to programPath(). This one goes on running until it is restarted.
bool replaceProgram(const std::filesystem::path &fresh);
