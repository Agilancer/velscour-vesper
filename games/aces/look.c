// The look: the game's own cards, frames and goods off its sheets, bars, buttons, and its lettering.
#define _GNU_SOURCE
#include "aces.h"
#include <stdarg.h>

static Tex T_board, T_hand, T_ui, T_field, T_wall[5], T_hero[8]; Beastpic beastpic[600]; typedef struct { char n[20]; Spr s; } Named; static Named tab[1024];
static unsigned hash(const char *s) { unsigned h = 5381; while (*s) h = h * 33 + (unsigned char)*s++; return h & 1023; }
static Tex load(const char *f) { char p[500]; return tex_load_full(fmts(p, sizeof p, "%s/%s", dir_aces, f)); }
bool look_init(void) {
  T_board = load("board.png"); T_hand = load("hand.png"); T_ui = load("ui.png"); T_field = load("field.png"); for (int i = 0; i < 5; i++) { char n[20]; T_wall[i] = load(fmts(n, sizeof n, "wall%d.png", i)); } if (!T_board.id || !T_hand.id || !T_ui.id) return false;
  char p[500]; char *b = read_all(fmts(p, sizeof p, "%s/names.txt", dir_aces), NULL), *q = NULL; if (!b) return false;
  for (char *l = strtok_r(b, "\n", &q); l; l = strtok_r(NULL, "\n", &q)) { char s[12], n[20]; int x, y, w, h; if (sscanf(l, "%11s %19s %d %d %d %d", s, n, &x, &y, &w, &h) != 6) continue; if (!strcmp(s, "foe")) { int i = atoi(n); if (i >= 0 && i < 600) beastpic[i] = (Beastpic){(short)x, (short)y, (short)w, h != 0}; continue; }
    unsigned k = hash(n); while (*tab[k].n) k = (k + 1) & 1023; strcpy(tab[k].n, n); tab[k].s = (Spr){(short)x, (short)y, (short)w, (short)h, *s == 'b' ? &T_board : *s == 'h' ? &T_hand : &T_ui}; }
  free(b); return true;
}
const Spr *spr(const char *f, ...) { char n[32]; va_list a; va_start(a, f); vsnprintf(n, sizeof n, f, a); va_end(a); static const Spr none; for (unsigned k = hash(n); *tab[k].n; k = (k + 1) & 1023) if (!strcmp(tab[k].n, n)) return &tab[k].s; return &none; }
const Tex *hero_pic(int c) { char n[20]; if (!T_hero[c].id) T_hero[c] = load(fmts(n, sizeof n, "hero%d.png", c)); return &T_hero[c]; }
const Tex *one_pic(const char *n) { static struct { char n[24]; Tex t; } o[10]; int i = 0; while (i < 9 && *o[i].n && strcmp(o[i].n, n)) i++; if (strcmp(o[i].n, n)) { char f[40]; tex_free(&o[i].t); snprintf(o[i].n, 24, "%s", n); o[i].t = load(fmts(f, sizeof f, "%s.png", n)); } return &o[i].t; }
// a creature is small and square-cut: it is doubled as it is, so that its edges stay its own at any size
#include "../../vendor/stb_image.h"
const Tex *foe_pic(int b) {
  static struct { int b; float t; Tex x; } o[4]; int k = 0; for (int i = 0; i < 4; i++) { if (o[i].x.id && o[i].b == b) { o[i].t = T; return &o[i].x; } if (o[i].t < o[k].t) k = i; }
  char p[500]; size_t n; int w, h, c; tex_free(&o[k].x); o[k].b = b; o[k].t = T; char *f = read_all(fmts(p, sizeof p, "%s/foe/%d.png", dir_aces, b), &n); unsigned char *d = f ? stbi_load_from_memory((stbi_uc *)f, (int)n, &w, &h, &c, 4) : NULL; free(f); if (!d) return &o[k].x;
  uint32_t *z = malloc((size_t)(w * h) * 16); for (int y = 0; y < h * 2; y++) for (int x = 0; x < w * 2; x++) { unsigned char *q = d + ((y / 2) * w + x / 2) * 4, *r = (unsigned char *)&z[y * w * 2 + x]; for (int i = 0; i < 3; i++) r[i] = (unsigned char)(q[i] * q[3] / 255); r[3] = q[3]; } o[k].x = tex_from(w * 2, h * 2, z); free(z); stbi_image_free(d); return &o[k].x;
}

