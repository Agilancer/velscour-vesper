// What Jump World Jamie has of its own in the player (games/page/): three of its innermost loops, handed over by tools/jwj_pack.py, and its map, painted when the card is
// built (tools/jwj_bake.py) and read while the title stands.
#define _GNU_SOURCE
#include "../page/page.h"
#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static FN(h_light) { UN;      // one light into the sum of all: buf, its width, x0, x1, y0, y1, and where, how far and how strong
  int w = (int)ARG(1), x0 = (int)ARG(2), x1 = (int)ARG(3), y0 = (int)ARG(4), y1 = (int)ARG(5); float lx = (float)ARG(6), ly = (float)ARG(7), r = (float)ARG(8), s = (float)ARG(9), k = 1.8f / r; if (r <= 0 || x1 < x0 || y1 < y0) return none(); float *b = bytes(c, a[0], (size_t)(y1 + 1) * (size_t)w * 4); if (!b) return none();
  for (int y = y0; y <= y1; y++) { float dy = (float)y + .5f - ly, h2 = r * r - dy * dy; if (h2 <= 0) continue; float h = sqrtf(h2); int l = (int)floorf(lx - h - .5f), e = (int)ceilf(lx + h - .5f); l = l < x0 ? x0 : l; e = e > x1 ? x1 : e; float *q = b + (size_t)y * (size_t)w; for (int x = l; x <= e; x++) { float dx = (float)x + .5f - lx, v = 1.8f - sqrtf(dx * dx + dy * dy) * k; v = v < 0 ? 0 : v > 1 ? 1 : v; q[x] = 1 - (1 - q[x]) * (1 - s * v); } } return none(); }
static FN(h_dark) { UN;      // the sum as four shades of dark, one in the grain of the other
  int w = (int)ARG(2), h = (int)ARG(3), bx = (int)ARG(4), by = (int)ARG(5); uint32_t A[5]; for (int i = 0; i < 4; i++) A[i] = (uint32_t)ARG(6 + i); A[4] = A[3]; const float *b = bytes(c, a[0], (size_t)w * (size_t)h * 4); uint32_t *o = bytes(c, a[1], (size_t)w * (size_t)h * 4); if (!b || !o) return none();
  static const float B[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5}; for (int y = 0; y < h; y++) { float T[4]; for (int i = 0; i < 4; i++) T[i] = 1 - (B[((y + by) & 3) * 4 + ((i + bx) & 3)] + .5f) / 16; const float *q = b + (size_t)y * (size_t)w; uint32_t *p = o + (size_t)y * (size_t)w; for (int x = 0; x < w; x++) { float v = (1 - q[x]) * 3; int k = (int)v; k += v - (float)k > 1 - T[x & 3]; p[x] = A[k & 7 ? k > 4 ? 4 : k : 0]; } } return none(); }
