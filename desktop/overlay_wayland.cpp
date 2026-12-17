// Puts the game over the other windows on Wayland desktops that have wlr-layer-shell
// (Hyprland, KDE, Sway). GNOME does not have it.
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <atomic>
#include <cmath>
#include <wayland-client.h>
#include "fractional-scale-v1.h"
#include "viewporter.h"
#include "wlr-layer-shell.h"
#include "desktop.h"
#include "platform.h"

namespace {
const int FRAME_MS = 50, GAME_FRAME_MS = 20;  // at rest, and while playing or dragging
const int ZOOM = 2;                           // screen pixels for one sprite pixel at 100 % scale
const uint32_t LEFT_BUTTON = 0x110, RIGHT_BUTTON = 0x111;

struct Buffer {
  wl_buffer *wl = nullptr;
  uint32_t *px = nullptr;
  std::vector<Rect> drawn;  // to erase before the next picture
  size_t bytes = 0;
  bool busy = false;
};

struct App {
  explicit App(uint32_t seed) : desktop(seed) {}
  Desktop desktop;
  wl_compositor *compositor = nullptr;
  wl_shm *shm = nullptr;
  wl_seat *seat = nullptr;
  wl_pointer *pointer = nullptr;
  zwlr_layer_shell_v1 *shell = nullptr;
  wp_viewporter *viewporter = nullptr;
  wp_fractional_scale_manager_v1 *scales = nullptr;
  wl_surface *surface = nullptr;
  zwlr_layer_surface_v1 *layer = nullptr;
  wp_viewport *viewport = nullptr;
  Buffer buffers[2];
  double scale = 1;
  int logicalW = 0, logicalH = 0;
  std::vector<Rect> onScreen;
  double mouseX = 0, mouseY = 0;
  bool frameWanted = true, redraw = true;
  std::atomic<bool> running{true};
};

uint32_t nowMs() {
  timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (uint32_t)(t.tv_sec * 1000 + t.tv_nsec / 1000000);
}

void resizeDesktop(App &a) {
  a.desktop.resize((int)lround(a.logicalW * a.scale), (int)lround(a.logicalH * a.scale),
                   (int)lround(ZOOM * a.scale), (int)a.scale);
}

void dropBuffers(App &a) {
  for (Buffer &b : a.buffers) {
    if (b.wl) wl_buffer_destroy(b.wl);
    if (b.px) munmap(b.px, b.bytes);
    b = Buffer();
  }
}

const wl_buffer_listener BUFFER_EVENTS = {[](void *d, wl_buffer *) { ((Buffer *)d)->busy = false; }};

bool makeBuffer(App &a, Buffer &b) {
  int w = a.desktop.width(), h = a.desktop.height();
  b.bytes = (size_t)w * h * 4;
  int fd = memfd_create("tamapoke", MFD_CLOEXEC);
  if (fd < 0) return false;
  void *map = ftruncate(fd, (off_t)b.bytes) == 0
                  ? mmap(nullptr, b.bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0)
                  : MAP_FAILED;
  if (map == MAP_FAILED) {
    close(fd);
    return false;
  }
  b.px = (uint32_t *)map;
  wl_shm_pool *pool = wl_shm_create_pool(a.shm, fd, (int32_t)b.bytes);
  b.wl = wl_shm_pool_create_buffer(pool, 0, w, h, w * 4, WL_SHM_FORMAT_ARGB8888);
  wl_shm_pool_destroy(pool);
  close(fd);
  wl_buffer_add_listener(b.wl, &BUFFER_EVENTS, &b);
  return true;
}

const wl_callback_listener FRAME_EVENTS = {[](void *d, wl_callback *cb, uint32_t) {
  wl_callback_destroy(cb);
  ((App *)d)->frameWanted = true;
}};

void paint(App &a) {
  // The game goes on while it is hidden, when the system asks for no frames.
  if (a.desktop.step(nowMs())) a.redraw = true;
  if (!a.logicalW || !a.frameWanted || !a.redraw) return;
  Buffer *b = !a.buffers[0].busy ? &a.buffers[0] : !a.buffers[1].busy ? &a.buffers[1] : nullptr;
  if (!b) return;
  if (!b->wl && !makeBuffer(a, *b)) {
    fprintf(stderr, "Not enough memory for the picture\n");
    a.running = false;
    return;
  }
  Picture picture = {b->px, a.desktop.width(), a.desktop.height()};
  for (const Rect &r : b->drawn) picture.fill(r, 0);
  b->drawn = a.desktop.draw(b->px);
  // The rest of the clicks go to the window below.
  wl_region *region = wl_compositor_create_region(a.compositor);
  for (const Rect &r : a.desktop.solid())
    wl_region_add(region, (int)(r.x / a.scale), (int)(r.y / a.scale), (int)ceil(r.w / a.scale),
                  (int)ceil(r.h / a.scale));
  wl_surface_set_input_region(a.surface, region);
  wl_region_destroy(region);
  wp_viewport_set_destination(a.viewport, a.logicalW, a.logicalH);
  wl_surface_attach(a.surface, b->wl, 0, 0);
  for (auto *changed : {&a.onScreen, &b->drawn})
    for (const Rect &r : *changed) wl_surface_damage_buffer(a.surface, r.x, r.y, r.w, r.h);
  a.onScreen = b->drawn;
  wl_callback_add_listener(wl_surface_frame(a.surface), &FRAME_EVENTS, &a);
  wl_surface_commit(a.surface);
  b->busy = true;
  a.frameWanted = a.redraw = false;
}

const zwlr_layer_surface_v1_listener LAYER_EVENTS = {
    [](void *d, zwlr_layer_surface_v1 *layer, uint32_t serial, uint32_t w, uint32_t h) {
      App &a = *(App *)d;
      zwlr_layer_surface_v1_ack_configure(layer, serial);
      a.logicalW = (int)w;
      a.logicalH = (int)h;
      dropBuffers(a);
      resizeDesktop(a);
      a.redraw = true;
    },
    [](void *d, zwlr_layer_surface_v1 *) { ((App *)d)->running = false; }};

const wp_fractional_scale_v1_listener SCALE_EVENTS = {
    [](void *d, wp_fractional_scale_v1 *, uint32_t scale120) {
      App &a = *(App *)d;
      a.scale = scale120 / 120.0;
      if (!a.logicalW) return;
      dropBuffers(a);
      resizeDesktop(a);
      a.redraw = true;
    }};

void mouseAt(App &a, wl_fixed_t x, wl_fixed_t y) {
  a.mouseX = wl_fixed_to_double(x) * a.scale;
  a.mouseY = wl_fixed_to_double(y) * a.scale;
}

// Seat version 1, so these are all the events there are.
const wl_pointer_listener POINTER_EVENTS = {
    .enter = [](void *d, wl_pointer *, uint32_t, wl_surface *, wl_fixed_t x,
                wl_fixed_t y) { mouseAt(*(App *)d, x, y); },
    .leave = [](void *, wl_pointer *, uint32_t, wl_surface *) {},
    .motion =
        [](void *d, wl_pointer *, uint32_t, wl_fixed_t x, wl_fixed_t y) {
          App &a = *(App *)d;
          mouseAt(a, x, y);
          a.desktop.move((int)a.mouseX, (int)a.mouseY);
        },
    .button =
        [](void *d, wl_pointer *, uint32_t, uint32_t, uint32_t button, uint32_t state) {
          App &a = *(App *)d;
          bool down = state == WL_POINTER_BUTTON_STATE_PRESSED;
          if (button == LEFT_BUTTON && down) a.desktop.press((int)a.mouseX, (int)a.mouseY);
          if (button == LEFT_BUTTON && !down) a.desktop.release();
          if (button == RIGHT_BUTTON && down) a.desktop.rightClick((int)a.mouseX, (int)a.mouseY);
        },
    .axis = [](void *, wl_pointer *, uint32_t, uint32_t, wl_fixed_t) {},
    .frame = nullptr,
    .axis_source = nullptr,
    .axis_stop = nullptr,
    .axis_discrete = nullptr,
    .axis_value120 = nullptr,
    .axis_relative_direction = nullptr,
};

const wl_seat_listener SEAT_EVENTS = {[](void *d, wl_seat *seat, uint32_t can) {
                                        App &a = *(App *)d;
                                        if ((can & WL_SEAT_CAPABILITY_POINTER) && !a.pointer) {
                                          a.pointer = wl_seat_get_pointer(seat);
                                          wl_pointer_add_listener(a.pointer, &POINTER_EVENTS, &a);
                                        } else if (!(can & WL_SEAT_CAPABILITY_POINTER) && a.pointer) {
                                          a.desktop.release();
                                          wl_pointer_destroy(a.pointer);
                                          a.pointer = nullptr;
                                        }
                                      },
                                      nullptr};

const wl_registry_listener REGISTRY_EVENTS = {
    [](void *d, wl_registry *r, uint32_t id, const char *name, uint32_t version) {
      App &a = *(App *)d;
      auto bind = [&](auto *&slot, const wl_interface &i, uint32_t v) {
        if (!slot && !strcmp(name, i.name) && version >= v)
          slot = (std::remove_reference_t<decltype(slot)>)wl_registry_bind(r, id, &i, v);
      };
      bind(a.compositor, wl_compositor_interface, 4);
      bind(a.shm, wl_shm_interface, 1);
      bind(a.seat, wl_seat_interface, 1);
      bind(a.shell, zwlr_layer_shell_v1_interface, 1);
      bind(a.viewporter, wp_viewporter_interface, 1);
      bind(a.scales, wp_fractional_scale_manager_v1_interface, 1);
    },
    [](void *, wl_registry *, uint32_t) {}};
}  // namespace

