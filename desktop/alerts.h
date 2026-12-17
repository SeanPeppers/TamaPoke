#pragma once
#include <stdint.h>
#include <string>

// When to tell the user that the Pokemon needs something: once for each need, and again
// after an hour if it is still waiting. Never twice in five minutes.
class Alerts {
 public:
  bool due(const std::string &need, uint32_t now) {  // need: empty = nothing
    uint32_t passed = now - at_;
    if (need.empty() || (any_ && passed < (need == last_ ? 3600000u : 300000u))) return false;
    last_ = need;
    at_ = now;
    any_ = true;
    return true;
  }

 private:
  std::string last_;
  uint32_t at_ = 0;
  bool any_ = false;
};
