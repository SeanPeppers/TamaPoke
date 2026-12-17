// The board's hardware, done with the computer: clock, random numbers, save, sprites, sound,
// weather, touch. The headers are the board's own, or their stand-ins in host/.
#include <miniz.h>
#include <atomic>
#include <chrono>
#include <fstream>
#include <map>
#include <random>
#include <thread>
#include "Arduino.h"
#include "LittleFS.h"
#include "Preferences.h"
#include "TouchDrvCSTXXX.hpp"
#include "game.h"
#include "platform.h"
#include "update.h"
#include "src/board/pin_config.h"
#include "src/board/audio.h"
#include "src/game/sfx.h"
#include "src/board/bttime.h"
#include "src/board/nettime.h"
#include "src/board/deepsleep.h"
#include "src/board/rtcbat.h"
#ifndef _WIN32
#include <poll.h>
#include <unistd.h>
#endif

HostSerial Serial;
HostEsp ESP;
HostWire Wire;
HostLittleFS LittleFS;

// ---------- time and chance ----------
uint32_t millis() {
  using namespace std::chrono;
  static const auto start = steady_clock::now();
  return (uint32_t)duration_cast<milliseconds>(steady_clock::now() - start).count();
}

long random(long low, long high) {
  static std::mt19937 generator{std::random_device{}()};
  return low >= high ? low : low + (long)(generator() % (uint32_t)(high - low));
}
long random(long high) { return random(0, high); }

// The board keeps local time as if it were UTC, so the same is done here.
static long testOffset = 0;  // TIME command
static uint32_t localEpoch() {
  static long zone = 0;
  static uint32_t zoneAt = 0;
  // It changes twice a year, or on a trip. Not during a lookup: it changes TZ for a moment, and
  // that thread starts another program.
  if (!zoneAt || (millis() - zoneAt > 600000 && !netTimeBusy() && !updateBusy())) {
    zone = localTimeOffset();
    zoneAt = millis() | 1;
  }
  return (uint32_t)(time(nullptr) + zone);
}
bool rtcBegin() { return true; }
uint32_t rtcEpoch() { return (uint32_t)(localEpoch() + testOffset); }
// The computer's clock is right already; only tests change the time.
void rtcSetEpoch(uint32_t e) {
  if (getenv("TAMAPOKE_CONSOLE")) testOffset = (long)e - (long)localEpoch();
}

// ---------- power: always plugged in ----------
bool batBegin() { return true; }
void pmuEnablePanel() {}
void batSetPollMs(uint32_t) {}
int batPercent() { return -1; }  // the computer shows its own
bool batCharging() { return false; }
int batMillivolts() { return 0; }
bool batShouldShutdown() { return false; }
void batPowerOff() {}
void deepSleep(uint32_t) {}  // the desktop has no PWR button
bool startedByButton() { return false; }
bool usbPresent() { return true; }
bool usbPresentNow() { return true; }
void pwrSetup() {}

// ---------- console ----------
static bool console() {
  static const bool on = getenv("TAMAPOKE_CONSOLE") != nullptr;
  return on;
}
size_t HostSerial::write(const uint8_t *data, size_t n) {
  if (!console()) return n;
  size_t done = fwrite(data, 1, n, stdout);
  fflush(stdout);
  return done;
}
#ifdef _WIN32
int HostSerial::available() { return 0; }
String HostSerial::readStringUntil(char) { return String(); }
#else
int HostSerial::available() {
  pollfd p = {STDIN_FILENO, POLLIN, 0};
  return console() && poll(&p, 1, 0) > 0 && (p.revents & POLLIN);
}
String HostSerial::readStringUntil(char end) {
  std::string line;
  char c;
  while (::read(STDIN_FILENO, &c, 1) == 1 && c != end) line += c;
  return line;
}
#endif

// ---------- save: "space/key" and its bytes, in one file ----------
static std::map<std::string, std::string> saved;
static bool saveChanged = false;
static const char SAVE_MAGIC[] = "TamaPoke save 1\n";

static std::filesystem::path savePath() { return saveFolder() / "save.bin"; }

static bool readSave(const std::filesystem::path &path) {
  std::ifstream in(path, std::ios::binary);
  std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  size_t at = strlen(SAVE_MAGIC);
  if (text.compare(0, at, SAVE_MAGIC) != 0) return false;
  std::map<std::string, std::string> found;
  auto next = [&](std::string &out) {
    uint32_t n;
    if (text.size() - at < sizeof(n)) return false;
    memcpy(&n, &text[at], sizeof(n));
    at += sizeof(n);
    if (text.size() - at < n) return false;
    out = text.substr(at, n);
    at += n;
    return true;
  };
  while (at < text.size()) {
    std::string key, value;
    if (!next(key) || !next(value)) return false;
    found[key] = value;
  }
  saved = std::move(found);
  return true;
}

