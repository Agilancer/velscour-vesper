// A browser game without a browser. JavaScriptCore runs the game's own files as they are; page.js is the page they find themselves in. Its pictures are drawn small
// (canvas.c) and laid over the screen by the graphics chip, every dot a square of the same size; its sounds are made as it asks for them (synth.c, music.c).
// The switches, each behind the game's own name (JWJ, VW: `game.env`):
//   $VW            where the game's files are (/usr/share/<its id>)      $VW_QUERY  what would stand behind the ? in its address (level=7, play=new&room=road, ...)
//   $VW_DRIVE=1    no window, no sound card, a clock that only the tests move: orders are read from the keyboard's end, one a line (see `drive`)
//   $VW_STATS=1    how long its pictures take, now and then, in the log      $VW_BEAT=0, $VW_LATE=0: without what pace.c does
#define _GNU_SOURCE
#include "page.h"
#include <dlfcn.h>
#include <malloc.h>
#include "../../src/ui/window.h"
#include <GLES2/gl2.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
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
#include <sys/stat.h>
#include <unistd.h>
enum { LAYERS = 2 };      // canvases that lie on the page, the first at the bottom
JSGlobalContextRef js; static JSObjectRef on_frame, on_ready, on_key, on_size, on_flush, on_end, on_settle; static float show[LAYERS * 8], pads[4 * 22]; static double synth[SY_WORDS]; static int scrw = 1920, scrh = 1080; bool drive_; static double virt; static volatile sig_atomic_t over; char dir_[300], over_[300]; static char keep_[400]; int faults; static int refused;
static double ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6; }
static void on_term(int s) { (void)s; over = 1; }

// ---- between C and the script ----
JSValueRef num(double v) { return JSValueMakeNumber(js, v); } JSValueRef none(void) { return JSValueMakeUndefined(js); }
char *chars(JSValueRef v) { JSStringRef s = JSValueToStringCopy(js, v, NULL); if (!s) return NULL; size_t n = JSStringGetMaximumUTF8CStringSize(s); char *c = malloc(n); if (c) JSStringGetUTF8CString(s, c, n); JSStringRelease(s); return c; }
JSValueRef get(JSObjectRef o, const char *k) { JSStringRef s = JSStringCreateWithUTF8CString(k); JSValueRef v = JSObjectGetProperty(js, o, s, NULL); JSStringRelease(s); return v; }
void set(JSObjectRef o, const char *k, JSValueRef v) { JSStringRef s = JSStringCreateWithUTF8CString(k); JSObjectSetProperty(js, o, s, v, 0, NULL); JSStringRelease(s); }
void set_text(JSObjectRef o, const char *k, const char *t) { JSStringRef s = JSStringCreateWithUTF8CString(t); set(o, k, JSValueMakeString(js, s)); JSStringRelease(s); }
static void complain(JSValueRef ex) { if (!ex) return; faults++; if (faults > 400) return; char *t = chars(ex), *st = NULL, *l = NULL; static char *said[20]; static int nsaid; for (int i = 0; t && i < nsaid; i++) if (!strcmp(said[i], t)) { free(t); return; } if (t && nsaid < 20) said[nsaid++] = strdup(t);      // (each only once)
  if (JSValueIsObject(js, ex)) { JSObjectRef o = JSValueToObject(js, ex, NULL); st = chars(get(o, "stack")); l = chars(get(o, "line")); } vlog("FAULT %s (line %s) %.600s", t ? t : "?", l ? l : "?", st ? st : ""); free(t); free(st); free(l); }
JSValueRef call(JSObjectRef f, int n, const JSValueRef *a) { JSValueRef ex = NULL, r = JSObjectCallAsFunction(js, f, NULL, (size_t)n, a, &ex); complain(ex); return r; }
JSValueRef evals(JSStringRef s, const char *name) { JSStringRef u = JSStringCreateWithUTF8CString(name); JSValueRef ex = NULL, r = JSEvaluateScript(js, s, NULL, u, 1, &ex); JSStringRelease(s); JSStringRelease(u); complain(ex); return r; }      // (lets go of `s`)
JSValueRef eval(const char *code, const char *name) { return evals(JSStringCreateWithUTF8CString(code), name); }
static char *opt(const char *k) { static char b[60]; snprintf(b, sizeof b, "%s_%s", game.env, k); return getenv(b); }
static FN(h_go) { UN; int next = cv_go((int)ARG(0)); return num(next + 100 * cv_waits()); }
static FN(h_read) { UN; cv_wait(); JSObjectRef o = JSValueToObject(c, a[5], NULL); int w = (int)ARG(3), h = (int)ARG(4); uint8_t *d = JSObjectGetTypedArrayBytesPtr(c, o, NULL); if (d && JSObjectGetTypedArrayByteLength(c, o, NULL) >= (size_t)w * (size_t)h * 4) cv_read((int)ARG(0), (int)ARG(1), (int)ARG(2), w, h, d + JSObjectGetTypedArrayByteOffset(c, o, NULL)); return none(); }
static FN(h_image) { UN;      // data:image/png;base64,... -> its size
  char *s = chars(a[1]), *p = s ? strstr(s, "base64,") : NULL; int r = 0, w, h; if (p) { p += 7; uint8_t *b = malloc(strlen(p) * 3 / 4 + 4); size_t m = 0; uint32_t v = 0; int bits = 0; for (; b && *p; p++) { int d = *p >= 'A' && *p <= 'Z' ? *p - 'A' : *p >= 'a' && *p <= 'z' ? *p - 'a' + 26 : *p >= '0' && *p <= '9' ? *p - '0' + 52 : *p == '+' ? 62 : *p == '/' ? 63 : -1; if (d < 0) continue; v = v << 6 | (uint32_t)d; bits += 6; if (bits >= 8) { bits -= 8; b[m++] = (uint8_t)(v >> bits); } }
    uint8_t *q = b ? ld_png(b, m, &w, &h, 4) : NULL; if (q) { cv_wait(); if (cv_make((int)ARG(0), w, h, q)) r = w << 16 | h; free(q); } free(b); } if (!r) vlog("a picture that cannot be read"); free(s); return r ? num(r) : JSValueMakeBoolean(c, false); }
