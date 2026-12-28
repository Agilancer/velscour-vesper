#define _GNU_SOURCE
#include "pads.h"
#include "common.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <unistd.h>

const char *const KEYS[K_N] = {"a", "b", "x", "y", "lb", "rb", "back", "start", "guide", "l3", "r3", "up", "down", "left", "right", "lt", "rt"};
int key_named(const char *s) { for (int i = 0; i < K_N; i++) if (!strcmp(s, KEYS[i])) return i; return -1; }

#define MAXDEV 24
#define HAS(b, n) ((b)[(n) / 8] >> ((n) % 8) & 1)
enum { NONE, PAD, KEYBOARD };
enum { AX_LX, AX_LY, AX_RX, AX_RY, AX_LT, AX_RT, AX_N };                      // the virtual pad's axes
typedef struct { short code; signed char dir; } Src;                          // dir 0: a button; else an axis, toward -1 or +1
typedef struct {
  int fd, kind, slot; char node[24], name[80], uniq[40], drv[40], make; unsigned vendor, product, bus, version; bool generic, inv[AX_N];                // make: whose names its buttons bear (pads.h); inv[]: that axis runs the other way
  Src key[K_N]; short axis[AX_N]; struct input_absinfo abs[ABS_CNT];         // key[]: what raises each named key; axis[]: which real axis feeds each virtual one (-1 none)
  bool down[K_N], shift; int64_t chord; bool chorded; int ff[16];            // chord: since when BACK and START have both been held
} Dev;
typedef struct { int fd; char name[80], uniq[40]; int dev; bool sent[K_N]; int ax[AX_N], hat[2]; } Slot;   // a player's place; dev -1: his pad is gone
static Dev D[MAXDEV]; static Slot S[SLOTS]; static PadHooks H; static int ino = -1; static bool ingame, learning;

