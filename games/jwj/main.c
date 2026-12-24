// Jump World Jamie, without a browser. JavaScriptCore runs the game's own files as they are; browser.js is the page they find themselves in. Its picture is drawn small
// (canvas.c) and laid over the screen by the graphics chip, every dot a square of the same size; its sounds are made as it asks for them (synth.c).
//   $JWJ            where the game's files are (/usr/share/jwj)      $JWJ_QUERY  what would stand behind the ? in its address (level=7, arena=velscour, ...)
//   $JWJ_DRIVE=1    no window, no sound card, a clock that only the tests move: orders are read from the keyboard's end, one a line (see `drive`)
//   $JWJ_STATS=1    how long its pictures take, now and then, in the log
#define _GNU_SOURCE
#include "jwj.h"
#include "../../src/ui/window.h"
#include <GLES2/gl2.h>
#include <JavaScriptCore/JavaScript.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <math.h>
#include <pthread.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#include "../../vendor/stb_image.h"
#pragma GCC diagnostic pop
static JSGlobalContextRef js; static JSObjectRef on_frame, on_ready, on_key, on_size, on_flush; static float show[8], pads[4 * 22]; static double synth[SY_WORDS]; static int scrw = 1920, scrh = 1080; static bool drive_; static double virt; static volatile sig_atomic_t over; static char dir_[300], keep_[400]; static int faults;
static double ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6; }
static void on_term(int s) { (void)s; over = 1; }

// ---- between C and the script ----
static JSValueRef num(double v) { return JSValueMakeNumber(js, v); } static JSValueRef none(void) { return JSValueMakeUndefined(js); }
static char *chars(JSValueRef v) { JSStringRef s = JSValueToStringCopy(js, v, NULL); if (!s) return NULL; size_t n = JSStringGetMaximumUTF8CStringSize(s); char *c = malloc(n); if (c) JSStringGetUTF8CString(s, c, n); JSStringRelease(s); return c; }
static JSValueRef get(JSObjectRef o, const char *k) { JSStringRef s = JSStringCreateWithUTF8CString(k); JSValueRef v = JSObjectGetProperty(js, o, s, NULL); JSStringRelease(s); return v; }
static void set(JSObjectRef o, const char *k, JSValueRef v) { JSStringRef s = JSStringCreateWithUTF8CString(k); JSObjectSetProperty(js, o, s, v, 0, NULL); JSStringRelease(s); }
static void set_text(JSObjectRef o, const char *k, const char *t) { JSStringRef s = JSStringCreateWithUTF8CString(t); set(o, k, JSValueMakeString(js, s)); JSStringRelease(s); }
static void complain(JSValueRef ex) { if (!ex) return; faults++; if (faults > 40) return; char *t = chars(ex), *st = NULL, *l = NULL; if (JSValueIsObject(js, ex)) { JSObjectRef o = JSValueToObject(js, ex, NULL); st = chars(get(o, "stack")); l = chars(get(o, "line")); } vlog("FAULT %s (line %s) %.600s", t ? t : "?", l ? l : "?", st ? st : ""); free(t); free(st); free(l); }
static JSValueRef call(JSObjectRef f, int n, const JSValueRef *a) { JSValueRef ex = NULL, r = JSObjectCallAsFunction(js, f, NULL, (size_t)n, a, &ex); complain(ex); return r; }
static JSValueRef eval(const char *code, const char *name) { JSStringRef s = JSStringCreateWithUTF8CString(code), u = JSStringCreateWithUTF8CString(name); JSValueRef ex = NULL, r = JSEvaluateScript(js, s, NULL, u, 1, &ex); JSStringRelease(s); JSStringRelease(u); complain(ex); return r; }
#define FN(name) static JSValueRef name(JSContextRef c, JSObjectRef f, JSObjectRef me, size_t n, const JSValueRef a[], JSValueRef *ex)
#define UN (void)c, (void)f, (void)me, (void)n, (void)a, (void)ex
#define ARG(i) JSValueToNumber(c, a[i], NULL)
FN(h_go) { UN; return num(cv_go((int)ARG(0))); }
FN(h_read) { UN; cv_wait(); JSObjectRef o = JSValueToObject(c, a[5], NULL); int w = (int)ARG(3), h = (int)ARG(4); uint8_t *d = JSObjectGetTypedArrayBytesPtr(c, o, NULL); if (d && JSObjectGetTypedArrayByteLength(c, o, NULL) >= (size_t)w * (size_t)h * 4) cv_read((int)ARG(0), (int)ARG(1), (int)ARG(2), w, h, d + JSObjectGetTypedArrayByteOffset(c, o, NULL)); return none(); }
FN(h_image) { UN;      // data:image/png;base64,... -> its size
  char *s = chars(a[1]), *p = s ? strstr(s, "base64,") : NULL; int r = 0, w, h, k; if (p) { p += 7; uint8_t *b = malloc(strlen(p) * 3 / 4 + 4); size_t m = 0; uint32_t v = 0; int bits = 0; for (; b && *p; p++) { int d = *p >= 'A' && *p <= 'Z' ? *p - 'A' : *p >= 'a' && *p <= 'z' ? *p - 'a' + 26 : *p >= '0' && *p <= '9' ? *p - '0' + 52 : *p == '+' ? 62 : *p == '/' ? 63 : -1; if (d < 0) continue; v = v << 6 | (uint32_t)d; bits += 6; if (bits >= 8) { bits -= 8; b[m++] = (uint8_t)(v >> bits); } }
    uint8_t *q = b ? stbi_load_from_memory(b, (int)m, &w, &h, &k, 4) : NULL; if (q) { cv_wait(); if (cv_make((int)ARG(0), w, h, q)) r = w << 16 | h; stbi_image_free(q); } free(b); } if (!r) vlog("a picture that cannot be read"); free(s); return r ? num(r) : JSValueMakeBoolean(c, false); }
