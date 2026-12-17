// Puts the game over the other windows on Windows; the Pokemon stands on the taskbar.
// Windows sends clicks on fully transparent pixels to the window below by itself.
#define UNICODE
#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <mmsystem.h>
#include <shellapi.h>
#include <wininet.h>
#include <stdlib.h>
#include <time.h>
#include <algorithm>
#include "desktop.h"
#include "platform.h"

namespace {
const UINT FRAME_MS = 50, GAME_FRAME_MS = 20;  // at rest, and while playing or dragging
const int ZOOM = 2;                            // screen pixels for one sprite pixel at 100 % scale

const UINT TRAY_MESSAGE = WM_APP;
NOTIFYICONDATAW tray = {};  // the icon next to the clock, which Windows needs for notifications

void addTrayIcon() {
  tray.uFlags = NIF_ICON | NIF_TIP | NIF_MESSAGE;
  Shell_NotifyIconW(NIM_ADD, &tray);
}

// A film, a game or a presentation fills the screen: the overlay would be in the way. A
// maximized window does not count; those have a title bar.
bool somethingFullScreen() {
  HWND front = GetForegroundWindow();
  wchar_t type[32] = L"";
  RECT r;
  MONITORINFO screen = {};
  screen.cbSize = sizeof(screen);
  if (!front || !GetWindowRect(front, &r) || !GetClassNameW(front, type, 32)) return false;
  if (!wcscmp(type, L"Progman") || !wcscmp(type, L"WorkerW")) return false;  // the desktop itself
  if ((GetWindowLongW(front, GWL_STYLE) & WS_CAPTION) == WS_CAPTION) return false;
  HMONITOR primary = MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY);
  return MonitorFromWindow(front, MONITOR_DEFAULTTONEAREST) == primary && GetMonitorInfoW(primary, &screen) &&
         r.left <= screen.rcMonitor.left && r.top <= screen.rcMonitor.top &&
         r.right >= screen.rcMonitor.right && r.bottom >= screen.rcMonitor.bottom;
}

struct App {
  explicit App(uint32_t seed) : desktop(seed) {}
  Desktop desktop;
  HDC dc = nullptr;
  HBITMAP bitmap = nullptr;
  uint32_t *px = nullptr;
  POINT at = {};
  std::vector<Rect> drawn;  // to erase before the next picture
  bool busy = false, redraw = true;
};
App *app = nullptr;

bool place(HWND window) {
  RECT work;
  SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
  int dpi = (int)GetDpiForWindow(window);
  app->desktop.resize(work.right - work.left, work.bottom - work.top, MulDiv(ZOOM, dpi, 96), dpi / 96);
  int w = app->desktop.width(), h = app->desktop.height();
  app->at = {work.left, work.top};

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
  app->drawn.clear();
  app->redraw = true;
  return true;
}

void paint(HWND window) {
  if (app->desktop.step(GetTickCount())) app->redraw = true;
  if (app->desktop.isBusy() != app->busy) {
    app->busy = app->desktop.isBusy();
    SetTimer(window, 1, app->busy ? GAME_FRAME_MS : FRAME_MS, nullptr);
  }
  static uint32_t lookedAt = 0;
  if (GetTickCount() - lookedAt > 1000) {
    lookedAt = GetTickCount();
    bool hide = somethingFullScreen();
    if (hide == (IsWindowVisible(window) != 0)) ShowWindow(window, hide ? SW_HIDE : SW_SHOWNOACTIVATE);
  }
  if (app->desktop.wantsToQuit()) {
    DestroyWindow(window);
    return;
  }
  if (!app->redraw) return;
  app->redraw = false;
  Picture picture = {app->px, app->desktop.width(), app->desktop.height()};
  for (const Rect &r : app->drawn) picture.fill(r, 0);
  app->drawn = app->desktop.draw(app->px);
  SIZE size = {picture.w, picture.h};
  POINT from = {0, 0};
  BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
  UpdateLayeredWindow(window, nullptr, &app->at, &size, app->dc, &from, 0, &blend, ULW_ALPHA);
}

