// Puts the strip over the other windows on Windows, just above the taskbar.
// Windows sends clicks on fully transparent pixels to the window below by itself.
#define UNICODE
#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <mmsystem.h>
#include <wininet.h>
#include <stdlib.h>
#include <time.h>
#include "desktop.h"
#include "platform.h"

namespace {
const UINT FRAME_MS = 50, GAME_FRAME_MS = 20;  // with the game closed and open
const int ZOOM = 2;                            // screen pixels for one sprite pixel at 100 % scale

struct App {
  explicit App(uint32_t seed) : desktop(seed) {}
  Desktop desktop;
  HDC dc = nullptr;
  HBITMAP bitmap = nullptr;
  uint32_t *px = nullptr;
  POINT at = {};
  int height = 0;
  bool gameTimer = false;
};
App *app = nullptr;

bool place(HWND window) {
  RECT work;
  SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
  int dpi = (int)GetDpiForWindow(window);
  app->desktop.resize(work.right - work.left, MulDiv(ZOOM, dpi, 96), dpi / 96);
  int w = app->desktop.width(), h = app->desktop.height();
  app->at = {work.left, work.bottom - h};
  app->height = h;

  BITMAPINFO info = {};
  info.bmiHeader.biSize = sizeof(info.bmiHeader);
  info.bmiHeader.biWidth = w;
  info.bmiHeader.biHeight = -h;  // top row first
  info.bmiHeader.biPlanes = 1;
  info.bmiHeader.biBitCount = 32;
  void *px = nullptr;
  HBITMAP fresh = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &px, nullptr, 0);
  if (!fresh) return false;
  SelectObject(app->dc, fresh);
  if (app->bitmap) DeleteObject(app->bitmap);
  app->bitmap = fresh;
  app->px = (uint32_t *)px;
  return true;
}

void paint(HWND window) {
  bool changed = app->desktop.step(GetTickCount());
  if (app->desktop.height() != app->height) {
    if (!place(window)) {
      DestroyWindow(window);
      return;
    }
    changed = true;
  }
  if (app->desktop.gameOpen() != app->gameTimer) {
    app->gameTimer = app->desktop.gameOpen();
    SetTimer(window, 1, app->gameTimer ? GAME_FRAME_MS : FRAME_MS, nullptr);
  }
  if (!changed) return;
  app->desktop.draw(app->px);
  SIZE size = {app->desktop.width(), app->desktop.height()};
  POINT from = {0, 0};
  BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
  UpdateLayeredWindow(window, nullptr, &app->at, &size, app->dc, &from, 0, &blend, ULW_ALPHA);
}

LRESULT CALLBACK onMessage(HWND window, UINT message, WPARAM wp, LPARAM lp) {
  int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
  switch (message) {
    case WM_TIMER: paint(window); return 0;
    case WM_LBUTTONDOWN:
      SetCapture(window);  // a swipe may end outside of the game
      app->desktop.press(x, y);
      return 0;
    case WM_MOUSEMOVE: app->desktop.move(x, y); return 0;
    case WM_LBUTTONUP: ReleaseCapture(); return 0;
    case WM_CAPTURECHANGED: app->desktop.release(); return 0;
    case WM_RBUTTONUP:
      app->desktop.rightClick(x, y);
      if (app->desktop.wantsToQuit()) DestroyWindow(window);
      return 0;
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;  // keeps the keyboard in the user's window
    case WM_DPICHANGED:
    case WM_DISPLAYCHANGE:
    case WM_SETTINGCHANGE:  // the taskbar moved
      if (!place(window)) DestroyWindow(window);
      return 0;
    case WM_ENDSESSION:  // Windows is shutting down
      if (wp) app->desktop.end();
      return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
  }
  return DefWindowProcW(window, message, wp, lp);
}

int fail(const wchar_t *why) {
  MessageBoxW(nullptr, why, L"TamaPoke", MB_ICONERROR);
  return 1;
}
}  // namespace

// ---------- platform.h ----------
std::filesystem::path saveFolder() {
  const wchar_t *data = _wgetenv(L"APPDATA");
  return std::filesystem::path(data ? data : L".") / L"TamaPoke";
}

void playWav(const std::vector<uint8_t> &wav) {
  static std::vector<uint8_t> playing;  // Windows reads it while it sounds
  PlaySoundW(nullptr, nullptr, 0);
  playing = wav;
  PlaySoundW((LPCWSTR)playing.data(), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}

bool httpsGet(const char *url, char *buf, size_t cap) {
  HINTERNET net = InternetOpenA("TamaPoke", INTERNET_OPEN_TYPE_PRECONFIG, nullptr, nullptr, 0);
  if (!net) return false;
  DWORD wait = 10000;
  InternetSetOptionA(net, INTERNET_OPTION_CONNECT_TIMEOUT, &wait, sizeof(wait));
  InternetSetOptionA(net, INTERNET_OPTION_RECEIVE_TIMEOUT, &wait, sizeof(wait));
  HINTERNET page = InternetOpenUrlA(
      net, url, nullptr, 0,
      INTERNET_FLAG_SECURE | INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_COOKIES | INTERNET_FLAG_NO_UI, 0);
  DWORD status = 0, size = sizeof(status), n = 0;
  size_t got = 0;
  bool ok = page &&
            HttpQueryInfoA(page, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER, &status, &size, nullptr) &&
            status == 200;
  while (ok && got < cap && (ok = InternetReadFile(page, buf + got, (DWORD)(cap - got), &n)) && n) got += n;
  if (page) InternetCloseHandle(page);
  InternetCloseHandle(net);
  if (!ok || got == 0 || got == cap) return false;
  buf[got] = 0;
  return true;
}

long localTimeOffset() {
  TIME_ZONE_INFORMATION zone;
  DWORD season = GetTimeZoneInformation(&zone);
  long minutes = zone.Bias + (season == TIME_ZONE_ID_DAYLIGHT   ? zone.DaylightBias
                              : season == TIME_ZONE_ID_STANDARD ? zone.StandardBias
                                                                : 0);
  return -60 * minutes;
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int) {
  CreateMutexW(nullptr, FALSE, L"TamaPokeIsOpen");
  if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  App theApp(GetTickCount());
  app = &theApp;
  if (!app->desktop.begin()) return fail(L"Cannot use the save in %APPDATA%\\TamaPoke.");

  WNDCLASSW type = {};
  type.lpfnWndProc = onMessage;
  type.hInstance = instance;
  type.hCursor = LoadCursor(nullptr, IDC_HAND);
  type.lpszClassName = L"TamaPokeStrip";
  RegisterClassW(&type);
  HWND window =
      CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, type.lpszClassName,
                      L"TamaPoke", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, instance, nullptr);
  app->dc = CreateCompatibleDC(nullptr);
  if (!window || !app->dc || !place(window)) return fail(L"Could not open the overlay.");
  ShowWindow(window, SW_SHOWNOACTIVATE);  // a layered window stays invisible until it is painted
  SetTimer(window, 1, FRAME_MS, nullptr);

  MSG message;
  while (GetMessageW(&message, nullptr, 0, 0) > 0) DispatchMessageW(&message);
  app->desktop.end();
  return 0;
}