FN(h_log) { UN; char *s = chars(a[0]); vlog("%.900s", s ? s : ""); free(s); return none(); }
FN(h_now) { UN; static double t0; if (drive_) return num(virt); if (!t0) t0 = ms(); return num(ms() - t0); }
FN(h_clock) { UN; return num(sy_now()); }
FN(h_play) { UN; sy_do(synth, (int)ARG(0)); return none(); }
FN(h_wave) { UN; JSObjectRef o = JSValueToObject(c, a[1], NULL); uint8_t *d = JSObjectGetTypedArrayBytesPtr(c, o, NULL); if (d) sy_wave((int)ARG(0), (const float *)(const void *)(d + JSObjectGetTypedArrayByteOffset(c, o, NULL)), (int)JSObjectGetTypedArrayLength(c, o, NULL)); return none(); }
static void bye(JSObjectRef o) { cv_forget((int)(intptr_t)JSObjectGetPrivate(o)); } static JSClassRef owned;      // (called when the script has no more use for a canvas)
FN(h_own) { UN; return JSObjectMake(c, owned, (void *)(intptr_t)(int)ARG(0)); }

// ---- inner loops of the game's, and its map (tools/jwj_pack.py, tools/jwj_bake.py) ----
static void *bytes(JSContextRef c, JSValueRef v, size_t need) { JSObjectRef o = JSValueToObject(c, v, NULL); if (!o || JSObjectGetTypedArrayByteLength(c, o, NULL) < need) return NULL; uint8_t *p = JSObjectGetTypedArrayBytesPtr(c, o, NULL); return p ? p + JSObjectGetTypedArrayByteOffset(c, o, NULL) : NULL; }
FN(h_light) { UN;      // one light into the sum of all: buf, its width, x0, x1, y0, y1, and where, how far and how strong
  int w = (int)ARG(1), x0 = (int)ARG(2), x1 = (int)ARG(3), y0 = (int)ARG(4), y1 = (int)ARG(5); float lx = (float)ARG(6), ly = (float)ARG(7), r = (float)ARG(8), s = (float)ARG(9), k = 1.8f / r; if (r <= 0 || x1 < x0 || y1 < y0) return none(); float *b = bytes(c, a[0], (size_t)(y1 + 1) * (size_t)w * 4); if (!b) return none();
  for (int y = y0; y <= y1; y++) { float dy = (float)y + .5f - ly, h2 = r * r - dy * dy; if (h2 <= 0) continue; float h = sqrtf(h2); int l = (int)floorf(lx - h - .5f), e = (int)ceilf(lx + h - .5f); l = l < x0 ? x0 : l; e = e > x1 ? x1 : e; float *q = b + (size_t)y * (size_t)w; for (int x = l; x <= e; x++) { float dx = (float)x + .5f - lx, v = 1.8f - sqrtf(dx * dx + dy * dy) * k; v = v < 0 ? 0 : v > 1 ? 1 : v; q[x] = 1 - (1 - q[x]) * (1 - s * v); } } return none(); }
