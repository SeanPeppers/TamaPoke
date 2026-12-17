#include "update.h"
#include <atomic>
#include <chrono>
#include <fstream>
#include <mutex>
#include <thread>
#include "platform.h"
#include "release.h"

namespace {
const std::string REPO = "SeanPeppers/TamaPoke";
std::atomic<UpdateState> state{UPDATE_NONE};
std::atomic<bool> busy{false};
std::mutex replacing;
Release found;  // written by the thread that looks, before it sets UPDATE_AVAILABLE

void look() {
  std::string answer(512 * 1024, 0);
  size_t got = 0;
  if (httpsGet(("https://api.github.com/repos/" + REPO + "/releases/latest").c_str(), answer.data(),
               answer.size(), 20, &got)) {
    answer.resize(got);
    Release r = readRelease(answer, RELEASE_FILE);
    if (r.number > releaseNumber(DESKTOP_VERSION)) {
      found = r;
      state = UPDATE_AVAILABLE;
    }
  }
  busy = false;
}

// Puts the new program where this one is. Nothing changes unless all of it arrived.
bool install() {
  std::string data(found.size + 2, 0);  // room to notice a file that is longer than it should
  std::string url = "https://github.com/" + REPO + "/releases/download/desktop-" +
                    std::to_string(found.number) + "/" + RELEASE_FILE;
  size_t got = 0;
  if (!httpsGet(url.c_str(), data.data(), data.size(), 600, &got) || got != found.size) return false;
  if (data.compare(0, RELEASE_MAGIC.size(), RELEASE_MAGIC) != 0) return false;  // not a program
  std::filesystem::path fresh = programPath();
  fresh += ".new";
  {
    std::ofstream f(fresh, std::ios::binary | std::ios::trunc);
    f.write(data.data(), (std::streamsize)got);
    f.close();
    std::lock_guard<std::mutex> lock(replacing);
    if (f && replaceProgram(fresh)) return true;
  }
  std::error_code error;
  std::filesystem::remove(fresh, error);
  return false;
}
}  // namespace

void updateTick() {
  using Clock = std::chrono::steady_clock;
  static Clock::time_point next = Clock::now();
  if (!releaseNumber(DESKTOP_VERSION)) return;  // built at home: there is nothing to compare
  if (busy || state != UPDATE_NONE || Clock::now() < next) return;
  next = Clock::now() + std::chrono::hours(24);
  busy = true;
  std::thread(look).detach();
}

UpdateState updateState() { return state; }
bool updateBusy() { return busy; }

void updateHoldOff() {  // Windows can ask to close twice
  static std::once_flag once;
  std::call_once(once, [] { replacing.lock(); });
}

void updateInstall() {
  if (busy || (state != UPDATE_AVAILABLE && state != UPDATE_FAILED)) return;
  busy = true;
  state = UPDATE_DOWNLOADING;
  std::thread([] {
    state = install() ? UPDATE_READY : UPDATE_FAILED;
    busy = false;
  }).detach();
}
