// What Vesperwrithe has of its own in the player (games/page/): its scripts are one file (system/bin/vesperwrithe-build puts it together from the repository's), and its
// doors are drawn here, as three.js would.
#define _GNU_SOURCE
#include "../page/page.h"
#include <math.h>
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
static void start(JSObjectRef on) { (void)on; cv_game = slab; }
static const Hook hooks[] = {{"slab", h_slab}, {NULL, NULL}};
static bool opt_off(const char *k) { char b[40]; const char *v = getenv(fmts(b, sizeof b, "VW_%s", k)); return v && *v == '0'; }
static bool load(JSObjectRef on) { (void)on; char p[700], *t = read_all(file_("game.js", p, sizeof p), NULL); if (!t) { vlog("the game is not in %s", dir_); return false; } int n; char *l = opt_off("LISTS") ? NULL : lists_plain(t, &n); eval(l ? l : t, "game.js"); free(l); free(t); return true; }
extern const char game_js[];
const Game game = {.id = "vesperwrithe", .env = "VW", .title = "Vesperwrithe", .probe = "game.js", .query = "lean=1", .script = game_js, .hooks = hooks, .start = start, .load = load};