// ---- the virtual controller ----
static int vpad_open(int n) {
  int fd = open("/dev/uinput", O_RDWR | O_NONBLOCK | O_CLOEXEC); if (fd < 0) return -1;
  static const int keys[] = {BTN_A, BTN_B, BTN_X, BTN_Y, BTN_TL, BTN_TR, BTN_SELECT, BTN_START, BTN_MODE, BTN_THUMBL, BTN_THUMBR};
  ioctl(fd, UI_SET_EVBIT, EV_KEY); ioctl(fd, UI_SET_EVBIT, EV_ABS); ioctl(fd, UI_SET_EVBIT, EV_FF); ioctl(fd, UI_SET_FFBIT, FF_RUMBLE);
  for (size_t i = 0; i < sizeof keys / sizeof *keys; i++) ioctl(fd, UI_SET_KEYBIT, keys[i]);
  static const struct { int code, lo, hi, fuzz, flat; } ax[] = {{ABS_X, -32768, 32767, 16, 128}, {ABS_Y, -32768, 32767, 16, 128}, {ABS_RX, -32768, 32767, 16, 128}, {ABS_RY, -32768, 32767, 16, 128}, {ABS_Z, 0, 255, 0, 0}, {ABS_RZ, 0, 255, 0, 0}, {ABS_HAT0X, -1, 1, 0, 0}, {ABS_HAT0Y, -1, 1, 0, 0}};
  for (size_t i = 0; i < sizeof ax / sizeof *ax; i++) { ioctl(fd, UI_SET_ABSBIT, ax[i].code); struct uinput_abs_setup a = {.code = (__u16)ax[i].code, .absinfo = {.minimum = ax[i].lo, .maximum = ax[i].hi, .fuzz = ax[i].fuzz, .flat = ax[i].flat}}; ioctl(fd, UI_ABS_SETUP, &a); }
  struct uinput_setup u = {.id = {.bustype = BUS_USB, .vendor = 0x045e, .product = 0x028e, .version = 0x0110}, .ff_effects_max = 16}; snprintf(u.name, sizeof u.name, "Velscour Vesper Pad %d", n + 1);
  if (ioctl(fd, UI_DEV_SETUP, &u) || ioctl(fd, UI_DEV_CREATE)) { vlog("no virtual pad: %s", strerror(errno)); close(fd); return -1; }
  return fd;
}
static void emit(int fd, int type, int code, int val) { struct input_event e = {.type = (__u16)type, .code = (__u16)code, .value = val}; if (fd >= 0 && write(fd, &e, sizeof e) < 0) { /* its queue is full: the next report puts it right */ } }
static const int VBTN[K_N] = {BTN_A, BTN_B, BTN_X, BTN_Y, BTN_TL, BTN_TR, BTN_SELECT, BTN_START, 0, BTN_THUMBL, BTN_THUMBR};
static const int VAX[AX_N] = {ABS_X, ABS_Y, ABS_RX, ABS_RY, ABS_Z, ABS_RZ};
static void slot_rest(Slot *s) {                                              // everything let go
  if (s->fd < 0) return; for (int k = 0; k < K_N; k++) if (s->sent[k] && VBTN[k]) emit(s->fd, EV_KEY, VBTN[k], 0);
  for (int a = 0; a < AX_N; a++) if (s->ax[a]) emit(s->fd, EV_ABS, VAX[a], 0);
  if (s->hat[0]) emit(s->fd, EV_ABS, ABS_HAT0X, 0); if (s->hat[1]) emit(s->fd, EV_ABS, ABS_HAT0Y, 0);
  emit(s->fd, EV_SYN, SYN_REPORT, 0); memset(s->sent, 0, sizeof s->sent); memset(s->ax, 0, sizeof s->ax); s->hat[0] = s->hat[1] = 0;
}
static void slot_rumble(Slot *s) {                                            // the game's rumble, passed on to the real pad
  struct input_event e; Dev *d = s->dev >= 0 ? &D[s->dev] : NULL;
  while (read(s->fd, &e, sizeof e) == sizeof e) {
    if (e.type == EV_UINPUT && e.code == UI_FF_UPLOAD) {
      struct uinput_ff_upload u = {.request_id = (__u32)e.value}; if (ioctl(s->fd, UI_BEGIN_FF_UPLOAD, &u)) continue; int id = u.effect.id; u.retval = 0;
      if (d && id >= 0 && id < 16) { struct ff_effect f = u.effect; f.id = (__s16)d->ff[id]; if (!ioctl(d->fd, EVIOCSFF, &f)) d->ff[id] = f.id; }
      ioctl(s->fd, UI_END_FF_UPLOAD, &u);
    } else if (e.type == EV_UINPUT && e.code == UI_FF_ERASE) {
      struct uinput_ff_erase u = {.request_id = (__u32)e.value}; if (ioctl(s->fd, UI_BEGIN_FF_ERASE, &u)) continue; u.retval = 0;
      if (d && u.effect_id < 16 && d->ff[u.effect_id] >= 0) { ioctl(d->fd, EVIOCRMFF, d->ff[u.effect_id]); d->ff[u.effect_id] = -1; } ioctl(s->fd, UI_END_FF_ERASE, &u);
    } else if (e.type == EV_FF && e.code < 16 && d && d->ff[e.code] >= 0) emit(d->fd, EV_FF, d->ff[e.code], e.value);
  }
}

