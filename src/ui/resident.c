// The Resident: one of five small people lives on Home. They walk along the tops of the tiles and of the cards under them, and do what is written in share/resident/doings.txt, a line each
// (its head explains the language; the verbs are `step` below). Who they are and what they own is share/resident/cast.txt with a picture for each, drawn by tools/make_residents.py.
// They never ask for a picture of their own: they move in those that Home draws for its background anyway (`moving` stays as it is), so they cost a console that rests nothing.
// Settings: `resident` (wick grimble nyx tumble pym none). What each has been seen doing is kept in <data>/residents, and what has not been seen comes sooner.
#define _GNU_SOURCE
#include "ui.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#define DOT 3.f
enum { WHO = 5, MOST = 700, THINGS = 6, NBITS = 160 };
typedef struct { short x, y, w, h, ox, oy, hx, hy, tx, ty; } Pose; typedef struct { char name[14]; float fps; bool loop; int at, n; } Clip; typedef struct { char name[14]; short x, y, w, h, ox, oy; } Thing;
static const struct { const char *id, *name, *line, *more; } FOLK[WHO] = {
  {"wick", "Wick", "A stub of candle", "Kind, bright, and afraid of draughts."}, {"grimble", "Grimble", "A gargoyle's pup", "Grumbles at everything. Loves all of it."}, {"nyx", "Nyx", "A cat in boots", "Owns this console. Lets you use it."},
  {"tumble", "Sir Tumble", "A small knight in large armour", "Brave first. Careful never."}, {"pym", "Pym", "A ghost of good family", "Polite, curious, and will not say boo."}};
static Pose *pose_; static Clip *clips; static struct { int at, n; } folk[WHO]; static Thing *things; static int nclip, nthing; static Tex sheet[WHO], stuff; static bool asked_[WHO + 1];
static struct { short who; char *id, *when, *say; } D[MOST]; static int nd; static unsigned char seen[WHO][MOST]; static bool unsaved, learnt, bad;

typedef enum { STILL, BOB, SPIN, BOUNCE, JUGGLE, ORBIT, FALL, RISE, ROLL, FLY, SWING, SHAKE, TOSS, WANDER, FLUTTER, GROW, AWAY, NWAY } Way; static const char *const WAYS[NWAY] = {"still", "bob", "spin", "bounce", "juggle", "orbit", "fall", "rise", "roll", "fly", "swing", "shake", "toss", "wander", "flutter", "grow", "away"};
typedef enum { HAND, HEAD, ABOVE, BACK, UNDER, FRONT, HERE, SKY, NSPOT } Spot; static const char *const SPOTS[NSPOT] = {"hand", "head", "above", "back", "under", "front", "here", "sky"};
typedef struct { const Thing *t; Spot at; Way way; float age, x, face, off; int tile; } Held;      // x: how far along its tile, for what stands on the ground
typedef struct { int who, lev, tile, doing, next, left; float f, x, y, face, ct, wait, to, pace, up, rise, size, tosize, spin, tospin, there, tothere, talk, talked, rest, blink, drop; const Clip *clip; bool going, home; char line[400], say[90]; char *p; Held h[THINGS]; short last[24]; int nlast; } Res;
typedef struct { float x, y, vx, vy, t, life, s, r, vr, g; Col c; int k; } Bit; static Bit bits[NBITS]; static int nbits;
static struct { Ledge l[2][SHELF + 2]; int n[2]; float lo[2], hi[2]; int chosen; const Game *g; float title; } H; static int shook = -1; static Res me = {.who = -1}; static unsigned luck_ = 91;
static float rnd(void) { luck_ = luck_ * 1664525u + 1013904223u; return (float)(luck_ >> 8) / 16777216.f; } static float rr(float a, float b) { return a + (b - a) * rnd(); }

