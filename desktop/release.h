#pragma once
#include <stdlib.h>
#include <string>

// Reading GitHub's answer about the latest release.

struct Release {
  int number = 0;   // 3 for "desktop-3"; 0 = none
  size_t size = 0;  // of the file for this system, in bytes
};

// "desktop-3" -> 3. Anything else, like a version that someone built at home -> 0.
inline int releaseNumber(const std::string &tag) {
  const std::string start = "desktop-";
  if (tag.compare(0, start.size(), start) != 0 || tag.size() == start.size() || tag.size() > start.size() + 6)
    return 0;
  for (size_t i = start.size(); i < tag.size(); i++)
    if (tag[i] < '0' || tag[i] > '9') return 0;
  return atoi(tag.c_str() + start.size());
}

// The value after "key", from a position on; empty if it is not there.
inline std::string jsonValue(const std::string &json, const std::string &key, size_t from = 0) {
  size_t at = json.find('"' + key + '"', from);
  if (at == std::string::npos) return "";
  at = json.find_first_not_of(" \t\r\n:", at + key.size() + 2);
  if (at == std::string::npos) return "";
  bool text = json[at] == '"';
  size_t end = text ? json.find('"', at + 1) : json.find_first_of(",}] \r\n", at);
  if (end == std::string::npos) return "";
  return json.substr(at + text, end - at - text);
}

inline Release readRelease(const std::string &json, const std::string &file) {
  Release r;
  size_t at = json.find('"' + file + '"');
  if (at == std::string::npos) return r;  // this release has nothing for this system
  r.size = (size_t)strtoul(jsonValue(json, "size", at).c_str(), nullptr, 10);
  if (r.size > 64 * 1024 * 1024) r.size = 0;  // ours are 6 MB
  if (r.size) r.number = releaseNumber(jsonValue(json, "tag_name"));
  return r;
}