// ---- what each make of pad calls its buttons ----
static void drv_of(const char *node, char *out, size_t n) { char p[128], l[256]; ssize_t r = readlink(fmts(p, sizeof p, "/sys/class/input/%s/device/device/driver", node), l, sizeof l - 1); if (r <= 0) { *out = 0; return; } l[r] = 0; char *b = strrchr(l, '/'); snprintf(out, n, "%.*s", (int)n - 1, b ? b + 1 : l); }
static char *map_path(char *o, size_t n, const Dev *d) { return fmts(o, n, "%s/pads/%04x-%04x.map", dir_data(), d->vendor, d->product); }
static bool parse_src(const char *v, Src *s) { if (*v == 'b') { *s = (Src){(short)atoi(v + 1), 0}; return s->code > 0 && s->code < KEY_CNT; } if (*v == 'a') { char *e; long c = strtol(v + 1, &e, 10); if (c < 0 || c >= ABS_CNT || (*e != '-' && *e != '+')) return false; *s = (Src){(short)c, *e == '-' ? -1 : 1}; return true; } return false; }
static int nth(const unsigned char *b, bool axes, int n) {                     // the n-th button or axis a pad has, in the order SDL counts them
  if (axes) { for (int i = 0; i < ABS_MAX; i++) if (HAS(b, i) && (i < ABS_HAT0X || i > ABS_HAT3Y) && !n--) return i; return -1; }
  for (int i = BTN_JOYSTICK; i < KEY_MAX; i++) if (HAS(b, i) && !n--) return i; for (int i = 0; i < BTN_JOYSTICK; i++) if (HAS(b, i) && !n--) return i; return -1;
}
static bool listed(Dev *d, const unsigned char *kb, const unsigned char *ab) { // is it in share/pads.txt? This very version of it, or else another one
  char p[400], *all = read_all(fmts(p, sizeof p, "%s/pads.txt", dir_share()), NULL), *m = all, *l, *hit = NULL; if (!all) return false;
  while ((l = strsep(&m, "\n"))) { unsigned b, v, q, r; if (*l == '#' || sscanf(l, "%x %x %x %x", &b, &v, &q, &r) != 4 || v != d->vendor || q != d->product || (b != d->bus && hit)) continue; if (b == d->bus && r == d->version) { hit = l; break; } if (v != 0x045e) hit = l; }      // (two versions of one of Microsoft's may number their buttons differently; the newer give them their right names)
  if (hit) {
    char *t = strstr(hit, " # "); if (t) *t = 0; d->make = hit[20]; static const char *const AXN[AX_N] = {"lx", "ly", "rx", "ry", "lt", "rt"};
    for (char *w = strtok_r(hit + 21, " ", &m); w; w = strtok_r(NULL, " ", &m)) {
      char *v = strchr(w, '='); if (!v) continue; *v++ = 0; int k = key_named(w), a = -1; for (int i = 0; i < AX_N; i++) if (!strcmp(w, AXN[i])) a = i;
      if (*v == 'b') { int c = nth(kb, false, atoi(v + 1)); if (k >= 0 && c >= 0) d->key[k] = (Src){(short)c, 0}; }
      else if (*v == 'h') { int h = atoi(v + 1), w4 = atoi(v + 3), c = ABS_HAT0X + 2 * (h & 3) + (w4 == 1 || w4 == 4); if (k >= 0 && HAS(ab, c)) d->key[k] = (Src){(short)c, w4 == 1 || w4 == 8 ? -1 : 1}; }
      else { int half = *v == '+' ? 1 : *v == '-' ? -1 : 0, c = nth(ab, true, atoi(v + (half ? 2 : 1))); if (c < 0) continue; if (a >= 0 && !half) { d->axis[a] = (short)c; d->inv[a] = strchr(v, '~'); } else if (k >= 0 && (half || k < K_UP || k > K_RIGHT)) d->key[k] = (Src){(short)c, half ? (signed char)half : 1}; }
    }
    if (d->axis[AX_LX] < 0 && d->key[K_UP].code < 0 && HAS(ab, ABS_X) && HAS(ab, ABS_Y)) { d->axis[AX_LX] = ABS_X; d->axis[AX_LY] = ABS_Y; }
  }
  free(all); return hit;
}
static void map_pad(Dev *d, const unsigned char *kb, const unsigned char *ab) {
  const char *drv = d->drv; for (int i = 0; i < K_N; i++) d->key[i] = (Src){-1, 0}; for (int i = 0; i < AX_N; i++) { d->axis[i] = -1; d->inv[i] = false; } d->make = 'x'; d->generic = false;
#define B(k, c) if (HAS(kb, c)) d->key[k] = (Src){c, 0}
  bool sony = strstr(drv, "playstation") || strstr(drv, "sony"), nin = strstr(drv, "nintendo"), own = sony || nin || strstr(drv, "xpad") || strstr(drv, "steam");      // (own: a driver that gives every button its right name)
  if (nin && (d->product == 0x2006 || d->product == 0x2007)) {                 // one Joy-Con by itself is held on its side, SL and SR up
    bool l = d->product == 0x2006; d->make = 'j';
    if (l) { B(K_A, BTN_DPAD_LEFT); B(K_B, BTN_DPAD_DOWN); B(K_X, BTN_DPAD_UP); B(K_Y, BTN_DPAD_RIGHT); B(K_LB, BTN_TR); B(K_RB, BTN_TR2); B(K_BACK, BTN_TL); B(K_LT, BTN_TL2); B(K_START, BTN_SELECT); B(K_GUIDE, BTN_Z); B(K_L3, BTN_THUMBL); }
    else { B(K_A, BTN_EAST); B(K_B, BTN_NORTH); B(K_X, BTN_SOUTH); B(K_Y, BTN_WEST); B(K_LB, BTN_TL); B(K_RB, BTN_TL2); B(K_BACK, BTN_TR); B(K_LT, BTN_TR2); B(K_START, BTN_START); B(K_GUIDE, BTN_MODE); B(K_L3, BTN_THUMBR); }
    bool r = HAS(ab, ABS_RX); d->axis[AX_LX] = r ? ABS_RY : ABS_Y; d->axis[AX_LY] = r ? ABS_RX : ABS_X; d->inv[l ? AX_LY : AX_LX] = true;
  } else if (own || (d->vendor == 0x045e && !HAS(kb, BTN_C)) || !listed(d, kb, ab)) {      // (over Bluetooth Microsoft's own pads number their buttons, two different ways)
    d->generic = !HAS(kb, BTN_SOUTH); d->make = sony ? (d->product == 0x0ce6 || d->product == 0x0df2 ? 'p' : 's') : nin ? 'n' : 'x';
    if (!d->generic) {                                                         // the kernel's own names for a gamepad's buttons
      // X and Y: Xbox pads and their kin report them by letter (X 0x133, Y 0x134), Sony's and Nintendo's drivers by place (0x133 the top one)
      bool byplace = sony || nin;
      B(K_A, BTN_SOUTH); B(K_B, BTN_EAST); B(byplace ? K_Y : K_X, BTN_NORTH); B(byplace ? K_X : K_Y, BTN_WEST);
      B(K_LB, BTN_TL); B(K_RB, BTN_TR); B(K_BACK, BTN_SELECT); B(K_START, BTN_START); B(K_GUIDE, BTN_MODE); B(K_L3, BTN_THUMBL); B(K_R3, BTN_THUMBR); B(K_LT, BTN_TL2); B(K_RT, BTN_TR2);
      if (!HAS(kb, BTN_SELECT)) B(K_BACK, KEY_BACK);                           // (an early Bluetooth Xbox pad's View)
      if (!HAS(kb, BTN_MODE)) B(K_GUIDE, KEY_HOMEPAGE);
    } else {                                                                   // an unnamed joystick: twelve buttons in the old order, till it is taught
      static const signed char old[13] = {K_Y, K_B, K_A, K_X, K_LB, K_RB, K_LT, K_RT, K_BACK, K_START, K_L3, K_R3, K_GUIDE}; for (int i = 0; i < 13; i++) B(old[i], BTN_TRIGGER + i);
    }
    bool cross = HAS(kb, BTN_DPAD_UP), hat = HAS(ab, ABS_HAT0X) && HAS(ab, ABS_HAT0Y) && (!cross || d->abs[ABS_HAT0X].maximum < 3);      // (a Steam Controller's "hat" is its left touch pad, and it has a cross besides)
    if (hat) { d->key[K_LEFT] = (Src){ABS_HAT0X, -1}; d->key[K_RIGHT] = (Src){ABS_HAT0X, 1}; d->key[K_UP] = (Src){ABS_HAT0Y, -1}; d->key[K_DOWN] = (Src){ABS_HAT0Y, 1}; }
    else if (cross) { B(K_UP, BTN_DPAD_UP); B(K_DOWN, BTN_DPAD_DOWN); B(K_LEFT, BTN_DPAD_LEFT); B(K_RIGHT, BTN_DPAD_RIGHT); }
    else { B(K_LEFT, BTN_TRIGGER_HAPPY1); B(K_RIGHT, BTN_TRIGGER_HAPPY2); B(K_UP, BTN_TRIGGER_HAPPY3); B(K_DOWN, BTN_TRIGGER_HAPPY4); }      // (xpad's name for the cross of some)
    if (HAS(ab, ABS_X) && HAS(ab, ABS_Y)) { d->axis[AX_LX] = ABS_X; d->axis[AX_LY] = ABS_Y; }
    bool r = HAS(ab, ABS_RX) && HAS(ab, ABS_RY), z = HAS(ab, ABS_Z) && HAS(ab, ABS_RZ), g = HAS(ab, ABS_GAS) && HAS(ab, ABS_BRAKE);
    if (r) { d->axis[AX_RX] = ABS_RX; d->axis[AX_RY] = ABS_RY; } else if (z) { d->axis[AX_RX] = ABS_Z; d->axis[AX_RY] = ABS_RZ; }
    if (g) { d->axis[AX_LT] = ABS_BRAKE; d->axis[AX_RT] = ABS_GAS; } else if (r && z) { d->axis[AX_LT] = ABS_Z; d->axis[AX_RT] = ABS_RZ; }
  }
#undef B
  for (int i = 0; i < 2; i++) if (d->axis[AX_LT + i] >= 0) d->key[K_LT + i] = (Src){-1, 0};      // a trigger that says how far it is pulled need not say as well that it is
  Kv m = {0}; char p[300]; if (kv_load(&m, map_path(p, sizeof p, d))) {         // what the player taught it goes over all of that
    for (int i = 0; i < K_N; i++) { const char *v = kv_get(&m, KEYS[i], NULL); Src s = {-1, 0}; if (!v || (!parse_src(v, &s) && strcmp(v, "none"))) continue; d->key[i] = s; if (i >= K_LT) { if (s.dir > 0 && s.code == d->axis[AX_LT + i - K_LT]) d->key[i] = (Src){-1, 0}; else d->axis[AX_LT + i - K_LT] = -1; } }
    d->generic = false;
  }
  kv_free(&m); vlog("pad %s: %s (%04x:%04x, %s)%s", d->node, d->name, d->vendor, d->product, *drv ? drv : "no driver", d->generic ? ", layout guessed" : "");
}