// what the page fetches lies in the game's folder, and nowhere else
char *file_(const char *rel, char *p, size_t n) { if (*over_ && !access(fmts(p, n, "%s/%s", over_, rel), F_OK)) return p; return fmts(p, n, "%s/%s", dir_, rel); }
static char *inside(JSValueRef v, char *p, size_t n) { char *s = chars(v), *q = s; if (!s) return NULL; while (*q == '/' || (*q == '.' && q[1] == '/')) q++; char *e = strpbrk(q, "?#"); if (e) *e = 0; bool ok = *q && !strstr(q, "..") && strlen(q) + 302 < n; if (ok) file_(q, p, n); free(s); return ok ? p : NULL; }
static FN(h_there) { UN; char p[700]; return JSValueMakeBoolean(c, inside(a[0], p, sizeof p) && !access(p, R_OK)); }
static FN(h_size) { UN; char p[700]; struct stat s; return num(inside(a[0], p, sizeof p) && !stat(p, &s) ? (double)s.st_size : 0); }
static FN(h_text) { UN; char p[700], *t = inside(a[0], p, sizeof p) ? read_all(p, NULL) : NULL; if (!t) return JSValueMakeNull(c); JSStringRef s = JSStringCreateWithUTF8CString(t); JSValueRef v = JSValueMakeString(c, s); JSStringRelease(s); free(t); return v; }
static FN(h_json) { UN; char p[700], *t = inside(a[0], p, sizeof p) ? read_all(p, NULL) : NULL; if (!t) return none(); JSStringRef s = JSStringCreateWithUTF8CString(t); free(t); JSValueRef v = JSValueMakeFromJSONString(c, s); JSStringRelease(s); return v ? v : none(); }
static FN(h_picture) { UN; char p[700]; ld_ask((int)ARG(0), inside(a[1], p, sizeof p) ? p : "", JSValueToBoolean(c, a[2])); return none(); }
static int32_t came[3 * 64]; static FN(h_come) { UN; return num(ld_come(came, 64)); }      // [id, width, height] each, in `came`
static FN(h_song) { UN; char p[700]; double secs = 0; int i = inside(a[0], p, sizeof p) ? mu_load(p, JSValueToBoolean(c, a[1]), ARG(2), &secs) : 0; JSValueRef r[2] = {num(i), num(secs)}; return JSObjectMakeArray(c, 2, r, NULL); }
static FN(h_sound) { UN; char p[700]; double secs = 0; int i = !inside(a[0], p, sizeof p) ? 0 : n > 2 ? mu_cut(p, (long)ARG(1), (int)ARG(2), &secs) : mu_sound(p, &secs); JSValueRef r[2] = {num(i), num(secs)}; return JSObjectMakeArray(c, 2, r, NULL); }
static FN(h_want) { UN; mu_want((int)ARG(0), sy_now()); return none(); }
static FN(h_unsong) { UN; mu_drop((int)ARG(0)); return none(); }
static FN(h_again) { UN; over = 2; return none(); }      // the page asks to be loaded anew
static FN(h_heavy) { UN; JSReportExtraMemoryCost(c, (size_t)ARG(0)); return none(); }      // (so that what the script has let go of is looked for in time: its pictures are not in its own memory)
static FN(h_log) { UN; char *s = chars(a[0]); vlog("%.900s", s ? s : ""); free(s); return none(); }
static double pace_, work_at, worked_; static FN(h_worked) { UN; return num(worked_); }      // (how long the drawing's thread took for the last picture; not told in the tests, where nothing may hang on it)

static FN(h_now) { UN; static double t0; if (drive_) return num(virt + (pace_ > 0 ? (ms() - work_at) * pace_ : 0)); if (!t0) t0 = ms(); return num(ms() - t0); }
static FN(h_clock) { UN; return num(sy_now()); }
static FN(h_play) { UN; sy_do(synth, (int)ARG(0)); return none(); }
static FN(h_wave) { UN; JSObjectRef o = JSValueToObject(c, a[1], NULL); uint8_t *d = JSObjectGetTypedArrayBytesPtr(c, o, NULL); if (d) sy_wave((int)ARG(0), (const float *)(const void *)(d + JSObjectGetTypedArrayByteOffset(c, o, NULL)), (int)JSObjectGetTypedArrayLength(c, o, NULL), n > 2 ? (int)ARG(2) : SY_RATE); return none(); }
static void bye(JSObjectRef o) { cv_forget((int)(intptr_t)JSObjectGetPrivate(o)); } static JSClassRef owned;      // (called when the script has no more use for a canvas)
static FN(h_own) { UN; return JSObjectMake(c, owned, (void *)(intptr_t)(int)ARG(0)); }

void *bytes(JSContextRef c, JSValueRef v, size_t need) { JSObjectRef o = JSValueToObject(c, v, NULL); if (!o || JSObjectGetTypedArrayByteLength(c, o, NULL) < need) return NULL; uint8_t *p = JSObjectGetTypedArrayBytesPtr(c, o, NULL); return p ? p + JSObjectGetTypedArrayByteOffset(c, o, NULL) : NULL; }