// ---- what is written ----
static const Clip *clip_of(int who, const char *n) { for (int i = 0; i < folk[who].n; i++) if (!strcmp(clips[folk[who].at + i].name, n)) return &clips[folk[who].at + i]; return NULL; }
static const Thing *thing_of(const char *n) { for (int i = 0; i < nthing; i++) if (!strcmp(things[i].name, n)) return &things[i]; return NULL; }
static int folk_of(const char *id) { for (int i = 0; i < WHO; i++) if (!strcmp(FOLK[i].id, id)) return i; return -1; }
static int in(const char *const *l, int n, const char *w) { for (int i = 0; i < n; i++) if (!strcmp(l[i], w)) return i; return -1; }
static bool learn(void) {
  if (learnt || bad) return learnt; bad = true; srand((unsigned)now_ms()); luck_ = (unsigned)rand() | 1; char p[400], *s = read_all(fmts(p, sizeof p, "%s/resident/cast.txt", dir_share()), NULL), *l, *m = s; if (!s) return false; size_t lines = 1; for (char *q = s; *q; q++) lines += *q == '\n';
  pose_ = calloc(lines, sizeof *pose_); clips = calloc(lines, sizeof *clips); things = calloc(lines, sizeof *things); if (!pose_ || !clips || !things) return false; int np = 0, w = -1;
  while ((l = strsep(&m, "\n"))) { char n[14]; float f; int lp; Pose q; Thing t; if (sscanf(l, "who %13s", n) == 1) { if ((w = folk_of(n)) >= 0) folk[w].at = nclip; } else if (w < 0) continue; else if (sscanf(l, "clip %13s %f %d", n, &f, &lp) == 3) { Clip *c = &clips[nclip++]; memcpy(c->name, n, sizeof n); c->fps = f; c->loop = lp; c->at = np; folk[w].n++; } else if (sscanf(l, "prop %13s %hd %hd %hd %hd %hd %hd", t.name, &t.x, &t.y, &t.w, &t.h, &t.ox, &t.oy) == 7) things[nthing++] = t; else if (nclip && sscanf(l, "%hd %hd %hd %hd %hd %hd %hd %hd %hd %hd", &q.x, &q.y, &q.w, &q.h, &q.ox, &q.oy, &q.hx, &q.hy, &q.tx, &q.ty) == 10) { pose_[np++] = q; clips[nclip - 1].n++; } }
  free(s); m = read_all(fmts(p, sizeof p, "%s/resident/doings.txt", dir_share()), NULL); if (!m) return false;      // (kept: the doings point into it)
  while ((l = strsep(&m, "\n"))) { if (!*l || *l == '/' || nd >= MOST) continue; char *c = strstr(l, " : "), *a, *i, *w_; if (!c) continue; *c = 0; a = strsep(&l, " "); i = strsep(&l, " "); w_ = l; if (!i || !w_) continue; D[nd].who = (short)(*a == '*' ? -1 : folk_of(a)); D[nd].id = i; D[nd].when = w_; D[nd].say = c + 3; nd++; }
  for (int i = 0; i < WHO; i++) if (!clip_of(i, "stand") || !clip_of(i, "walk") || !clip_of(i, "run")) return false;
  if ((s = m = read_all(fmts(p, sizeof p, "%s/residents", dir_data()), NULL))) { while ((l = strsep(&m, "\n"))) { char a[14], i[24]; int k; if (sscanf(l, "%13s %23s", a, i) == 2 && (k = folk_of(a)) >= 0) for (int d = 0; d < nd; d++) if ((D[d].who < 0 || D[d].who == k) && !strcmp(D[d].id, i)) seen[k][d] = 1; } free(s); }
  bad = false; return learnt = nd > 0;
}
void resident_save(void) {
  if (!unsaved) return; unsaved = false; char p[400], q[400]; FILE *f = fopen(fmts(q, sizeof q, "%s/residents.new", dir_data()), "w"); if (!f) return; for (int w = 0; w < WHO; w++) for (int d = 0; d < nd; d++) if (seen[w][d]) fprintf(f, "%s %s\n", FOLK[w].id, D[d].id); bool ok = !ferror(f); if (fclose(f) || !ok) { unlink(q); return; } rename(q, fmts(p, sizeof p, "%s/residents", dir_data()));
}
static void counted(int who, int *have, int *all) { *have = *all = 0; for (int d = 0; d < nd; d++) if (D[d].who < 0 || D[d].who == who) { ++*all; *have += seen[who][d]; } }
static bool dressed(int who) {      // its pictures, fetched meanwhile
  char p[400]; Tex *t = who < WHO ? &sheet[who] : &stuff; if (t->id) return true; fmts(p, sizeof p, "%s/resident/%s.png", dir_share(), who < WHO ? FOLK[who].id : "props"); if (!asked_[who]) { asked_[who] = true; tex_ahead(p, 2048); return false; } if (tex_waiting(p)) return false; *t = tex_dots(p); return t->id != 0;
}

// ---- specks ----
static const struct { const char *name, *pic; Col c[2]; float s, life, g, up, wide; bool sky; } FX[] = {{"note", "_note", {0xffe08aff, 0x9adcffff}, 1, 1.7f, -40, 60, 50, 0}, {"heart", "_heart", {0xff5a78ff, 0xff9ab0ff}, 1, 1.7f, -50, 50, 50, 0}, {"star", "_star", {0xffe680ff, 0xffffffff}, 1, 1, 160, 190, 170, 0}, {"spark", NULL, {0xffd060ff, 0xffffffff}, 1, .6f, 700, 260, 260, 0}, {"dust", NULL, {0xc8b8a0a0, 0x988870a0}, 2, .7f, -20, 40, 130, 0}, {"smoke", NULL, {0x78708890, 0x58506890}, 3, 1.6f, -70, 60, 50, 0},
  {"snow", "_snow", {0xffffffff, 0xd0e8ffff}, .7f, 4, 14, -60, 90, 1}, {"leaf", "_leaf", {0xd8803cff, 0xb0502cff}, 1, 3.4f, 20, -80, 90, 1}, {"petal", "_petal", {0xffc0d8ff, 0xff90b8ff}, 1, 3.4f, 20, -80, 90, 1}, {"confetti", NULL, {0, 0}, 1.6f, 2.4f, 260, 420, 260, 0}, {"drop", NULL, {0x8ad0ffff, 0xc8ecffff}, 1, .8f, 700, 0, 60, 1}, {"zzz", "_zzz", {0xe0e4ffff, 0xb0b8f0ff}, 1, 2.4f, -20, 50, 26, 0}, {"magic", "_star", {0xc890ffff, 0x90c0ffff}, .7f, 1.1f, -40, 120, 150, 0}, {"soul", "_soul", {0x80ffd0d0, 0xc0fff0d0}, 1, 2, -60, 50, 90, 0}, {"bubble", "_bubble", {0xd0f0ffd0, 0xffd8ffd0}, 1, 2.6f, -36, 50, 80, 0}, {"ember", NULL, {0xffa040ff, 0xffe080ff}, 1, 1.6f, -90, 90, 70, 0}};
