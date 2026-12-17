#pragma once
// Stand-in for the Arduino core, so that the board's code runs on a computer.
// Only what the game uses. The other headers in this folder replace the board's libraries.
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <string>
#include <utility>
#include "Print.h"

#ifdef _WIN32
static inline int setenv(const char *name, const char *value, int) { return _putenv_s(name, value); }
#endif

using std::max;
using std::min;

#define PROGMEM
#define PI 3.1415926535897932384626433832795
#define IRAM_ATTR
#define HIGH 1
#define LOW 0
#define INPUT_PULLUP 0
#define FALLING 0
#define constrain(x, lo, hi) ((x) < (lo) ? (lo) : (x) > (hi) ? (hi) : (x))
#define digitalPinToInterrupt(pin) (pin)
#define portMUX_TYPE int
#define portMUX_INITIALIZER_UNLOCKED 0
// Everything runs on one thread, so there is nothing to protect.
#define portENTER_CRITICAL(m) ((void)(m))
#define portEXIT_CRITICAL(m) ((void)(m))
#define portENTER_CRITICAL_ISR(m) ((void)(m))
#define portEXIT_CRITICAL_ISR(m) ((void)(m))

uint32_t millis();
static inline void delay(uint32_t) {}  // the desktop program decides when the loop runs
long random(long howbig);
long random(long howsmall, long howbig);
int digitalRead(int pin);
static inline void pinMode(int, int) {}
#define CHANGE 3
static inline void noInterrupts() {}
static inline void interrupts() {}
static inline void attachInterrupt(int, void (*)(), int) {}
static inline void detachInterrupt(int) {}
static inline void *ps_malloc(size_t n) { return malloc(n); }

class String {
 public:
  String(const char *s = "") : s_(s ? s : "") {}
  String(std::string s) : s_(std::move(s)) {}
  const char *c_str() const { return s_.c_str(); }
  unsigned length() const { return (unsigned)s_.size(); }
  char operator[](int i) const { return i < (int)s_.size() ? s_[i] : 0; }
  bool operator==(const char *o) const { return s_ == o; }
  bool operator!=(const char *o) const { return s_ != o; }
  bool startsWith(const char *p) const { return s_.rfind(p, 0) == 0; }
  int indexOf(char c, int from = 0) const { return (int)s_.find(c, from); }
  int indexOf(const char *t) const { return (int)s_.find(t); }
  int lastIndexOf(char c) const { return (int)s_.rfind(c); }
  String substring(int from, int to = -1) const {
    if (from > (int)s_.size()) return String();
    return s_.substr(from, to < 0 ? std::string::npos : (size_t)max(0, to - from));
  }
  long toInt() const { return atol(s_.c_str()); }
  void trim() {
    size_t a = s_.find_first_not_of(" \t\r\n"), b = s_.find_last_not_of(" \t\r\n");
    s_ = a == std::string::npos ? "" : s_.substr(a, b - a + 1);
  }
  friend String operator+(const char *a, const String &b) { return String(a + b.s_); }

 private:
  std::string s_;
};

inline size_t Print::print(const String &s) { return print(s.c_str()); }

// The serial console, on the terminal, when TAMAPOKE_CONSOLE is set (for tests).
struct HostSerial : Print {
  void begin(long) {}
  void setRxBufferSize(int) {}
  void setTxTimeoutMs(int) {}
  void setTimeout(int) {}
  void flush() { fflush(stdout); }
  int available();
  String readStringUntil(char end);
  size_t readBytes(uint8_t *, size_t) { return 0; }
  size_t write(uint8_t c) override { return write(&c, 1); }
  size_t write(const uint8_t *data, size_t n) override;
};
extern HostSerial Serial;

struct HostEsp {
  uint32_t getFreeHeap() { return 0; }
  uint32_t getMinFreeHeap() { return 0; }
  void restart() { exit(0); }
};
extern HostEsp ESP;