static void slot_take(int di) {                                               // a player's place: his own again if he had one, else the first free
  Dev *d = &D[di]; int pick = -1;
  for (int i = 0; i < SLOTS && pick < 0; i++) if (S[i].dev < 0 && S[i].name[0] && !strcmp(S[i].name, d->name) && !strcmp(S[i].uniq, d->uniq)) pick = i;
  for (int i = 0; i < SLOTS && pick < 0; i++) if (S[i].dev < 0 && (!ingame || !S[i].name[0])) pick = i;
  for (int i = 0; i < SLOTS && pick < 0; i++) if (S[i].dev < 0) pick = i;
  d->slot = pick; if (pick < 0) return; Slot *s = &S[pick]; s->dev = di; snprintf(s->name, sizeof s->name, "%s", d->name); snprintf(s->uniq, sizeof s->uniq, "%s", d->uniq); if (s->fd < 0) s->fd = vpad_open(pick);
}
static void dev_open(const char *node) {
  if (strncmp(node, "event", 5)) return; for (int i = 0; i < MAXDEV; i++) if (D[i].kind && !strcmp(D[i].node, node)) return;
  char p[64]; int fd = open(fmts(p, sizeof p, "/dev/input/%.20s", node), O_RDWR | O_NONBLOCK | O_CLOEXEC); if (fd < 0) return;
  unsigned char kb[KEY_CNT / 8 + 1] = {0}, ab[ABS_CNT / 8 + 1] = {0}; Dev d = {.fd = fd, .slot = -1}; struct input_id id = {0}; snprintf(d.node, sizeof d.node, "%.20s", node);
  ioctl(fd, EVIOCGNAME(sizeof d.name - 1), d.name); ioctl(fd, EVIOCGUNIQ(sizeof d.uniq - 1), d.uniq); ioctl(fd, EVIOCGID, &id); ioctl(fd, EVIOCGBIT(EV_KEY, sizeof kb), kb); ioctl(fd, EVIOCGBIT(EV_ABS, sizeof ab), ab);
  d.vendor = id.vendor; d.product = id.product; d.bus = id.bustype; d.version = id.version; drv_of(d.node, d.drv, sizeof d.drv); for (char *c = d.name; *c; c++) if (*c == '|' || *c == '\n') *c = ' ';
  bool pad = HAS(kb, BTN_SOUTH) || (HAS(kb, BTN_TRIGGER) && HAS(ab, ABS_X)) || (HAS(kb, BTN_DPAD_UP) && HAS(ab, ABS_X)), keys = HAS(kb, KEY_ENTER) && (HAS(kb, KEY_A) || HAS(kb, KEY_UP));
  if (!strncmp(d.name, "Velscour Vesper Pad", 19) || (!HAS(kb, BTN_SOUTH) && (HAS(kb, BTN_TOOL_FINGER) || HAS(kb, BTN_LEFT))) || (!pad && !keys && !HAS(kb, KEY_POWER))) { close(fd); return; }   // our own; a pad's touch surface; a mouse; its motion sensors (some pads are a mouse as well, all in one: they are pads)
  int i = 0; while (i < MAXDEV && D[i].kind) i++; if (i == MAXDEV) { close(fd); return; }
  d.kind = pad ? PAD : KEYBOARD; for (int k = 0; k < 16; k++) d.ff[k] = -1;
  if (pad) { for (int a = 0; a < ABS_CNT; a++) if (HAS(ab, a)) ioctl(fd, EVIOCGABS(a), &d.abs[a]); map_pad(&d, kb, ab); }
  D[i] = d; if (pad) { slot_take(i); if (H.changed) H.changed(); }
}
static void dev_close(Dev *d) {
  int kind = d->kind, slot = d->slot; close(d->fd); if (kind == PAD && slot >= 0) { slot_rest(&S[slot]); S[slot].dev = -1; if (!ingame) S[slot].name[0] = 0; }
  if (kind == PAD) for (int k = 0; k < K_N; k++) if (d->down[k] && !ingame && H.key) H.key(slot, k, false);
  vlog("gone: %s", d->name); memset(d, 0, sizeof *d); if (kind == PAD) { if (H.changed) H.changed(); if (ingame && slot >= 0 && H.lost) H.lost(slot); }
}

