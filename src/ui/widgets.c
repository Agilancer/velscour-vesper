#define _GNU_SOURCE
#include "ui.h"
#include <sys/stat.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

void button(const char *b, float x, float y, float s, Col c) {   // a pad's button, or a key's cap
  size_t n = strlen(b); float w = n > 1 ? s * (.62f + .30f * (float)n) : s; Col k = n > 1 ? 0 : *b == 'A' ? 0x7ac86aff : *b == 'B' ? 0xe8605aff : *b == 'X' ? 0x5aa0e8ff : *b == 'Y' ? 0xf0c04aff : 0; box(x, y - s / 2, w, s, s / 2, 0x0a071090); rule(x, y - s / 2, w, s, s / 2, 2.2f, alpha(k ? k : c, .85f)); text(F_BOLD, s * .56f, x + w / 2, y + s * .20f, CENTER, k ? k : c, b);
}
float hint_y = 1012;
void hints(const char *const *h) {
  float x = SW - 72, y = hint_y; int n = 0; while (h[n]) n += 2; for (int i = n - 2; i >= 0; i -= 2) { float w = textw(F_TEXT, 26, h[i + 1]); text(F_TEXT, 26, x, y + 9, RIGHT, DIM, h[i + 1]); x -= w + 14; size_t k = strlen(h[i]); float bw = k > 1 ? 36 * (.62f + .30f * (float)k) : 36; button(h[i], x - bw, y, 36, IVORY); x -= bw + 40; }
}
Tex *mark(void) { static Tex m; if (!m.id) { char p[400]; m = tex_load(fmts(p, sizeof p, "%s/art/mark.png", dir_share())); } return &m; }
void name(int f, float size, float x, float y, float w, int al, Col c, const char *s) { float t = textw(f, size, s); if (t > w) size *= w / t; text(f, size, x, y, al, c, s); }
void topbar(const char *title) { pic(mark(), 62, 32, 80, 80, 0, 0xffffffff); if (title) name(F_TITLE, 46, 164, 91, 900, LEFT, IVORY, title); else { track = .30f; text(F_TITLE, 23, 162, 86, LEFT, 0xf3eef0d0, "VELSCOUR VESPER"); track = 0; } }
const char *day_text(char *o, size_t n) { static const char *const DAY[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"}, *const MON[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"}; time_t t = time(NULL); struct tm m; localtime_r(&t, &m); return fmts(o, n, "%s %d %s", DAY[m.tm_wday % 7], m.tm_mday, MON[m.tm_mon % 12]); }      // THU 31 DEC
void status(float a) {                                    // the clock, the network, the controllers: over every page alike, so they never move as pages change
  char t[24], d[24]; clock_text(t, sizeof t); float x = SW - 72; push(); fade(a); if (*t) { text(F_TEXT, 32, x, 87, RIGHT, IVORY, t); x -= textw(F_TEXT, 32, t) + 22; box2(x - .7f, 58, 1.4f, 36, 0, alpha(PALE, .05f), alpha(PALE, .7f)); x -= 22; track = .16f; text(F_BOLD, 20, x, 84, RIGHT, alpha(GOLD, .9f), day_text(d, sizeof d)); x -= textw(F_BOLD, 20, d) + 30; track = 0; }      // (the day beside the hour, a hairline of gold between them, cut as the mark is)
  if (N.wired) { icon(I_CABLE, x - 36, 58, 36, DIM); x -= 56; } else if (N.wifi || N.online) { int k = I_WIFI0; if (N.ssid[0] && N.nnets) k = N.nets[0].dbm > -58 ? I_WIFI3 : N.nets[0].dbm > -70 ? I_WIFI2 : I_WIFI1; icon(k, x - 36, 56, 36, N.online ? DIM : FAINT); x -= 56; }
  for (int i = npads - 1; i >= 0; i--) { bool low = padi[i].bat >= 0 && padi[i].bat < 15; if (padi[i].bat >= 0) { char b[12]; float w = textw(F_TEXT, 24, fmts(b, sizeof b, "%d%%", padi[i].bat)); text(F_TEXT, 24, x, 84, RIGHT, low ? 0xf0606aff : DIM, b); x -= w + 8; } icon(I_PAD, x - 38, 55, 38, low ? 0xf0606aff : DIM); x -= 58; } pop();
}