bool hostLoadSave() {
  std::error_code error;
  std::filesystem::create_directories(saveFolder(), error);
  if (!std::filesystem::exists(savePath(), error)) return !error;
  if (!std::ifstream(savePath(), std::ios::binary)) return false;  // it may be fine: leave it alone
  if (readSave(savePath())) return true;
  // Keeps a file it cannot read instead of writing a new game over it.
  std::filesystem::rename(savePath(), saveFolder() / "save-damaged.bin", error);
  return !error;
}

bool hostSaveFlush() {
  if (!saveChanged) return true;
  std::string text = SAVE_MAGIC;
  auto add = [&text](const std::string &s) {
    uint32_t n = (uint32_t)s.size();
    text.append(reinterpret_cast<const char *>(&n), sizeof(n)).append(s);
  };
  for (auto &[key, value] : saved) {
    add(key);
    add(value);
  }
  // A new file, then a rename: losing power never leaves half a save.
  std::filesystem::path fresh = savePath();
  fresh += ".new";
  {
    std::ofstream out(fresh, std::ios::binary | std::ios::trunc);
    out.write(text.data(), (std::streamsize)text.size());
    out.flush();
    if (!out) return false;  // disk full: tries again on the next call
  }
  std::error_code error;
  std::filesystem::rename(fresh, savePath(), error);
  if (!error) saveChanged = false;
  return !error;
}

void hostSaveBackup() {
  std::error_code error;  // without a backup, the update goes on
  std::filesystem::copy_file(savePath(), saveFolder() / "save-before-update.bin",
                             std::filesystem::copy_options::overwrite_existing, error);
}

const std::string *Preferences::find(const char *key) const {
  auto it = saved.find(space_ + "/" + key);
  return it == saved.end() ? nullptr : &it->second;
}
size_t Preferences::putBytes(const char *key, const void *data, size_t n) {
  std::string &value = saved[space_ + "/" + key];
  if (value.size() != n || memcmp(value.data(), data, n) != 0) {
    value.assign((const char *)data, n);
    saveChanged = true;
  }
  return n;
}
void Preferences::remove(const char *key) { saveChanged |= saved.erase(space_ + "/" + key) > 0; }
void Preferences::clear() {
  saveChanged |= std::erase_if(saved, [&](auto &e) { return e.first.rfind(space_ + "/", 0) == 0; }) > 0;
}

// ---------- sprites: the files inside the program (pack.py) ----------
extern "C" const uint8_t filePack[];

fs::File fs::FS::open(const char *path, const char *) {
  struct Entry {
    char name[12];
    uint32_t offset, size;
  };
  const char *name = strrchr(path, '/');
  uint32_t count;
  memcpy(&count, filePack, sizeof(count));
  for (uint32_t i = 0; name && i < count; i++) {
    Entry e;
    memcpy(&e, filePack + sizeof(count) + i * sizeof(e), sizeof(e));
    if (strncmp(e.name, name + 1, sizeof(e.name)) == 0) return File(filePack + e.offset, e.size);
  }
  return File();
}

// ---------- sound ----------
static bool soundOn = true, soundAsleep = false;
static uint8_t volume = 0;