// ---- hearing them ----
static void press(int di, int k, bool down) {
  Dev *d = &D[di]; if (d->down[k] == down) return; d->down[k] = down; if (learning) return;
  if (k == K_GUIDE || !ingame) { if (H.key) H.key(d->slot, k, down); if (k == K_GUIDE) return; }
  else if (d->slot >= 0) { Slot *s = &S[d->slot]; if (VBTN[k]) { emit(s->fd, EV_KEY, VBTN[k], down); s->sent[k] = down; } }
  if (k == K_BACK || k == K_START) { bool both = d->down[K_BACK] && d->down[K_START]; if (!both) { d->chord = 0; d->chorded = false; } else if (!d->chord) d->chord = now_ms(); }   // for pads with no guide button
}
static double unit(const Dev *d, int code, int v) { const struct input_absinfo *a = &d->abs[code]; double r = a->maximum - a->minimum; return r > 0 ? (v - a->minimum) / r : 0; }
static void axis(int di, int code, int v) {
  Dev *d = &D[di]; double u = unit(d, code, v), c = u * 2 - 1; Slot *s = d->slot >= 0 ? &S[d->slot] : NULL;
  for (int k = 0; k < K_N; k++) if (d->key[k].code == code && d->key[k].dir) { double t = c * d->key[k].dir; press(di, k, t > (d->down[k] ? .35 : .55)); }
  if (code == d->axis[AX_LT] || code == d->axis[AX_RT]) { int k = code == d->axis[AX_LT] ? K_LT : K_RT; if (d->inv[AX_LT + k - K_LT]) u = 1 - u; press(di, k, u > (d->down[k] ? .3 : .5)); }
  if (!ingame && (code == d->axis[AX_LX] || code == d->axis[AX_LY])) {         // the left stick walks the screens like the d-pad
    if (d->inv[code == d->axis[AX_LX] ? AX_LX : AX_LY]) c = -c; int lo = code == d->axis[AX_LX] ? K_LEFT : K_UP, hi = code == d->axis[AX_LX] ? K_RIGHT : K_DOWN; press(di, lo, -c > (d->down[lo] ? .4 : .62)); press(di, hi, c > (d->down[hi] ? .4 : .62)); }
  if (ingame && s && !learning) for (int a = 0; a < AX_N; a++) if (d->axis[a] == code) { int o = a >= AX_LT ? (int)(u * 255 + .5) : (int)((d->inv[a] ? -c : c) * 32767); if (o != s->ax[a]) { s->ax[a] = o; emit(s->fd, EV_ABS, VAX[a], o); } }
}
static void hats(int di) {                                                     // the d-pad as the virtual pad's hat; a trigger that is a button as a pull all the way
  Dev *d = &D[di]; if (!ingame || learning || d->slot < 0) return; Slot *s = &S[d->slot]; int h[2] = {d->down[K_RIGHT] - d->down[K_LEFT], d->down[K_DOWN] - d->down[K_UP]};
  for (int i = 0; i < 2; i++) if (h[i] != s->hat[i]) emit(s->fd, EV_ABS, ABS_HAT0X + i, s->hat[i] = h[i]);
  for (int i = 0; i < 2; i++) if (d->axis[AX_LT + i] < 0) { int v = d->down[K_LT + i] ? 255 : 0; if (v != s->ax[AX_LT + i]) emit(s->fd, EV_ABS, VAX[AX_LT + i], s->ax[AX_LT + i] = v); }
}
static void typed(Dev *d, int c, bool down) {
  static const char lo[] = "\0\0331234567890-=\b\tqwertyuiop[]\n\0asdfghjkl;'`\0\\zxcvbnm,./\0*\0 ", hi[] = "\0\033!@#$%^&*()_+\b\tQWERTYUIOP{}\n\0ASDFGHJKL:\"~\0|ZXCVBNM<>?\0*\0 ";
  if (c == KEY_LEFTSHIFT || c == KEY_RIGHTSHIFT) { d->shift = down; return; }
  static const struct { short c; signed char k; } nav[] = {{KEY_UP, K_UP}, {KEY_DOWN, K_DOWN}, {KEY_LEFT, K_LEFT}, {KEY_RIGHT, K_RIGHT}, {KEY_ENTER, K_A}, {KEY_KPENTER, K_A}, {KEY_ESC, K_B}, {KEY_TAB, K_Y}, {KEY_DELETE, K_X}, {KEY_PAGEUP, K_LB}, {KEY_PAGEDOWN, K_RB}, {KEY_LEFTMETA, K_GUIDE}, {KEY_HOMEPAGE, K_GUIDE}, {KEY_F12, K_GUIDE}, {KEY_POWER, K_N}};
  for (size_t i = 0; i < sizeof nav / sizeof *nav; i++) if (nav[i].c == c) { if ((!ingame || nav[i].k == K_GUIDE || nav[i].k == K_N) && H.key) H.key(-1, nav[i].k, down); return; }
  if (down && !ingame && c > 0 && c < (int)sizeof lo - 1 && lo[c] && H.text) { char t[2] = {d->shift ? hi[c] : lo[c], 0}; if (t[0] == '\b' || (unsigned char)t[0] >= 32) H.text(t); }
}
static void dev_read(int di) {
  Dev *d = &D[di]; struct input_event ev[64]; ssize_t r;
  while ((r = read(d->fd, ev, sizeof ev)) > 0) for (int i = 0; i < (int)(r / (ssize_t)sizeof *ev); i++) {
    struct input_event *e = &ev[i];
    if (d->kind == KEYBOARD) { if (e->type == EV_KEY && e->value != 2) typed(d, e->code, e->value); continue; }
    if (learning && H.raw && ((e->type == EV_KEY && e->value == 1) || e->type == EV_ABS)) { char w[16] = ""; if (e->type == EV_KEY) snprintf(w, sizeof w, "b%d", e->code); else { double c = unit(d, e->code, e->value) * 2 - 1; if (d->abs[e->code].maximum - d->abs[e->code].minimum < 3 ? c != 0 : (c > .8 || c < -.8)) snprintf(w, sizeof w, "a%d%c", e->code, c < 0 ? '-' : '+'); } if (*w) H.raw(di, w); }
    if (e->type == EV_KEY) { for (int k = 0; k < K_N; k++) if (d->key[k].code == e->code && !d->key[k].dir) press(di, k, e->value); }
    else if (e->type == EV_ABS) axis(di, e->code, e->value);
    else if (e->type == EV_SYN && e->code == SYN_REPORT) { hats(di); if (ingame && d->slot >= 0 && !learning) emit(S[d->slot].fd, EV_SYN, SYN_REPORT, 0); }
    else if (e->type == EV_SYN && e->code == SYN_DROPPED) { unsigned char kb[KEY_CNT / 8 + 1] = {0}; if (ioctl(d->fd, EVIOCGKEY(sizeof kb), kb) >= 0) for (int k = 0; k < K_N; k++) if (d->key[k].code >= 0 && !d->key[k].dir) press(di, k, HAS(kb, d->key[k].code)); for (int a = 0; a < ABS_CNT; a++) { struct input_absinfo q; if (d->abs[a].maximum > d->abs[a].minimum && !ioctl(d->fd, EVIOCGABS(a), &q)) axis(di, a, q.value); } }      // (more than its queue holds: what is it now?)
  }
  if (r == 0 || (r < 0 && errno == ENODEV)) dev_close(d);
}