// ---------- platform.h ----------
std::filesystem::path saveFolder() {
  const char *data = getenv("XDG_DATA_HOME"), *home = getenv("HOME");
  if (data && *data) return std::filesystem::path(data) / "tamapoke";
  return std::filesystem::path(home ? home : ".") / ".local/share/tamapoke";
}

// With whichever player the system has.
void playWav(const std::vector<uint8_t> &wav) {
  int fd = memfd_create("sound", 0);
  if (fd < 0) return;
  char path[32];
  snprintf(path, sizeof(path), "/proc/self/fd/%d", fd);
  if (write(fd, wav.data(), wav.size()) == (ssize_t)wav.size() && fork() == 0) {
    int nothing = open("/dev/null", O_WRONLY);
    dup2(nothing, STDOUT_FILENO);
    dup2(nothing, STDERR_FILENO);
    execlp("pw-play", "pw-play", path, nullptr);
    execlp("paplay", "paplay", path, nullptr);
    execlp("aplay", "aplay", "-q", path, nullptr);
    _exit(1);
  }
  close(fd);
}

void notify(const std::string &title, const std::string &text) {
  const char *t = title.c_str(), *b = text.c_str();
  if (fork() != 0) return;
  execlp("notify-send", "notify-send", "-a", "TamaPoke", t, b, nullptr);
  // Not everyone has it, but systemd's tool can ask for the same.
  execlp("busctl", "busctl", "--user", "--quiet", "--", "call", "org.freedesktop.Notifications",
         "/org/freedesktop/Notifications", "org.freedesktop.Notifications", "Notify", "susssasa{sv}i",
         "TamaPoke", "0", "", t, b, "0", "0", "-1", nullptr);
  _exit(1);
}