// a slab of dark glass with one edge cut to the slope of the V, and a thread of light down the cut
void panel(float x, float w, bool right, float in) {
  float k = .16f, off = (1 - in) * (w + 260) * (right ? 1 : -1), a = right ? x : x - 900, e = right ? x - 3 : x + w; if (in < .004f) return; push(); move(off, 0); lean(right ? k : -k, 540);
  soft(e - 40, -20, 80, 1120, 0, 160, 0x00000090); glass(a, -20, w + 900, 1120, 0, 0x0c0814c4); box2(a, -20, w + 900, 1120, 0, 0xffffff0a, 0x00000030); box2(e, -20, 3, 1120, 0, alpha(PALE, .10f), alpha(PALE, 1)); soft2(e + 1, -20, 2, 1120, 0, 64, glow(EMBER, 0), glow(EMBER, .75f));
  if (!calm()) for (int j = 0; j < (rich() && page != &MENU ? 2 : 1); j++) { float u = page == &MENU ? page_t / 1.5f : fmodf(T * .085f + (float)j * .5f + x * .0007f, 1), y = -40 + 1160 * u; if (u >= 1) break; if (page == &MENU) moving = true; float k = sinf(u * 3.1416f) * in; soft2(e, y - 150, 3, 150, 1, 7, glow(PALE, 0), glow(0xffe6b0ff, .60f * k)); soft(e, y - 3, 3, 6, 2, 26, glow(0xffb050ff, .55f * k)); }      // (a drop of light runs down the cut, slowly, for as long as the slab stands; over a held game once, as it comes: a picture is drawn there only when something is pressed)
  pop();
}
// what is in hand, in any list
void lit(float x, float y, float w, float h, float r, float k) { if (k > .02f && !calm()) soft(x, y, w, h, r, rich() ? 34 : 22, glow(0xd88a30ff, k * (.13f + .03f * sinf(T * 1.7f)))); box2(x, y, w, h, r, alpha(0xffe9b8ff, .05f + .15f * k), alpha(0xe8a84cff, .04f + .09f * k)); if (k > .02f) rule2(x, y, w, h, r, 2.4f, alpha(PALE, k), alpha(BRONZE, k)); if (k > .5f) comet(x, y, w, h, r, 1, 190, k * 2 - 1); }

// ---- rows: every list in the console ----
Row *row(Rows *l, int kind, int id, int ic, const char *label, const char *fmt, ...) { if (l->n >= 80) l->n = 79; Row *r = &l->r[l->n++]; memset(r, 0, sizeof *r); r->kind = (unsigned)kind; r->id = id; r->icon = ic; r->tone = IVORY; snprintf(r->label, sizeof r->label, "%s", label); if (fmt) { va_list a; va_start(a, fmt); vsnprintf(r->value, sizeof r->value, fmt, a); va_end(a); } return r; }
static bool stops(const Row *r) { return r->kind == R_ACT || r->kind == R_PICK || r->kind == R_SLIDE; }
static float rowh(const Row *r) { return r->kind == R_HEAD ? 66 : 74; }
static void settle(Rows *l) { if (l->sel >= l->n) l->sel = l->n - 1; if (l->sel < 0) l->sel = 0; if (l->n && !stops(&l->r[l->sel])) { for (int d = 1; d < l->n; d++) { if (l->sel + d < l->n && stops(&l->r[l->sel + d])) { l->sel += d; return; } if (l->sel - d >= 0 && stops(&l->r[l->sel - d])) { l->sel -= d; return; } } } }
void rows_draw(Rows *l, float x, float y, float w, float h, bool on) {
  settle(l); float at = 0, all = 0; for (int i = 0; i < l->n; i++) { if (i == l->sel) at = all; all += rowh(&l->r[i]); } float to = at + 37 - h * .5f, top = all - h; if (to > top) to = top; if (to < 0) to = 0; ease(&l->y, to, 14); ease(&l->glow, at, 24); clip(x - 28, y - 6, w + 56, h + 12); push(); move(0, y - l->y);
  if (l->n && stops(&l->r[l->sel])) lit(x - 20, l->glow + 3, w + 40, 68, 14, on ? 1 : 0); int nth = 0; bool come = page_t < 1 && !calm() && !modal();      // (as a page opens its rows come in one after the other)
  float q = 0; for (int i = 0; i < l->n; i++) { Row *r = &l->r[i]; float rh = rowh(r); if (q + rh > l->y - 10 && q < l->y + h + 10) { bool s = on && i == l->sel; float bx = x, m = q + 37, in = come ? seg_((page_t - .05f - .028f * (float)nth++) / .34f) : 1; if (come) { push(); fade(in); move((1 - in) * 90, 0); moving = true; }
      if (r->kind == R_HEAD) { track = .14f; text(F_BOLD, 21, x, q + 46, LEFT, alpha(GOLD, .8f), r->label); track = 0; } else {
        if (r->icon >= 0) { icon(r->icon, x, m - 18, 36, s ? GOLD : alpha(r->tone, .7f)); bx += 58; } float vw = 0; Col vc = s ? IVORY : DIM;
        if (r->kind == R_SLIDE) { vw = r->label[0] || w - (bx - x) > 400 ? 330 : w - (bx - x) - 6; float sx = x + w - vw, f = r->at < 0 ? 0 : r->at > 1 ? 1 : r->at; box(sx, m - 4, vw - 80, 8, 4, HAIR); box2(sx, m - 4, (vw - 80) * f, 8, 4, GOLD, mix(GOLD, EMBER, .35f)); box(sx + (vw - 80) * f - 11, m - 11, 22, 22, 11, s ? IVORY : 0xbdb3a8ff); text(F_TEXT, 28, x + w, m + 10, RIGHT, vc, r->value); }
        else if (r->value[0]) { vw = textw(F_TEXT, 28, r->value); if (vw > w * .55f) vw = w * .55f; float vx = x + w; if (r->kind == R_PICK) { icon(I_CHEV, x + w - 26, m - 13, 26, s ? GOLD : FAINT); vx -= 36; push(); move(vx - vw - 36, 0); zoom(-1, 13, m); icon(I_CHEV, 0, m - 13, 26, s ? GOLD : FAINT); pop(); text_fit(F_TEXT, 28, vx, m + 10, vw + 2, RIGHT, vc, r->value); vw += 80; } else text_fit(F_TEXT, 28, vx, m + 10, vw + 2, RIGHT, vc, r->value); }
        if (r->label[0]) text_fit(F_TEXT, 31, bx, m + 11, w - (bx - x) - vw - 24, LEFT, r->kind == R_INFO ? DIM : r->tone, r->label); } if (come) pop(); } q += rh; }
  pop(); unclip();
}
bool rows_hush;                                          // whoever draws the list makes its own sounds
int rows_key(Rows *l, int k) {
  settle(l); if (!l->n) return -1; if (k == K_UP || k == K_DOWN) { int d = k == K_UP ? -1 : 1, i = l->sel + d; while (i >= 0 && i < l->n && !stops(&l->r[i])) i += d; if (i >= 0 && i < l->n) { l->sel = i; if (!rows_hush) sound(S_MOVE); } return -1; }
  Row *r = &l->r[l->sel]; if (!stops(r)) return -1; if (k == K_A) return r->kind == R_SLIDE ? -1 : r->kind == R_PICK ? r->id + 1000 : r->id; if (k == K_X) return r->id + 3000; if (r->kind != R_ACT && (k == K_LEFT || k == K_RIGHT)) { sound(S_MOVE); return r->id + (k == K_RIGHT ? 1000 : 2000); } return -1;
}