FN(h_dark) { UN;      // the sum as four shades of dark, one in the grain of the other
  int w = (int)ARG(2), h = (int)ARG(3), bx = (int)ARG(4), by = (int)ARG(5); uint32_t A[5]; for (int i = 0; i < 4; i++) A[i] = (uint32_t)ARG(6 + i); A[4] = A[3]; const float *b = bytes(c, a[0], (size_t)w * (size_t)h * 4); uint32_t *o = bytes(c, a[1], (size_t)w * (size_t)h * 4); if (!b || !o) return none();
  static const float B[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5}; for (int y = 0; y < h; y++) { float T[4]; for (int i = 0; i < 4; i++) T[i] = 1 - (B[((y + by) & 3) * 4 + ((i + bx) & 3)] + .5f) / 16; const float *q = b + (size_t)y * (size_t)w; uint32_t *p = o + (size_t)y * (size_t)w; for (int x = 0; x < w; x++) { float v = (1 - q[x]) * 3; int k = (int)v; k += v - (float)k > 1 - T[x & 3]; p[x] = A[k & 7 ? k > 4 ? 4 : k : 0]; } } return none(); }
static uint8_t *map_; static size_t map_n; static pthread_t map_th; static bool map_on; static char map_p[400];
static void *map_read(void *u) { (void)u; size_t n; char *f = read_all(map_p, &n); int w, h, k; if (f) { map_ = stbi_load_from_memory((uint8_t *)f, (int)n, &w, &h, &k, 1); map_n = map_ ? (size_t)w * (size_t)h : 0; free(f); } if (!map_) vlog("the map cannot be read"); return NULL; }
static void map_start(void) { static bool did; if (!did && *map_p) { did = true; map_on = !pthread_create(&map_th, NULL, map_read, NULL); if (!map_on) map_read(NULL); } }      // (a third of a second of unpacking: it is done while the title stands)
static void map_done(void) { map_start(); if (map_on) { pthread_join(map_th, NULL); map_on = false; } }
static JSObjectRef buffer(void *b, size_t n);
FN(h_map) { UN; map_done(); return buffer(map_, map_n); }
FN(h_mapinfo) { UN; char p[400]; fmts(p, sizeof p, "%s", map_p); char *e = strrchr(p, '.'); if (e) memcpy(e, ".json", 6); char *s = read_all(p, NULL); JSStringRef t = JSStringCreateWithUTF8CString(s ? s : "{}"); JSValueRef v = JSValueMakeString(c, t); JSStringRelease(t); free(s); return v; }
FN(h_spread) { UN; map_done(); size_t w = (size_t)ARG(2), h = (size_t)ARG(3), l = (size_t)ARG(1); const uint32_t *p = bytes(c, a[4], 4); size_t np = JSObjectGetTypedArrayLength(c, JSValueToObject(c, a[4], NULL), NULL); uint32_t *o = malloc(w * h * 4); if (p && o && map_n >= (l + 1) * w * h) { const uint8_t *s = map_ + l * w * h; for (size_t i = 0; i < w * h; i++) o[i] = s[i] < np ? p[s[i]] : 0; cv_wait(); cv_make((int)ARG(0), (int)w, (int)h, (const uint8_t *)o); } free(o); return none(); }
FN(h_water) { UN; map_done(); int x0 = (int)ARG(1), y0 = (int)ARG(2), w = (int)ARG(3), h = (int)ARG(4); const uint32_t *p = bytes(c, a[5], 4); size_t np = JSObjectGetTypedArrayLength(c, JSValueToObject(c, a[5], NULL), NULL), l = (size_t)ARG(0) * (size_t)w * (size_t)h; uint32_t *o = bytes(c, a[6], 128 * 128 * 4); if (!p || !o || map_n < l + (size_t)w * (size_t)h) return none();
  memset(o, 0, 128 * 128 * 4); for (int y = 0; y < 128 && y0 + y < h; y++) { const uint8_t *s = map_ + l + (size_t)(y0 + y) * (size_t)w + (size_t)x0; for (int x = 0; x < 128 && x0 + x < w; x++) if (s[x] && s[x] < np) o[y * 128 + x] = p[s[x]]; } return none(); }