static int fx_of(const char *n) { for (size_t i = 0; i < sizeof FX / sizeof *FX; i++) if (!strcmp(FX[i].name, n)) return (int)i; return -1; }
static void fx(const Res *r, int k, int n) {
  if (k < 0 || calm()) return; bool slow = FX[k].life > 1.5f; for (int i = 0; i < n; i++) { Bit *b = &bits[nbits < NBITS ? nbits++ : (int)rr(0, NBITS - .1f)]; float s = r->size; *b = (Bit){r->x + rr(-14, 14) * s, r->y - r->up - rr(30, 80) * s, rr(-1, 1) * FX[k].wide, -FX[k].up * rr(.5f, 1.1f), slow ? -rr(0, .09f) * (float)i : 0, FX[k].life * rr(.7f, 1.2f), DOT * FX[k].s, 0, rr(-3, 3), FX[k].g, FX[k].c[i & 1], k}; if (FX[k].sky) { b->x = r->x + rr(-80, 80); b->y = r->y - r->up - rr(120, 170) * s; } if (!FX[k].c[0]) { static const Col C[] = {0xff5a5aff, 0xffd84aff, 0x4ad0ffff, 0x8aff7aff, 0xd080ffff}; b->c = C[i % 5]; } if (k == 11) b->vx = rr(6, 26); }
}
static void thing(const Thing *t, float x, float y, float s, float rot, float face, Col c) {      // its foot stands at x, y
  if (rot != 0) { push(); turn(rot, x, y - (float)t->h * s * .5f); } float w = (float)t->w * s, u0 = (float)t->x / (float)stuff.w, u1 = (float)(t->x + t->w) / (float)stuff.w; float left = face < 0 ? x - (float)(t->w - t->ox) * s : x - (float)t->ox * s; pic_part(&stuff, left, y - (float)t->oy * s, w, (float)t->h * s, face < 0 ? u1 : u0, (float)t->y / (float)stuff.h, face < 0 ? u0 : u1, (float)(t->y + t->h) / (float)stuff.h, c); if (rot != 0) pop();
}
static void bits_draw(void) {
  for (int i = 0; i < nbits; i++) { Bit *b = &bits[i]; b->t += DT; if (b->t >= b->life) { *b = bits[--nbits]; i--; continue; } if (b->t < 0) continue; b->vy += b->g * DT; b->x += b->vx * DT; b->y += b->vy * DT; b->vx *= expf(-1.2f * DT); float q = b->t / b->life, a = q < .7f ? 1 : (1 - q) / .3f; const char *n = FX[b->k].pic; const Thing *t = n ? thing_of(n) : NULL; Col c = alpha(b->c, a); if (t) thing(t, b->x + (FX[b->k].life > 2 ? 8 * sinf(b->t * 3 + (float)i) : 0), b->y, b->s, FX[b->k].life > 3 ? b->vr * b->t : 0, 1, c); else { float s = b->s * (b->k == 4 || b->k == 5 ? 1 + q * 1.6f : 1); box(b->x - s / 2, b->y - s / 2, s, s * (b->k == 10 ? 2 : 1), 0, c); } }
}

// ---- when ----
static struct tm now_tm(void) { time_t t = time(NULL); struct tm o; localtime_r(&t, &o); const char *f = getenv("VV_HOUR"); if (f) o.tm_hour = atoi(f); return o; }
static bool one(const char *w, const Game *g, const char *on) {
  static struct tm t; static float at = -99; if (T - at > 20 || T < at) { at = T; t = now_tm(); } int h = t.tm_hour, d = t.tm_mday, m = t.tm_mon + 1; extern float idle_for(void);
  if (!strncmp(w, "on=", 3)) return on && !strcmp(w + 3, on); if (on) return false; if (!strncmp(w, "game=", 5)) return g && !strcmp(g->id, w + 5); if (!strcmp(w, "-")) return true; if (!strcmp(w, "night")) return h >= 21 || h < 5; if (!strcmp(w, "late")) return h < 5; if (!strcmp(w, "morning")) return h >= 5 && h < 11; if (!strcmp(w, "noon")) return h >= 11 && h < 15; if (!strcmp(w, "evening")) return h >= 17 && h < 23;
  if (!strcmp(w, "mon")) return t.tm_wday == 1; if (!strcmp(w, "fri")) return t.tm_wday == 5; if (!strcmp(w, "weekend")) return t.tm_wday == 0 || t.tm_wday == 6; if (!strcmp(w, "winter")) return m == 12 || m < 3; if (!strcmp(w, "spring")) return m >= 3 && m < 6; if (!strcmp(w, "summer")) return m >= 6 && m < 9; if (!strcmp(w, "autumn")) return m >= 9 && m < 12;
  if (!strcmp(w, "xmas")) return m == 12 && d >= 18 && d <= 27; if (!strcmp(w, "newyear")) return (m == 12 && d == 31) || (m == 1 && d <= 2); if (!strcmp(w, "halloween")) return m == 10 && d >= 24; if (!strcmp(w, "valentine")) return m == 2 && d == 14; if (!strcmp(w, "fool")) return m == 4 && d == 1;
  if (!strcmp(w, "nopad")) return !npads; if (!strcmp(w, "nonet")) return !N.online && T > 30; if (!strcmp(w, "two")) return npads > 1; if (!strcmp(w, "lowbat")) { for (int i = 0; i < npads; i++) if (padi[i].bat >= 0 && padi[i].bat <= 15) return true; return false; } if (!strcmp(w, "update")) return update_new() != NULL; if (!strcmp(w, "idle")) return idle_for() > 60; if (!strcmp(w, "rare")) return true;
  if (!strcmp(w, "own")) return g && g->own; if (!strcmp(w, "sys")) return g && g->sys; if (!strcmp(w, "port")) return g && (g->port || is_folder(g)); if (!strcmp(w, "web")) return !g || g->web; return false;
}
static float likely(int d, int who, const Game *g, const char *on) {      // 0: not now
  if (D[d].who >= 0 && D[d].who != who) return 0; float k = D[d].who == who ? 3 : 1; char b[80], *s = b, *w; snprintf(b, sizeof b, "%s", D[d].when); bool about = false; while ((w = strsep(&s, ","))) { if (!one(w, g, on)) return 0; if (!strcmp(w, "rare")) k *= .25f; else if (strcmp(w, "-")) about = true; } if (on) { if (strncmp(D[d].when, "on=", 3)) return 0; } else if (about) k *= 2.5f; return seen[who][d] ? k : k * 3;
}
static int choose(Res *r, const char *on) {
  static float k[MOST]; float all = 0; for (int d = 0; d < nd; d++) { k[d] = likely(d, r->who, r->home ? H.g : NULL, on); if (!on) for (int i = 0; i < 24 && i < r->nlast; i++) if (r->last[i] == d) k[d] = 0; else (void)0; else if (d == r->doing) k[d] *= .2f; all += k[d]; } float q = rnd() * all; for (int d = 0; d < nd; d++) if (k[d] > 0 && (q -= k[d]) <= 0) return d; return -1;
}