static void bit(const Spr *s, float sx, float sy, float sw, float sh, float x, float y, float w, float h, Col c) { if (!s->t) return; float tw = (float)s->t->w, th = (float)s->t->h, u0 = ((float)s->x + sx) / tw, v0 = ((float)s->y + sy) / th, u1 = u0 + sw / tw, v1 = v0 + sh / th; quad4(s->t, (float[]){x, y, x + w, y, x, y + h, x + w, y + h}, (float[]){u0, v0, u1, v0, u0, v1, u1, v1}, (Col[]){c, c, c, c}); }
void put(const Spr *s, float x, float y, float w, float h, Col c) { bit(s, 0, 0, s->w, s->h, x, y, w, h, c); }
void put_in(const Spr *s, float cx, float cy, float z, Col c) { float k = z / (float)(s->w > s->h ? s->w : s->h), w = (float)s->w * k, h = (float)s->h * k; put(s, cx - w / 2, cy - h / 2, w, h, c); }
void nine(const char *name, float cut, float x, float y, float w, float h, float e, Col c) {
  const Spr *s = spr("%s", name); float sw = s->w, sh = s->h, mw = sw - 2 * cut, mh = sh - 2 * cut, k = e / cut, iw = w - 2 * e, ih = h - 2 * e; int nx = (int)roundf(iw / (mw * k)), ny = (int)roundf(ih / (mh * k)); if (nx < 1) nx = 1; if (ny < 1) ny = 1; float tw = iw / (float)nx, th = ih / (float)ny;
  for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) bit(s, cut, cut, mw, mh, x + e + tw * (float)i, y + e + th * (float)j, tw, th, c);
  for (int i = 0; i < nx; i++) { bit(s, cut, 0, mw, cut, x + e + tw * (float)i, y, tw, e, c); bit(s, cut, sh - cut, mw, cut, x + e + tw * (float)i, y + h - e, tw, e, c); }
  for (int j = 0; j < ny; j++) { bit(s, 0, cut, cut, mh, x, y + e + th * (float)j, e, th, c); bit(s, sw - cut, cut, cut, mh, x + w - e, y + e + th * (float)j, e, th, c); }
  bit(s, 0, 0, cut, cut, x, y, e, e, c); bit(s, sw - cut, 0, cut, cut, x + w - e, y, e, e, c); bit(s, 0, sh - cut, cut, cut, x, y + h - e, e, e, c); bit(s, sw - cut, sh - cut, cut, cut, x + w - e, y + h - e, e, e, c);
}
void panel(float x, float y, float w, float h, int g) { soft(x, y + 8, w, h, 10, 26, 0x000000b0); box2(x + 4, y + 4, w - 8, h - 8, 4, 0x17130fff, 0x0c0a09ff); soft(x + w * .1f, y - h * .2f, w * .8f, h * .6f, h * .3f, h * .3f, glow(0x3a2a18ff, .35f)); nine(g == 2 ? "frame_grand" : g ? "frame" : "frame_plain", 30, x, y, w, h, 30, WHITE); }
void plate(float x, float y, float w, float h, int kind) { nine(kind == 2 ? "plate_red" : kind ? "plate_on" : "plate", 24, x, y, w, h, h < 56 ? 18 : 24, WHITE); }
void wall(int ch, Col over) { const Tex *t = &T_wall[ch]; float w = (float)t->w * 1.5f, h = (float)t->h * 1.5f; Spr s = {0, 0, (short)t->w, (short)t->h, t}; for (float y = -60; y < 1080; y += h) for (float x = -40; x < SW; x += w) put(&s, x, y, w, h, WHITE); box(0, 0, SW, 1080, 0, over); }