// ---- saves: written beside, then moved into place, on a thread of their own so that no picture waits for the card ----
static pthread_mutex_t k_mu = PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t k_go = PTHREAD_COND_INITIALIZER; static char *k_new; static bool k_end, k_on; static pthread_t k_th;
static void *keeper(void *u) { (void)u; pthread_mutex_lock(&k_mu); for (;;) { while (!k_new && !k_end) pthread_cond_wait(&k_go, &k_mu); char *s = k_new; k_new = NULL; if (!s) break; pthread_mutex_unlock(&k_mu); if (!write_atomic(keep_, s, strlen(s))) vlog("the save could not be written: %s", strerror(errno)); free(s); pthread_mutex_lock(&k_mu); } pthread_mutex_unlock(&k_mu); return NULL; }
static FN(h_keep) { UN; char *s = chars(a[0]); if (!s) return none(); pthread_mutex_lock(&k_mu); free(k_new); k_new = s; pthread_cond_signal(&k_go); pthread_mutex_unlock(&k_mu); return none(); }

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
static FN(h_rumble) { UN; int i = (int)ARG(0) & 3; if (P[i].fd <= 0) return none(); double s = fmin(1, fmax(0, ARG(1))), w = fmin(1, fmax(0, ARG(2))); struct ff_effect x = {.type = FF_RUMBLE, .id = (short)P[i].ff, .replay = {.length = (unsigned short)fmin(5000, ARG(3))}}; x.u.rumble.strong_magnitude = (unsigned short)(s * 65535); x.u.rumble.weak_magnitude = (unsigned short)(w * 65535); if (ioctl(P[i].fd, EVIOCSFF, &x) < 0) return none(); P[i].ff = x.id; struct input_event e = {.type = EV_FF, .code = (unsigned short)x.id, .value = 1}; if (write(P[i].fd, &e, sizeof e) < 0) { /* it cannot shake */ } return none(); }
static void key(int c, bool d) {      // a keyboard, for those who have one plugged in
  static const struct { short c; const char *n; } K[] = {{KEY_LEFT, "ArrowLeft"}, {KEY_RIGHT, "ArrowRight"}, {KEY_UP, "ArrowUp"}, {KEY_DOWN, "ArrowDown"}, {KEY_SPACE, "Space"}, {KEY_ENTER, "Enter"}, {KEY_KPENTER, "NumpadEnter"}, {KEY_ESC, "Escape"}, {KEY_TAB, "Tab"}, {KEY_BACKSPACE, "Backspace"}, {KEY_LEFTSHIFT, "ShiftLeft"}, {KEY_RIGHTSHIFT, "ShiftRight"}, {KEY_LEFTCTRL, "ControlLeft"}, {KEY_RIGHTCTRL, "ControlRight"}, {KEY_LEFTALT, "AltLeft"}, {KEY_RIGHTALT, "AltRight"}, {KEY_COMMA, "Comma"}, {KEY_DOT, "Period"}, {KEY_SLASH, "Slash"}, {KEY_SEMICOLON, "Semicolon"}, {KEY_APOSTROPHE, "Quote"}, {KEY_LEFTBRACE, "BracketLeft"}, {KEY_RIGHTBRACE, "BracketRight"}, {KEY_MINUS, "Minus"}, {KEY_EQUAL, "Equal"}, {KEY_BACKSLASH, "Backslash"}, {KEY_GRAVE, "Backquote"}, {KEY_HOME, "Home"}, {KEY_END, "End"}, {KEY_PAGEUP, "PageUp"}, {KEY_PAGEDOWN, "PageDown"}, {KEY_DELETE, "Delete"}, {KEY_A, "KeyA"}, {KEY_B, "KeyB"}, {KEY_C, "KeyC"}, {KEY_D, "KeyD"}, {KEY_E, "KeyE"}, {KEY_F, "KeyF"}, {KEY_G, "KeyG"}, {KEY_H, "KeyH"}, {KEY_I, "KeyI"}, {KEY_J, "KeyJ"}, {KEY_K, "KeyK"}, {KEY_L, "KeyL"}, {KEY_M, "KeyM"}, {KEY_N, "KeyN"}, {KEY_O, "KeyO"}, {KEY_P, "KeyP"}, {KEY_Q, "KeyQ"}, {KEY_R, "KeyR"}, {KEY_S, "KeyS"}, {KEY_T, "KeyT"}, {KEY_U, "KeyU"}, {KEY_V, "KeyV"}, {KEY_W, "KeyW"}, {KEY_X, "KeyX"}, {KEY_Y, "KeyY"}, {KEY_Z, "KeyZ"}, {KEY_1, "Digit1"}, {KEY_2, "Digit2"}, {KEY_3, "Digit3"}, {KEY_4, "Digit4"}, {KEY_5, "Digit5"}, {KEY_6, "Digit6"}, {KEY_7, "Digit7"}, {KEY_8, "Digit8"}, {KEY_9, "Digit9"}, {KEY_0, "Digit0"}};
  if (js && on_key) for (size_t i = 0; i < sizeof K / sizeof *K; i++) if (K[i].c == c) { JSStringRef s = JSStringCreateWithUTF8CString(K[i].n); JSValueRef a[2] = {JSValueMakeString(js, s), JSValueMakeBoolean(js, d)}; JSStringRelease(s); call(on_key, 2, a); }
}

