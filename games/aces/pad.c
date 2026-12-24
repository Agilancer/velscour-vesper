// The console hands every game the same pads ("Velscour Vesper Pad 1" to 4, each an Xbox 360 one): this reads them, a
// keyboard by way of the window, and, for the tests, a pipe that names the buttons ($ACES_KEYS).
#define _GNU_SOURCE
#include "aces.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <poll.h>
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <unistd.h>
bool pad_seen; static bool now[B_N], fresh[B_N]; static float again[B_N]; static struct { int fd, no, ff; short lo[2], hi[2]; bool st[4], tr[2]; } P[8]; static int nw = -1, pipe_ = -1;
static void set(int b, bool d) { if (d && !now[b]) { fresh[b] = true; again[b] = T + .38f; } now[b] = d; }
bool hit(int b) { bool f = fresh[b]; fresh[b] = false; return f; }
void pad_push(int b) { fresh[b] = true; }
void pad_clear(void) { memset(fresh, 0, sizeof fresh); }
void pad_key(int c, bool d) {
  static const struct { short c, b; } K[] = {{KEY_ENTER, B_A}, {KEY_SPACE, B_A}, {KEY_ESC, B_B}, {KEY_BACKSPACE, B_B}, {KEY_X, B_X}, {KEY_S, B_X}, {KEY_Y, B_Y}, {KEY_Q, B_Y}, {KEY_LEFTBRACE, B_LB}, {KEY_RIGHTBRACE, B_RB}, {KEY_TAB, B_BACK}, {KEY_N, B_BACK}, {KEY_M, B_START}, {KEY_UP, B_UP}, {KEY_DOWN, B_DOWN}, {KEY_LEFT, B_LEFT}, {KEY_RIGHT, B_RIGHT}, {KEY_R, B_LT}, {KEY_E, B_RT}};
  for (size_t i = 0; i < sizeof K / sizeof *K; i++) if (K[i].c == c) set(K[i].b, d);
}
static void look(void) {
  DIR *d = opendir("/dev/input"); struct dirent *e; if (!d) return;
  while ((e = readdir(d))) { int no; if (sscanf(e->d_name, "event%d", &no) != 1) continue; int k = -1; for (int i = 0; i < 8; i++) { if (P[i].fd > 0 && P[i].no == no) { k = -2; break; } if (P[i].fd <= 0 && k == -1) k = i; } if (k < 0) continue;
    char p[60], n[80] = ""; int fd = open(fmts(p, sizeof p, "/dev/input/event%d", no), O_RDWR | O_NONBLOCK | O_CLOEXEC); if (fd < 0) continue; unsigned char kb[KEY_CNT / 8 + 1] = {0}; ioctl(fd, EVIOCGNAME(sizeof n), n); ioctl(fd, EVIOCGBIT(EV_KEY, sizeof kb), kb); if (!(kb[BTN_SOUTH / 8] >> (BTN_SOUTH % 8) & 1)) { close(fd); continue; }
    memset(&P[k], 0, sizeof P[k]); P[k].fd = fd; P[k].no = no; P[k].ff = -1; } closedir(d);
}
void pad_open(void) { nw = inotify_init1(IN_NONBLOCK | IN_CLOEXEC); if (nw >= 0) inotify_add_watch(nw, "/dev/input", IN_CREATE | IN_ATTRIB); const char *f = getenv("ACES_KEYS"); if (f) pipe_ = open(f, O_RDWR | O_NONBLOCK | O_CLOEXEC); look(); }
int pad_fds(void *v, int max) { struct pollfd *p = v; int n = 0; if (nw >= 0 && n < max) p[n++] = (struct pollfd){.fd = nw, .events = POLLIN}; if (pipe_ >= 0 && n < max) p[n++] = (struct pollfd){.fd = pipe_, .events = POLLIN}; for (int i = 0; i < 8; i++) if (P[i].fd > 0 && n < max) p[n++] = (struct pollfd){.fd = P[i].fd, .events = POLLIN}; return n; }
extern void shot(const char *path); extern void trick(const char *line);
void pad_poll(void) {
  char b[4096]; if (nw >= 0 && read(nw, b, sizeof b) > 0) look();
  for (int i = 0; i < 8; i++) { if (P[i].fd <= 0) continue; struct input_event e; ssize_t r; while ((r = read(P[i].fd, &e, sizeof e)) == sizeof e) { bool d = e.value != 0;
      if (e.type == EV_KEY) { static const struct { short c, b; } K[] = {{BTN_SOUTH, B_A}, {BTN_EAST, B_B}, {BTN_NORTH, B_X}, {BTN_WEST, B_Y}, {BTN_TL, B_LB}, {BTN_TR, B_RB}, {BTN_SELECT, B_BACK}, {BTN_START, B_START}}; if (!pad_seen) vlog("aces: the first button, on pad %d", i + 1); pad_seen = true; for (int k = 0; k < 8; k++) if (K[k].c == e.code) set(K[k].b, d); }
      else if (e.type == EV_ABS) { if (e.code == ABS_HAT0X) { set(B_LEFT, e.value < 0); set(B_RIGHT, e.value > 0); } else if (e.code == ABS_HAT0Y) { set(B_UP, e.value < 0); set(B_DOWN, e.value > 0); }
        else if (e.code == ABS_X || e.code == ABS_Y) { int a = e.code == ABS_Y, lo = a ? B_UP : B_LEFT; for (int s = 0; s < 2; s++) { int v = s ? e.value : -e.value; bool *q = &P[i].st[a * 2 + s]; bool on = v > (*q ? 12000 : 19000); if (on != *q) { *q = on; set(lo + s, on); } } }      // a stick counts as pushed until it is well back
        else if (e.code == ABS_Z || e.code == ABS_RZ) { int a = e.code == ABS_RZ; bool on = e.value > (P[i].tr[a] ? 60 : 110); if (on != P[i].tr[a]) { P[i].tr[a] = on; set(a ? B_RT : B_LT, on); } } } }
    if (r < 0 && errno == ENODEV) { close(P[i].fd); P[i].fd = 0; memset(now, 0, sizeof now); } }
  static char l[600]; static size_t n; ssize_t r; if (pipe_ >= 0 && (r = read(pipe_, l + n, sizeof l - 1 - n)) > 0) { n += (size_t)r; char *e; l[n] = 0; while ((e = strchr(l, '\n'))) { *e = 0; static const char *const N[B_N] = {"a", "b", "x", "y", "lb", "rb", "back", "start", "up", "down", "left", "right", "lt", "rt"}; bool was = false; for (int i = 0; i < B_N; i++) if (!strcmp(N[i], l)) { fresh[i] = true; was = true; } if (!was) { if (!strncmp(l, "shot ", 5)) shot(l + 5); else trick(l); } n -= (size_t)(e + 1 - l); memmove(l, e + 1, n + 1); } }
  for (int i = B_UP; i <= B_RIGHT; i++) if (now[i] && T > again[i]) { fresh[i] = true; again[i] = T + .11f; }
}
void rumble(float a, float b, int ms) {
  for (int i = 0; i < 8; i++) if (P[i].fd > 0) { struct ff_effect f = {.type = FF_RUMBLE, .id = (short)P[i].ff, .replay = {.length = (unsigned short)ms}}; f.u.rumble.strong_magnitude = (unsigned short)(clampf(a, 0, 1) * 65535); f.u.rumble.weak_magnitude = (unsigned short)(clampf(b, 0, 1) * 65535); if (ioctl(P[i].fd, EVIOCSFF, &f) < 0) continue; P[i].ff = f.id; struct input_event e = {.type = EV_FF, .code = (unsigned short)f.id, .value = 1}; if (write(P[i].fd, &e, sizeof e) < 0) { } }
}