bool httpsGet(const char *url, char *buf, size_t cap, int seconds, size_t *size) {
  std::string limit = std::to_string(seconds);
  int ends[2];
  if (pipe2(ends, O_CLOEXEC) != 0) return false;
  pid_t child = fork();
  if (child == 0) {
    dup2(ends[1], STDOUT_FILENO);
    execlp("curl", "curl", "-fsSL", "--proto", "=https", "--max-time", limit.c_str(), "-A", "TamaPoke", url,
           nullptr);
    _exit(1);
  }
  close(ends[1]);
  size_t got = 0;
  ssize_t n;
  while (got < cap && (n = read(ends[0], buf + got, cap - got)) > 0) got += (size_t)n;
  close(ends[0]);
  if (child < 0 || got == 0 || got == cap) return false;
  buf[got] = 0;
  if (size) *size = got;
  return true;
}

const std::string RELEASE_FILE = "TamaPoke-linux", RELEASE_MAGIC =
                                                       "\x7F"
                                                       "ELF";

std::filesystem::path programPath() {
  std::error_code error;  // read once: after an update the link says "(deleted)"
  static const std::filesystem::path path = std::filesystem::read_symlink("/proc/self/exe", error);
  return path;
}

bool replaceProgram(const std::filesystem::path &fresh) {
  return chmod(fresh.c_str(), 0755) == 0 && rename(fresh.c_str(), programPath().c_str()) == 0;
}

