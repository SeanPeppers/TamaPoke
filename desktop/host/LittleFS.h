#pragma once
#include "FS.h"

struct HostLittleFS : fs::FS {
  bool begin(bool, const char *, int, const char *) { return true; }
  unsigned long long usedBytes() { return 0; }
  unsigned long long totalBytes() { return 0; }
};
extern HostLittleFS LittleFS;