// ---- what it is at ----
static void play(Res *r, const char *n) { const Clip *c = clip_of(r->who, n); if (!c) c = clip_of(r->who, "stand"); if (c != r->clip) { r->clip = c; r->ct = 0; } else if (!c->loop) r->ct = 0; }
static void empty(Res *r) { for (int i = 0; i < THINGS; i++) if (r->h[i].t && r->h[i].off <= 0) r->h[i].off = .22f; }
static void begin(Res *r, int d) {
  empty(r); r->going = false; r->wait = 0; r->tosize = r->tothere = 1; r->tospin = r->spin = 0; r->left = 0; r->doing = d; if (d < 0) { r->p = NULL; return; } snprintf(r->line, sizeof r->line, "%s", D[d].say); r->p = r->line; if (r->home && !seen[r->who][d]) { seen[r->who][d] = 1; unsaved = true; } r->last[r->nlast++ % 24] = (short)d; if (r->nlast >= 48) r->nlast -= 24;
}
static void settle(Res *r) {      // on which tile it stands, from where it is
  if (!r->home) return; int n = H.n[r->lev]; if (!n) return; const Ledge *l = H.l[r->lev]; int b = 0; float best = 1e9f; for (int i = 0; i < n; i++) { float d = r->x < l[i].x ? l[i].x - r->x : r->x > l[i].x + l[i].w ? r->x - l[i].x - l[i].w : 0; if (d < best) { best = d; b = i; } } r->tile = b; r->f = (r->x - l[b].x) / l[b].w; r->y = l[b].y;
}
static float lo_(const Res *r) { return H.lo[r->home ? r->lev : 0]; } static float hi_(const Res *r) { return H.hi[r->home ? r->lev : 0]; }
static void walk_to(Res *r, float x, const char *how) { float lo = lo_(r), hi = hi_(r); x = x < lo ? lo : x > hi ? hi : x; float d = fabsf(x - r->x); bool quick = !strcmp(how, "run"); r->to = x; r->pace = fmaxf(quick ? 250 : !strcmp(how, "sneak") ? 60 : 90, d / (quick ? 2.6f : 5)); r->going = true; if (d > 1) r->face = (x > r->x ? 1 : -1) * (!strcmp(how, "moonwalk") ? -1.f : 1.f); play(r, !strcmp(how, "go") ? "walk" : how); }
static void hold(Res *r, const char *what, Spot at, Way way) {
  const Thing *t = thing_of(what); if (!t) return; int i = 0; while (i < THINGS && r->h[i].t) i++; if (i == THINGS) i = 0; Held *h = &r->h[i]; float x = r->x + (at == FRONT || at == SKY ? r->face * (float)(16 + t->w / 2) * DOT : 0); if (!r->home || x > hi_(r) + 40 || x < lo_(r) - 40) { if (at == FRONT || at == SKY) { r->face = x > (lo_(r) + hi_(r)) / 2 ? -1 : 1; x = r->x + r->face * (float)(16 + t->w / 2) * DOT; } } *h = (Held){t, at, at == SKY && way == STILL ? FALL : way, 0, x, r->face, 0, r->tile}; if (r->home && H.n[r->lev]) h->x = x - H.l[r->lev][r->tile].x;
}
static void step(Res *r) {      // the next thing it is to do; the short ones all at once
  while (r->p && *r->p) {
    char *s = strsep(&r->p, ";"); while (*s == ' ') s++; char *e = s + strlen(s); while (e > s && e[-1] == ' ') *--e = 0; if (!*s) continue; char *rest = s, *v = strsep(&rest, " "); while (rest && *rest == ' ') rest++; float n = rest ? strtof(rest, NULL) : 0;
    if (!strcmp(v, "say")) { snprintf(r->say, sizeof r->say, "%s", rest ? rest : ""); r->talk = 1.5f + .065f * (float)strlen(r->say); r->talked = 0; continue; }
    if (!strcmp(v, "fx")) { char k[14] = ""; int m = 5; if (rest) sscanf(rest, "%13s %d", k, &m); fx(r, fx_of(k), m); continue; }
    if (!strcmp(v, "with")) { char a[14] = "", b[14] = "hand", c[14] = "still"; if (rest) sscanf(rest, "%13s %13s %13s", a, b, c); int p = in(SPOTS, NSPOT, b), w = in(WAYS, NWAY, c); hold(r, a, p < 0 ? HAND : (Spot)p, w < 0 ? STILL : (Way)w); continue; }
    if (!strcmp(v, "send")) { char a[14] = "", c[14] = ""; if (rest) sscanf(rest, "%13s %13s", a, c); int w = in(WAYS, NWAY, c); for (int i = 0; i < THINGS; i++) if (r->h[i].t && r->h[i].off <= 0 && !strcmp(r->h[i].t->name, a)) { r->h[i].way = w < 0 ? STILL : (Way)w; r->h[i].age = 0; r->h[i].face = r->face; } continue; }
    if (!strcmp(v, "off")) { for (int i = 0; i < THINGS; i++) if (r->h[i].t && r->h[i].off <= 0 && rest && !strcmp(r->h[i].t->name, rest)) { r->h[i].off = .22f; break; } continue; }
    if (!strcmp(v, "clear")) { empty(r); continue; } if (!strcmp(v, "thump")) { if (r->home && !calm()) shook = r->lev ? -1 : r->tile; fx(r, fx_of("dust"), 6); continue; } if (!strcmp(v, "size")) { r->tosize = n; r->wait = .5f; play(r, "stand"); return; }
    if (!strcmp(v, "vanish")) { r->tothere = 0; r->wait = .4f; return; } if (!strcmp(v, "appear")) { r->tothere = 1; r->wait = .4f; play(r, "stand"); return; }
    if (!strcmp(v, "face")) { if (rest && !strcmp(rest, "left")) r->face = -1; else if (rest && !strcmp(rest, "right")) r->face = 1; else if (rest && !strcmp(rest, "turn")) r->face = -r->face; else if (rest && !strcmp(rest, "tile") && r->home) r->face = H.l[0][H.chosen].x + H.l[0][H.chosen].w / 2 > r->x ? 1 : -1; continue; }      // (you: they look out of the picture anyway)
    if (!strcmp(v, "wait")) { r->wait = n > 0 ? n : 1; play(r, "stand"); return; } if (!strcmp(v, "jump")) { r->left = n > 0 ? (int)n : 1; r->rise = 330; play(r, "leap"); return; } if (!strcmp(v, "flip")) { r->left = n > 0 ? (int)n : 1; r->rise = 400; r->tospin = 1; r->spin = 0; play(r, "leap"); return; }
    if (!strcmp(v, "swap")) { if (!r->home || H.hi[!r->lev] - H.lo[!r->lev] < 150) continue; float was = r->y; r->lev = !r->lev; settle(r); r->x = fmaxf(lo_(r), fminf(hi_(r), r->x)); settle(r); r->up = r->y - was; r->rise = r->lev ? 120 : 330; r->drop = 1; if (!r->lev) r->up = was < r->y ? 0 : r->y - was, r->rise = 1180; r->left = 0; play(r, r->lev ? "fall" : "leap"); return; }
    if (!strcmp(v, "go") || !strcmp(v, "run") || !strcmp(v, "sneak") || !strcmp(v, "tiptoe") || !strcmp(v, "moonwalk") || !strcmp(v, "swim")) {
      float lo = lo_(r), hi = hi_(r), x = r->x, side = r->x > (lo + hi) / 2 ? -1 : 1; if (!rest) rest = (char *)"near"; if (*rest == '+' || *rest == '-') { x += n * DOT * r->face; if (x > hi || x < lo) x = r->x - n * DOT * r->face; } else if (!strcmp(rest, "left")) x = lo; else if (!strcmp(rest, "right")) x = hi; else if (!strcmp(rest, "mid")) x = (lo + hi) / 2; else if (!strcmp(rest, "far")) x += side * rr(260, 560); else if (!strcmp(rest, "tile") && r->home && !r->lev) x = H.l[0][H.chosen].x + H.l[0][H.chosen].w * rr(.3f, .7f); else { float d = rr(90, 200) * (rnd() < .6f ? r->face : -r->face); x += x + d > hi || x + d < lo ? -d : d; } walk_to(r, x, v); return; }
    play(r, v); float own = r->clip->loop ? 2 : (float)r->clip->n / r->clip->fps; r->wait = n > 0 ? r->clip->loop ? n : fmaxf(own, n * .7f) : own; return;
  }
  r->p = NULL; r->doing = -1; empty(r); r->tothere = r->tosize = 1; r->rest = calm() ? rr(8, 20) : rr(1.2f, 4); static const char *const IDLE[] = {"stand", "stand", "look", "stand", "sit", "sitlook", "look"}; play(r, IDLE[(int)rr(0, 6.99f)]);
}
static void live(Res *r) {
  if (!r->clip) { play(r, "stand"); r->size = r->tosize = r->tothere = 1; r->face = rnd() < .5f ? -1 : 1; r->rest = r->home ? .6f : rr(.3f, 2); r->doing = -1; } r->ct += DT; r->talked += DT; if (r->talk > 0) r->talk -= DT; r->blink -= DT; if (r->blink < -.14f) r->blink = rr(1.6f, 5);
  float d = r->tosize - r->size; r->size += d * fminf(1, DT * 9); d = r->tothere - r->there; r->there += (d > 0 ? 1 : -1) * fminf(fabsf(d), DT * 3.2f); for (int i = 0; i < THINGS; i++) { Held *h = &r->h[i]; if (!h->t) continue; h->age += DT; if (h->off > 0 && (h->off -= DT) <= 0) h->t = NULL; }
  if (r->rise != 0 || r->up > 0) {      // off the ground
    r->up += r->rise * DT; r->rise -= 1500 * DT; if (r->tospin > 0) r->spin = fminf(1, r->spin + DT * 1.9f); if (r->rise < 0 && r->drop > 0 && r->clip == clip_of(r->who, "leap")) play(r, "fall"); if (r->up <= 0 && r->rise < 0) { r->up = r->rise = r->spin = 0; r->drop = 0; if (--r->left > 0) { r->rise = r->tospin > 0 ? 400 : 330; r->ct = 0; } else { r->tospin = 0; r->wait = .16f; play(r, "land"); } } return;
  }
  if (r->going) { float s = r->pace * DT, a = r->to - r->x; if (fabsf(a) <= s) { r->x = r->to; r->going = false; settle(r); step(r); } else { r->x += a > 0 ? s : -s; settle(r); } return; }
  if (r->wait > 0) { r->wait -= DT; if (r->wait <= 0) step(r); return; } if (r->p) { step(r); return; } r->rest -= DT; if (r->rest <= 0) { begin(r, choose(r, NULL)); step(r); }
}