// ---- starting ----
static void keep_free(void *b, void *u) { (void)b; (void)u; }
JSObjectRef buffer(void *b, size_t n) { return JSObjectMakeArrayBufferWithBytesNoCopy(js, b, n, keep_free, NULL, NULL); }
static JSObjectRef floats(float *b, size_t n) { return JSObjectMakeTypedArrayWithBytesNoCopy(js, kJSTypedArrayTypeFloat32Array, b, n * 4, keep_free, NULL, NULL); }
JSObjectRef hook(JSObjectRef on, const char *k) { JSValueRef v = get(on, k); JSObjectRef o = JSValueIsObject(js, v) ? JSValueToObject(js, v, NULL) : NULL; if (o) JSValueProtect(js, o); return o; }
static void give(JSObjectRef h, const Hook *l) { for (; l && l->n; l++) { JSStringRef s = JSStringCreateWithUTF8CString(l->n); set(h, l->n, JSObjectMakeFunctionWithCallback(js, s, l->f)); JSStringRelease(s); } }
extern const char page_js[]; extern void JSSynchronousGarbageCollectForDebugging(JSContextRef); extern void JSGlobalContextSetUnhandledRejectionCallback(JSGlobalContextRef, JSObjectRef, JSValueRef *);      // (exported, but in no header that is given out)
// A promise that was refused with nobody to hear it: a game whose start is an async function dies like that, without a word and before its first picture. In a test it is a fault like any other; in play it is said in the log, and looked into (`main`)
static FN(h_refused) { UN; int was = faults; complain(n > 1 ? a[1] : JSValueMakeUndefined(c)); if (!drive_) faults = was; refused++; return none(); }
static FN(h_sweep) { UN; JSSynchronousGarbageCollectForDebugging(js); chip_spare(); return none(); }      // the game says that now is a good moment to clear up (behind a loading screen): what the script has no more use for, and what the chip has not drawn for half a second
static bool blank(void) { cv_wait(); for (int k = 0; k < LAYERS; k++) { int w = 0, h = 0; const uint32_t *p = k && show[k * 8 + 5] == 0 ? NULL : cv_look((int)show[k * 8], &w, &h); for (int i = 1; p && i < w * h; i++) if (p[i] != p[0]) return false; } return true; }      // nothing is to be seen but one colour
static void modified(JSObjectRef h) { char p[700]; int y, m, d; Kv v = {0}; if (kv_load(&v, file_("version", p, sizeof p)) && sscanf(kv_get(&v, "date", ""), "%d-%d-%d", &y, &m, &d) == 3) set_text(h, "modified", fmts(p, sizeof p, "%02d/%02d/%04d 00:00:00", m, d, y)); kv_free(&v); }      // the day of the game's version, as a page would say it
static bool begin(void) {
  js = JSGlobalContextCreate(NULL); JSClassDefinition d = kJSClassDefinitionEmpty; d.className = "Own"; d.finalize = bye; owned = JSClassCreate(&d); JSObjectRef g = JSContextGetGlobalObject(js), h = JSObjectMake(js, NULL, NULL), on = JSObjectMake(js, NULL, NULL); set(g, "__host", h); set(h, "on", on);
  static const Hook L[] = {{"go", h_go}, {"size", h_size}, {"read", h_read}, {"image", h_image}, {"log", h_log}, {"now", h_now}, {"clock", h_clock}, {"play", h_play}, {"wave", h_wave}, {"own", h_own}, {"keep", h_keep}, {"rumble", h_rumble}, {"there", h_there}, {"text", h_text}, {"json", h_json}, {"picture", h_picture}, {"come", h_come}, {"song", h_song}, {"unsong", h_unsong}, {"sound", h_sound}, {"want", h_want}, {"again", h_again}, {"heavy", h_heavy}, {"sweep", h_sweep}, {"worked", h_worked}, {NULL, NULL}}; give(h, L); give(h, game.hooks);
  JSValueRef bl[CV_BLOCKS]; for (int i = 0; i < CV_BLOCKS; i++) bl[i] = buffer(cv_block(i), CV_WORDS * 4); set(h, "blocks", JSObjectMakeArray(js, CV_BLOCKS, bl, NULL)); set(h, "words", num(CV_WORDS)); set(h, "chip", JSValueMakeBoolean(js, chip_on)); set(h, "synth", buffer(synth, sizeof synth)); set(h, "rate", num(SY_RATE)); set(h, "show", floats(show, LAYERS * 8)); set(h, "pads", floats(pads, 4 * 22)); set(h, "came", buffer(came, sizeof came)); set(h, "w", num(scrw)); set(h, "h", num(scrh)); set(h, "strong", JSValueMakeBoolean(js, strong())); set_text(h, "id", game.id);
  JSStringRef rs = JSStringCreateWithUTF8CString("refused"); JSGlobalContextSetUnhandledRejectionCallback(js, JSObjectMakeFunctionWithCallback(js, rs, h_refused), NULL); JSStringRelease(rs); modified(h); if (game.start) game.start(h); const char *q = opt("QUERY"); char qs[600] = ""; if ((q && *q) || game.query) snprintf(qs, sizeof qs, "?%s%s%s", game.query ? game.query : "", game.query && q && *q ? "&" : "", q ? q : ""); set_text(h, "query", qs); char *k = read_all(keep_, NULL); if (k) set_text(h, "kept", k); free(k);
  eval(page_js, "page.js"); if (game.script) eval(game.script, "own.js"); on_frame = hook(on, "frame"); on_ready = hook(on, "ready"); on_key = hook(on, "key"); on_size = hook(on, "size"); on_flush = hook(on, "flush"); on_end = hook(on, "end"); on_settle = hook(on, "settle"); if (!on_frame || !on_ready || !on_flush) return false;
  if (opt("SEED")) { char s[700]; eval(fmts(s, sizeof s, "(() => { let a = %d >>> 0; globalThis.__seed = (n) => { a = n; }; Math.random = () => { a |= 0; a = (a + 0x6d2b79f5) | 0; let t = Math.imul(a ^ (a >>> 15), 1 | a); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; }; for (const k of ['sin', 'cos', 'tan', 'atan', 'atan2', 'exp', 'log', 'pow', 'hypot', 'cbrt', 'asin', 'acos']) { const f = Math[k]; Math[k] = (...a) => Math.fround(f(...a)); } })()", atoi(opt("SEED"))), "seed"); }
  if (opt("MUTE")) eval("delete globalThis.AudioContext", "mute"); if (!game.load(on)) return false; call(on_ready, 0, NULL); call(on_flush, 0, NULL); return !faults;
}