// The game sets TZ to UTC for itself, so the real time zone is looked up without it.
long localTimeOffset() {
  static const char *const userZone = getenv("TZ");
  static const std::string zone = userZone ? userZone : "";
  std::string gameZone = getenv("TZ") ? getenv("TZ") : "";
  if (userZone)
    setenv("TZ", zone.c_str(), 1);
  else
    unsetenv("TZ");
  tzset();
  time_t now = time(nullptr);
  tm local = {};
  localtime_r(&now, &local);
  if (gameZone.empty())
    unsetenv("TZ");
  else
    setenv("TZ", gameZone.c_str(), 1);
  tzset();
  return local.tm_gmtoff;
}

int main() {
  programPath();
  localTimeOffset();         // remembers the user's time zone before the game changes it
  signal(SIGCHLD, SIG_IGN);  // nobody waits for the sound player
  std::error_code error;
  std::filesystem::create_directories(saveFolder(), error);
  int lock = open((saveFolder() / "lock").c_str(), O_CREAT | O_RDWR | O_CLOEXEC, 0600);
  if (lock < 0 || flock(lock, LOCK_EX | LOCK_NB) != 0) {
    fprintf(stderr, lock < 0 ? "Cannot write in %s\n" : "TamaPoke is already open (%s)\n",
            saveFolder().c_str());
    return 1;
  }

  App app((uint32_t)time(nullptr));
  wl_display *display = wl_display_connect(nullptr);
  if (!display) {
    fprintf(stderr, "This needs a Wayland desktop\n");
    return 1;
  }
  wl_registry_add_listener(wl_display_get_registry(display), &REGISTRY_EVENTS, &app);
  wl_display_roundtrip(display);
  if (!app.compositor || !app.shm || !app.shell || !app.viewporter) {
    fprintf(stderr, "This desktop has no support for overlays (wlr-layer-shell)\n");
    return 1;
  }
  if (app.seat) wl_seat_add_listener(app.seat, &SEAT_EVENTS, &app);

  app.surface = wl_compositor_create_surface(app.compositor);
  app.viewport = wp_viewporter_get_viewport(app.viewporter, app.surface);
  // "top" is above windows but below full-screen ones, so it never covers a film or a game.
  app.layer = zwlr_layer_shell_v1_get_layer_surface(app.shell, app.surface, nullptr,
                                                    ZWLR_LAYER_SHELL_V1_LAYER_TOP, "tamapoke");
  zwlr_layer_surface_v1_add_listener(app.layer, &LAYER_EVENTS, &app);
  zwlr_layer_surface_v1_set_anchor(
      app.layer, ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP | ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM |
                     ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT | ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT);
  if (app.scales)
    wp_fractional_scale_v1_add_listener(
        wp_fractional_scale_manager_v1_get_fractional_scale(app.scales, app.surface), &SCALE_EVENTS, &app);
  if (!app.desktop.begin()) {
    fprintf(stderr, "Cannot use the save in %s\n", saveFolder().c_str());
    return 1;
  }
  wl_surface_commit(app.surface);  // asks for a size: between the edges, without the bars
  static App *stopping = &app;
  for (int s : {SIGINT, SIGTERM, SIGHUP}) signal(s, [](int) { stopping->running = false; });

  while (app.running) {
    while (wl_display_prepare_read(display) != 0) wl_display_dispatch_pending(display);
    wl_display_flush(display);
    pollfd p = {wl_display_get_fd(display), POLLIN, 0};
    int wait = app.desktop.isBusy() ? GAME_FRAME_MS : FRAME_MS;
    if (poll(&p, 1, wait) > 0)
      wl_display_read_events(display);
    else
      wl_display_cancel_read(display);
    if (wl_display_dispatch_pending(display) < 0) {
      fprintf(stderr, "Lost the desktop: %s\n", strerror(wl_display_get_error(display)));
      app.desktop.end();
      return 1;
    }
    static uint32_t last = 0;
    if (nowMs() - last >= (uint32_t)wait) {
      last = nowMs();
      paint(app);
    }
    if (app.desktop.wantsToQuit()) app.running = false;
  }
  app.desktop.end();
  wl_display_disconnect(display);
  if (app.desktop.wantsToRestart()) {
    signal(SIGCHLD, SIG_DFL);
    execl(programPath().c_str(), programPath().c_str(), nullptr);
  }
  return 0;
}
