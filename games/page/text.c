// Letters for canvas.c and chip.c: read from the game's fonts, drawn once as covering, dot by dot, and kept.
#include "canvas.h"
#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#pragma GCC diagnostic ignored "-Wconversion"
#pragma GCC diagnostic ignored "-Wsign-conversion"
#pragma GCC diagnostic ignored "-Wdouble-promotion"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wcast-qual"
#pragma GCC diagnostic ignored "-Wshadow"
#include "../../vendor/stb_truetype.h"
#pragma GCC diagnostic pop
enum { FONTS = 16 };
static struct { stbtt_fontinfo f; unsigned char *data; float em; int up, down, gap; } F[FONTS]; static int nf; static Glyph *G[4096]; static int ng; static size_t gb; static unsigned gid; static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;      // (the script measures while the drawing goes on)
static struct { uint64_t k; float v; } K[16384];
bool tx_font(int i, const char *file) { if (i < 0 || i >= FONTS) return false; F[i].data = (unsigned char *)read_all(file, NULL); if (!F[i].data || !stbtt_InitFont(&F[i].f, F[i].data, 0)) { free(F[i].data); F[i].data = NULL; vlog("no font %s", file); return false; } F[i].em = stbtt_ScaleForMappingEmToPixels(&F[i].f, 1); stbtt_GetFontVMetrics(&F[i].f, &F[i].up, &F[i].down, &F[i].gap); if (i >= nf) nf = i + 1; return true; }
void tx_metrics(int i, float *up, float *down, float *gap) {      // as a browser takes them: from the table the font itself says is the one that counts
  if (i < 0 || i >= nf || !F[i].data) i = 0; *up = .8f; *down = .2f; *gap = 0; if (!F[i].data) return; int a = F[i].up, d = F[i].down, g = F[i].gap; uint32_t o = stbtt__find_table(F[i].data, 0, "OS/2"); if (o && ttUSHORT(F[i].data + o + 62) & 128) stbtt_GetFontVMetricsOS2(&F[i].f, &a, &d, &g); *up = (float)a * F[i].em; *down = -(float)d * F[i].em; *gap = (float)g * F[i].em;
}
float tx_em(int i) { int a, d, g; if (i < 0 || i >= nf || !F[i].data) return .8f; if (!stbtt_GetFontVMetricsOS2(&F[i].f, &a, &d, &g) || a - d <= 0) { a = F[i].up; d = F[i].down; } return (float)a / (float)(a - d); }      // how much of the em lies above the line
static int find(int *font, uint32_t cp) { int i = *font; if (i < 0 || i >= nf || !F[i].data) i = 0; if (!F[i].data) return 0; int g = stbtt_FindGlyphIndex(&F[i].f, (int)cp); if (!g) { int l = nf - 1; if (l > 0 && F[l].data && (g = stbtt_FindGlyphIndex(&F[l].f, (int)cp))) i = l; else g = cp == '?' ? 0 : stbtt_FindGlyphIndex(&F[i].f, '?'); } *font = i; return g; }      // (what a font has not, the last one may have: signs and arrows)
static float kern(int font, uint32_t a, uint32_t b) {      // in parts of the letters' size
  if (a <= 32 || b <= 32) return 0; uint64_t k = (uint64_t)(unsigned)(font + 1) << 48 | (uint64_t)(a & 0xffffff) << 24 | (b & 0xffffff); unsigned h = (unsigned)((k * 0x9e3779b97f4a7c15ull) >> 50); if (K[h].k == k) return K[h].v; int fa = font, fb = font, ga = find(&fa, a), gb_ = find(&fb, b); float v = fa == fb && F[fa].data ? (float)stbtt_GetGlyphKernAdvance(&F[fa].f, ga, gb_) * F[fa].em : 0; K[h].k = k; K[h].v = v; return v;
}
float tx_kern(int font, uint32_t a, uint32_t b) { pthread_mutex_lock(&mu); float v = kern(font, a, b); pthread_mutex_unlock(&mu); return v; }
static float wide1(int font, uint32_t cp) { static struct { uint32_t k; float v; } W[8192]; uint32_t k = (cp << 4 | (uint32_t)(font & 15)) + 1, h = (k * 2654435761u) >> 19; if (W[h].k == k) return W[h].v; int f = font, g = find(&f, cp), adv = 0, lsb; if (F[f].data) stbtt_GetGlyphHMetrics(&F[f].f, g, &adv, &lsb); W[h].k = k; W[h].v = (float)adv * F[f].em; return W[h].v; }
float tx_x(int i) { int a, b, c, d; return i < 0 || i >= nf || !F[i].data || !stbtt_GetCodepointBox(&F[i].f, 'x', &a, &b, &c, &d) ? .5f : (float)d * F[i].em; }      // how high a small letter is
double tx_wide(int font, const uint32_t *s, int n, float px, float gap) { double w = 0; pthread_mutex_lock(&mu); for (int i = 0; i < n; i++) w += (double)((wide1(font, s[i]) + (i + 1 < n ? kern(font, s[i], s[i + 1]) : 0)) * px + gap); pthread_mutex_unlock(&mu); return w; }
int tx_face(int font, uint32_t cp) { find(&font, cp); return font; }
void tx_outline(int font, float px, uint32_t cp, float x, float y, const float *m) {      // added to the path
  pthread_mutex_lock(&mu); int g = find(&font, cp); stbtt_vertex *v = NULL; int n = F[font].data ? stbtt_GetGlyphShape(&F[font].f, g, &v) : 0; float s = F[font].em * px, q[6] = {m[0] * s, m[1] * s, -m[2] * s, -m[3] * s, m[0] * x + m[2] * y + m[4], m[1] * x + m[3] * y + m[5]}, X, Y; pthread_mutex_unlock(&mu); int first = npath;
  for (int i = 0; i < n; i++) { if (v[i].type == STBTT_vmove) { if (npath > first) path[npath - 1].shut = true; at(q, v[i].x, v[i].y, &X, &Y); add(X, Y, true); } else if (v[i].type == STBTT_vline) { at(q, v[i].x, v[i].y, &X, &Y); add(X, Y, false); } else if (v[i].type == STBTT_vcurve) sh_quad(q, v[i].cx, v[i].cy, v[i].x, v[i].y); else sh_cubic(q, v[i].cx, v[i].cy, v[i].cx1, v[i].cy1, v[i].x, v[i].y); } if (npath > first) path[npath - 1].shut = true; if (v) stbtt_FreeShape(&F[font].f, v);
}
static void clear(void) { for (int i = 0; i < 4096; i++) { Glyph *g = G[i]; while (g) { Glyph *n = g->next; free(g->a); free(g); g = n; } G[i] = NULL; } ng = 0; gb = 0; }
static uint8_t *outlined(int font, float px, uint32_t cp, float line, float frac, int *w, int *h, int *ox, int *oy);
const Glyph *tx_glyph(int font, float px, uint32_t cp, float line, float frac) {      // line below nought: only how wide it is. (Only the drawing asks for these)
  short sub = (short)(frac * 4); px = roundf(px * 8) / 8; line = line < 0 ? -1 : roundf(line * 4) / 4; unsigned h = (cp * 2654435761u ^ (unsigned)(px * 8) * 40503u ^ (unsigned)font * 977u ^ (unsigned)(line * 4 + 8) * 131u ^ (unsigned)sub * 31u) & 4095; for (Glyph *g = G[h]; g; g = g->next) if (g->cp == cp && g->px == px && g->font == font && g->line == line && g->sub == sub) return g;
  if (ng > 6000 || gb > 6 << 20) clear(); Glyph *g = calloc(1, sizeof *g); if (!g) return NULL; g->cp = cp; g->px = px; g->font = (short)font; g->line = line; g->sub = sub; g->id = ++gid; pthread_mutex_lock(&mu); g->adv = wide1(font, cp) * px; int f = font, i = find(&f, cp), x0, y0, x1, y1; float s = F[f].em * px;
  if (line == 0 && F[f].data) { stbtt_GetGlyphBitmapBoxSubpixel(&F[f].f, i, s, s, (float)sub / 4, 0, &x0, &y0, &x1, &y1); int w = x1 - x0, t = y1 - y0; if (w > 0 && t > 0 && w < 2000 && t < 2000 && (g->a = malloc((size_t)w * (size_t)t))) { stbtt_MakeGlyphBitmapSubpixel(&F[f].f, g->a, w, t, w, s, s, (float)sub / 4, 0, i); g->w = (short)w; g->h = (short)t; g->ox = (short)x0; g->oy = (short)y0; } }
  pthread_mutex_unlock(&mu); if (line > 0) { int w, t, ox, oy; g->a = outlined(font, px, cp, line, (float)sub / 4, &w, &t, &ox, &oy); if (g->a) { g->w = (short)w; g->h = (short)t; g->ox = (short)ox; g->oy = (short)oy; } }
  if (g->a) gb += (size_t)g->w * (size_t)g->h; ng++; g->next = G[h]; G[h] = g; return g;
}
extern uint8_t *cv_covering(int *x, int *y, int *w, int *h);      // canvas.c: the path as covering, dot by dot
static uint8_t *outlined(int font, float px, uint32_t cp, float line, float frac, int *w, int *h, int *ox, int *oy) {
  static const float one[6] = {1, 0, 0, 1, 0, 0}; Pt *old = path; int on = npath, oc = cpath; path = NULL; npath = cpath = 0; tx_outline(font, px, cp, frac, 0, one); Pt *in = path; int n = npath; path = NULL; npath = cpath = 0; if (n) sh_stroke(in, n, one, line, 1, 1, 10, NULL, 0, 0); uint8_t *a = npath ? cv_covering(ox, oy, w, h) : NULL; free(in); free(path); path = old; npath = on; cpath = oc; return a;
}