FN(h_dump) { UN; FILE *o_ = fopen(getenv("JWJ_DUMP"), "wb"); JSObjectRef o = JSValueToObject(c, a[0], NULL); size_t k = JSObjectGetTypedArrayByteLength(c, o, NULL); if (o_) { fwrite(bytes(c, a[0], k), 1, k, o_); fclose(o_); } return none(); }

// ---- saves: written beside, then moved into place, on a thread of their own so that no picture waits for the card ----
static pthread_mutex_t k_mu = PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t k_go = PTHREAD_COND_INITIALIZER; static char *k_new; static bool k_end, k_on; static pthread_t k_th;
static void *keeper(void *u) { (void)u; pthread_mutex_lock(&k_mu); for (;;) { while (!k_new && !k_end) pthread_cond_wait(&k_go, &k_mu); char *s = k_new; k_new = NULL; if (!s) break; pthread_mutex_unlock(&k_mu); if (!write_atomic(keep_, s, strlen(s))) vlog("the save could not be written: %s", strerror(errno)); free(s); pthread_mutex_lock(&k_mu); } pthread_mutex_unlock(&k_mu); return NULL; }
FN(h_keep) { UN; char *s = chars(a[0]); if (!s) return none(); pthread_mutex_lock(&k_mu); free(k_new); k_new = s; pthread_cond_signal(&k_go); pthread_mutex_unlock(&k_mu); return none(); }

// ---- controllers: the console's own pads, "Velscour Vesper Pad 1" to 4 ----
static struct { int fd, no, ff; } P[4]; static int nw = -1;
static void look(void) {
  DIR *d = opendir("/dev/input"); struct dirent *e; if (!d) return; while ((e = readdir(d))) { int no; if (sscanf(e->d_name, "event%d", &no) != 1) continue; int k = -1; for (int i = 0; i < 4; i++) { if (P[i].fd > 0 && P[i].no == no) { k = -2; break; } if (P[i].fd <= 0 && k == -1) k = i; } if (k < 0) continue;
    char p[60]; int fd = open(fmts(p, sizeof p, "/dev/input/event%d", no), O_RDWR | O_NONBLOCK | O_CLOEXEC); if (fd < 0) continue; unsigned char kb[KEY_CNT / 8 + 1] = {0}; ioctl(fd, EVIOCGBIT(EV_KEY, sizeof kb), kb); if (!(kb[BTN_SOUTH / 8] >> (BTN_SOUTH % 8) & 1)) { close(fd); continue; } P[k].fd = fd; P[k].no = no; P[k].ff = -1; memset(pads + k * 22, 0, 22 * sizeof *pads); pads[k * 22] = 1; } closedir(d);
}
static void pad_poll(void) {
  char b[2048]; if (nw >= 0 && read(nw, b, sizeof b) > 0) look();
  for (int i = 0; i < 4; i++) { if (P[i].fd <= 0) continue; struct input_event e; ssize_t r; float *o = pads + i * 22, *q = o + 5; while ((r = read(P[i].fd, &e, sizeof e)) == sizeof e) {
      if (e.type == EV_KEY) { static const struct { short c, b; } K[] = {{BTN_SOUTH, 0}, {BTN_EAST, 1}, {BTN_NORTH, 2}, {BTN_WEST, 3}, {BTN_TL, 4}, {BTN_TR, 5}, {BTN_SELECT, 8}, {BTN_START, 9}, {BTN_THUMBL, 10}, {BTN_THUMBR, 11}, {BTN_MODE, 16}}; static bool seen; if (!seen) vlog("the first button, on pad %d", i + 1); seen = true; for (size_t k = 0; k < sizeof K / sizeof *K; k++) if (K[k].c == e.code) q[K[k].b] = e.value ? 1 : 0; }
      else if (e.type == EV_ABS) switch (e.code) { case ABS_X: o[1] = (float)e.value / 32768; break; case ABS_Y: o[2] = (float)e.value / 32768; break; case ABS_RX: o[3] = (float)e.value / 32768; break; case ABS_RY: o[4] = (float)e.value / 32768; break; case ABS_Z: q[6] = (float)e.value / 255; break; case ABS_RZ: q[7] = (float)e.value / 255; break; case ABS_HAT0X: q[14] = e.value < 0; q[15] = e.value > 0; break; case ABS_HAT0Y: q[12] = e.value < 0; q[13] = e.value > 0; break; } }
    if (r < 0 && errno == ENODEV) { close(P[i].fd); P[i].fd = 0; o[0] = 0; } }
}
FN(h_rumble) { UN; int i = (int)ARG(0) & 3; if (P[i].fd <= 0) return none(); double s = fmin(1, fmax(0, ARG(1))), w = fmin(1, fmax(0, ARG(2))); struct ff_effect x = {.type = FF_RUMBLE, .id = (short)P[i].ff, .replay = {.length = (unsigned short)fmin(5000, ARG(3))}}; x.u.rumble.strong_magnitude = (unsigned short)(s * 65535); x.u.rumble.weak_magnitude = (unsigned short)(w * 65535); if (ioctl(P[i].fd, EVIOCSFF, &x) < 0) return none(); P[i].ff = x.id; struct input_event e = {.type = EV_FF, .code = (unsigned short)x.id, .value = 1}; if (write(P[i].fd, &e, sizeof e) < 0) { /* it cannot shake */ } return none(); }
static void key(int c, bool d) {      // a keyboard, for those who have one plugged in
  static const struct { short c; const char *n; } K[] = {{KEY_LEFT, "ArrowLeft"}, {KEY_RIGHT, "ArrowRight"}, {KEY_UP, "ArrowUp"}, {KEY_DOWN, "ArrowDown"}, {KEY_A, "KeyA"}, {KEY_D, "KeyD"}, {KEY_W, "KeyW"}, {KEY_S, "KeyS"}, {KEY_Z, "KeyZ"}, {KEY_SPACE, "Space"}, {KEY_K, "KeyK"}, {KEY_X, "KeyX"}, {KEY_LEFTSHIFT, "ShiftLeft"}, {KEY_J, "KeyJ"}, {KEY_C, "KeyC"}, {KEY_L, "KeyL"}, {KEY_V, "KeyV"}, {KEY_ESC, "Escape"}, {KEY_P, "KeyP"}, {KEY_ENTER, "Enter"}, {KEY_M, "KeyM"}};
  if (js && on_key) for (size_t i = 0; i < sizeof K / sizeof *K; i++) if (K[i].c == c) { JSStringRef s = JSStringCreateWithUTF8CString(K[i].n); JSValueRef a[2] = {JSValueMakeString(js, s), JSValueMakeBoolean(js, d)}; JSStringRelease(s); call(on_key, 2, a); }
}