// ---- the screen: a square for each canvas on the page ----
static GLuint prog, tex[LAYERS][3]; static int tw[LAYERS][3], th_[LAYERS][3], which; static unsigned tn[LAYERS][3]; static int rows_; static GLint u_box;
static GLuint shader(GLenum k, const char *s) { GLuint i = glCreateShader(k); glShaderSource(i, 1, &s, NULL); glCompileShader(i); GLint ok; glGetShaderiv(i, GL_COMPILE_STATUS, &ok); if (!ok) { char b[400]; glGetShaderInfoLog(i, sizeof b, NULL, b); vlog("%s", b); } return i; }
static bool gl_open(void) {
  prog = glCreateProgram(); glAttachShader(prog, shader(GL_VERTEX_SHADER, "attribute vec2 p; uniform vec4 b; varying vec2 t; void main() { t = p; gl_Position = vec4(b.xy + p * b.zw, 0., 1.); }")); glAttachShader(prog, shader(GL_FRAGMENT_SHADER, "precision mediump float; varying vec2 t; uniform sampler2D s; void main() { gl_FragColor = texture2D(s, t); }")); glBindAttribLocation(prog, 0, "p"); glLinkProgram(prog); GLint ok; glGetProgramiv(prog, GL_LINK_STATUS, &ok); if (!ok) return false; u_box = glGetUniformLocation(prog, "b"); glGenTextures(LAYERS * 3, tex[0]); return true;
}
static void patches(const Shown *o, int l, unsigned from) {      // of a canvas that says where it has changed, only that
  if (!rows_) rows_ = strstr((const char *)glGetString(GL_EXTENSIONS), "GL_EXT_unpack_subimage") ? 1 : -1; int w = o->w[l]; for (unsigned i = from; i != o->patch.n; i++) { const int *r = o->patch.r[i % CV_SPOTS]; if (r[2] <= r[0] || r[3] <= r[1]) continue; if (rows_ > 0) { glPixelStorei(0x0CF2, w); glTexSubImage2D(GL_TEXTURE_2D, 0, r[0], r[1], r[2] - r[0], r[3] - r[1], GL_RGBA, GL_UNSIGNED_BYTE, o->px[l] + (size_t)r[1] * (size_t)w + r[0]); glPixelStorei(0x0CF2, 0); } else glTexSubImage2D(GL_TEXTURE_2D, 0, 0, r[1], w, r[3] - r[1], GL_RGBA, GL_UNSIGNED_BYTE, o->px[l] + (size_t)r[1] * (size_t)w); }
}
bool strong(void) { static signed char is = -1; if (is < 0) is = machine()->gen >= 5 && machine()->ram_mb > 1500; return is; }      // a Pi 5: what its chip and its memory can carry and a Pi 3's cannot is done where this says so, and nowhere else
// the size the game is told: the window's, or a smaller one of the same shape ($VW_LINES=0: as large as it is, whatever the machine)
static int lines_(void) { static int n = -1; if (n < 0) { const char *s = opt("LINES"); long mb = sysconf(_SC_PHYS_PAGES) / 256 * (sysconf(_SC_PAGESIZE) / 1024) / 4; n = s ? atoi(s) : mb > 1500 ? 0 : game.lines; } return n; }
static void size_(int *w, int *h) { win_size(w, h); int n = lines_(); if (n && *h > n) { *w = (*w * n + *h / 2) / *h; *h = n; } }
static void present(void) {
  const Shown *now = cv_newest(); if (!now) return; chip_play();
  int W, H; win_size(&W, &H); glViewport(0, 0, W, H); glDisable(GL_BLEND); glDisable(GL_SCISSOR_TEST); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); glUseProgram(prog); glBindBuffer(GL_ARRAY_BUFFER, 0); static const GLfloat q[] = {0, 0, 1, 0, 0, 1, 1, 1}; glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, q);
  float fw = (float)scrw, fh = (float)scrh; bool other = W != scrw || H != scrh; which = (which + 1) % 3; int i = which; bool under = false;      // (three textures in turn, so that none is written to while the chip still reads it)
  for (int l = 0; l < LAYERS; l++) { const float *s = now->at[l]; int w = now->w[l], h = now->h[l]; const uint32_t *px = now->px[l]; GLuint own = chip_name(now->chip[l], other); if (!px && !own) continue; glBindTexture(GL_TEXTURE_2D, px ? tex[l][i] : own);
    if (!px) { } else if (tw[l][i] != w || th_[l][i] != h) { glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px); tw[l][i] = w; th_[l][i] = h; GLint soft = other || (fabsf(s[3] - (float)w) > .5f && l) ? GL_LINEAR : GL_NEAREST; glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, soft); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, soft); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); } else if (now->patch.id == (int)s[0] && now->patch.id && now->patch.n - tn[l][i] <= CV_SPOTS) patches(now, l, tn[l][i]); else glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px); tn[l][i] = now->patch.id == (int)s[0] ? now->patch.n : 0;
    if (under) { glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA); } under = true; glUniform4f(u_box, s[1] / fw * 2 - 1, 1 - s[2] / fh * 2, s[3] / fw * 2, -s[4] / fh * 2); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); }
  if (under) win_swap();
}
static double js_ms, wait_ms, js_top, wait_top; static int pictures; static double chip_ms; static void afresh(void) { chip_ms = 0; js_ms = wait_ms = js_top = wait_top = 0; pictures = 0; }
static void settle(void) { for (int calm = 0; calm < 2 && on_settle;) { ld_wait(); JSValueRef v = call(on_settle, 0, NULL); calm = v && JSValueToNumber(js, v, NULL) > 0 ? 0 : calm + 1; } }      // (the tests: whatever was asked for is there before the next picture, as in tests/vw_parity.mjs)
static double slow_; static bool chipped; static int chip_of[LAYERS]; static void frame(double t) { double a = work_at = ms(); JSValueRef v = num(t); call(on_frame, 1, &v); double b = ms(); cv_wait(); if (chipped) { cv_show(show); cv_shown(-1); const Shown *o = cv_newest(); for (int l = 0; l < LAYERS; l++) chip_of[l] = o->chip[l]; double z = ms(); chip_play(); if (chipped) glFinish(); chip_ms += ms() - z; } else cv_tick(); double c = ms(); js_ms += b - a; wait_ms += c - b; if (b - a > js_top) js_top = b - a; if (c - a > wait_top) wait_top = c - a; pictures++; if (slow_ > 0 && c - a > slow_) printf("slow %d: script %.1f, drawing %.1f\n", pictures, b - a, c - b); }

// In a window. The drawing goes on beside the script, on its own core. If it is done in good time the picture is shown at once. If not, the next one is begun while it is being finished, and each is
// shown one picture later: a frame then takes as long as the longer of the two, not as long as both.
static struct { int n, late, js[256], cv[256]; double longest, js_most, cv_most, from, put; char worst[80]; int worst_n; } sm;
static void smooth_say(void) {      // how smoothly it ran, for whoever reads the log (every five minutes, and at the end): the script and the drawing have a core each, and a picture's time (16.7 ms) each
  if (sm.n < 600) return; double q[4]; for (int k = 0; k < 4; k++) { const int *h = k < 2 ? sm.js : sm.cv; int s = 0, i = 0, need = k & 1 ? sm.n - sm.n / 20 : sm.n / 2; while (i < 255 && (s += h[i]) < need) i++; q[k] = (i + 1) * .25; } char t[20] = "", mhz[20] = ""; read_line("/sys/class/thermal/thermal_zone0/temp", t, sizeof t); read_line("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq", mhz, sizeof mhz); int lp = low_power();
  vlog("smooth: %.1f minutes, %d pictures, %.1f in 100 late, the longest %.0f ms, begun %.1f ms later for the pad's sake; middle, 1 in 20, most: script %.1f %.1f %.0f, drawing %.1f %.1f %.0f ms; %d MHz, %d degrees%s%s%s", (ms() - sm.from) / 60000, sm.n, 100. * sm.late / sm.n, sm.longest, sm.put / sm.n, q[0], q[1], sm.js_most, q[2], q[3], sm.cv_most, atoi(mhz) / 1000, atoi(t) / 1000, lp == 2 ? ", the power supply is too weak" : lp == 1 ? ", the power supply has been too weak" : "", *sm.worst ? "; roughest in " : "", sm.worst); memset(&sm, 0, sizeof sm);
}
static void smooth(double js_, double cv_) {      // once a picture. Late: it came half a picture's time after its turn or more. What a picture after a long wait takes (another room, a menu's stillness) counts as one
  static double last; static int late, n; double t = ms(), gap = last ? t - last : 16; last = t; if (!sm.n) sm.from = t; sm.n++; int i = (int)(js_ * 4), j = (int)(cv_ * 4); sm.js[i < 0 ? 0 : i > 255 ? 255 : i]++; sm.cv[j < 0 ? 0 : j > 255 ? 255 : j]++; sm.js_most = fmax(sm.js_most, js_); sm.cv_most = fmax(sm.cv_most, cv_); if (gap > sm.longest) sm.longest = gap;
  if (gap > 25) { sm.late++; late++; } if (++n == 300) { if (late > sm.worst_n && game.where) { char *w = chars(eval(game.where, "where")); if (w && *w) { snprintf(sm.worst, sizeof sm.worst, "%.60s (%d in 300)", w, late); sm.worst_n = late; } free(w); } n = late = 0; } if (t - sm.from > 300000) smooth_say();
}
static double patience = 13; static bool live(double t, double put) {      // whether there is a picture to be shown; put: it was begun so much later
  static bool behind; double a = ms(); JSValueRef v = num(t); call(on_frame, 1, &v); double b = ms(); cv_shown(-1); cv_show(show); double left = patience - put - (ms() - a); bool ok = cv_shown(left > 0 ? left : 0), any = ok || behind; behind = !ok; double c = ms(); js_ms += b - a; wait_ms += c - b; if (b - a > js_top) js_top = b - a; if (c - a > wait_top) wait_top = c - a; pictures++; smooth(b - a, worked_ = cv_worked()); return any;
}