// ---- drawn ----
static void held(const Res *r, const Pose *q, const Held *h, float s) {
  float a = h->age, x, y, rot = 0, k = 1, f = h->face; bool ground = h->at == FRONT || h->at == HERE || h->at == SKY; float bx = r->x, by = r->y - r->up, lying = r->clip == clip_of(r->who, "lie") ? 1.f : 0.f; if (ground) { x = h->x + (r->home && H.n[r->lev] ? H.l[r->lev][h->tile < H.n[r->lev] ? h->tile : 0].x : 0); y = r->y; } else { f = r->face; x = bx; y = by; }
  switch (h->at) { case HAND: x += (float)q->hx * s * r->face; y -= ((float)q->hy - (h->t->oy > 16 ? 6.f : 3.f)) * s; break; case HEAD: if (lying > 0) { x -= 14 * s * r->face; y -= 8 * s; } else { x += (float)q->tx * s * r->face; y -= (float)q->ty * s; } break; case ABOVE: x += (float)q->tx * s * r->face; y -= (float)(q->ty + 8) * s; break; case BACK: x -= 17 * s * r->face; y = r->y; break; default: break; }
  switch (h->way) { case BOB: y -= (3 + 3 * sinf(a * 3)) * DOT; break; case SPIN: rot = a * 7; break; case BOUNCE: y -= fabsf(sinf(a * 4.5f)) * 14 * DOT; break; case FALL: { float t = a * 1.9f; if (t < 1) y -= (1 - t * t) * 75 * DOT; else y -= fabsf(sinf((t - 1) * 5)) * 7 * DOT * fmaxf(0, 1 - (t - 1) * 1.2f); break; } case RISE: if (h->at != UNDER) { y -= a * a * 60 + a * 60; k = fmaxf(0, 1 - a * .45f); x += 10 * sinf(a * 3); } break;
    case ROLL: x += f * a * 190; rot = f * a * 9; k = fmaxf(0, 1 - a * .5f); break; case FLY: x += f * a * 420; y -= (float)(h->at == FRONT ? 6 : 0) * DOT + 190 * a - 150 * a * a; k = fmaxf(0, 1 - a * .75f); rot = h->t->w > h->t->h ? 0 : f * a * 6; break; case SWING: rot = .35f * sinf(a * 5); break; case SHAKE: x += 1.5f * DOT * sinf(a * 34); break; case TOSS: { float t = fmodf(a, .95f) / .95f; y -= 4 * t * (1 - t) * 26 * DOT; break; } case WANDER: x += 34 * sinf(a * 1.1f); f = cosf(a * 1.1f) > 0 ? -1 : 1; y -= fabsf(sinf(a * 9)) * 3; break;
    case FLUTTER: x += 42 * sinf(a * 1.7f) + 14 * sinf(a * 4.1f); y -= 20 + 16 * sinf(a * 2.9f); f = cosf(a * 1.7f) > 0 ? 1 : -1; break; case ORBIT: x += 60 * cosf(a * 2.6f); y += 40 + 14 * sinf(a * 2.6f); break; case GROW: { float t = fminf(1, a / .6f); s *= .15f + .85f * (1 + 2.4f * powf(t - 1, 3) + 1.4f * (t - 1) * (t - 1)); break; } case AWAY: x += f * a * a * 330; y -= fabsf(sinf(a * 13)) * 6; f = -f; k = fmaxf(0, 1 - a * .7f); break; default: break; }
  if (h->off > 0) { k *= h->off / .22f; s *= .6f + .4f * h->off / .22f; } else if (a < .12f) s *= .6f + .4f * a / .12f; if (k <= .01f) return; Col c = alpha(0xffffffff, k * (ground ? 1 : r->there)); if (h->way == JUGGLE) { for (int i = 0; i < 3; i++) { float t = fmodf(a * .75f + (float)i / 3, 1), u = t * 6.2832f; thing(h->t, x + 15 * DOT * cosf(u), y - 6 * DOT + 9 * DOT * -sinf(u), s, u, 1, c); } return; } thing(h->t, x, y, s, rot, f, c);
}
static void show(Res *r) {
  const Clip *c = r->clip; if (!c || !sheet[r->who].id || !stuff.id) return; int i = (int)(r->ct * c->fps); i = c->loop ? i % c->n : i >= c->n ? c->n - 1 : i; const Clip *b = clip_of(r->who, "blink"); const Pose *q = &pose_[c->at + i]; if (r->blink < 0 && b && !strcmp(c->name, "stand")) q = &pose_[b->at]; float s = DOT * r->size, lift = 0; const Tex *t = &sheet[r->who];
  for (int k = 0; k < THINGS; k++) if (r->h[k].t && r->h[k].at == UNDER && r->h[k].off <= 0) lift = (float)(r->h[k].t->oy - 1) * s + (r->h[k].way == RISE ? fminf(90, r->h[k].age * 34) + 6 * sinf(r->h[k].age * 2) : 0); static float lifted[WHO]; lifted[r->who] += (lift - lifted[r->who]) * fminf(1, DT * 14); lift = lifted[r->who];
  float up = r->up + lift, far = fminf(1, up / 160); soft(r->x - 11 * s, r->y - 3, 22 * s, 5, 2.5f, 8, alpha(0x000000ff, .5f * r->there * (1 - .7f * far))); if (r->who == 0 && !calm() && strcmp(c->name, "out")) { float g = .30f + .04f * sinf(T * 11) + .03f * sinf(T * 17.3f); soft(r->x - 6, r->y - up - 34 * s, 12, 12, 6, 110 * r->size, glow(0xff9a3cff, g * r->there)); }
  Res at = *r; at.up = up; for (int k = 0; k < THINGS; k++) { Held *h = &r->h[k]; if (h->t && (h->at == BACK || h->at == HERE)) held(&at, q, h, DOT); } for (int k = 0; k < THINGS; k++) { Held *h = &r->h[k]; if (h->t && h->at == UNDER) { Res u = *r; if (h->way == RISE) u.up += lift - (float)(h->t->oy - 1) * s; held(&u, q, h, DOT * r->size); } }
  if (r->there > .01f) { float x = r->x, y = r->y - up, w = (float)q->w * s, left = r->face < 0 ? x - (float)(q->w - q->ox) * s : x - (float)q->ox * s, u0 = (float)q->x / (float)t->w, u1 = (float)(q->x + q->w) / (float)t->w; push(); if (r->spin > 0 && r->spin < 1) turn(r->spin * 6.2832f * r->face, x, y - 15 * s); if (r->there < 1) squash(.5f + .5f * r->there, 2 - r->there, x, y); pic_part(t, left, y - (float)q->oy * s, w, (float)q->h * s, r->face < 0 ? u1 : u0, (float)q->y / (float)t->h, r->face < 0 ? u0 : u1, (float)(q->y + q->h) / (float)t->h, alpha(0xffffffff, r->there)); pop(); }
  for (int k = 0; k < THINGS; k++) { Held *h = &r->h[k]; if (h->t && h->at != BACK && h->at != HERE && h->at != UNDER) held(&at, q, h, h->at == HAND || h->at == HEAD ? s : DOT); }
}
static void speak(const Res *r, float lo, float hi, float title) {      // what it says, over its head; beside it where the name of a game stands
  if (r->talk <= 0 || !*r->say) return; float in_ = fminf(1, r->talked / .16f), a = fminf(1, r->talk / .25f) * in_, w = textw(F_BOLD, 23, r->say) + 32, h = 42, x = r->x - w / 2, y = r->y - r->up - 46 * DOT * r->size - h - 6; bool side = title > 0 && x < title + 20; if (side) { x = r->x + 52; y = r->y - r->up - 28 * DOT; if (x + w > hi) x = r->x - 52 - w; } if (x + w > hi) x = hi - w; if (x < lo) x = lo;
  push(); fade(a); zoom(.8f + .2f * in_, r->x, y + h); soft(x, y + 4, w, h, 14, 16, 0x00000090); box(x, y, w, h, 14, 0xf6f0f4ff); if (!side) { push(); turn(.7854f, r->x, y + h - 1); box(r->x - 6, y + h - 7, 12, 12, 2, 0xf6f0f4ff); pop(); } text(F_BOLD, 23, x + 16, y + 29, LEFT, 0x241634ff, r->say); pop();
}