// ---- starting ----
static void keep_free(void *b, void *u) { (void)b; (void)u; }
static JSObjectRef buffer(void *b, size_t n) { return JSObjectMakeArrayBufferWithBytesNoCopy(js, b, n, keep_free, NULL, NULL); }
static JSObjectRef floats(float *b, size_t n) { return JSObjectMakeTypedArrayWithBytesNoCopy(js, kJSTypedArrayTypeFloat32Array, b, n * 4, keep_free, NULL, NULL); }
static JSObjectRef hook(JSObjectRef on, const char *k) { JSValueRef v = get(on, k); JSObjectRef o = JSValueToObject(js, v, NULL); if (o) JSValueProtect(js, o); return o; }
extern const char browser_js[];
static bool begin(void) {
  js = JSGlobalContextCreate(NULL); JSClassDefinition d = kJSClassDefinitionEmpty; d.className = "Own"; d.finalize = bye; owned = JSClassCreate(&d); JSObjectRef g = JSContextGetGlobalObject(js), h = JSObjectMake(js, NULL, NULL), on = JSObjectMake(js, NULL, NULL); set(g, "__host", h); set(h, "on", on);
  static const struct { const char *n; JSObjectCallAsFunctionCallback f; } L[] = {{"go", h_go}, {"read", h_read}, {"image", h_image}, {"log", h_log}, {"now", h_now}, {"clock", h_clock}, {"play", h_play}, {"wave", h_wave}, {"own", h_own}, {"keep", h_keep}, {"rumble", h_rumble}, {"light", h_light}, {"dark", h_dark}, {"map", h_map}, {"mapinfo", h_mapinfo}, {"spread", h_spread}, {"water", h_water}};
  for (size_t i = 0; i < sizeof L / sizeof *L; i++) { JSStringRef s = JSStringCreateWithUTF8CString(L[i].n); set(h, L[i].n, JSObjectMakeFunctionWithCallback(js, s, L[i].f)); JSStringRelease(s); }
  JSValueRef bl[CV_BLOCKS]; for (int i = 0; i < CV_BLOCKS; i++) bl[i] = buffer(cv_block(i), CV_WORDS * 4); set(h, "blocks", JSObjectMakeArray(js, CV_BLOCKS, bl, NULL)); set(h, "words", num(CV_WORDS)); set(h, "synth", buffer(synth, sizeof synth)); set(h, "rate", num(SY_RATE)); set(h, "show", floats(show, 8)); set(h, "pads", floats(pads, 4 * 22)); set(h, "w", num(scrw)); set(h, "h", num(scrh));
  fmts(map_p, sizeof map_p, "%s/map.png", dir_); if (access(map_p, R_OK)) *map_p = 0; set(h, "baked", JSValueMakeBoolean(js, *map_p)); if (getenv("JWJ_DUMP")) { JSStringRef s = JSStringCreateWithUTF8CString("dump"); set(h, "dump", JSObjectMakeFunctionWithCallback(js, s, h_dump)); JSStringRelease(s); }
  const char *q = getenv("JWJ_QUERY"); char qs[600] = ""; if (q && *q) snprintf(qs, sizeof qs, "?%s", q); set_text(h, "query", qs); char *k = read_all(keep_, NULL); if (k) set_text(h, "kept", k); free(k);
  eval(browser_js, "browser.js"); on_frame = hook(on, "frame"); on_ready = hook(on, "ready"); on_key = hook(on, "key"); on_size = hook(on, "size"); on_flush = hook(on, "flush"); if (!on_frame || !on_ready || !on_flush) return false;
  if (getenv("JWJ_SEED")) { char s[700]; eval(fmts(s, sizeof s, "(() => { let a = %d >>> 0; Math.random = () => { a |= 0; a = (a + 0x6d2b79f5) | 0; let t = Math.imul(a ^ (a >>> 15), 1 | a); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; }; for (const k of ['sin', 'cos', 'tan', 'atan', 'atan2', 'exp', 'log', 'pow', 'hypot', 'cbrt', 'asin', 'acos']) { const f = Math[k]; Math[k] = (...a) => Math.fround(f(...a)); } })()", atoi(getenv("JWJ_SEED"))), "seed"); }
  char p[700], *l = read_all(fmts(p, sizeof p, "%s/order", dir_), NULL), *sv = NULL; if (!l) { vlog("the game is not in %s", dir_); return false; } int n = 0;
  for (char *f = strtok_r(l, "\n", &sv); f && !over; f = strtok_r(NULL, "\n", &sv)) { char *t = read_all(fmts(p, sizeof p, "%s/%s", dir_, f), NULL); if (!t) { vlog("%s is missing", f); free(l); return false; } eval(t, f); free(t); call(on_flush, 0, NULL); n++; } free(l);
  call(on_ready, 0, NULL); eval("if (globalThis.J && J.audio) J.audio.unlock()", "sound"); call(on_flush, 0, NULL); return n > 0 && !faults;      // (a browser wants a key pressed before it makes a sound; a console does not)
}

