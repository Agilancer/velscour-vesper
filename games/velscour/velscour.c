// What Velscour has of its own in the player (games/page/): its fonts, and how wide a word is in them. The page it finds itself in is a fuller one (ctx.js, css.js, dom.js, ... beside this file; docs/VELSCOUR.md).
#define _GNU_SOURCE
#include "../page/canvas.h"
#include <stdlib.h>
#include <string.h>
#include <webp/decode.h>
static const struct { const char *family; int weight; const char *file; } FONT[] = {{"sans", 400, "sans400"}, {"sans", 700, "sans700"}, {"cinzel", 500, "cinzel500"}, {"cinzel", 700, "cinzel700"}, {"cinzel", 900, "cinzel900"}, {"serif", 400, "serif400"}, {"serif", 700, "serif700"}, {"mono", 400, "signs"}};      // (the last one has the signs and arrows that the others have not)
enum { NF = sizeof FONT / sizeof *FONT };
static int points(const char *s, uint32_t *o, int most) { int n = 0; const unsigned char *p = (const unsigned char *)s; while (*p && n < most) { uint32_t c = *p++; int k = c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : c >= 0xc0 ? 1 : 0; if (k) c &= 0x3fu >> k; while (k-- && (*p & 0xc0) == 0x80) c = c << 6 | (*p++ & 0x3f); o[n++] = c; } return n; }
static FN(h_wide) { UN; char *s = chars(a[2]); if (!s) return num(0); size_t l = strlen(s) + 1; uint32_t *u = malloc(l * 4); double w = u ? tx_wide((int)ARG(0), u, points(s, u, (int)l), (float)ARG(1), n > 3 ? (float)ARG(3) : 0) : 0; free(u); free(s); return num(w); }
static FN(h_metrics) { UN; float up, down, gap; tx_metrics((int)ARG(0), &up, &down, &gap); JSValueRef r[5] = {num(up), num(down), num(tx_em((int)ARG(0))), num(tx_x((int)ARG(0))), num(gap)}; return JSObjectMakeArray(c, 5, r, NULL); }
static const Hook hooks[] = {{"wide", h_wide}, {"metrics", h_metrics}, {NULL, NULL}};
static uint8_t *webp(const uint8_t *f, size_t n, int *w, int *h) {      // (nearly all its pictures are WebP)
  if (n < 16 || memcmp(f, "RIFF", 4) || !WebPGetInfo(f, n, w, h) || *w > 16383 || *h > 16383) return NULL; size_t z = (size_t)*w * (size_t)*h * 4; uint8_t *o = malloc(z); if (o && !WebPDecodeRGBAInto(f, n, o, z, *w * 4)) { free(o); return NULL; } return o;
}
static uint32_t *webp_low(const uint8_t *f, size_t n, int *w, int *h) {
  WebPDecoderConfig k; if (n < 16 || memcmp(f, "RIFF", 4) || !WebPInitDecoderConfig(&k) || WebPGetFeatures(f, n, &k.input) != VP8_STATUS_OK) return NULL; *w = k.input.width; *h = k.input.height; int W = dn(*w, 1), H = dn(*h, 1); uint32_t *o = malloc((size_t)W * (size_t)H * 4); if (!o) return NULL;
  k.options.use_scaling = 1; k.options.scaled_width = W; k.options.scaled_height = H; k.output.colorspace = MODE_rgbA; k.output.is_external_memory = 1; k.output.u.RGBA.rgba = (uint8_t *)o; k.output.u.RGBA.stride = W * 4; k.output.u.RGBA.size = (size_t)W * (size_t)H * 4; if (WebPDecode(f, n, &k) != VP8_STATUS_OK) { free(o); return NULL; } return o;
}
static bool webp_size(const uint8_t *f, size_t n, int *w, int *h) { return n >= 30 && !memcmp(f, "RIFF", 4) && WebPGetInfo(f, n, w, h); }
static void start(JSObjectRef h) {
  ld_other = webp; ld_size = webp_size; ld_low = webp_low;
  JSValueRef l[NF]; for (int i = 0; i < NF; i++) { char p[700], f[60]; if (!tx_font(i, file_(fmts(f, sizeof f, "fonts/%s.ttf", FONT[i].file), p, sizeof p))) faults++; JSStringRef s = JSStringCreateWithUTF8CString(FONT[i].family); JSValueRef v[3] = {JSValueMakeString(js, s), num(FONT[i].weight), JSValueMakeBoolean(js, false)}; JSStringRelease(s); l[i] = JSObjectMakeArray(js, 3, v, NULL); } set(h, "fonts", JSObjectMakeArray(js, NF, l, NULL));
}
static bool load(JSObjectRef on) { (void)on; char p[700], *t = read_all(file_("game.js", p, sizeof p), NULL); if (!t) { vlog("the game is not in %s", dir_); return false; } int was = faults; eval(t, "game.js"); free(t); return faults == was; }
const Game game = {.id = "velscour", .env = "VS", .title = "Velscour", .probe = "game.js", .hooks = hooks, .start = start, .load = load, .chip = true, .lines = 720, .ahead = 12};