// ---- on Home ----
static char happened[12]; void resident_event(const char *what) { snprintf(happened, sizeof happened, "%s", what); }
const char *resident_name(void) { return me.who >= 0 && learnt && sheet[me.who].id ? FOLK[me.who].name : NULL; }
int resident_shook(void) { int i = shook; shook = -1; return i; }
void resident_home(const Ledge *tiles, int nt, const Ledge *cards, int nc, float words, float title, int chosen, const Game *g) {
  const char *id = kv_get(&set, "resident", "wick"); int who = folk_of(id); if (who < 0) { me.who = -1; return; } if (T < .8f || !learn()) return; if (!dressed(WHO) || !dressed(who)) return; for (int i = 0; i < WHO; i++) if (i != who && sheet[i].id) { tex_free(&sheet[i]); asked_[i] = false; }
  if (nt > SHELF + 2) nt = SHELF + 2; if (nc > SHELF + 2) nc = SHELF + 2; memcpy(H.l[0], tiles, (size_t)nt * sizeof *tiles); memcpy(H.l[1], cards, (size_t)nc * sizeof *cards); H.n[0] = nt; H.n[1] = nc; H.chosen = chosen; H.g = g; H.title = title; if (!nt || !nc) return; H.lo[0] = fmaxf(130, fmaxf(words, title) + 60); H.hi[0] = fminf(SW - 80, tiles[nt - 1].x + tiles[nt - 1].w - 34); H.lo[1] = cards[0].x + 40; H.hi[1] = cards[nc - 1].x + cards[nc - 1].w - 40;
  bool fits = H.hi[0] - H.lo[0] > 150, first = me.who != who; static int was_n = -1; if (first) { bool new_ = me.who != -1; me = (Res){.who = who, .home = true, .lev = fits ? 0 : 1}; me.x = lo_(&me) + (hi_(&me) - lo_(&me)) * rr(.5f, .95f); settle(&me); live(&me); int have, all; counted(who, &have, &all); if (new_ || !have) resident_event("new"); else if (!*happened) resident_event(getenv("VV_LAST") && T < 6 ? "back" : "hello"); was_n = npads; nbits = 0; }
  if (npads != was_n) { if (T > 5) resident_event(npads > was_n ? "pad" : "nopad"); was_n = npads; } if (me.tile >= H.n[me.lev]) me.tile = H.n[me.lev] - 1; const Ledge *l = &H.l[me.lev][me.tile]; float x0 = me.x; me.x = l->x + me.f * l->w; me.y = l->y; if (me.going) me.to += me.x - x0;
  static float moved = -99; static int hops, was_c = -1; if (chosen != was_c) { if (was_c >= 0) { hops = T - moved < .5f ? hops + 1 : 1; moved = T; if (hops == 9) resident_event("hurry"); else if (hops < 3 && !me.lev && me.tile == chosen && me.up <= 0 && rnd() < .6f && me.x >= lo_(&me) && me.x <= hi_(&me)) { resident_event("bump"); } } was_c = chosen; }
  // the ground went from under it: names are read there, or it was carried off the screen
  bool out = me.x < lo_(&me) - 8 || me.x > hi_(&me) + 8; if (!me.lev && !fits && me.up <= 0) { me.lev = 1; float was = me.y; me.x = fmaxf(lo_(&me), fminf(hi_(&me), me.x)); settle(&me); me.up = fmaxf(1, me.y - was); me.rise = 150; me.drop = 1; me.left = 0; me.going = false; begin(&me, -1); play(&me, "fall"); }
  else if (out && T - moved > .30f && !me.going && me.up <= 0) { if (me.x < -60 || me.x > SW + 60) { begin(&me, -1); me.x = rr(lo_(&me), hi_(&me)); settle(&me); me.up = 420; me.rise = -10; me.drop = 1; play(&me, "fall"); resident_event("far"); } else { begin(&me, -1); walk_to(&me, me.x < lo_(&me) ? lo_(&me) + rr(20, 90) : hi_(&me) - rr(20, 90), "run"); } }
  if (*happened && me.up <= 0 && !(out && strcmp(happened, "far"))) { if (!me.going || !strcmp(happened, "call") || !strcmp(happened, "bye")) { int d = choose(&me, happened); *happened = 0; if (d >= 0) { begin(&me, d); step(&me); } } }
  static const char *f; static int fast = 1, upto; static bool asked; if (!asked) { asked = true; f = getenv("VV_DOING"); if (f && !strcmp(f, "all")) fast = 120; }      // (for the desk and tests/resident_play.sh: the same one over and over, or all it can do, one after another and fast)
  for (int k = 0; k < fast; k++) { if (f && !me.p && me.doing < 0 && me.up <= 0) { if (fast == 1) { for (int d = 0; d < nd; d++) if (!strcmp(D[d].id, f) && (D[d].who < 0 || D[d].who == who)) { begin(&me, d); step(&me); break; } } else { while (upto < nd && D[upto].who >= 0 && D[upto].who != who) upto++; if (upto < nd) { begin(&me, upto++); step(&me); } else if (upto++ == nd) vlog("the resident: all done"); } } live(&me); if (fast > 1 && !(me.x > -100 && me.x < SW + 100 && me.y > 0 && me.up < 900 && me.size > .1f)) vlog("the resident: lost at %.0f, %.0f, %.0f up, doing %s", me.x, me.y, me.up, me.doing >= 0 ? D[me.doing].id : "nothing"); }
  show(&me); bits_draw(); speak(&me, 40, SW - 40, me.lev ? 0 : title); static float kept; if (T - kept > 600) { kept = T; resident_save(); }
}

