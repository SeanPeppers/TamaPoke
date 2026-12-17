#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Weather and season of the background. Everything is drawn with plain shapes,
// so it costs no image storage. nettime.cpp downloads the weather.

enum WeatherKind : uint8_t { WX_CLEAR, WX_CLOUDY, WX_FOG, WX_RAIN, WX_SNOW, WX_STORM };
enum Season : uint8_t { SEASON_SPRING, SEASON_SUMMER, SEASON_AUTUMN, SEASON_WINTER };

struct Weather {
  bool valid = false;
  WeatherKind kind = WX_CLEAR;
  int8_t tempC = 20;
  bool south = false;  // southern hemisphere: the seasons are swapped
};

// WMO weather code, as Open-Meteo reports it
static inline WeatherKind weatherKind(int code) {
  if (code >= 95) return WX_STORM;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return WX_SNOW;
  if (code >= 51) return WX_RAIN;
  if (code == 45 || code == 48) return WX_FOG;
  return code >= 3 ? WX_CLOUDY : WX_CLEAR;
}

// month: 0..11 as in struct tm
static inline Season seasonOf(int month, bool south) {
  int s = ((month + 10) % 12) / 3;  // March, April and May give 0
  return (Season)((s + (south ? 2 : 0)) % 4);
}

// Reads the number after "key": in a JSON text. The search starts at `section`,
// because Open-Meteo repeats every name in a block of units.
static inline bool jsonNumber(const char *json, const char *section, const char *key, float *out) {
  const char *p = section ? strstr(json, section) : json;
  if (!p) return false;
  size_t n = strlen(key);
  while ((p = strstr(p, key)) != nullptr) {
    bool whole = p > json && p[-1] == '"' && p[n] == '"' && p[n + 1] == ':';
    p += n;
    if (!whole) continue;
    char *end;
    float v = strtof(p + 2, &end);
    if (end == p + 2) return false;
    *out = v;
    return true;
  }
  return false;
}

// Looks up the approximate place of this connection, then its weather. The place
// is rounded to 0.1 degrees (about 11 km) and is not stored.
static inline Weather fetchWeather(bool (*httpsGet)(const char *url, char *buf, size_t cap)) {
  static char buf[1024];
  float lat, lon, code, temp;
  Weather w;
  if (httpsGet("https://ipwho.is/?fields=success,latitude,longitude", buf, sizeof(buf)) &&
      jsonNumber(buf, nullptr, "latitude", &lat) && jsonNumber(buf, nullptr, "longitude", &lon)) {
    char url[160];
    snprintf(url, sizeof(url),
             "https://api.open-meteo.com/v1/"
             "forecast?latitude=%.1f&longitude=%.1f&current=temperature_2m,weather_code",
             lat, lon);
    if (httpsGet(url, buf, sizeof(buf)) && jsonNumber(buf, "\"current\":", "weather_code", &code) &&
        jsonNumber(buf, "\"current\":", "temperature_2m", &temp)) {
      w.valid = true;
      w.kind = weatherKind((int)code);
      w.tempC = (int8_t)(temp < -100 ? -100 : temp > 100 ? 100 : temp);
      w.south = lat < 0;
    }
  }
  return w;
}