bool pads_init(const PadHooks *h) {
  H = *h; for (int i = 0; i < SLOTS; i++) { S[i].fd = -1; S[i].dev = -1; }
  mkdir("/dev/input", 0755);                              // (so early that there may be none yet)
  ino = inotify_init1(IN_NONBLOCK | IN_CLOEXEC); if (ino < 0 || inotify_add_watch(ino, "/dev/input", IN_CREATE | IN_ATTRIB) < 0) { vlog("no /dev/input here: no controllers"); return false; }
  DIR *q = opendir("/dev/input"); if (q) { struct dirent *e; while ((e = readdir(q))) dev_open(e->d_name); closedir(q); } return true;
}
void pads_quit(void) { for (int i = 0; i < SLOTS; i++) if (S[i].fd >= 0) { ioctl(S[i].fd, UI_DEV_DESTROY); close(S[i].fd); } }
int pads_pollfds(struct pollfd *p, int max) {
  int n = 0; if (ino >= 0 && n < max) p[n++] = (struct pollfd){.fd = ino, .events = POLLIN}; for (int i = 0; i < MAXDEV && n < max; i++) if (D[i].kind) p[n++] = (struct pollfd){.fd = D[i].fd, .events = POLLIN};
  for (int i = 0; i < SLOTS && n < max; i++) if (S[i].fd >= 0) p[n++] = (struct pollfd){.fd = S[i].fd, .events = POLLIN}; return n;
}
void pads_handle(const struct pollfd *p, int n) {
  for (int i = 0; i < n; i++) if (p[i].revents) {
    if (p[i].fd == ino) { char b[4096] __attribute__((aligned(8))); ssize_t r = read(ino, b, sizeof b); for (char *q = b; r > 0 && q < b + r;) { struct inotify_event *e = (void *)q; if (e->len) dev_open(e->name); q += sizeof *e + e->len; } continue; }
    for (int k = 0; k < MAXDEV; k++) if (D[k].kind && D[k].fd == p[i].fd) { dev_read(k); break; }
    for (int k = 0; k < SLOTS; k++) if (S[k].fd == p[i].fd) slot_rumble(&S[k]);
  }
  int64_t t = now_ms(); for (int i = 0; i < MAXDEV; i++) if (D[i].kind == PAD && D[i].chord && !D[i].chorded && t - D[i].chord > 900) { D[i].chorded = true; if (H.key) { H.key(D[i].slot, K_GUIDE, true); H.key(D[i].slot, K_GUIDE, false); } }
}
void pads_route(bool g) {
  if (g == ingame) return; if (!g) for (int i = 0; i < SLOTS; i++) slot_rest(&S[i]);
  for (int i = 0; i < MAXDEV; i++) if (D[i].kind == PAD) for (int k = 0; k < K_N; k++) if (D[i].down[k] && !ingame && H.key) H.key(D[i].slot, k, false);   // (down[] stays: a button still held says nothing new till it is let go and pressed again)
  ingame = g; if (!g) for (int i = 0; i < SLOTS; i++) if (S[i].dev < 0) S[i].name[0] = 0;
}
int pads_count(void) { int n = 0; for (int i = 0; i < MAXDEV; i++) n += D[i].kind == PAD; return n; }
char *pads_list(char *out, size_t n) {
  size_t o = 0; out[0] = 0;
  for (int i = 0; i < MAXDEV; i++) if (D[i].kind == PAD) {
    char p[160], c[16]; int bat = -1; glob_t g; if (!glob(fmts(p, sizeof p, "/sys/class/input/%s/device/device/power_supply/*/capacity", D[i].node), 0, NULL, &g)) { if (read_line(g.gl_pathv[0], c, sizeof c) > 0) bat = atoi(c); } globfree(&g);
    int w = snprintf(out + o, n - o, "%s%d|%s|%d|%s|%04x:%04x", o ? "\n" : "", D[i].slot, D[i].name, bat, D[i].generic ? "guessed" : "known", D[i].vendor, D[i].product); if (w < 0 || (size_t)w >= n - o) { out[o] = 0; break; } o += (size_t)w;
  }
  return out;
}
char *pads_makes(char out[SLOTS + 1]) { for (int i = 0; i < SLOTS; i++) out[i] = S[i].dev >= 0 ? D[S[i].dev].make : '-'; out[SLOTS] = 0; return out; }
void pads_learn(bool on) { learning = on; for (int i = 0; i < MAXDEV; i++) memset(D[i].down, 0, sizeof D[i].down); }
bool pads_teach(int di, const char *map) {
  if (di < 0 || di >= MAXDEV || D[di].kind != PAD) return false; Kv m = {0}; char *t = strdup(map), *sv = NULL, p[300]; Src s;
  for (char *w = strtok_r(t, " ", &sv); w; w = strtok_r(NULL, " ", &sv)) { char *e = strchr(w, '='); if (!e) continue; *e = 0; if (key_named(w) >= 0 && (parse_src(e + 1, &s) || !strcmp(e + 1, "none"))) kv_set(&m, w, e + 1); }
  free(t); bool ok = m.n > 3 && kv_save(&m, map_path(p, sizeof p, &D[di])); kv_free(&m);
  unsigned char kb[KEY_CNT / 8 + 1] = {0}, ab[ABS_CNT / 8 + 1] = {0}; ioctl(D[di].fd, EVIOCGBIT(EV_KEY, sizeof kb), kb); ioctl(D[di].fd, EVIOCGBIT(EV_ABS, sizeof ab), ab); map_pad(&D[di], kb, ab); if (H.changed) H.changed(); return ok;
}