// ---- the screen: one square with the picture on it ----
static GLuint prog, tex[3]; static int tw[3], th_[3], which; static GLint u_box;
static GLuint shader(GLenum k, const char *s) { GLuint i = glCreateShader(k); glShaderSource(i, 1, &s, NULL); glCompileShader(i); GLint ok; glGetShaderiv(i, GL_COMPILE_STATUS, &ok); if (!ok) { char b[400]; glGetShaderInfoLog(i, sizeof b, NULL, b); vlog("%s", b); } return i; }
static bool gl_open(void) {
  prog = glCreateProgram(); glAttachShader(prog, shader(GL_VERTEX_SHADER, "attribute vec2 p; uniform vec4 b; varying vec2 t; void main() { t = p; gl_Position = vec4(b.xy + p * b.zw, 0., 1.); }")); glAttachShader(prog, shader(GL_FRAGMENT_SHADER, "precision mediump float; varying vec2 t; uniform sampler2D s; void main() { gl_FragColor = vec4(texture2D(s, t).rgb, 1.); }")); glBindAttribLocation(prog, 0, "p"); glLinkProgram(prog); GLint ok; glGetProgramiv(prog, GL_LINK_STATUS, &ok); if (!ok) return false; u_box = glGetUniformLocation(prog, "b"); glGenTextures(3, tex); return true;
}
static void present(void) {
  int w, h, W, H; const uint32_t *px = cv_look((int)show[0], &w, &h); win_size(&W, &H); if (!px) return; which = (which + 1) % 3; int i = which; glBindTexture(GL_TEXTURE_2D, tex[i]);      // three in turn, so that none is written to while the chip still reads it
  if (tw[i] != w || th_[i] != h) { glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px); tw[i] = w; th_[i] = h; glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); } else glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px);
  glViewport(0, 0, W, H); glDisable(GL_BLEND); glDisable(GL_SCISSOR_TEST); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); glUseProgram(prog); glBindBuffer(GL_ARRAY_BUFFER, 0); static const GLfloat q[] = {0, 0, 1, 0, 0, 1, 1, 1}; glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, q); float fw = (float)W, fh = (float)H; glUniform4f(u_box, show[1] / fw * 2 - 1, 1 - show[2] / fh * 2, show[3] / fw * 2, -show[4] / fh * 2); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); win_swap();
}
static double js_ms, wait_ms, js_top, wait_top; static int pictures;
static void frame(double t) { double a = ms(); JSValueRef v = num(t); call(on_frame, 1, &v); double b = ms(); cv_wait(); double c = ms(); js_ms += b - a; wait_ms += c - b; if (b - a > js_top) js_top = b - a; if (c - a > wait_top) wait_top = c - a; pictures++; }

