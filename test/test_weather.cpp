// Weather codes, seasons and the JSON reader (weather.h).
#include "framework.h"
#include "src/game/weather.h"

TEST(weather, codes_map_to_kinds) {
  CHECK_EQ((int)weatherKind(0), (int)WX_CLEAR);
  CHECK_EQ((int)weatherKind(3), (int)WX_CLOUDY);
  CHECK_EQ((int)weatherKind(45), (int)WX_FOG);
  CHECK_EQ((int)weatherKind(61), (int)WX_RAIN);
  CHECK_EQ((int)weatherKind(75), (int)WX_SNOW);
  CHECK_EQ((int)weatherKind(81), (int)WX_RAIN);
  CHECK_EQ((int)weatherKind(86), (int)WX_SNOW);
  CHECK_EQ((int)weatherKind(96), (int)WX_STORM);
}

TEST(weather, seasons_follow_month_and_hemisphere) {
  CHECK_EQ((int)seasonOf(2, false), (int)SEASON_SPRING);
  CHECK_EQ((int)seasonOf(7, false), (int)SEASON_SUMMER);
  CHECK_EQ((int)seasonOf(10, false), (int)SEASON_AUTUMN);
  CHECK_EQ((int)seasonOf(11, false), (int)SEASON_WINTER);
  CHECK_EQ((int)seasonOf(1, false), (int)SEASON_WINTER);
  CHECK_EQ((int)seasonOf(11, true), (int)SEASON_SUMMER);
}

TEST(weather, reads_numbers_after_the_units_block) {
  // shape of a real Open-Meteo answer
  const char *json =
    "{\"latitude\":51.4,\"current_units\":{\"temperature_2m\":\"C\",\"weather_code\":\"wmo code\"},"
    "\"current\":{\"temperature_2m\":-7.5,\"weather_code\":61}}";
  float v = 0;
  CHECK(jsonNumber(json, "\"current\":", "weather_code", &v));
  CHECK_EQ((int)v, 61);
  CHECK(jsonNumber(json, "\"current\":", "temperature_2m", &v));
  CHECK_EQ((int)(v * 10), -75);
  CHECK_MSG(!jsonNumber(json, nullptr, "weather_code", &v), "a text value is not a number");
  CHECK(!jsonNumber(json, nullptr, "longitude", &v));
  CHECK(!jsonNumber("", "\"current\":", "weather_code", &v));
}