void audioBegin() {
  Preferences p;
  p.begin("tamapoke");
  soundOn = p.getBool("snd", true);
  volume = p.getUChar("vol", 0) % VOL_LEVELS;
}
void sfxPlay(uint8_t id) {
  if (!soundOn || soundAsleep || id >= SFX_COUNT) return;
  std::vector<uint8_t> wav(44);
  for (int i = 0; i < SFX[id].len; i++)
    playTone(SFX[id].n[i].f, SFX[id].n[i].ms, sfxAmp(volume), [&wav](int16_t s) {
      wav.push_back((uint8_t)s);
      wav.push_back((uint8_t)(s >> 8));
    });
  uint32_t data = (uint32_t)wav.size() - 44;
  const struct {
    char riff[4];
    uint32_t size;
    char wave[8];
    uint32_t formatSize;
    uint16_t pcm, channels;
    uint32_t rate, bytesPerSecond;
    uint16_t blockSize, bits;
    char data[4];
    uint32_t dataSize;
  } header = {{'R', 'I', 'F', 'F'},
              data + 36,
              {'W', 'A', 'V', 'E', 'f', 'm', 't', ' '},
              16,
              1,
              1,
              SAMPLE_RATE,
              SAMPLE_RATE * 2,
              2,
              16,
              {'d', 'a', 't', 'a'},
              data};
  static_assert(sizeof(header) == 44);
  memcpy(wav.data(), &header, sizeof(header));
  playWav(wav);
}
void audioSetEnabled(bool on) {
  soundOn = on;
  Preferences p;
  p.begin("tamapoke");
  p.putBool("snd", on);
}
bool audioEnabled() { return soundOn; }
void audioSetVolume(uint8_t level) {
  volume = level % VOL_LEVELS;
  Preferences p;
  p.begin("tamapoke");
  p.putUChar("vol", volume);
}
uint8_t audioVolume() { return volume; }
void audioSetSleeping(bool sleeping) { soundAsleep = sleeping; }
bool audioBusy() { return false; }
void audioSetIdle(bool) {}
void audioEnd() {}

// ---------- weather: the board's network code asks for it together with the time ----------
static std::atomic<NetTimeAsync> lookup{NT_IDLE};
static Weather lastWeather;  // written by the thread before it sets NT_OK

bool netTimeHasCreds() { return true; }
bool netTimeBusy() { return lookup == NT_RUNNING; }
Weather netWeather() { return lastWeather; }
bool netTimeStartAsync() {
  if (netTimeBusy()) return false;
  lookup = NT_RUNNING;
  std::thread([] {
    lastWeather =
        fetchWeather([](const char *url, char *buf, size_t cap) { return httpsGet(url, buf, cap, 10); });
    lookup = NT_OK;
  }).detach();
  return true;
}
NetTimeAsync netTimeAsyncTake(uint32_t *epoch) {
  NetTimeAsync now = lookup;
  if (now == NT_OK) {
    *epoch = rtcEpoch();
    Serial.printf("Weather %s kind=%d temp=%d\n", lastWeather.valid ? "ok" : "unavailable", lastWeather.kind,
                  lastWeather.tempC);
    lookup = NT_IDLE;
  }
  return now;
}
bool netSerialCommand(const String &) { return false; }

void btTimeStart(uint32_t, bool) {}
void btTimeStop() {}
void btTimePoll() {}
bool btTimeBusy() { return false; }
uint32_t btTimeAppliedCount() { return 0; }
bool btTimeHasBond() { return false; }
bool btSerialCommand(const String &) { return false; }

// ---------- touch ----------
extern volatile bool gTouchIrq;  // TamaPoke.ino
static TouchPoints finger;
static bool fingerSeen = true, liftPending = false;

void hostTouch(bool down, int x, int y) {
  if (down) {
    fingerSeen = finger.pressed && fingerSeen;
    liftPending = false;
    finger = {true, {(int16_t)constrain(x, 0, LCD_WIDTH), (int16_t)constrain(y, 0, LCD_HEIGHT)}};
  } else if (!fingerSeen) {
    liftPending = true;  // a click faster than the game looks: it still has to see it
  } else {
    finger.pressed = false;
  }
  gTouchIrq = true;
}
static TouchPoints readFinger() {
  TouchPoints now = finger;
  if (finger.pressed) fingerSeen = true;
  if (liftPending) {
    liftPending = finger.pressed = false;
    gTouchIrq = true;
  }
  return now;
}
const TouchPoints &TouchDrvCST92xx::getTouchPoints() {
  static TouchPoints now;
  now = readFinger();
  return now;
}
// The chip is mounted upside down, so its coordinates are mirrored (see trainingtouch.h).
size_t HostWire::readBytes(uint8_t *out, size_t n) {
  memset(out, 0, n);
  TouchPoints now = readFinger();
  int x = LCD_WIDTH - now.point.x, y = LCD_HEIGHT - now.point.y;
  if (n < 7) return n;
  if (now.pressed) {
    out[0] = 0x06;
    out[1] = (uint8_t)(x >> 4);
    out[2] = (uint8_t)(y >> 4);
    out[3] = (uint8_t)((x & 15) << 4 | (y & 15));
    out[5] = 1;
  }
  out[6] = 0xAB;
  return n;
}
int digitalRead(int pin) {
  if (pin == TP_INT) return gTouchIrq ? LOW : HIGH;
  return pin == BOOT_BUTTON_PIN ? HIGH : !PWR_SENSE_PRESSED;  // neither button is pressed
}