// ---- for the tests: a game that is played by lines of text ----
static void drive(void) {
  char l[4000]; double t = 0; FILE *wav = NULL; long frames = 0; setvbuf(stdout, NULL, _IOLBF, 0); printf("ready %d\n", faults);
  while (fgets(l, sizeof l, stdin)) { trim(l); char *a = strchr(l, ' '); if (a) *a++ = 0; else a = l + strlen(l);
    if (!strcmp(l, "frames")) { for (int i = atoi(a); i > 0; i--) { t += 1000. / 60; virt = t; frame(t); static int16_t o[832 * 2]; static int left; left += SY_RATE / 60; int n = left / 64 * 64; left -= n; sy_render(o, n); if (wav) fwrite(o, 4, (size_t)n, wav); frames++; } printf("ok %ld\n", frames); }
    else if (!strcmp(l, "key")) { char k[40]; int d; if (sscanf(a, "%39s %d", k, &d) == 2) { JSStringRef s = JSStringCreateWithUTF8CString(k); JSValueRef v[2] = {JSValueMakeString(js, s), JSValueMakeBoolean(js, d)}; JSStringRelease(s); call(on_key, 2, v); } puts("ok"); }
    else if (!strcmp(l, "pad")) { int i, b; float v; if (sscanf(a, "%d %d %f", &i, &b, &v) == 3 && i >= 0 && i < 4 && b >= -5 && b < 17) { pads[i * 22] = 1; pads[i * 22 + 5 + b] = v; } puts("ok"); }      // a button by its number; -4 to -1 are the sticks; -5 takes the pad away with 0
    else if (!strcmp(l, "eval")) { JSValueRef v = eval(a, "eval"); JSStringRef s = v ? JSValueCreateJSONString(js, v, 0, NULL) : NULL; if (s) { size_t n = JSStringGetMaximumUTF8CStringSize(s); char *c = malloc(n); JSStringGetUTF8CString(s, c, n); puts(c); free(c); JSStringRelease(s); } else puts("undefined"); call(on_flush, 0, NULL); cv_wait(); }
    else if (!strcmp(l, "shot")) { int w = 0, h = 0; cv_wait(); const uint32_t *p = cv_look((int)show[0], &w, &h); FILE *f = p ? fopen(a, "wb") : NULL; if (f) { fprintf(f, "P6\n%d %d\n255\n", w, h); for (int i = 0; i < w * h; i++) fwrite(p + i, 1, 3, f); fclose(f); } puts(f ? "ok" : "no"); }
    else if (!strcmp(l, "hash")) { int w = 0, h = 0; cv_wait(); const uint32_t *p = cv_look((int)show[0], &w, &h); uint64_t x = 1469598103934665603ull; for (int i = 0; p && i < w * h; i++) x = (x ^ (p[i] & 0xffffff)) * 1099511628211ull; printf("%016llx\n", (unsigned long long)x); }
    else if (!strcmp(l, "wav")) { if (wav) fclose(wav); wav = *a ? fopen(a, "wb") : NULL; puts("ok"); }      // (s16le, stereo, 48000, no header)
    else if (!strcmp(l, "time")) { printf("%d pictures, script %.2f ms (most %.1f), drawing after it %.2f ms, both at most %.1f; canvases %.1f MB, %d faults\n", pictures, js_ms / pictures, js_top, wait_ms / pictures, wait_top, (double)cv_bytes() / 1e6, faults); js_ms = wait_ms = js_top = wait_top = 0; pictures = 0; }
    else if (!strcmp(l, "quit")) break; else puts("what?"); }
  if (wav) fclose(wav);
}