float say(int f, float z, float x, float y, int al, Col c, const char *s) { text(f, z, x + 1.5f, y + 2, al, alpha(0x000000d0, (float)(c & 255) / 255), s); return text(f, z, x, y, al, c, s); }
float rich(float z, float x, float y, float w, float lead, Col c, const char *s, bool draw) {
  float cx = 0, cy = 0, sp = textw(F_TEXT, z, "n n") - textw(F_TEXT, z, "nn"); int st = 0; bool first = true;
  while (*s) {
    if (*s == '\n') { cy += lead * (s[1] == '\n' ? 0 : 1.32f); if (s[1] == '\n') { cy += lead * 1.0f; } cx = 0; first = true; s++; continue; }
    if (*s == ' ') { s++; continue; } float ww = 0; int s2 = st; const char *e = s; char b[80]; int n = 0;          // a word: all up to the next space, whatever its styles
    for (; *e && *e != ' ' && *e != '\n'; e++) { if (*e == '*' || *e == '~') { b[n] = 0; if (n) ww += textw(s2 == 1 ? F_BOLD : F_TEXT, z, b); n = 0; int k = *e == '*' ? 1 : 2; s2 = s2 == k ? 0 : k; } else if (n < 78) b[n++] = *e; } b[n] = 0; if (n) ww += textw(s2 == 1 ? F_BOLD : F_TEXT, z, b);
    if (!first && cx + sp + ww > w) { cx = 0; cy += lead; first = true; } if (!first) cx += sp; first = false; n = 0;
    for (; ; s++) { bool end = s == e; if (end || *s == '*' || *s == '~') { b[n] = 0; if (n) { int f = st == 1 ? F_BOLD : F_TEXT; if (draw) text(f, z, x + cx, y + cy, LEFT, st == 1 ? alpha(GOLDC, (float)(c & 255) / 255) : st == 2 ? mix(c, alpha(0x5a5244ff, (float)(c & 255) / 255), .55f) : c, b); cx += textw(f, z, b); } n = 0; if (end) break; int k = *s == '*' ? 1 : 2; st = st == k ? 0 : k; } else if (n < 78) b[n++] = *s; }
  }
  return cy + lead;
}
void bar(float x, float y, float w, float h, float v, float lag, int kind, const char *s) {
  static const Col a[3] = {0xf06a55ff, 0xe0567cff, 0xf0c45aff}, b[3] = {0x8c1a17ff, 0x741231ff, 0x8a5a14ff}; v = clampf(v, 0, 1); lag = clampf(lag, 0, 1);
  box(x - 3, y - 3, w + 6, h + 6, 7, 0x000000ff); rule(x - 3, y - 3, w + 6, h + 6, 7, 2, 0x8a7448ff); box2(x, y, w, h, 4, 0x140d0cff, 0x241816ff); if (lag > v) box(x, y, w * lag, h, 4, 0xf4dcb0b0); if (v > .004f) { box2(x, y, fmaxf(w * v, 6), h, 4, a[kind], b[kind]); box(x + 3, y + 3, fmaxf(w * v - 6, 1), h * .26f, 3, 0xffffff30); }
  if (s) say(F_BOLD, h * .78f, x + w / 2, y + h * .76f, CENTER, 0xfff6e4ff, s);
}
float chip(float x, float y, const char *s, int k) { float w = textw(F_BOLD, 21, s) + 26; box2(x, y, w, 33, 7, k == 1 ? 0x5a2a16ff : k == 2 ? 0x7a1f1aff : 0x2a231cff, k == 1 ? 0x34170dff : k == 2 ? 0x45100eff : 0x17130fff); rule(x, y, w, 33, 7, 1.6f, k == 1 ? 0xc07a3aff : k == 2 ? 0xf08a5aff : 0x6a5b42ff); text(F_BOLD, 21, x + 13, y + 23.5f, LEFT, k == 2 ? 0xffe0c0ff : k ? 0xffd79aff : PARCH, s); return w; }
void star(float x, float y, float s, bool lit) {
  static Tex w; if (!w.id) { uint32_t p[4] = {~0u, ~0u, ~0u, ~0u}; w = tex_from(2, 2, p); } Col c = lit ? GOLDC : 0x4a4236ff, m = lit ? 0xfff2b0ff : c;
  for (int k = 0; k < 5; k++) { float a = -PI / 2 + (float)k * PI * 2 / 5, r = s * .5f, q = s * .22f, o[8] = {x + cosf(a) * r, y + sinf(a) * r, x + cosf(a + PI / 5) * q, y + sinf(a + PI / 5) * q, x + cosf(a - PI / 5) * q, y + sinf(a - PI / 5) * q, x, y}; quad4(&w, o, (float[8]){.5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f}, (Col[4]){m, c, c, c}); }
}
void stars(float cx, float cy, float s, int n) { for (int i = 0; i < 3; i++) star(cx + (float)(i - 1) * s * 1.08f, cy, s, i < n); }                     // three of them, so many lit
static void button(float cx, float cy, int b, float a) {
  static const struct { const char *s; Col c; } B[B_N] = {{"A", 0x5fae4aff}, {"B", 0xc8453cff}, {"X", 0x3f7fd0ff}, {"Y", 0xd8a632ff}, {"LB", 0x8d8474ff}, {"RB", 0x8d8474ff}, {"", 0x8d8474ff}, {"", 0x8d8474ff}, {"", 0}, {"", 0}, {"", 0}, {"", 0}, {"LT", 0x8d8474ff}, {"RT", 0x8d8474ff}};
  if (b < 4) { box2(cx - 16, cy - 16, 32, 32, 16, alpha(0x2a2620ff, a), alpha(0x100e0cff, a)); rule(cx - 16, cy - 16, 32, 32, 16, 2.4f, alpha(B[b].c, a)); text(F_BOLD, 22, cx, cy + 7.5f, CENTER, alpha(mix(B[b].c, WHITE, .35f), a), B[b].s); }
  else if (b >= B_UP && b <= B_RIGHT) { for (int i = 0; i < 2; i++) { Col c = alpha(i ? 0x2a2620ff : 0xa89c84ff, a); float g = i ? 0 : 2; box(cx - 5.5f - g, cy - 16 - g, 11 + g * 2, 32 + g * 2, 3, c); box(cx - 16 - g, cy - 5.5f - g, 32 + g * 2, 11 + g * 2, 3, c); } bool lr = b == B_LEFT || b == B_RIGHT; box(cx - (lr ? 14 : 4), cy - (lr ? 4 : 14), 8, 8, 2, alpha(GOLDC, a)); box(cx + (lr ? 6 : -4), cy + (lr ? -4 : 6), 8, 8, 2, alpha(GOLDC, a)); }
  else { box2(cx - 21, cy - 14, 42, 28, 9, alpha(0x2a2620ff, a), alpha(0x100e0cff, a)); rule(cx - 21, cy - 14, 42, 28, 9, 2, alpha(0xa89c84ff, a)); if (b == B_START) for (int i = -1; i < 2; i++) box(cx - 8, cy - 1.2f + (float)i * 6, 16, 2.6f, 1, alpha(BONE, a)); else if (b == B_BACK) { rule(cx - 9, cy - 7, 11, 9, 2, 2, alpha(BONE, a)); rule(cx - 3, cy - 2, 11, 9, 2, 2, alpha(BONE, a)); } else text(F_BOLD, 19, cx, cy + 6.5f, CENTER, alpha(BONE, a), B[b].s); }
}
float prompt(float x, float y, int b, const char *s, bool on) { float a = on ? 1 : .32f, r = b < 4 || (b >= B_UP && b <= B_RIGHT) ? 17 : 22; button(x + r, y, b, a); float w = say(F_TEXT, 25, x + r * 2 + 9, y + 8, LEFT, alpha(PARCH, a), s); return x + r * 2 + 9 + w + 30; }
void item_icon(int it, float cx, float cy, float s, float a) { put_in(spr("slot"), cx, cy, s, alpha(WHITE, a)); const Spr *p = spr("it%d", it); if (!p->t) p = spr("slot_armour"); put_in(p, cx, cy, s * .82f, alpha(WHITE, a)); }
void item_line(int it, char *o, size_t n) { const Item *i = &ITEMS[it]; int k = 0; *o = 0; if (i->perks.atk) k += snprintf(o + k, n - (size_t)k, "*+%d Attack*. ", i->perks.atk); if (i->perks.hp) k += snprintf(o + k, n - (size_t)k, "*+%d Life*. ", i->perks.hp); if (i->text) snprintf(o + k, n - (size_t)k, "%s", i->text); }
Col tier(int t) { return t >= 5 ? 0xffb85cff : t == 4 ? 0xd6a8ffff : t == 3 ? 0x9fd0ffff : t == 2 ? 0xa8e08cff : BONE; }

static const Spr *cardspr(const Card *c, char k) { return c->w ? spr("%c_%s", k, c->little ? "little" : "big") : spr("%c_%d_%d", k, c->s, c->r); }
void card_shade(float cx, float cy, float w, float h, float a) { soft(cx - w / 2 + 2, cy - h / 2 + 7, w - 4, h - 4, 8, 12, alpha(0x000000c0, a)); }
static void turned(const Spr *s, float cx, float cy, float k, float rot, Col c) { push(); if (rot) turn(rot, cx, cy); float w = (float)s->w * k, h = (float)s->h * k; put(s, cx - w / 2, cy - h / 2, w, h, c); pop(); }
void card_hand(const Card *c, float cx, float cy, float k, float rot, Col t) { turned(cardspr(c, 'h'), cx, cy, k, rot, t); }
void card_back(float cx, float cy, float k, float rot, Col t) { turned(spr("h_back"), cx, cy, k, rot, t); }
void card_board(const Card *c, float cx, float cy, float kx, float ky, Col t) { const Spr *s = cardspr(c, 'b'); float w = (float)s->w * kx, h = (float)s->h * ky; put(s, cx - w / 2, cy - h / 2, w, h, t); }
