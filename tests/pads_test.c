// Every make of controller, as the kernel tells of it, through src/pads.c to what a game sees: each button, stick, trigger and the cross by itself, in both directions, and that nothing else moves and nothing is left behind.
// First the common ones, written down here as their drivers in the kernel name things (Xbox by wire and by Bluetooth, PlayStation 3 to 5, Nintendo's, Steam's, Stadia's, plain joysticks); then every line of share/pads.txt.
//   gcc -O2 -w tests/pads_test.c src/common.c -o build/pads-test && VV_SHARE=share build/pads-test
#include "../src/pads.c"
#include <stdarg.h>
static int in_[2], out_[2], bad, checks; static int vb[K_N], va[AX_N], vh[2]; static const char *now_name;
static void fault(const char *f, ...) { va_list a; va_start(a, f); printf("FAULT %s: ", now_name); vprintf(f, a); puts(""); va_end(a); bad++; }
static void hear(void) { struct input_event e; while (read(out_[0], &e, sizeof e) == sizeof e) { if (e.type == EV_KEY) { for (int k = 0; k < K_N; k++) if (VBTN[k] == e.code) vb[k] = e.value; } else if (e.type == EV_ABS) { for (int a = 0; a < AX_N; a++) if (VAX[a] == e.code) va[a] = e.value; if (e.code >= ABS_HAT0X) vh[e.code - ABS_HAT0X] = e.value; } } }
static void feed(int t, int c, int v) { struct input_event e[2] = {{.type = (__u16)t, .code = (__u16)c, .value = v}, {.type = EV_SYN}}; if (write(in_[1], e, sizeof e) != sizeof e) abort(); dev_read(0); hear(); }
static bool others(int k, int a, int h) { for (int i = 0; i < K_N; i++) if (i != k && vb[i]) return true; for (int i = 0; i < AX_N; i++) if (i != a && abs(va[i]) > 300) return true; for (int i = 0; i < 2; i++) if (i != h && vh[i]) return true; return false; }
static void low(int code, int *lo, int *mid, int *hi) { const struct input_absinfo *i = &D[0].abs[code]; *lo = i->minimum; *hi = i->maximum; *mid = (int)((i->minimum + (long)i->maximum + 1) / 2); }
// what: "a=304 lx=a0 ly=a1~ lt=a2 up=h17- down=+a5" with the kernel's own numbers
static void check(char *what) {
  char *sv = NULL; static const char *const AXN[AX_N] = {"lx", "ly", "rx", "ry", "lt", "rt"};
  for (char *w = strtok_r(what, " ", &sv); w; w = strtok_r(NULL, " ", &sv)) {
    char *v = strchr(w, '='); *v++ = 0; int k = key_named(w), ax = -1, lo, mid, hi; for (int i = 0; i < AX_N; i++) if (!strcmp(w, AXN[i])) ax = i; checks++;
    int half = *v == '+' ? 1 : *v == '-' ? -1 : 0; char *n = v + (half != 0); bool axis_ = *n == 'a' || *n == 'h'; int c = atoi(n + axis_); if (*n == 'h') half = strchr(n, '-') ? -1 : 1; bool turned = strchr(v, '~');
    if (axis_) low(c, &lo, &mid, &hi); int rest = !axis_ ? 0 : half || (ax >= 0 && ax < AX_LT) ? mid : turned ? hi : lo, on = !axis_ ? 1 : half < 0 ? lo : half > 0 ? hi : turned ? lo : hi, t = axis_ ? EV_ABS : EV_KEY;
    if (ax >= 0 && ax < AX_LT) {
      feed(t, c, hi); if (va[ax] * (turned ? -1 : 1) < 32000) fault("%s all the way is %d", w, va[ax]); if (others(-1, ax, -1)) fault("%s moves something else", w);
      feed(t, c, lo); if (va[ax] * (turned ? -1 : 1) > -32000) fault("%s all the way back is %d", w, va[ax]); feed(t, c, mid); if (abs(va[ax]) > 300) fault("%s does not come to rest: %d", w, va[ax]); continue; }
    feed(t, c, on); int h = k >= K_UP && k <= K_RIGHT ? k >= K_LEFT ? 0 : 1 : -1, tr = k >= K_LT ? AX_LT + k - K_LT : -1;
    if (k == K_GUIDE) { if (others(-1, -1, -1)) fault("the guide button reaches the game"); }
    else if (h >= 0) { if (vh[h] != (k == K_UP || k == K_LEFT ? -1 : 1)) fault("%s is not the cross's", w); }
    else if (tr >= 0) { if (va[tr] < 250) fault("%s pulled is %d", w, va[tr]); }
    else if (!vb[k]) fault("%s is not heard", w);
    if (others(tr >= 0 || h >= 0 ? -1 : k, tr, h)) fault("%s presses something else too", w);
    feed(t, c, rest); if (others(-1, -1, -1)) { fault("%s stays down", w); memset(vb, 0, sizeof vb); }
  }
}
static void begin(const char *name, const char *drv, int bus, int ven, int pro, int ver, unsigned char *kb, unsigned char *ab, const struct input_absinfo *abs) {
  now_name = name; Dev *d = &D[0]; memset(d, 0, sizeof *d); d->kind = PAD; d->fd = in_[0]; d->slot = 0; d->bus = (unsigned)bus; d->vendor = (unsigned)ven; d->product = (unsigned)pro; d->version = (unsigned)ver; snprintf(d->name, sizeof d->name, "%s", name); snprintf(d->drv, sizeof d->drv, "%s", drv); memcpy(d->abs, abs, sizeof d->abs);
  map_pad(d, kb, ab); memset(vb, 0, sizeof vb); memset(va, 0, sizeof va); memset(vh, 0, sizeof vh); int f = S[0].fd; memset(&S[0], 0, sizeof S[0]); S[0].fd = f; S[0].dev = 0;
}
#define ON(b, n) ((b)[(n) / 8] |= (unsigned char)(1 << ((n) % 8)))
static void known(const char *name, const char *drv, int bus, int ven, int pro, int ver, const char *keys, const char *axes, char make, const char *what) {      // keys: "304-318 544"; axes: "0:-32768:32767"
  unsigned char kb[KEY_CNT / 8 + 1] = {0}, ab[ABS_CNT / 8 + 1] = {0}; struct input_absinfo abs[ABS_CNT] = {0}; char *t = strdup(keys), *s = NULL; int a, b, c;
  for (char *w = strtok_r(t, " ", &s); w; w = strtok_r(NULL, " ", &s)) { if (sscanf(w, "%d-%d", &a, &b) != 2) b = a = atoi(w); for (; a <= b; a++) ON(kb, a); } free(t); t = strdup(axes);
  for (char *w = strtok_r(t, " ", &s); w; w = strtok_r(NULL, " ", &s)) if (sscanf(w, "%d:%d:%d", &a, &b, &c) == 3) { ON(ab, a); abs[a].minimum = b; abs[a].maximum = c; } free(t);
  begin(name, drv, bus, ven, pro, ver, kb, ab, abs); if (D[0].make != make) fault("its buttons are said to be named after %c, not %c", D[0].make, make); t = strdup(what); check(t); free(t);
}
#define HAT " 16:-1:1 17:-1:1"
#define CROSS " up=h17- down=h17+ left=h16- right=h16+"
#define STICKS16 "0:-32768:32767 1:-32768:32767 3:-32768:32767 4:-32768:32767"
#define BYTES6 "0:0:255 1:0:255 2:0:255 3:0:255 4:0:255 5:0:255"
int main(void) {
  if (pipe2(in_, O_NONBLOCK) || pipe2(out_, O_NONBLOCK)) return 1; S[0].fd = out_[1]; for (int i = 1; i < SLOTS; i++) { S[i].fd = -1; S[i].dev = -1; } ingame = true;
  const char *xb = "a=304 b=305 x=307 y=308 lb=310 rb=311 back=314 start=315 guide=316 l3=317 r3=318 lx=a0 ly=a1 rx=a3 ry=a4 lt=a2 rt=a5" CROSS, *xk = "304 305 307 308 310 311 314-318";
  known("Xbox 360, by wire", "xpad", 3, 0x045e, 0x028e, 0x114, xk, STICKS16 " 2:0:255 5:0:255" HAT, 'x', xb); known("Xbox One, by wire", "xpad", 3, 0x045e, 0x02ea, 0x408, xk, STICKS16 " 2:0:1023 5:0:1023" HAT, 'x', xb); known("Xbox Series, by wire", "xpad", 3, 0x045e, 0x0b12, 0x507, "167 304 305 307 308 310 311 314-318", STICKS16 " 2:0:1023 5:0:1023" HAT, 'x', xb); known("Xbox Elite 2, by wire", "xpad", 3, 0x045e, 0x0b00, 0x507, "304 305 307 308 310 311 314-318 708-711", STICKS16 " 2:0:1023 5:0:1023" HAT, 'x', xb);
  known("Xbox 360, by radio", "xpad", 3, 0x045e, 0x0719, 0x100, "304 305 307 308 310 311 314-318 704-707", STICKS16 " 2:0:255 5:0:255", 'x', "a=304 b=305 x=307 y=308 lb=310 rb=311 back=314 start=315 guide=316 lx=a0 ly=a1 rx=a3 ry=a4 lt=a2 rt=a5 left=704 right=705 up=706 down=707");
  known("a third maker's Xbox pad", "xpad", 3, 0x24c6, 0x543a, 0x101, xk, STICKS16 " 2:0:255 5:0:255" HAT, 'x', xb); known("Logitech F310, its switch at X", "xpad", 3, 0x046d, 0xc21d, 0x4014, xk, STICKS16 " 2:0:255 5:0:255" HAT, 'x', xb);
  const char *bt = "0:0:65535 1:0:65535 2:0:65535 5:0:65535 9:0:1023 10:0:1023" HAT, *btw = "a=304 b=305 x=307 y=308 lb=310 rb=311 back=314 start=315 guide=316 l3=317 r3=318 lx=a0 ly=a1 rx=a2 ry=a5 lt=a10 rt=a9" CROSS;
  known("Xbox Series, by Bluetooth", "microsoft", 5, 0x045e, 0x0b13, 0x515, "167 304-318", bt, 'x', btw); known("Xbox One S, by Bluetooth", "microsoft", 5, 0x045e, 0x0b20, 0x517, "304-318", bt, 'x', btw); known("Xbox Elite 2, by Bluetooth", "microsoft", 5, 0x045e, 0x0b22, 0x517, "304-318", bt, 'x', btw);
  known("Xbox One S, by Bluetooth, as it was in 2017", "microsoft", 5, 0x045e, 0x02fd, 0x903, "158 172 304-318", bt, 'x', "a=304 b=305 x=307 y=308 lb=310 rb=311 back=158 start=315 guide=172 l3=317 r3=318 lx=a0 ly=a1 rx=a2 ry=a5 lt=a10 rt=a9" CROSS); known("Xbox One S, by Bluetooth, as it first was", "microsoft", 5, 0x045e, 0x02e0, 0x903, "304-314", "0:0:65535 1:0:65535 2:0:1023 3:0:65535 4:0:65535 5:0:1023" HAT, 'x', "a=304 b=305 x=306 y=307 lb=308 rb=309 back=310 start=311 l3=312 r3=313 guide=314 lx=a0 ly=a1 rx=a3 ry=a4 lt=a2 rt=a5" CROSS);
  const char *ps = "a=304 b=305 y=307 x=308 lb=310 rb=311 back=314 start=315 guide=316 l3=317 r3=318 lx=a0 ly=a1 rx=a3 ry=a4 lt=a2 rt=a5" CROSS, *pk = "304 305 307 308 310-318";
  known("PlayStation 5, by wire", "playstation", 3, 0x054c, 0x0ce6, 0x8111, pk, BYTES6 HAT, 'p', ps); known("PlayStation 5, by Bluetooth", "playstation", 5, 0x054c, 0x0ce6, 0x8100, pk, BYTES6 HAT, 'p', ps); known("DualSense Edge", "playstation", 3, 0x054c, 0x0df2, 0x8111, pk, BYTES6 HAT, 'p', ps); known("PlayStation 4, by wire", "playstation", 3, 0x054c, 0x09cc, 0x8111, pk, BYTES6 HAT, 's', ps); known("PlayStation 4, by Bluetooth", "playstation", 5, 0x054c, 0x05c4, 0x8100, pk, BYTES6 HAT, 's', ps);
  known("PlayStation 3", "sony", 3, 0x054c, 0x0268, 0x8111, "304 305 307 308 310-318 544-547", BYTES6, 's', "a=304 b=305 y=307 x=308 lb=310 rb=311 back=314 start=315 guide=316 l3=317 r3=318 up=544 down=545 left=546 right=547 lx=a0 ly=a1 rx=a3 ry=a4 lt=a2 rt=a5");
  const char *sw = "a=304 b=305 y=307 x=308 lb=310 rb=311 lt=312 rt=313 back=314 start=315 guide=316 l3=317 r3=318 lx=a0 ly=a1 rx=a3 ry=a4" CROSS, *st = "0:-32767:32767 1:-32767:32767 3:-32767:32767 4:-32767:32767" HAT;
  known("Switch Pro, by wire", "nintendo", 3, 0x057e, 0x2009, 0x8111, "304 305 307-318", st, 'n', sw); known("Switch Pro, by Bluetooth", "nintendo", 5, 0x057e, 0x2009, 0x8001, "304 305 307-318", st, 'n', sw); known("Super Nintendo for the Switch", "nintendo", 5, 0x057e, 0x2017, 0x8001, "304 305 307 308 310-315", "16:-1:1 17:-1:1", 'n', "a=304 b=305 y=307 x=308 lb=310 rb=311 lt=312 rt=313 back=314 start=315" CROSS);
  known("the left Joy-Con by itself", "nintendo", 5, 0x057e, 0x2006, 0x8001, "309 310-314 317 544-547", "0:-32767:32767 1:-32767:32767", 'j', "a=546 b=545 x=544 y=547 lb=311 rb=313 back=310 lt=312 start=314 guide=309 l3=317 lx=a1 ly=a0~"); known("the right Joy-Con by itself", "nintendo", 5, 0x057e, 0x2007, 0x8001, "304 305 307 308 310-313 315 316 318", "3:-32767:32767 4:-32767:32767", 'j', "a=305 b=307 x=304 y=308 lb=310 rb=312 back=311 lt=313 start=315 guide=316 l3=318 lx=a4~ ly=a3");
  known("Steam Controller", "hid-steam", 3, 0x28de, 0x1102, 1, "304 305 307 308 310-318 544-547", "0:-32767:32767 1:-32767:32767 3:-32767:32767 4:-32767:32767 16:-32767:32767 17:-32767:32767 20:0:255 21:0:255", 'x', "a=304 b=305 x=307 y=308 lb=310 rb=311 lt=312 rt=313 back=314 start=315 guide=316 up=544 down=545 left=546 right=547 lx=a0 ly=a1");
  known("Stadia", "hid-generic", 3, 0x18d1, 0x9400, 0x111, "304 305 307 308 310 311 314-318 704-707", "0:1:255 1:1:255 2:1:255 5:1:255 9:0:255 10:0:255" HAT, 'x', btw); known("8BitDo Pro 2", "hid-generic", 5, 0x2dc8, 0x6006, 0x100, "304-318", "0:0:255 1:0:255 2:0:255 5:0:255 9:0:255 10:0:255" HAT, 'n', "a=305 b=304 x=308 y=307 lb=310 rb=311 back=314 start=315 guide=316 l3=317 r3=318 lx=a0 ly=a1 rx=a2 ry=a5 lt=a10 rt=a9" CROSS);
  known("Logitech F310, its switch at D", "hid-generic", 3, 0x046d, 0xc216, 0x110, "288-299", "0:0:255 1:0:255 2:0:255 5:0:255" HAT, 'x', "x=288 a=289 b=290 y=291 lb=292 rb=293 lt=294 rt=295 back=296 start=297 l3=298 r3=299 lx=a0 ly=a1 rx=a2 ry=a5" CROSS); known("PowerA for the Switch", "hid-generic", 3, 0x20d6, 0xa713, 0x111, "304-317", "0:0:255 1:0:255 2:0:255 5:0:255" HAT, 'n', "x=304 a=305 b=306 y=307 lb=308 rb=309 lt=310 rt=311 back=312 start=313 l3=314 r3=315 guide=316 lx=a0 ly=a1 rx=a2 ry=a5" CROSS);
  known("a joystick nobody knows", "hid-generic", 3, 0x1234, 0x5678, 0x100, "288-299", "0:0:255 1:0:255 2:0:255 5:0:255" HAT, 'x', "y=288 b=289 a=290 x=291 lb=292 rb=293 lt=294 rt=295 back=296 start=297 l3=298 r3=299 lx=a0 ly=a1 rx=a2 ry=a5" CROSS); if (!D[0].generic) fault("it is not said to be guessed at");
  int n = checks; char p[400], *all = read_all(fmts(p, sizeof p, "%s/pads.txt", dir_share()), NULL), *m = all, *l; int rows = 0;      // every line of the list, on a pad that has 31 buttons in a row, sixteen axes and four crosses
  while (all && (l = strsep(&m, "\n"))) {
    unsigned b, v, q, r; char *t = strstr(l, " # "); if (*l == '#' || !t || sscanf(l, "%x %x %x %x", &b, &v, &q, &r) != 4) continue; *t = 0; char w[900] = "", nm[200], *s = NULL; snprintf(nm, sizeof nm, "%s (%04x:%04x %04x)", t + 3, v, q, r);
    unsigned char kb[KEY_CNT / 8 + 1] = {0}, ab[ABS_CNT / 8 + 1] = {0}; struct input_absinfo abs[ABS_CNT] = {0}; for (int i = 288; i < 319; i++) ON(kb, i); for (int i = 0; i < 24; i++) { ON(ab, i); abs[i].minimum = i < 16 ? 0 : -1; abs[i].maximum = i < 16 ? 255 : 1; }
    for (char *k = strtok_r(l + 21, " ", &s); k; k = strtok_r(NULL, " ", &s)) { char *e = strchr(k, '='), z[40]; *e++ = 0; int h, d; if (*e == 'b' && atoi(e + 1) > 30) continue; else if (*e == 'b') snprintf(z, sizeof z, "%s=%d ", k, 288 + atoi(e + 1)); else if (sscanf(e, "h%d.%d", &h, &d) == 2) snprintf(z, sizeof z, "%s=h%d%c ", k, 16 + 2 * h + (d == 1 || d == 4), d == 1 || d == 8 ? '-' : '+'); else if (key_named(k) >= K_UP && key_named(k) <= K_RIGHT && *e == 'a') continue; else snprintf(z, sizeof z, "%s=%s ", k, e); strcat(w, z); }
    begin(nm, "hid-generic", (int)b, (int)v, (int)q, (int)r, kb, ab, abs); check(w); rows++; }
  if (rows < 200) { now_name = "share/pads.txt"; fault("only %d lines", rows); } printf("%d faults: %d controllers told of here, %d in the list, %d buttons, sticks and triggers\n", bad, 34, rows, checks); (void)n; return bad > 0;
}