// ---- a word from the console, low on the screen ----
static struct { char s[160]; float t, at; } tt; static float tshow; static Spr tdrop;
void toast(const char *fmt, ...) { va_list a; va_start(a, fmt); vsnprintf(tt.s, sizeof tt.s, fmt, a); va_end(a); tt.t = T + 3.4f; tt.at = T; moving = true; }
static bool typing(void);
void toasts(void) { if (N.note[0]) { toast("%s", N.note); N.note[0] = 0; } bool on = T < tt.t; ease(&tshow, on ? 1 : 0, 12); float k = calm() ? tshow : spr(&tdrop, on ? 1 : 0, 230, .52f); if (tshow < .01f) return;      // a pill of glass that drops in on a spring: a stud of gold, a gleam across it as it lands, and a thread under the words that runs out as its time does
  float w = textw(F_TEXT, 28, tt.s) + 108, x = (SW - w) / 2, y = 42 - (1 - k) * 110, left = (tt.t - T) / 3.4f, u = (T - tt.at - .16f) / .7f; push(); fade(tshow); soft(x + 2, y + 8, w - 4, 64, 32, 50, 0x000000b4); glass(x, y, w, 64, 32, 0x1b1326cc); box2(x, y, w, 64, 32, 0xffffff18, 0xffffff02); rule2(x, y, w, 64, 32, 1.8f, alpha(PALE, .8f), alpha(BRONZE, .7f));
  soft(x + 34, y + 30, 4, 4, 2, 20, glow(0xf0a040ff, .55f)); push(); turn(.7854f, x + 36, y + 32); box(x + 31, y + 27, 10, 10, 1.5f, GOLD); pop(); text(F_TEXT, 28, x + 60, y + 42, LEFT, IVORY, tt.s); if (left > 0) box2(x + 60, y + 52, (w - 108) * left, 1.5f, 0, alpha(PALE, .55f), alpha(BRONZE, .55f));
  if (!calm() && u > 0 && u < 1) { clip(x + 2, y, w - 4, 64); push(); lean(-.35f, y + 32); soft(x - 80 + (w + 160) * u, y - 20, 20, 104, 8, 40, glow(0xfff0d0ff, .30f * sinf(u * 3.1416f))); pop(); unclip(); moving = true; } pop(); }

