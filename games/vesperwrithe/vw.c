// What Vesperwrithe has of its own in the player (games/page/): its scripts are one file (system/bin/vesperwrithe-build puts it together from the repository's), and its
// doors are drawn here, as three.js would.
#define _GNU_SOURCE
#include "../page/canvas.h"
#include <math.h>
#include <mpg123.h>
#include <stdlib.h>
#include <string.h>
// A door on its hinge. The script says what is to be drawn (h_slab) and gets a number; the drawing's thread draws it when the order with that number comes to its turn (slab), by when the pictures on it are done.
typedef struct { int w, h, np, ng; float mx, my, k, eye, back, co, si; float *pos, *uv; int32_t *g; } Slab; static Slab *slabs[64];
static FN(h_slab) { UN;      // the canvas's width and height; where on it the middle of the view lies (x, y); how long one is, one away; where the eye stands; where the hinge stands and how far it is turned; corners, places on their pictures, [first, how many, picture] each
  size_t np = n < 11 ? 0 : JSObjectGetTypedArrayLength(c, JSValueToObject(c, a[8], NULL), NULL) / 3, ng = n < 11 ? 0 : JSObjectGetTypedArrayLength(c, JSValueToObject(c, a[10], NULL), NULL) / 3; if (!np || !ng || np > 65536 || ng > 256) return num(0); const float *pos = bytes(c, a[8], np * 12), *uv = bytes(c, a[9], np * 8); const int32_t *g = bytes(c, a[10], ng * 12); int k = 1; while (k < 64 && __atomic_load_n(&slabs[k], __ATOMIC_ACQUIRE)) k++;
  Slab *s = pos && uv && g && k < 64 ? malloc(sizeof *s + np * 20 + ng * 12) : NULL; if (!s) return num(0); *s = (Slab){(int)ARG(0), (int)ARG(1), (int)np, (int)ng, (float)ARG(2), (float)ARG(3), (float)ARG(4), (float)ARG(5), (float)ARG(6), cosf((float)ARG(7)), sinf((float)ARG(7)), (float *)(s + 1), NULL, NULL}; s->uv = s->pos + np * 3; s->g = (int32_t *)(s->uv + np * 2); memcpy(s->pos, pos, np * 12); memcpy(s->uv, uv, np * 8); memcpy(s->g, g, ng * 12); __atomic_store_n(&slabs[k], s, __ATOMIC_RELEASE); return num(k);
}
static void slab(int id, int job) {
  Slab *s = job > 0 && job < 64 ? __atomic_load_n(&slabs[job], __ATOMIC_ACQUIRE) : NULL; if (!s) return; int w = s->w, h = s->h; size_t np = (size_t)s->np, ng = (size_t)s->ng; float mx = s->mx, my = s->my, k = s->k, eye = s->eye, back = s->back, co = s->co, si = s->si; const float *pos = s->pos, *uv = s->uv; const int32_t *g = s->g;
  size_t dots = (size_t)w * (size_t)h; uint32_t *px = w > 0 && h > 0 && w <= 1024 && h <= 1024 ? calloc(dots, 4) : NULL; float *near_ = px ? calloc(dots, 4) : NULL; if (!near_) { free(px); goto out; }
  for (; ng--; g += 3) { int tw, th; const uint32_t *t = cv_look(g[2], &tw, &th); if (!t) continue;
    for (size_t i = (size_t)g[0]; i + 2 < (size_t)(g[0] + g[1]) && i + 2 < np; i += 3) { float X[3], Y[3], Q[3], U[3], V[3]; bool seen = true; for (int j = 0; j < 3; j++) { const float *p = pos + (i + (size_t)j) * 3, *q = uv + (i + (size_t)j) * 2; float d = eye - (p[2] * co - p[0] * si + back); if (d < 8) { seen = false; break; } Q[j] = 1 / d; X[j] = mx + (p[0] * co + p[2] * si) * k * Q[j]; Y[j] = my - p[1] * k * Q[j]; U[j] = q[0] * (float)tw * Q[j]; V[j] = (1 - q[1]) * (float)th * Q[j]; }
      float area = seen ? (X[1] - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (Y[1] - Y[0]) : 0; if (fabsf(area) < 1e-6f) continue;
      int x0 = (int)floorf(fmaxf(0, fminf(X[0], fminf(X[1], X[2])))), x1 = (int)ceilf(fminf((float)w, fmaxf(X[0], fmaxf(X[1], X[2])))), y0 = (int)floorf(fmaxf(0, fminf(Y[0], fminf(Y[1], Y[2])))), y1 = (int)ceilf(fminf((float)h, fmaxf(Y[0], fmaxf(Y[1], Y[2]))));
      for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) { float cx = (float)x + .5f, cy = (float)y + .5f, W[3]; bool in = true; for (int j = 0; j < 3 && in; j++) { int m = (j + 1) % 3, l = (j + 2) % 3; float ex = X[l] - X[m], ey = Y[l] - Y[m]; W[j] = (ex * (cy - Y[m]) - ey * (cx - X[m])) / area; if (area < 0) { ex = -ex; ey = -ey; } in = W[j] > 0 || (W[j] == 0 && (ey < 0 || (ey == 0 && ex > 0))); } if (!in) continue;
          float q = W[0] * Q[0] + W[1] * Q[1] + W[2] * Q[2]; size_t o = (size_t)y * (size_t)w + (size_t)x; if (q < near_[o]) continue; int u = (int)((W[0] * U[0] + W[1] * U[1] + W[2] * U[2]) / q), v = (int)((W[0] * V[0] + W[1] * V[1] + W[2] * V[2]) / q); u = u < 0 ? 0 : u >= tw ? tw - 1 : u; v = v < 0 ? 0 : v >= th ? th - 1 : v; uint32_t d = t[(size_t)v * (size_t)tw + (size_t)u]; if (d >> 24 < 128) continue; px[o] = d; near_[o] = q; } } }
  cv_make(id, w, h, (const uint8_t *)px); free(px); free(near_); out: __atomic_store_n(&slabs[job], NULL, __ATOMIC_RELEASE); free(s);
}
// Pictures in other colours. The game makes them dot by dot out of what it reads back from a canvas (twoTone in its src/assets.js, tintedZombies in src/enemies.js, lift in src/moon.js): 1.5 million dots for a sheet of foes, a quarter
// of a second on a Pi 3 the moment a room is entered or a foe is hit for the first time. Here the canvas holds the picture already, and the drawing's threads change its colours where it lies. Dot for dot what the scripts would make:
// what has some alpha is taken apart and put together again just as getImageData and putImageData do (cv_read, put).
typedef struct { int kind, n; double cut; uint32_t v[]; } Dye; enum { TONES = 1, TABLE, NIGHT, DYES = 1024 }; static Dye *dyes[DYES];      // TONES: light, dark; by `cut`. TABLE: from, to (0xbbggrr) each. NIGHT: rungs up, the colour below it, how many rows of that, paler ones
static FN(h_dye) { UN;      // kind, cut, an Int32Array -> its number, from 64 on
  size_t m = n < 3 ? 0 : JSObjectGetTypedArrayLength(c, JSValueToObject(c, a[2], NULL), NULL); const uint32_t *v = m && m < 4096 ? bytes(c, a[2], m * 4) : NULL; int k = 1; while (k < DYES && __atomic_load_n(&dyes[k], __ATOMIC_ACQUIRE)) k++; Dye *d = v && k < DYES ? malloc(sizeof *d + m * 4) : NULL; if (!d) { vlog("a picture that keeps its colours"); return num(0); }
  *d = (Dye){.kind = (int)ARG(0), .n = (int)m, .cut = ARG(1)}; memcpy(d->v, v, m * 4); __atomic_store_n(&dyes[k], d, __ATOMIC_RELEASE); return num(k + 64);
}
static inline uint32_t apart(uint32_t p) { uint32_t a = p >> 24, r = a << 24; if (a == 255) return p; for (int k = 0; k < 24; k += 8) r |= ((p >> k & 255) * 255 + a / 2) / a << k; return r; }
static inline uint32_t together(uint32_t v, uint32_t a) { return a == 255 ? v | 0xff000000 : (mulp(v | 0xff000000, a) & 0xffffff) | a << 24; }
static double luma(uint32_t c) { return (c & 255) * .299 + (c >> 8 & 255) * .587 + (c >> 16 & 255) * .114; }
typedef struct { uint32_t *px; int w, h; const Dye *d; uint32_t from[256], to[256]; int n; uint32_t key[1024], val[1024]; } Vat; enum { BY = 16 };      // (sixteen rows at a time)
static void tones(int b, void *u) { const Vat *q = u; const Dye *d = q->d; uint32_t last = 0, lv = 0; for (size_t i = (size_t)b * BY * (size_t)q->w, e = (size_t)(b * BY + BY < q->h ? b * BY + BY : q->h) * (size_t)q->w; i < e; i++) { uint32_t p = q->px[i], a = p >> 24; if (!a) continue; if (p != last) { uint32_t v = apart(p); last = p; lv = together((v & 255) * .3 + (v >> 8 & 255) * .59 + (v >> 16 & 255) * .11 > d->cut ? d->v[0] : d->v[1], a); } q->px[i] = lv; } }
static inline uint32_t slot(uint32_t c) { return (c * 2654435761u) >> 22; }
static void table(int b, void *u) { const Vat *q = u; uint32_t last = 0, lv = 0; for (size_t i = (size_t)b * BY * (size_t)q->w, e = (size_t)(b * BY + BY < q->h ? b * BY + BY : q->h) * (size_t)q->w; i < e; i++) { uint32_t p = q->px[i], a = p >> 24; if (!a) continue; if (p != last) { uint32_t v = apart(p) & 0xffffff, k = slot(v); while (q->key[k] && q->key[k] != (v | 0x80000000)) k = (k + 1) & 1023; last = p; lv = together(q->key[k] ? q->val[k] : v, a); } q->px[i] = lv; } }
static uint32_t rung(const Vat *q, uint32_t c, int up) { for (int i = 0; i < q->n; i++) if (q->from[i] == c) return q->from[i + up < q->n ? i + up : q->n - 1]; return c; }
static void night(int b, void *u) { const Vat *q = u; uint32_t last = 0, lv = rung(q, 0, (int)q->d->v[0]); for (size_t i = (size_t)b * BY * (size_t)q->w, e = (size_t)(b * BY + BY < q->h ? b * BY + BY : q->h) * (size_t)q->w; i < e; i++) { uint32_t p = q->px[i]; if (p != last) { last = p; lv = rung(q, p, (int)q->d->v[0]); } q->px[i] = lv; } }
static void ladder(Vat *q) {      // the night's band colours (each covers a four-hundredth of it), darkest first, and then the paler ones
  size_t dots = (size_t)q->w * (size_t)q->h; static uint32_t c[4096]; static size_t many[4096]; int n = 0; for (size_t i = 0; i < dots;) { uint32_t p = q->px[i]; size_t j = i + 1; while (j < dots && q->px[j] == p) j++; int k = 0; while (k < n && c[k] != p) k++; if (k == n) { if (n == 4096) { i = j; continue; } c[n] = p; many[n++] = 0; } many[k] += j - i; i = j; }
  q->n = 0; for (int k = 0; k < n && q->n < 200; k++) if ((double)many[k] > (double)dots / 400) { int j = q->n++; while (j && luma(q->from[j - 1]) > luma(c[k])) { q->from[j] = q->from[j - 1]; j--; } q->from[j] = c[k]; } for (int k = 3; q->n && k < q->d->n; k++) if (luma(q->d->v[k]) > luma(q->from[q->n - 1])) q->from[q->n++] = q->d->v[k];
}
static void work(Vat *q, void (*f)(int, void *)) { int n = (q->h + BY - 1) / BY; if (q->w * q->h > 24000) cv_share(n, f, q); else for (int i = 0; i < n; i++) f(i, q); }      // (for one frame of a foe nobody is woken)
static void dye(int id, int job) {
  Dye *d = job > 0 && job < DYES ? __atomic_load_n(&dyes[job], __ATOMIC_ACQUIRE) : NULL; if (!d) return; static Vat q; q.d = d; q.px = cv_dots(id, &q.w, &q.h); int all = q.h;
  if (q.px && d->kind == TONES && d->n > 1) work(&q, tones); else if (q.px && d->kind == TABLE) { memset(q.key, 0, sizeof q.key); for (int i = 0; i + 1 < d->n && i < 1000; i += 2) { uint32_t v = d->v[i], k = slot(v); while (q.key[k] && q.key[k] != (v | 0x80000000)) k = (k + 1) & 1023; q.key[k] = v | 0x80000000; q.val[k] = d->v[i + 1]; } work(&q, table); }
  else if (q.px && d->kind == NIGHT && d->n > 2 && (int)d->v[2] <= q.h) { q.h -= (int)d->v[2]; ladder(&q); work(&q, night); uint32_t v = rung(&q, d->v[1], (int)d->v[0]); for (size_t i = (size_t)q.h * (size_t)q.w; i < (size_t)all * (size_t)q.w; i++) q.px[i] = v; }
  __atomic_store_n(&dyes[job], NULL, __ATOMIC_RELEASE); free(d);
}
static void own_job(int id, int job) { if (job < 64) slab(id, job); else dye(id, job - 64); }
// Its sounds are MP3s, many to a file (src/sampler.js). What unpacks them is on every card: Aces has its music from it. What the packer put before and after a sound goes (so a room's eight seconds go round without a seam)
static bool mp3(const uint8_t *b, size_t n, int16_t *to, int frames, int ch, int rate) {
  static bool there; if (!there) { mpg123_init(); there = true; } mpg123_handle *m = mpg123_new(NULL, NULL); if (!m) return false; size_t want = (size_t)frames * (size_t)ch * sizeof *to, at = 0; mpg123_param(m, MPG123_ADD_FLAGS, MPG123_QUIET | MPG123_GAPLESS, 0); mpg123_format_none(m); mpg123_format(m, rate, ch == 1 ? MPG123_MONO : MPG123_STEREO, MPG123_ENC_SIGNED_16);
  if (mpg123_open_feed(m) == MPG123_OK && mpg123_feed(m, b, n) == MPG123_OK) while (at < want) { size_t got = 0; int r = mpg123_read(m, (unsigned char *)to + at, want - at, &got); at += got; if (r != MPG123_OK && r != MPG123_NEW_FORMAT) break; } mpg123_delete(m); return at > 0;
}
static void start(JSObjectRef on) { (void)on; cv_game = own_job; mu_mp3 = mp3; }
static FN(h_room) { UN; (void)n; (void)a; int mb = strong() ? machine()->ram_mb / 12 : 0; return num(mb > 256 ? 256 : mb); }
static const Hook hooks[] = {{"room", h_room}, {"slab", h_slab}, {"dye", h_dye}, {NULL, NULL}};
static bool opt_off(const char *k) { char b[40]; const char *v = getenv(fmts(b, sizeof b, "VW_%s", k)); return v && *v == '0'; }
static bool load(JSObjectRef on) { (void)on; char p[700], *t = read_all(file_("game.js", p, sizeof p), NULL); if (!t) { vlog("the game is not in %s", dir_); return false; } int n; char *l = opt_off("LISTS") ? NULL : lists_plain(t, &n); JSObjectRef q = opt_off("QUICK") ? NULL : (JSObjectRef)(uintptr_t)get(JSContextGetGlobalObject(js), "__quick"); JSStringRef s = JSStringCreateWithUTF8CString(l ? l : t); free(l); free(t);
  if (q) { JSValueRef v = JSValueMakeString(js, s), r = call(q, 1, &v); if (r && JSValueIsString(js, r)) { JSStringRelease(s); s = JSValueToStringCopy(js, r, NULL); } } evals(s, "game.js"); return true; }
extern const char game_js[];
const Game game = {.id = "vesperwrithe", .env = "VW", .title = "Vesperwrithe", .probe = "game.js", .query = "lean=1", .script = game_js, .where = "globalThis.__game && __game.G && __game.G.room ? __game.G.room.id : ''", .hooks = hooks, .start = start, .load = load};
