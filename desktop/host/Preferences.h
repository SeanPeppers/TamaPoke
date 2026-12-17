#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <string>
#include "Arduino.h"

// The board's saved settings, kept in one file on the computer (see host.cpp).
class Preferences {
 public:
  bool begin(const char *space, bool = false) {
    space_ = space;
    return true;
  }
  void end() {}
  void clear();
  bool isKey(const char *key) const { return find(key) != nullptr; }
  void remove(const char *key);

  size_t putBytes(const char *key, const void *data, size_t n);
  size_t getBytes(const char *key, void *data, size_t cap) const {
    const std::string *v = find(key);
    if (!v || v->size() > cap) return 0;
    memcpy(data, v->data(), v->size());
    return v->size();
  }
  void putString(const char *key, const char *v) { putBytes(key, v, strlen(v) + 1); }
  size_t getString(const char *key, char *out, size_t cap) const { return getBytes(key, out, cap); }

  void putBool(const char *k, bool v) { put<uint8_t>(k, v); }
  void putUChar(const char *k, uint8_t v) { put(k, v); }
  void putShort(const char *k, int16_t v) { put(k, v); }
  void putUShort(const char *k, uint16_t v) { put(k, v); }
  void putUInt(const char *k, uint32_t v) { put(k, v); }
  bool getBool(const char *k, bool d) const { return get<uint8_t>(k, d) != 0; }
  uint8_t getUChar(const char *k, uint8_t d) const { return get(k, d); }
  int8_t getChar(const char *k, int8_t d) const { return get(k, d); }
  int16_t getShort(const char *k, int16_t d) const { return get(k, d); }
  uint16_t getUShort(const char *k, uint16_t d) const { return get(k, d); }
  uint32_t getUInt(const char *k, uint32_t d) const { return get(k, d); }

 private:
  const std::string *find(const char *key) const;
  template <class T>
  void put(const char *key, T v) {
    putBytes(key, &v, sizeof(v));
  }
  template <class T>
  T get(const char *key, T fallback) const {
    T v;
    return getBytes(key, &v, sizeof(v)) == sizeof(v) ? v : fallback;
  }
  std::string space_;
};