// ---- what stands over a page until it is answered: a question, a keyboard, a game's sheet, a pad being taught ----
enum { O_NONE, O_YES, O_KEYS, O_SHEET, O_LEARN }; static struct { int kind; float in; bool out; } O;
static bool typing(void) { return O.kind == O_KEYS; }
static struct { char title[90], body[600], yes[40]; void (*fn)(void); int sel; } Y; static struct { char title[90], hint[120], s[200]; bool secret, up, sym; int r, c; float x, y, w; void (*fn)(const char *); } E; static Game *sg; static Rows sr; static pid_t keeping; static char keep_id[104], keep_verb[8];
bool modal(void) { return O.kind && !O.out; }
static void shut(void) { O.out = true; moving = true; }
static void open_(int k) { O.kind = k; O.out = false; O.in = 0; moving = true; }
void ask_yes(const char *t, const char *b, const char *y, void (*fn)(void)) { snprintf(Y.title, sizeof Y.title, "%s", t); snprintf(Y.body, sizeof Y.body, "%s", b); snprintf(Y.yes, sizeof Y.yes, "%s", y); Y.fn = fn; Y.sel = 0; open_(O_YES); sound(S_OPEN); }
void ask_text(const char *t, const char *h, const char *s, bool secret, void (*fn)(const char *)) { memset(&E, 0, sizeof E); snprintf(E.title, sizeof E.title, "%s", t); snprintf(E.hint, sizeof E.hint, "%s", h); snprintf(E.s, sizeof E.s, "%s", s ? s : ""); E.secret = secret; E.fn = fn; E.r = 1; E.c = 4; open_(O_KEYS); sound(S_OPEN); }

static const char *const KB[3][4] = {{"1234567890", "qwertyuiop", "asdfghjkl-", "zxcvbnm./_"}, {"1234567890", "QWERTYUIOP", "ASDFGHJKL-", "ZXCVBNM./_"}, {"!@#$%^&*()", "+=[]{}|\\~`", ":;\"'<>?,-_", "\xc2\xa3\xe2\x82\xac\xc2\xa7\xc2\xb0\xc3\xa9\xc3\xa8\xc3\xa0\xc3\xb6\xc3\xbc\xc3\xb1"}};
static const char *const LAST[] = {"Shift", "#+=", "Space", "Erase", "Done"}; static const int span[] = {2, 1, 3, 2, 2};
static void kb_at(int r, int c, char out[8]) { const char *p = KB[E.sym ? 2 : E.up][r]; for (int i = 0; i <= c; i++) { int n = (*p & 0xF0) == 0xE0 ? 3 : (*p & 0xE0) == 0xC0 ? 2 : 1; memcpy(out, p, (size_t)n); out[n] = 0; p += n; } }
static void kb_put(const char *s) { if (strlen(E.s) + strlen(s) < sizeof E.s - 1) strcat(E.s, s); if (E.up && !E.sym) E.up = false; }
static void kb_del(void) { size_t n = strlen(E.s); while (n && (E.s[--n] & 0xC0) == 0x80) { } E.s[n] = 0; }
static int kb_slot(int c) { int a = 0; for (int i = 0; i < 5; i++) { if (c < a + span[i]) return i; a += span[i]; } return 4; }
static void kb_done(void) { char t[200]; memcpy(t, E.s, sizeof t); shut(); void (*f)(const char *) = E.fn; if (f) f(t); }
static void keys_draw(float in) {
  float y0 = 500 + (1 - in) * 600, kw = 124, kh = 82, g = 12, w = kw * 10 + g * 9, x0 = (SW - w) / 2; soft(0, y0 - 210, SW, 900, 0, 70, 0x000000b0); glass(-10, y0 - 210, SW + 20, 900, 0, 0x0c0814c8); box(-10, y0 - 212, SW + 20, 2, 0, alpha(PALE, .7f)); name(F_TITLE, 40, x0, y0 - 146, w * .6f, LEFT, IVORY, E.title); text_fit(F_TEXT, 25, x0 + w, y0 - 150, w * .6f, RIGHT, DIM, E.hint);
  box(x0, y0 - 118, w, 80, 14, 0x00000088); rule(x0, y0 - 118, w, 80, 14, 1.6f, alpha(GOLD, .45f)); char s[620]; s[0] = 0; if (E.secret && *E.s) { size_t k = strlen(E.s); for (size_t i = 0; i + 1 < k && i < 60; i++) strcat(s, "\xc2\xb7"); strcat(s, E.s + k - 1); } else snprintf(s, sizeof s, "%s", E.s); float tw = textw(F_TEXT, 38, s), mx = w - 60; clip(x0 + 20, y0 - 118, w - 40, 80); float tx = tw > mx ? x0 + 28 - (tw - mx) : x0 + 28; text(F_TEXT, 38, tx, y0 - 65, LEFT, IVORY, s); if (fmodf(T, 1) < .55f) box(tx + tw + 5, y0 - 100, 3, 44, 1, GOLD); unclip(); moving |= in < 1;
  float sx, sy, sw; if (E.r < 4) { sx = x0 + (float)E.c * (kw + g); sy = y0 + (float)E.r * (kh + g); sw = kw; } else { int a = 0, k = kb_slot(E.c); for (int i = 0; i < k; i++) a += span[i]; sx = x0 + (float)a * (kw + g); sy = y0 + 4 * (kh + g); sw = (float)span[k] * (kw + g) - g; } if (!E.w) { E.x = sx; E.y = sy - y0; E.w = sw; } ease(&E.x, sx, 26); ease(&E.y, sy - y0, 26); ease(&E.w, sw, 26);
  for (int r = 0; r < 4; r++) for (int c = 0; c < 10; c++) { char k[8]; kb_at(r, c, k); float x = x0 + (float)c * (kw + g), y = y0 + (float)r * (kh + g); box(x, y, kw, kh, 12, 0xffffff0d); text(F_TEXT, 38, x + kw / 2, y + 54, CENTER, E.r == r && E.c == c ? IVORY : 0xf4ece0d0, k); }
  int a = 0; for (int i = 0; i < 5; i++) { float x = x0 + (float)a * (kw + g), y = y0 + 4 * (kh + g), ww = (float)span[i] * (kw + g) - g; bool on = (i == 0 && E.up) || (i == 1 && E.sym); box(x, y, ww, kh, 12, i == 4 ? alpha(EMBER, .95f) : on ? alpha(GOLD, .28f) : 0xffffff0d); text(F_TEXT, 30, x + ww / 2, y + 51, CENTER, IVORY, LAST[i]); a += span[i]; }
  soft(E.x, y0 + E.y, E.w, kh, 12, 34, glow(GOLD, .35f)); rule(E.x - 2, y0 + E.y - 2, E.w + 4, kh + 4, 14, 3, GOLD); static const char *const h[] = {"X", "Erase", "Y", "Space", "START", "Done", "B", "Cancel", NULL}; push(); move(0, (1 - in) * 100); hints(h); pop();
}
static void keys_key(int k, int pad) {
  if (k == K_B) { shut(); sound(S_BACK); return; } if (k == K_START || (k == K_A && pad < 0)) { sound(S_OK); kb_done(); return; } if (k == K_X) { kb_del(); sound(S_MOVE); return; } if (k == K_Y && pad >= 0) { kb_put(" "); sound(S_MOVE); return; } if (k == K_LB || k == K_L3) { E.up = !E.up; return; } if (k == K_RB) { E.sym = !E.sym; return; }
  if (k == K_LEFT) { if (E.r == 4) { int i = kb_slot(E.c), a = 0; for (int j = 0; j < i; j++) a += span[j]; E.c = (a + 9) % 10; } else E.c = (E.c + 9) % 10; } else if (k == K_RIGHT) { if (E.r == 4) { int i = kb_slot(E.c), a = 0; for (int j = 0; j <= i; j++) a += span[j]; E.c = a % 10; } else E.c = (E.c + 1) % 10; } else if (k == K_UP) E.r = (E.r + 4) % 5; else if (k == K_DOWN) E.r = (E.r + 1) % 5;
  else if (k == K_A) { if (E.r < 4) { char c[8]; kb_at(E.r, E.c, c); kb_put(c); } else switch (kb_slot(E.c)) { case 0: E.up = !E.up; break; case 1: E.sym = !E.sym; break; case 2: kb_put(" "); break; case 3: kb_del(); break; default: sound(S_OK); kb_done(); return; } } else return; sound(S_MOVE);
}