int main(void) {
  const char *e = getenv("JWJ"), *x = getenv("XDG_DATA_HOME"), *h = getenv("HOME"); if (e && *e) snprintf(dir_, sizeof dir_, "%s", e); else { fmts(dir_, sizeof dir_, "%s/../jwj/order", dir_share()); if (access(dir_, R_OK)) snprintf(dir_, sizeof dir_, "/usr/share/jwj"); else dir_[strlen(dir_) - 6] = 0; }
  if (x && *x) fmts(keep_, sizeof keep_, "%s/jwj/save.json", x); else fmts(keep_, sizeof keep_, "%s/.local/share/jwj/save.json", h && *h ? h : "/tmp"); mkparent(keep_);
  struct sigaction sa = {.sa_handler = on_term}; sigaction(SIGTERM, &sa, NULL); sigaction(SIGINT, &sa, NULL); signal(SIGPIPE, SIG_IGN); drive_ = getenv("JWJ_DRIVE") != NULL; double t0 = ms(); if (!cv_open()) return 1; k_on = !pthread_create(&k_th, NULL, keeper, NULL); int code = 0;
  if (drive_) { sy_open(false); if (!begin()) code = 1; else drive(); if (faults) code = 1; }
  else { win_name = "Jump World Jamie"; win_key = key; if (!win_open(false) || !gl_open()) return 1; win_size(&scrw, &scrh); sy_open(true); if (!begin()) code = 1; vlog("ready after %d ms", (int)(ms() - t0));
    nw = inotify_init1(IN_NONBLOCK | IN_CLOEXEC); if (nw >= 0) inotify_add_watch(nw, "/dev/input", IN_CREATE | IN_ATTRIB); look(); bool stats = getenv("JWJ_STATS"), first = true; int W = scrw, H = scrh;
    while (!over && !code) { if (!win_pump()) break; if (!win_ready()) { struct pollfd p = {.fd = win_fd(), .events = POLLIN}; if (poll(&p, 1, 250) < 0 && errno != EINTR) break; continue; }
      pad_poll(); int w, h2; win_size(&w, &h2); if ((w != W || h2 != H) && on_size) { W = w; H = h2; JSValueRef a[2] = {num(w), num(h2)}; call(on_size, 2, a); } frame(ms() - t0); present();
      if (first) { first = false; tell_console("shown"); map_start(); vlog("the first picture after %d ms", (int)(ms() - t0)); js_ms = wait_ms = js_top = wait_top = 0; pictures = 0; } if (stats && pictures == 300) { vlog("script %.2f ms (most %.1f), drawing after it %.2f ms, both at most %.1f; canvases %.1f MB", js_ms / 300, js_top, wait_ms / 300, wait_top, (double)cv_bytes() / 1e6); js_ms = wait_ms = js_top = wait_top = 0; pictures = 0; } } eval("if (globalThis.J && J.writeSave) J.writeSave()", "end"); }
  if (k_on) { pthread_mutex_lock(&k_mu); k_end = true; pthread_cond_signal(&k_go); pthread_mutex_unlock(&k_mu); pthread_join(k_th, NULL); } sy_close(); cv_close(); if (!drive_) win_close(); _exit(code);      // (the engine is not taken apart: that takes longer than all of the above)
}
