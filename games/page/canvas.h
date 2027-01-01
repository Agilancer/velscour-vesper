// What canvas.c, shape.c, text.c and chip.c share: a canvas as it lies in memory, and what the script has set on it.
#ifndef CANVAS_H
#define CANVAS_H
#include "page.h"
enum { O_ON = 1, O_SIZE, O_FILLRECT, O_CLEAR, O_COLOR, O_ALPHA, O_COMP, O_SAVE, O_RESTORE, O_MOVE, O_SCALE, O_TURN, O_SET, O_BEGIN, O_TO, O_LINE, O_CLOSE, O_RECT, O_ELLIPSE, O_FILL, O_CLIP, O_FRAME, O_DRAW, O_PUT, O_PATTERN, O_SMOOTH, O_GIFT, O_SOLID,
  O_QUAD, O_CUBIC, O_ROUND, O_GRAD, O_STROKE, O_TILE, O_TEXT, O_SHADE, O_DIRTY, O_CHIP, O_FX, O_RECOLOR, O_GAME, O_GLOW, O_BEND, O_LAST };      // (from O_QUAD on: only the fuller page of games/velscour asks for them)
enum { OVER, ADD, IN, ATOP, DEST_IN, MUL, DEST_OUT, DEST_OVER, COPY, SATURATE, SCREEN, TINT };       // (the order of COMP in page.js; TINT is 'color')
typedef struct { int uses, x0, y0, x1, y1; size_t n; uint8_t a[]; } Mask;      // x0 to y1: outside of it there is nothing but noughts; n: how many
typedef struct { int uses, n; float x[96], y[96]; } Poly;      // a clip of the chip's canvases: a convex shape, its corners in order
typedef struct { int uses, kind, n; float c[6]; uint32_t lut[256]; } Grad;      // kind: 0 along a line, 1 round, 2 about a point; its 256 colours, multiplied by their alpha
typedef struct { float m[6], alpha; uint32_t col; int pat; uint8_t comp, smooth; int x0, y0, x1, y1; Mask *mask; Poly *poly; Grad *grad, *line; float pm[6]; bool tiled; struct Bits *bits; } St;
typedef struct Cv { int id, w, h; bool solid, chip; unsigned made, moved; char *path; unsigned seen; uint32_t *px, *zip; size_t nzip; bool nozip; unsigned char least, low; bool coarse; unsigned last, late; bool was; unsigned char again; St s, *kept; int nkept, cap; struct Cv *next; } Cv;      // was, again: its file has been read, and how often since; made: which state its dots are in; late: the last batch of strips that draws from it (canvas.c, `later`); least: 1 + how many times the chip has halved it at the least, 0: it has never asked; low: how many times its dots are halved as they lie here; coarse: a file that is read so (chip.c keeps copies by it), and in which picture they came to be so; least: the finest size the chip has asked for, and one (0: it never has: a sheet that others are cut from, which its file has again if it must)
typedef struct { float x, y; bool first, shut; } Pt;
extern Pt *path; extern int npath, cpath; void add(float x, float y, bool first); Cv *cv(int id); bool real(Cv *c), any_(Cv *c); extern unsigned cv_made; void cv_sharp(Cv *c); bool cv_cut(const Cv *c, int x, int y, int w, int h, uint32_t *o);      // cut: a part of one that is packed
bool cv_small(void);
static inline int dn(int v, int l) { return (v + (1 << l) - 1) >> l; }      // a side that has been halved so often
static inline uint32_t m255(uint32_t a, uint32_t b) { uint32_t t = a * b + 128; return (t + (t >> 8)) >> 8; }
static inline uint32_t mulp(uint32_t p, uint32_t a) { uint32_t rb = (p & 0xff00ff) * a + 0x800080, ag = (p >> 8 & 0xff00ff) * a + 0x800080; rb = (rb + (rb >> 8 & 0xff00ff)) >> 8 & 0xff00ff; ag = (ag + (ag >> 8 & 0xff00ff)) & 0xff00ff00; return rb | ag; }
static inline void at(const float *m, float x, float y, float *X, float *Y) { *X = m[0] * x + m[2] * y + m[4]; *Y = m[1] * x + m[3] * y + m[5]; }
// ---- shape.c ----
void sh_quad(const float *m, float x1, float y1, float x, float y), sh_cubic(const float *m, float x1, float y1, float x2, float y2, float x, float y), sh_round(const float *m, float x, float y, float w, float h, const float *r);
void sh_stroke(const Pt *in, int n, const float *m, float width, int cap, int join, float miter, const float *dash, int nd, float off);      // the outline of a line drawn along `in` is added to the path
Grad *sh_grad(int kind, const float *c, int n, const uint32_t *w, bool premultiplied);
void sh_ink(const Grad *g, const float *m, int y, int x0, int x1, uint32_t *o);      // the colours of a row of dots
void sh_shade(Cv *c, const float *p, uint32_t col);      // the soft shadow of a box: x y w h r blur spread inset
void sh_blur(uint8_t *a, int w, int h, float sigma), sh_blur4(uint32_t *p, int w, int h, float sigma);
void sh_fx(Cv *c, const float *m, float blur);           // every dot through a table of 3 x 4, then softened
void sh_glow(Cv *c, const Cv *im, float dx, float dy, float blur, uint32_t col);      // a picture as large as the canvas, which has nothing on it, laid down over its own soft shadow
void sh_recolor(Cv *c, const float *p);                  // (the game's own `recolor`, on this side)
// ---- text.c ----
typedef struct Glyph { uint32_t cp; short font, sub, w, h, ox, oy; float px, line, adv; uint8_t *a; struct Glyph *next; unsigned id; } Glyph;      // one letter as covering, dot by dot; line: how thick its outline is (0: filled)
bool tx_font(int i, const char *file); double tx_wide(int font, const uint32_t *s, int n, float px, float gap); void tx_metrics(int font, float *up, float *down, float *gap); float tx_em(int font); float tx_x(int font);
const Glyph *tx_glyph(int font, float px, uint32_t cp, float line, float frac); float tx_kern(int font, uint32_t a, uint32_t b); int tx_face(int font, uint32_t cp); void tx_outline(int font, float px, uint32_t cp, float x, float y, const float *m);
// ---- chip.c, and what it asks of canvas.c ----
bool chip_take(Cv *c), chip_do(Cv *c, int op, const uint32_t *p, const uint32_t *next); void chip_gone(int id), chip_size(Cv *c); unsigned chip_now(void); int chip_end(int id, int *w, int *h); void chip_done(void), chip_held(void), chip_say(double pictures);
void cv_one(Cv *c, const uint32_t *order, int words);      // one order carried out on a canvas that is nobody's
void cv_shift(float dx, float dy); bool cv_box(void);      // the path moved; whether it is one upright box
#endif