// a game's own sheet
static void gset(const char *k, const char *v) { Kv o = {0}; char p[400]; kv_load(&o, game_path(p, sizeof p, sg->id)); kv_set(&o, k, v); kv_save(&o, p); kv_free(&o); }
static const char *gget(const char *k, const char *d) { static Kv g; static float at; static char of[104]; if (strcmp(of, sg->id) || T - at > .5f || !at) { kv_free(&g); game_load(&g, sg->id); at = T; snprintf(of, sizeof of, "%s", sg->id); } static char v[2][200]; static int w; w ^= 1; snprintf(v[w], 200, "%s", kv_get(&g, k, d)); return v[w]; }
static const char *cycle(const char *const *o, const char *now, int d) { int n = 0, i = 0; while (o[n]) { if (!strcmp(o[n], now)) i = n; n++; } return o[(i + d + n) % n]; }
static const char *const AOO[] = {"auto", "on", "off", NULL}, *const DRAWN[] = {"auto", "gpu", "cpu", NULL};
static const char *spoken(const char *v) { return !strcmp(v, "auto") ? "Automatic" : !strcmp(v, "on") || !strcmp(v, "1") ? "On" : !strcmp(v, "off") || !strcmp(v, "0") ? "Off" : !strcmp(v, "gpu") ? "Graphics chip" : !strcmp(v, "cpu") ? "Processor" : v; }
void sheet_open(Game *g) { sg = g; memset(&sr, 0, sizeof sr); open_(O_SHEET); sound(S_OPEN); }
static const char *version_day(char *o, size_t n) {                             // the day of the version that is played: the update's, or the card's own
  char p[500]; Kv v = {0}, c = {0}; int y, m, d; bool own = kv_load(&c, fmts(p, sizeof p, "%s/../%s/version", dir_share(), sg->id)) || kv_load(&c, fmts(p, sizeof p, "/usr/share/%s/version", sg->id)), up = kv_load(&v, fmts(p, sizeof p, "%s/games/%s/current/version", dir_data(), sg->id)) && own && !strcmp(kv_get(&v, "over", "-"), kv_get(&c, "commit", ""));
  static const char *const M[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"}; if (sscanf(kv_get(up ? &v : &c, "date", ""), "%d-%d-%d", &y, &m, &d) == 3 && m > 0 && m < 13) snprintf(o, n, "Now: %d %s %d", d, M[m - 1], y); else snprintf(o, n, "%s", "From GitHub"); kv_free(&v); kv_free(&c); return o;
}
static void sheet_rows(void) {
  int s = sr.sel; float y = sr.y, gl = sr.glow; sr.n = 0; if (!sg->absent) row(&sr, R_ACT, 1, I_PLAY, "Play", NULL);
  if (sg->web || sg->renews) { Kv st = {0}; bool mine = !strcmp(keep_id, sg->id) && web_status(sg->id, &st); const char *ph = kv_get(&st, "phase", ""), *say = kv_get(&st, "step", ""); if (keeping && mine) { long f = atol(kv_get(&st, "files", "0")), of = atol(kv_get(&st, "of", "0")); double b = atof(kv_get(&st, "bytes", "0")), ob = atof(kv_get(&st, "ofbytes", "0")); if (!strcmp(ph, "fetching") && of) row(&sr, R_ACT, 3, I_DOWN, "Fetching", "%d%%  %.0f of %.0f MB", (int)(ob > 0 ? b * 100 / ob : (double)f * 100 / (double)of), b / 1e6, ob / 1e6); else row(&sr, R_ACT, 3, I_DOWN, !strcmp(ph, "building") && *say ? say : "Asking GitHub", "..."); moving = true; }
    else if (sg->absent) row(&sr, R_ACT, 8, I_DOWN, "Fetch the game", "About 390 MB"); else if (sg->renews) { char d[40], p[400]; row(&sr, R_ACT, 8, I_REFRESH, "Look for an update", "%s", version_day(d, sizeof d)); struct stat x; if (!lstat(fmts(p, sizeof p, "%s/games/%s/before", dir_data(), sg->id), &x)) row(&sr, R_ACT, 9, I_CLOCK, "Go back to the version before", NULL); }
    else if (sg->kept) row(&sr, R_ACT, 2, I_CHECK, "Kept on this console", "Look for an update"); else row(&sr, R_ACT, 2, I_DOWN, "Keep on this console", "Plays offline"); kv_free(&st); }
  if (sg->web || sg->both) row(&sr, R_HEAD, 0, -1, "HOW IT RUNS", NULL); if (sg->both) row(&sr, R_PICK, 10, I_GLOBE, "Played by", "%s", sg->web ? "The browser" : "This console");
  if (sg->web) { row(&sr, R_PICK, 4, I_CHIP, "Low-memory mode", "%s", spoken(gget("low_memory", kv_get(&set, "low_memory", "auto")))); row(&sr, R_PICK, 5, I_SCREEN, "Drawn by", "%s", spoken(gget("graphics", "auto"))); row(&sr, R_PICK, 6, I_METER, "Frame counter", "%s", spoken(gget("fps", "0"))); }
  if (sg->web || !sg->ships) { row(&sr, R_HEAD, 0, -1, "LIBRARY", NULL); row(&sr, R_ACT, 7, I_TRASH, "Remove", NULL); } else if (sg->absent) row(&sr, R_INFO, 0, I_CHECK, "Fetched once", "Then it plays offline"); else row(&sr, R_INFO, 0, I_CHECK, "Comes with the console", "Plays offline"); sr.sel = s; sr.y = y; sr.glow = gl;   // (a native game of the console's own has no address to be brought back by, and frees nothing)
}
bool kept_child(pid_t p, int code) {                                             // an errand of the sheet's has ended
  if (!keeping || p != keeping) return false; keeping = 0; Kv s = {0}; web_status(keep_id, &s); char why[200]; snprintf(why, sizeof why, "%s", kv_get(&s, "error", "")); kv_free(&s); bool up = !strcmp(keep_verb, "renew"), first = false, was = !strcmp(keep_verb, "back"); for (int i = 0; i < ngames; i++) if (!strcmp(games[i].id, keep_id)) first = games[i].absent; games_load(); const char *t = "The game"; for (int i = 0; i < ngames; i++) if (!strcmp(games[i].id, keep_id)) t = games[i].title;
  if (!code) { toast(up && first ? "%s is here. Play!" : up ? "%s is updated" : was ? "%s is the version before again" : "%s is kept on this console", t); sound(S_OK); } else if (up && code == 10) toast("This is the newest %s there is", t); else { toast("%s", *why ? why : "Not everything could be fetched"); sound(S_NO); } return true;
}
static void renew_it(const char *verb) { if (!sg) return; if (keeping) { toast("One at a time"); return; } snprintf(keep_id, sizeof keep_id, "%s", sg->id); snprintf(keep_verb, sizeof keep_verb, "%s", verb); keeping = run_web(verb, sg->id); }
static void now_fetch(void) { Game *g = sg; if (!g) return; renew_it("renew"); sheet_open(g); }
void fetch_first(Game *g) {                                                    // a console that was updated and never had this game's files
  if (keeping && !strcmp(keep_id, g->id)) { sheet_open(g); return; } sg = g; char t[160], b[400]; snprintf(t, sizeof t, "%s has a player of its own now", g->title); snprintf(b, sizeof b, "It needs no browser any more, but its files have to come from GitHub once: about 390 MB. After that it plays with no network.%s", g->both ? " (In the browser it still plays as before: Y, then Played by.)" : ""); ask_yes(t, b, "Fetch it", now_fetch);
}
static void really_remove(void) { run_web("drop", sg->id); sg = NULL; toast("Removed. Its saves are kept"); }
void game_away(Game *g) { sg = g; really_remove(); }
static void sheet_key(int k) {
  if (k == K_B || k == K_Y) { shut(); sound(S_BACK); return; } sheet_rows(); int a = rows_key(&sr, k), d = a >= 2000 ? -1 : 1; if (a < 0) return;
  if (a == 1) { shut(); start(sg); return; } if (a == 2) { snprintf(keep_id, sizeof keep_id, "%s", sg->id); snprintf(keep_verb, sizeof keep_verb, "keep"); keeping = run_web("keep", sg->id); sound(S_OK); } else if (a == 8 || a == 9) { sound(S_OK); renew_it(a == 8 ? "renew" : "back"); } else if (a % 1000 == 10 && a < 3000) { gset("type", sg->web ? "native" : "web"); games_load(); sound(S_OK); } else if (a == 3) toast("It goes on while you look around"); else if (a == 7) { shut(); char b[260]; snprintf(b, sizeof b, "%s leaves the library and its files leave the card. Its saves stay, should you bring it back.", sg->title); ask_yes("Remove this game?", b, "Remove", really_remove); }
  else if (a % 1000 == 4 && a < 3000) gset("low_memory", cycle(AOO, gget("low_memory", "auto"), d)); else if (a % 1000 == 5 && a < 3000) gset("graphics", cycle(DRAWN, gget("graphics", "auto"), d)); else if (a % 1000 == 6 && a < 3000) gset("fps", strcmp(gget("fps", "0"), "1") ? "1" : "0"); T += .6f;
}

// teaching a pad whose buttons the kernel has no names for
static struct { int dev, at; char map[700], last[16]; float t; } LN; static const struct { const char *k, *say; } LS[] = {{"a", "A: the lower button"}, {"b", "B: the right one"}, {"x", "X: the left one"}, {"y", "Y: the upper one"}, {"up", "Up on the d-pad"}, {"down", "Down"}, {"left", "Left"}, {"right", "Right"}, {"lb", "The left shoulder"}, {"rb", "The right shoulder"}, {"lt", "The left trigger"}, {"rt", "The right trigger"}, {"back", "Select, or Back"}, {"start", "Start"}, {"l3", "Press the left stick in"}, {"r3", "Press the right stick in"}, {"guide", "The home or guide button"}};
#define NLS (int)(sizeof LS / sizeof *LS)
bool learning_now(void) { return O.kind == O_LEARN && !O.out; }
void learn_open(void) { memset(&LN, 0, sizeof LN); LN.dev = -1; open_(O_LEARN); sound(S_OPEN); ask("learn on"); LN.t = T; }
static void learn_next(const char *w) { char b[40]; snprintf(b, sizeof b, "%s%s=%s", *LN.map ? " " : "", LS[LN.at].k, w); if (strlen(LN.map) + strlen(b) < sizeof LN.map) strcat(LN.map, b); LN.at++; LN.t = T; sound(S_OK); if (LN.at >= NLS) { ask("learn off"); ask("teach %d %s", LN.dev, LN.map); toast("Learned. It will be known from now on"); shut(); } }
void learn_raw(int dev, const char *w) { if (T - LN.t < .35f || (LN.dev >= 0 && dev != LN.dev) || LN.at >= NLS) return; char q[20]; snprintf(q, sizeof q, "=%s", w); char *s = strstr(LN.map, q); if (s && (s[strlen(q)] == ' ' || !s[strlen(q)])) return; LN.dev = dev; learn_next(w); }   // (a trigger that is an axis and a button both, or a stick at rest, is not taken twice)
static void learn_draw(float in) {
  if (T - LN.t > 9 && !O.out) { if (LN.dev < 0) { ask("learn off"); shut(); toast("No button was heard"); } else learn_next("none"); } push(); fade(in); box(0, 0, SW, 1080, 0, 0x08050ef0); icon(I_PAD, SW / 2 - 70, 210, 140, GOLD); name(F_TITLE, 64, SW / 2, 440, 1200, CENTER, IVORY, "Set up this controller"); text(F_TEXT, 30, SW / 2, 500, CENTER, DIM, LN.at ? "Wait a moment to skip one it does not have" : "Press each button as it is named"); if (LN.at < NLS) text(F_BOLD, 52, SW / 2, 640, CENTER, GOLD, LS[LN.at].say); float w = 600; box(SW / 2 - w / 2, 740, w, 6, 3, HAIR); box(SW / 2 - w / 2, 740, w * (float)LN.at / NLS, 6, 3, GOLD); float left = 1 - (T - LN.t) / 9; box(SW / 2 - 60 * left, 790, 120 * left, 3, 1.5f, FAINT); pop(); moving = true;
}
static void yes_draw(float in) {
  static const char *no = "Go back"; push(); fade(in); box(0, 0, SW, 1080, 0, 0x06040c90); float w = 860; int n = text_wrap(F_TEXT, 29, SW / 2, 0, w - 140, 42, CENTER, 0, Y.body); float more = n > 3 ? (float)(n - 3) * 42 : 0, h = 420 + more, x = (SW - w) / 2, y = 330 - more / 2 + (1 - in) * 24; soft(x, y, w, h, 26, 90, 0x000000cc); glass(x, y, w, h, 26, 0x140e1ed0); box2(x, y, w, h, 26, 0xffffff12, 0xffffff04); rule2(x, y, w, h, 26, 1.8f, alpha(PALE, .6f), alpha(BRONZE, .5f)); name(F_TITLE, 50, SW / 2, y + 96, w - 100, CENTER, IVORY, Y.title); text_wrap(F_TEXT, 29, SW / 2, y + 160, w - 140, 42, CENTER, DIM, Y.body);
  for (int i = 0; i < 2; i++) { float bx = SW / 2 + (i ? 14 : -334), by = y + h - 110; bool s = Y.sel == i; if (s) lit(bx, by, 320, 68, 14, 1); else box(bx, by, 320, 68, 14, 0xffffff10); text(F_BOLD, 29, bx + 160, by + 44, CENTER, IVORY, i ? Y.yes : no); } pop();
}
void modal_draw(void) {
  if (!O.kind) return; ease(&O.in, O.out ? 0 : 1, 13); if (O.out && O.in < .01f) { O.kind = O_NONE; O.out = false; return; } float in = O.in * O.in * (3 - 2 * O.in); if (rich() && page != &MENU && O.kind != O_LEARN) frost(in);      // (a Pi 5: the page behind goes out of focus, and the glass over it shows the page, not the sky alone)
  if (O.kind == O_YES) yes_draw(in); else if (O.kind == O_LEARN) learn_draw(in); else if (O.kind == O_KEYS) { push(); fade(in); box(0, 0, SW, 1080, 0, 0x06040c70); pop(); keys_draw(in); }
  else if (O.kind == O_SHEET && sg) { push(); fade(in); box(0, 0, SW, 1080, 0, 0x06040c66); pop(); panel(SW - 880, 880, true, in); push(); move((1 - in) * 900, 0); float x = SW - 700; draw_cover(sg, x + 12, 86, 270, 152, 12, 0xffffffff); name(F_TITLE, 46, x + 312, 160, 320, LEFT, IVORY, sg->title); text_fit(F_TEXT, 26, x + 312, 204, 320, LEFT, DIM, sg->by); sheet_rows(); rows_draw(&sr, x, 300, 630, 640, true); static const char *const h[] = {"B", "Close", NULL}; hints(h); pop(); }
}
void modal_key(int k, bool again, int pad) {
  if (again && k != K_UP && k != K_DOWN && k != K_LEFT && k != K_RIGHT && !(O.kind == O_KEYS && k == K_X)) return;
  if (O.kind == O_KEYS) keys_key(k, pad); else if (O.kind == O_SHEET) sheet_key(k); else if (O.kind == O_YES) { if (k == K_LEFT || k == K_RIGHT) { Y.sel ^= 1; sound(S_MOVE); } else if (k == K_B) { shut(); sound(S_BACK); } else if (k == K_A) { bool y = Y.sel; shut(); sound(y ? S_OK : S_BACK); if (y && Y.fn) Y.fn(); } }
}
void modal_text(const char *s) { if (O.kind != O_KEYS) return; if (*s == '\b') kb_del(); else kb_put(s); }