// ==== Settings, Screen, "Who lives on Home": the five side by side, each at what it likes ====
static Res five[WHO]; static int rsel; static Spr rp[WHO + 1]; static bool chosen_;
static void res_open(void) { rsel = folk_of(kv_get(&set, "resident", "wick")); if (rsel < 0) rsel = WHO; for (int i = 0; i <= WHO; i++) rp[i].v = i == rsel; memset(five, 0, sizeof five); for (int i = 0; i < WHO; i++) five[i].who = i; nbits = 0; chosen_ = false; learn(); resident_save(); }
static void res_draw(void) {
  topbar("Who lives on Home"); bool ok = learn(), stuff_ = ok && dressed(WHO); static int was = -1; static float ni; if (was != rsel) { was = rsel; ni = 0; } ease(&ni, 1, 9); int is = folk_of(kv_get(&set, "resident", "wick")); if (is < 0) is = WHO; char b[120] = "Home is empty, and very tidy."; const char *nm = rsel < WHO ? FOLK[rsel].name : "Nobody", *ln = rsel < WHO ? FOLK[rsel].line : "No one at all";
  push(); fade(ni); move((1 - ni) * 30, 0); name(F_TITLE, 92, 97, 304, 1300, LEFT, 0x00000090, nm); name(F_TITLE, 92, 96, 300, 1300, LEFT, IVORY, nm); text(F_TEXT, 32, 100, 360, LEFT, GOLD, ln); text(F_TEXT, 30, 100, 408, LEFT, DIM, rsel < WHO ? FOLK[rsel].more : b); if (rsel < WHO && ok) { int have, all; counted(rsel, &have, &all); text(F_TEXT, 27, SW - 96, 408, RIGHT, FAINT, fmts(b, sizeof b, "You have seen %d of the %d things it does", have, all)); } pop();
  float gap = 20, w = (SW - 192 - gap * WHO) / (WHO + 1), h = 400, y = 480; for (int i = 0; i <= WHO; i++) { float x = 96 + (float)i * (w + gap), p = spr(&rp[i], i == rsel, 420, .62f), k = p < 0 ? 0 : p > 1 ? 1 : p; push(); zoom(1 + .03f * p, x + w / 2, y + h / 2); soft(x, y + 12, w, h, 16, 40, 0x000000a8); glass(x, y, w, h, 16, 0x0e0918b0); box2(x, y, w, h, 16, 0xffffff14, 0xffffff04); lit(x, y, w, h, 16, k * .7f); box2(x + 1, y + h - 92, w - 2, 91, 15, 0xffffff10, 0x00000060); rule(x, y, w, h, 16, 1.2f, 0xffffff26);
    if (i < WHO) { if (ok && stuff_ && dressed(i)) { Res *r = &five[i]; H.lo[0] = x + 70; H.hi[0] = x + w - 70; if (!r->clip) { r->x = x + w / 2; r->y = y + h - 96; } clip(x + 2, y + 2, w - 4, h - 4); live(r); show(r); unclip(); } } else pic(mark(), x + w / 2 - 60, y + h / 2 - 90, 120, 120, 0, alpha(0xffffffff, .25f + .3f * k));
    text(F_BOLD, 30, x + w / 2, y + h - 36, CENTER, i == rsel ? IVORY : DIM, i < WHO ? FOLK[i].name : "Nobody"); if (p > .02f) rule2(x - 5, y - 5, w + 10, h + 10, 21, 4, alpha(PALE, fminf(1, p)), alpha(0xd89a3cff, fminf(1, p))); if (i == is) { box(x + w - 48, y + 12, 36, 36, 18, 0x0b0810e0); icon(I_CHECK, x + w - 42, y + 18, 24, GOLD); } pop(); }
  bits_draw(); for (int i = 0; i < WHO; i++) if (five[i].clip) speak(&five[i], 60, SW - 60, 0); static const char *const g[] = {"A", "Move in", "X", "Something else", "B", "Back", NULL}, *const o[] = {"A", "Choose", "B", "Back", NULL}; hints(rsel < WHO ? g : o);
}
static void res_key(int k, bool again) {
  if (k == K_LEFT || k == K_RIGHT) { int d = k == K_LEFT ? -1 : 1, was = rsel; rsel = again ? (rsel + d < 0 ? 0 : rsel + d > WHO ? WHO : rsel + d) : (rsel + d + WHO + 1) % (WHO + 1); if (rsel != was) sound(S_MOVE); return; } if (again) return;
  if (k == K_X && rsel < WHO && five[rsel].clip) { Res *r = &five[rsel]; r->up = r->rise = 0; begin(r, choose(r, NULL)); step(r); sound(S_OK); } else if (k == K_A) { setting("resident", rsel < WHO ? FOLK[rsel].id : "none"); sound(S_OK); if (rsel < WHO) toast("%s has moved in", FOLK[rsel].name); go(&SETTINGS); } else if (k == K_B) { sound(S_BACK); go(&SETTINGS); }
}
const char *resident_say(void) { int i = folk_of(kv_get(&set, "resident", "wick")); return i < 0 ? "Nobody" : FOLK[i].name; }
const Page RESIDENTS = {res_open, res_draw, res_key, NULL, 2, 0, .7f, .40f, .34f, true, false};