// ---- for the tests: a game that is played by lines of text ----
// $VW_CHIP=1: what the graphics chip would draw is drawn by one, or by what stands in for it, though there is no window
static bool chip_alone(void) { PFNEGLGETPLATFORMDISPLAYEXTPROC gpd = (PFNEGLGETPLATFORMDISPLAYEXTPROC)(void *)eglGetProcAddress("eglGetPlatformDisplayEXT"); EGLDisplay d = gpd ? gpd(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, NULL) : EGL_NO_DISPLAY; if (!d || !eglInitialize(d, NULL, NULL)) return false; eglBindAPI(EGL_OPENGL_ES_API); EGLint ca[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_NONE}, n = 0, xa[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE}; EGLConfig c; if (!eglChooseConfig(d, ca, &c, 1, &n) || !n) return false; EGLContext x = eglCreateContext(d, c, EGL_NO_CONTEXT, xa); return x && eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, x) && chip_open(); }
static const uint32_t *layer(int l, int *w, int *h) { static uint8_t *b[LAYERS]; if (!chipped || chip_of[l] < 0) return cv_look((int)show[l * 8], w, h); const Shown *o = cv_newest(); *w = o->w[l]; *h = o->h[l]; free(b[l]); b[l] = malloc((size_t)*w * (size_t)*h * 4); return b[l] && chip_look(chip_of[l], *w, *h, b[l]) ? (const uint32_t *)(void *)b[l] : NULL; }
static bool shot(const char *a) {      // `<file> [layer]`: one canvas as it is; `<file> all`: the screen as it would be seen
  char p[600], o[16] = ""; if (sscanf(a, "%599s %15s", p, o) < 1) return false; cv_wait(); int w = 0, h = 0; const uint32_t *px; FILE *f;
  if (strcmp(o, "all")) { px = layer(atoi(o) % LAYERS, &w, &h); f = px ? fopen(p, "wb") : NULL; if (!f) return false; fprintf(f, "P6\n%d %d\n255\n", w, h); for (int i = 0; i < w * h; i++) fwrite(px + i, 1, 3, f); return !fclose(f); }
  uint8_t *b = calloc((size_t)scrw * (size_t)scrh, 3); if (!b) return false; for (int l = 0; l < LAYERS; l++) { const float *s = show + l * 8; px = l && s[5] == 0 ? NULL : layer(l, &w, &h); if (!px || s[3] < 1 || s[4] < 1) continue;
    for (int y = 0; y < scrh; y++) for (int x = 0; x < scrw; x++) { int u = (int)floorf(((float)x + .5f - s[1]) * (float)w / s[3]), v = (int)floorf(((float)y + .5f - s[2]) * (float)h / s[4]); if (u < 0 || v < 0 || u >= w || v >= h) continue; uint32_t q = px[(size_t)v * (size_t)w + (size_t)u], k = l ? 255 - (q >> 24) : 0; uint8_t *d = b + ((size_t)y * (size_t)scrw + (size_t)x) * 3; for (int c = 0; c < 3; c++) { uint32_t e = (q >> (c * 8) & 255) + d[c] * k / 255; d[c] = (uint8_t)(e > 255 ? 255 : e); } } }
  f = fopen(p, "wb"); if (f) { fprintf(f, "P6\n%d %d\n255\n", scrw, scrh); fwrite(b, 3, (size_t)scrw * (size_t)scrh, f); fclose(f); } free(b); return f != NULL;
}
static int own_;
static bool own_word(const char *l, const char *a, double *t, long *frames) {      // the shelf's words for what `drive` does by its own
  static const char *const B[] = {"a", "b", "x", "y", "leftshoulder", "rightshoulder", "lt", "rt", "back", "start", "leftstick", "rightstick", "dpup", "dpdown", "dpleft", "dpright", "guide"}, *const X[] = {"lx", "ly", "rx", "ry"}; int i, v; char k[40];
  if (!strcmp(l, "pads")) { for (i = 0; i < atoi(a) && i < 4; i++) pads[i * 22] = 1; return true; } if (!strcmp(l, "gone")) { i = atoi(a); if (i >= 0 && i < 4) memset(pads + i * 22, 0, 22 * sizeof *pads); return true; }
  if (!strcmp(l, "pad") && sscanf(a, "%d %39s %d", &i, k, &v) == 3 && i >= 0 && i < 4) { for (int b = 0; b < 17; b++) if (!strcmp(B[b], k)) pads[i * 22 + 5 + b] = b == 6 || b == 7 ? (float)v / 32767 : (float)v; for (int x = 0; x < 4; x++) if (!strcmp(X[x], k)) pads[i * 22 + 1 + x] = (float)v / 32767; return true; }
  if (!strcmp(l, "wait")) { if (own_ == 2) for (i = atoi(a); i > 0; i--) { settle(); virt = *t += 1000. / 60; frame(*t); static int16_t o[832 * 2]; static int left; left += SY_RATE / 60; v = left / 64 * 64; left -= v; sy_render(o, v); ++*frames; } return true; }
  if (!strcmp(l, "shot")) { char p[620]; snprintf(p, sizeof p, "%s all", a); puts(shot(p) ? "ok" : "no"); return true; }
  if (!strcmp(l, "state")) { int n = 0; for (i = 0; i < 4; i++) n += pads[i * 22] > 0; printf("state pics=%ld ms=%ld w=%d h=%d gl=0 pads=%d\n", *frames, (long)*t, scrw, scrh, n); return true; }
  return false;
}
static void drive(void) {
  static char l[20000]; double t = 0; FILE *wav = NULL; long frames = 0; setvbuf(stdout, NULL, _IOLBF, 0); printf("ready %d\n", faults);
  if (own_) setvbuf(stdin, NULL, _IONBF, 0);      // (tests/shelf_games.py speaks to it as to every game of the shelf: shelf/own.c has the words)
  while (!over) { if (own_ == 1) { struct pollfd p = {.fd = 0, .events = POLLIN}; if (poll(&p, 1, 4) <= 0) { double now = ms(); static double was; if (!was) was = now; if (now - was >= 1000. / 60) { t += now - was; was = now; virt = t; settle(); frame(t); frames++; } continue; } }
    if (!fgets(l, sizeof l, stdin)) break; trim(l); char *a = strchr(l, ' '); if (a) *a++ = 0; else a = l + strlen(l); if (own_ && own_word(l, a, &t, &frames)) continue;
    if (!strcmp(l, "frames")) { for (int i = atoi(a); i > 0; i--) { settle(); t += 1000. / 60; virt = t; frame(t); static int16_t o[832 * 2]; static int left; left += SY_RATE / 60; int n = left / 64 * 64; left -= n; sy_render(o, n); if (wav) fwrite(o, 4, (size_t)n, wav); frames++; } printf("ok %ld\n", frames); }
    else if (!strcmp(l, "key")) { char k[40]; int d; if (sscanf(a, "%39s %d", k, &d) == 2) { JSStringRef s = JSStringCreateWithUTF8CString(k); JSValueRef v[2] = {JSValueMakeString(js, s), JSValueMakeBoolean(js, d)}; JSStringRelease(s); call(on_key, 2, v); } puts("ok"); }
    else if (!strcmp(l, "pad")) { int i, b; float v; if (sscanf(a, "%d %d %f", &i, &b, &v) == 3 && i >= 0 && i < 4 && b >= -5 && b < 17) { pads[i * 22] = 1; pads[i * 22 + 5 + b] = v; } puts("ok"); }      // a button by its number; -4 to -1 are the sticks; -5 takes the pad away with 0
    else if (!strcmp(l, "eval")) { double z = work_at = ms(); JSValueRef v = eval(a, "eval"); if (slow_ > 0) printf("eval %.1f\n", ms() - z); JSStringRef s = v ? JSValueCreateJSONString(js, v, 0, NULL) : NULL; if (s) { size_t n = JSStringGetMaximumUTF8CStringSize(s); char *c = malloc(n); JSStringGetUTF8CString(s, c, n); puts(c); free(c); JSStringRelease(s); } else puts("undefined"); call(on_flush, 0, NULL); cv_wait(); }
    else if (!strcmp(l, "shot")) puts(shot(a) ? "ok" : "no");
    else if (!strcmp(l, "hash")) { uint64_t x = 1469598103934665603ull; cv_wait(); for (int k = 0; k < LAYERS; k++) { int w = 0, h = 0; const uint32_t *p = k && show[k * 8 + 5] == 0 ? NULL : cv_look((int)show[k * 8], &w, &h); for (int i = 0; p && i < w * h; i++) x = (x ^ (p[i] & 0xffffff)) * 1099511628211ull; } printf("%016llx\n", (unsigned long long)x); }
    else if (!strcmp(l, "wav")) { if (wav) fclose(wav); wav = *a ? fopen(a, "wb") : NULL; puts("ok"); }      // (s16le, stereo, 48000, no header)
    else if (!strcmp(l, "prof")) {      // prof: the script's time is watched from here on; prof <file>: what was seen goes there (tools/prof.mjs reads it)
      JSContextGroupRef g = JSContextGetGroup(js); if (!*a) { bool (*on)(JSContextGroupRef) = (bool (*)(JSContextGroupRef))dlsym(RTLD_DEFAULT, "JSContextGroupEnableSamplingProfiler"); puts(on && on(g) ? "ok" : "no"); }
      else { JSStringRef (*take)(JSContextGroupRef) = (JSStringRef (*)(JSContextGroupRef))dlsym(RTLD_DEFAULT, "JSContextGroupTakeSamplesFromSamplingProfiler"); JSStringRef s = take ? take(g) : NULL; FILE *f = s ? fopen(a, "w") : NULL; if (f) { size_t z = JSStringGetMaximumUTF8CStringSize(s); char *b = malloc(z); if (b) { JSStringGetUTF8CString(s, b, z); fputs(b, f); free(b); } fclose(f); } if (s) JSStringRelease(s); puts(f ? "ok" : "no"); } }
    else if (!strcmp(l, "toll")) { cv_toll(pictures); afresh(); puts("ok"); }
    else if (!strcmp(l, "held")) { JSObjectRef (*use)(JSContextRef) = (JSObjectRef (*)(JSContextRef))(uintptr_t)dlsym(RTLD_DEFAULT, "JSGetMemoryUsageStatistics"); if (use) { JSStringRef s = JSValueCreateJSONString(js, use(js), 0, NULL); char c[600]; if (s) { JSStringGetUTF8CString(s, c, sizeof c); printf("script: %s\n", c); JSStringRelease(s); } } struct mallinfo2 m = mallinfo2(); printf("malloc: %.1f MB in use, %.1f MB of large blocks\n", (double)m.uordblks / 1e6, (double)m.hblkhd / 1e6); cv_list(*a ? atoi(a) : 40); } else if (!strcmp(l, "gc")) JSSynchronousGarbageCollectForDebugging(js); else if (!strcmp(l, "time")) { printf("%d pictures, script %.2f ms (most %.1f), drawing after it %.2f ms (the chip, or what stands in for it, %.2f of them), both at most %.1f; canvases %.1f MB, %d faults\n", pictures, js_ms / fmax(pictures, 1), js_top, wait_ms / fmax(pictures, 1), chip_ms / fmax(pictures, 1), wait_top, (double)cv_bytes() / 1e6, faults); afresh(); }
    else if (!strcmp(l, "slow")) { sscanf(a, "%lf %lf", &slow_, &pace_); puts("ok"); }      // slow <ms> [times]: from here on every picture that takes longer is told of: its number, the script's time, the drawing's after it. And the clock goes on inside a picture, so many times as fast as here: what the game does only while there is time stops where it would on a slower machine
    else if (!strcmp(l, "race")) { double w0 = ms(); int n = 0, got = 0; sscanf(a, "%d %lf", &n, &patience); for (int i = 0; i < n; i++) { t += 1000. / 60; virt = t; got += live(t, 0); } cv_wait(); smooth_say(); printf("%d pictures as fast as they come: %.2f ms each, %d shown\n", n, (ms() - w0) / fmax(n, 1), got); afresh(); }
    else if (!strcmp(l, "seen")) { bool no = blank(); if (no) { faults++; vlog("FAULT nothing is to be seen"); } puts(no ? "no" : "ok"); }      // (a game that draws nothing has not started, whatever else it says)
    else if (!strcmp(l, "quit")) break; else puts("what?"); }
  if (wav) fclose(wav);
}