LRESULT CALLBACK onMessage(HWND window, UINT message, WPARAM wp, LPARAM lp) {
  int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
  static const UINT TASKBAR_CREATED = RegisterWindowMessageW(L"TaskbarCreated");
  if (message == TASKBAR_CREATED) addTrayIcon();  // the taskbar crashed and came back empty
  switch (message) {
    case WM_TIMER: paint(window); return 0;
    case WM_LBUTTONDOWN:
      SetCapture(window);  // a swipe may end outside of the game
      app->desktop.press(x, y);
      return 0;
    case WM_MOUSEMOVE: app->desktop.move(x, y); return 0;
    case WM_LBUTTONUP: ReleaseCapture(); return 0;
    case WM_CAPTURECHANGED: app->desktop.release(); return 0;
    case WM_RBUTTONUP: app->desktop.rightClick(x, y); return 0;
    case TRAY_MESSAGE:  // a click on the icon or on a notification
      if (lp == WM_LBUTTONUP || lp == NIN_BALLOONUSERCLICK) app->desktop.openGame();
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
    case WM_DESTROY:
      Shell_NotifyIconW(NIM_DELETE, &tray);
      PostQuitMessage(0);
      return 0;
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

void notify(const std::string &title, const std::string &text) {
  auto copy = [](const std::string &from, wchar_t *to, int cap) {
    to[MultiByteToWideChar(CP_UTF8, 0, from.c_str(), -1, to, cap) ? cap - 1 : 0] = 0;
  };
  tray.uFlags = NIF_INFO;
  copy(title, tray.szInfoTitle, ARRAYSIZE(tray.szInfoTitle));
  copy(text, tray.szInfo, ARRAYSIZE(tray.szInfo));
  Shell_NotifyIconW(NIM_MODIFY, &tray);
}

bool httpsGet(const char *url, char *buf, size_t cap, int seconds, size_t *total) {
  HINTERNET net = InternetOpenA("TamaPoke", INTERNET_OPEN_TYPE_PRECONFIG, nullptr, nullptr, 0);
  if (!net) return false;
  DWORD wait = (DWORD)std::min(seconds, 30) * 1000;  // for each part of the answer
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
  if (total) *total = got;
  return true;
}

const std::string RELEASE_FILE = "TamaPoke.exe", RELEASE_MAGIC = "MZ";

std::filesystem::path programPath() {
  wchar_t path[32768];
  DWORD n = GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
  return std::wstring(path, n);
}

// Windows does not let a running program be written over, but it can be renamed.
static std::filesystem::path oldProgram() { return programPath() += L".old"; }

bool replaceProgram(const std::filesystem::path &fresh) {
  const std::filesystem::path here = programPath();
  if (!MoveFileExW(here.c_str(), oldProgram().c_str(), MOVEFILE_REPLACE_EXISTING)) return false;
  if (MoveFileExW(fresh.c_str(), here.c_str(), 0)) return true;
  MoveFileExW(oldProgram().c_str(), here.c_str(), 0);
  return false;
}

static void restart(const std::filesystem::path &program) {
  std::wstring command = L"\"" + program.wstring() + L"\"";
  STARTUPINFOW start = {};
  start.cb = sizeof(start);
  PROCESS_INFORMATION process;
  if (!CreateProcessW(program.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &start,
                      &process))
    return;
  CloseHandle(process.hThread);
  CloseHandle(process.hProcess);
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
  const std::filesystem::path program = programPath();  // an update renames this one
  HANDLE onlyOne = CreateMutexW(nullptr, FALSE, L"TamaPokeIsOpen");
  if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  App theApp(GetTickCount());
  app = &theApp;
  if (!app->desktop.begin()) return fail(L"Cannot use the save in %APPDATA%\\TamaPoke.");

  WNDCLASSW type = {};
  type.lpfnWndProc = onMessage;
  type.hInstance = instance;
  type.hCursor = LoadCursor(nullptr, IDC_HAND);
  type.lpszClassName = L"TamaPoke";
  RegisterClassW(&type);
  HWND window =
      CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, type.lpszClassName,
                      L"TamaPoke", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, instance, nullptr);
  app->dc = CreateCompatibleDC(nullptr);
  if (!window || !app->dc || !place(window)) return fail(L"Could not open the overlay.");
  ShowWindow(window, SW_SHOWNOACTIVATE);               // a layered window stays invisible until it is painted
  DeleteFileW((program.wstring() + L".old").c_str());  // left by an update; the old one has closed by now
  SetTimer(window, 1, FRAME_MS, nullptr);
  tray.cbSize = sizeof(tray);
  tray.hWnd = window;
  tray.uCallbackMessage = TRAY_MESSAGE;
  tray.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
  wcscpy(tray.szTip, L"TamaPoke");
  addTrayIcon();

  MSG message;
  while (GetMessageW(&message, nullptr, 0, 0) > 0) DispatchMessageW(&message);
  app->desktop.end();
  if (app->desktop.wantsToRestart()) {
    CloseHandle(onlyOne);
    restart(program);
  }
  return 0;
}
