#pragma once
#include <string.h>
#include "Arduino.h"

#define FILE_READ "r"
#define FILE_WRITE "w"

namespace fs {
// A file inside the program (see pack.py). Nothing can be written.
class File {
 public:
  File() = default;
  File(const uint8_t *data, uint32_t size) : data_(data), size_(size) {}
  explicit operator bool() const { return data_ != nullptr; }
  uint32_t size() const { return size_; }
  size_t read(uint8_t *out, size_t n) {
    n = min<size_t>(n, size_ - at_);
    memcpy(out, data_ + at_, n);
    at_ += (uint32_t)n;
    return n;
  }
  size_t write(const uint8_t *, size_t) { return 0; }
  void close() {}
  const char *name() const { return ""; }
  File openNextFile() { return File(); }

 private:
  const uint8_t *data_ = nullptr;
  uint32_t size_ = 0, at_ = 0;
};

struct FS {
  File open(const char *path, const char *mode = FILE_READ);
  File open(const String &path, const char *mode) { return open(path.c_str(), mode); }
  bool exists(const String &) { return false; }
  bool remove(const String &) { return false; }
  bool mkdir(const char *) { return true; }
};
}  // namespace fs
using fs::File;