int main(void) {
  (void)strong(); const char *e = getenv(game.env), *x = getenv("XDG_DATA_HOME"), *h = getenv("HOME"); if (e && *e) snprintf(dir_, sizeof dir_, "%s", e); else { char p[420]; snprintf(dir_, sizeof dir_, "%s/../%s", dir_share(), game.id); if (access(fmts(p, sizeof p, "%s/%s", dir_, game.probe), R_OK)) snprintf(dir_, sizeof dir_, "/usr/share/%s", game.id); }
  // a newer version than the card's own, fetched when it was asked for (src/web.c, renew): only what differs lies there, and it is good for the very version it was made over ("none": a card without the game, that has it all from there)
  { char p[420], q[420]; Kv o = {0}, v = {0}; const char *u = opt("OVER"); if (u) snprintf(over_, sizeof over_, "%s", u); else if (!e || !*e) { fmts(over_, sizeof over_, "%s/games/%s/current", dir_data(), game.id); if (!kv_load(&o, fmts(p, sizeof p, "%s/version", over_)) || (kv_load(&v, fmts(q, sizeof q, "%s/version", dir_)), strcmp(kv_get(&o, "over", "-"), kv_get(&v, "commit", "none"))) || access(fmts(p, sizeof p, "%s/%s", over_, game.probe), R_OK)) *over_ = 0; else vlog("version %.10s", kv_get(&o, "commit", "")); } kv_free(&o); kv_free(&v); }
  if (x && *x) fmts(keep_, sizeof keep_, "%s/%s/save.json", x, game.id); else fmts(keep_, sizeof keep_, "%s/.local/share/%s/save.json", h && *h ? h : "/tmp", game.id); mkparent(keep_);
  struct sigaction sa = {.sa_handler = on_term}; sigaction(SIGTERM, &sa, NULL); sigaction(SIGINT, &sa, NULL); signal(SIGPIPE, SIG_IGN); own_ = getenv("OWN_DRIVE") ? atoi(getenv("OWN_DRIVE")) : 0; drive_ = own_ || opt("DRIVE") != NULL; double t0 = ms(); if (lines_()) { setenv("JSC_forceRAMSize", "268435456", 0);      // (the engine lets its rubbish lie until a share of the machine is full of it: 110 MB less, for a tenth more work)
    // Its compilers took 100 MB and more for one function of a thousand lines that builds a castle and is run once (docs/VELSCOUR.md): what is that long is left to the first compiler, and the later two have a thread each. Places open sooner for it
    setenv("JSC_maximumOptimizationCandidateBytecodeCost", "8000", 0); setenv("JSC_numberOfDFGCompilerThreads", "1", 0); setenv("JSC_numberOfFTLCompilerThreads", "1", 0); }
  if (game.chip) { mallopt(M_MMAP_THRESHOLD, 192 << 10); mallopt(M_TRIM_THRESHOLD, 1 << 20); mallopt(M_ARENA_MAX, 2); }      // (hundreds of MB of pictures come and go: what is let go goes back to the system at once)
  if (!cv_open() || !ld_open() || !mu_open(!drive_)) return 1; k_on = !pthread_create(&k_th, NULL, keeper, NULL); int code = 0;
  if (lines_()) { char p[700]; ld_rough(file_("coarse", p, sizeof p)); } if (drive_) { if (lines_()) { scrw = 1920 * lines_() / 1080; scrh = lines_(); } if (opt("CHIP") && !(chipped = chip_alone())) vlog("no chip"); sy_open(false); if (!begin()) code = 1; else drive(); if (faults) code = 1; }
  else { win_name = game.title; win_key = key; if (!win_open(false) || !gl_open()) return 1; if (game.chip) chip_open(); size_(&scrw, &scrh); sy_open(true); if (!begin()) code = 1; vlog("ready after %d ms", (int)(ms() - t0));
    nw = inotify_init1(IN_NONBLOCK | IN_CLOEXEC); if (nw >= 0) inotify_add_watch(nw, "/dev/input", IN_CREATE | IN_ATTRIB); look(); bool stats = opt("STATS"), first = true, evenly = opt("BEAT") ? atoi(opt("BEAT")) != 0 : true, sooner = opt("LATE") ? atoi(opt("LATE")) != 0 : !game.chip || strong(); double put = 0;      // (where the chip draws the game it is not known here how long it takes: only where it has time to spare)
    int W = scrw, H = scrh;
    while (!over && !code) { if (!win_pump()) break; if (!win_ready()) { struct pollfd p = {.fd = win_fd(), .events = POLLIN}; if (poll(&p, 1, 250) < 0 && errno != EINTR) break; continue; }
      double word = ms(); if (put > .2) { struct timespec z = {0, (long)(put * 1e6)}; nanosleep(&z, NULL); } else put = 0; pad_poll(); int w, h2; size_(&w, &h2); if ((w != W || h2 != H) && on_size) { W = scrw = w; H = scrh = h2; JSValueRef a[2] = {num(w), num(h2)}; call(on_size, 2, a); } bool any = live(evenly ? pc_beat(word - t0) : word - t0, put); if (!any && !first) continue; if (!any) cv_shown(-1); present(); { double end = ms(); static double was; double w = pc_late(end - word - put, was ? word - was : 16); was = word; sm.put += put; put = sooner ? w : 0; }
      if (first) { first = false; tell_console("shown"); if (game.shown) game.shown(); vlog("the first picture after %d ms", (int)(ms() - t0)); afresh(); } if (refused) { static int n; if (++n == 240 && blank()) { vlog("FAULT it has not started: nothing is to be seen"); code = 1; } if (n > 240) refused = 0; } if (stats && pictures == 300) { vlog("script %.2f ms (most %.1f), drawing after it %.2f ms, both at most %.1f; canvases %.1f MB", js_ms / 300, js_top, wait_ms / 300, wait_top, (double)cv_bytes() / 1e6); afresh(); } } smooth_say(); if (on_end) call(on_end, 0, NULL); if (game.end) eval(game.end, "end"); }
  if (k_on) { pthread_mutex_lock(&k_mu); k_end = true; pthread_cond_signal(&k_go); pthread_mutex_unlock(&k_mu); pthread_join(k_th, NULL); } sy_close(); cv_close(); if (!drive_) win_close(); if (code && !drive_ && *over_ && !opt("OVER")) { char k[60]; vlog("the newer version does not start: the card's own is played"); setenv(fmts(k, sizeof k, "%s_OVER", game.env), "", 1); over = 2; }
  if (over == 2 && !drive_) { char *v[] = {(char *)(uintptr_t)game.id, NULL}; execv("/proc/self/exe", v); } _exit(code);      // (the engine is not taken apart: that takes longer than all of the above)
}