static uint8_t *map_; static size_t map_n; static pthread_t map_th; static bool map_on; static char map_p[400];
static void *map_read(void *u) { (void)u; size_t n; char *f = read_all(map_p, &n); int w, h; if (f) { map_ = ld_png((uint8_t *)f, n, &w, &h, 1); map_n = map_ ? (size_t)w * (size_t)h : 0; free(f); } if (!map_) vlog("the map cannot be read"); return NULL; }
static void map_start(void) { static bool did; if (!did && *map_p) { did = true; map_on = !pthread_create(&map_th, NULL, map_read, NULL); if (!map_on) map_read(NULL); } }      // (a third of a second of unpacking: it is done while the title stands)
static void map_done(void) { map_start(); if (map_on) { pthread_join(map_th, NULL); map_on = false; } }
static FN(h_map) { UN; map_done(); return buffer(map_, map_n); }
static FN(h_mapinfo) { UN; char p[400]; fmts(p, sizeof p, "%s", map_p); char *e = strrchr(p, '.'); if (e) memcpy(e, ".json", 6); char *s = read_all(p, NULL); JSStringRef t = JSStringCreateWithUTF8CString(s ? s : "{}"); JSValueRef v = JSValueMakeString(c, t); JSStringRelease(t); free(s); return v; }
static FN(h_spread) { UN; map_done(); size_t w = (size_t)ARG(2), h = (size_t)ARG(3), l = (size_t)ARG(1); const uint32_t *p = bytes(c, a[4], 4); size_t np = JSObjectGetTypedArrayLength(c, JSValueToObject(c, a[4], NULL), NULL); uint32_t *o = malloc(w * h * 4); if (p && o && map_n >= (l + 1) * w * h) { const uint8_t *s = map_ + l * w * h; for (size_t i = 0; i < w * h; i++) o[i] = s[i] < np ? p[s[i]] : 0; cv_wait(); cv_make((int)ARG(0), (int)w, (int)h, (const uint8_t *)o); } free(o); return none(); }
static FN(h_water) { UN; map_done(); int x0 = (int)ARG(1), y0 = (int)ARG(2), w = (int)ARG(3), h = (int)ARG(4); const uint32_t *p = bytes(c, a[5], 4); size_t np = JSObjectGetTypedArrayLength(c, JSValueToObject(c, a[5], NULL), NULL), l = (size_t)ARG(0) * (size_t)w * (size_t)h; uint32_t *o = bytes(c, a[6], 128 * 128 * 4); if (!p || !o || map_n < l + (size_t)w * (size_t)h) return none();
  memset(o, 0, 128 * 128 * 4); for (int y = 0; y < 128 && y0 + y < h; y++) { const uint8_t *s = map_ + l + (size_t)(y0 + y) * (size_t)w + (size_t)x0; for (int x = 0; x < 128 && x0 + x < w; x++) if (s[x] && s[x] < np) o[y * 128 + x] = p[s[x]]; } return none(); }
static FN(h_dump) { UN; FILE *o_ = fopen(getenv("JWJ_DUMP"), "wb"); JSObjectRef o = JSValueToObject(c, a[0], NULL); size_t k = JSObjectGetTypedArrayByteLength(c, o, NULL); if (o_) { fwrite(bytes(c, a[0], k), 1, k, o_); fclose(o_); } return none(); }
static const Hook hooks[] = {{"light", h_light}, {"dark", h_dark}, {"map", h_map}, {"mapinfo", h_mapinfo}, {"spread", h_spread}, {"water", h_water}, {"dump", h_dump}, {NULL, NULL}};
static void start(JSObjectRef h) { fmts(map_p, sizeof map_p, "%s/map.png", dir_); if (access(map_p, R_OK)) *map_p = 0; set(h, "baked", JSValueMakeBoolean(js, *map_p)); if (!getenv("JWJ_DUMP")) set(h, "dump", none()); }
static bool load(JSObjectRef on) {      // its files, one after the other
  char p[700], *l = read_all(fmts(p, sizeof p, "%s/order", dir_), NULL), *sv = NULL; int n = 0; if (!l) { vlog("the game is not in %s", dir_); return false; } JSObjectRef flush = hook(on, "flush"); if (!flush) return false; const char *q = getenv("JWJ_QUICK"); JSObjectRef quick = q && *q == '0' ? NULL : hook(JSContextGetGlobalObject(js), "__quick");      // (JWJ_QUICK=0: the scripts as they are packed)
  for (char *f = strtok_r(l, "\n", &sv); f; f = strtok_r(NULL, "\n", &sv)) { char *t = read_all(fmts(p, sizeof p, "%s/%s", dir_, f), NULL); if (!t) { vlog("%s is missing", f); free(l); return false; } JSStringRef u = JSStringCreateWithUTF8CString(t); if (quick) { JSStringRef nm = JSStringCreateWithUTF8CString(f); JSValueRef v[2] = {JSValueMakeString(js, nm), JSValueMakeString(js, u)}, r = call(quick, 2, v); JSStringRelease(nm); if (r && JSValueIsString(js, r)) { JSStringRelease(u); u = JSValueToStringCopy(js, r, NULL); } } evals(u, f); free(t); call(flush, 0, NULL); n++; } free(l); return n > 0;
}
extern const char game_js[];
const Game game = {.id = "jwj", .env = "JWJ", .title = "Jump World Jamie", .probe = "order", .script = game_js, .end = "if (globalThis.J && J.writeSave) J.writeSave()", .hooks = hooks, .start = start, .load = load, .shown = map_start};
