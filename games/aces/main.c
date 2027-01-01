// Aces of the Hollow, made for the console: a landscape table, a pad in the hands. The rules are rules.c; the screens are here,
// in road.c and in fight.c. The story runs as one long tale that waits for a button or for a card to land (a coroutine:
// `frame()` hands the picture back to the loop below), so that every screen reads from its top to its foot.
#define _GNU_SOURCE
#include "aces.h"
#include "../../src/ui/window.h"
#include "../page/pace.h"
#include <GLES2/gl2.h>
#include <pthread.h>
#include <setjmp.h>
#include <signal.h>
#include <stdarg.h>
#include <time.h>
#include <ucontext.h>
#include <unistd.h>
float T, DT; bool moving; const char *dir_aces; Meta M = {.music = 2, .sound = 2, .maxasc = -1}; Journey J; bool want_auto, pilot; char trick_[80];
static ucontext_t loop_, story_; static jmp_buf home; static int go; static bool in_menu, leaving; static volatile sig_atomic_t told; static float quick = 1, touched;
static void (*s_draw)(void), (*s_over)(void), (*s_ground)(void); static bool stale; static float s_since; static Dlg *lay[6]; static int nlay; static char toast_[90]; static float toast_t = -9; static char shot_[300];

float ease(float *v, float to, float rate) { float d = to - *v; if (fabsf(d) < .002f * (1 + fabsf(to))) { *v = to; return to; } moving = true; return *v += d * (1 - expf(-rate * DT)); }
float pace(void) { return quick * (M.brisk ? .55f : 1); }
void scene(void (*d)(void), void (*over)(void), void (*ground)(void)) { s_draw = d; s_over = over; s_ground = ground; stale = true; s_since = T; fx_clear(); pad_clear(); }
void toast(const char *f, ...) { va_list a; va_start(a, f); vsnprintf(toast_, sizeof toast_, f, a); va_end(a); toast_t = T; }
void shot(const char *p) { snprintf(shot_, sizeof shot_, "%s", p); } void trick(const char *l) { snprintf(trick_, sizeof trick_, "%s", l); }

// ---- what is kept: the journey whole (in a fight, the fight itself, dealer and all), and what the player has set ----
#define SAVE_V 1u
typedef struct { uint32_t magic, ver, size, sum; int uid; Journey j; } Kept;
static Kept kept; static bool due, k_stop; static Meta due_m; static pthread_t k_th; static pthread_mutex_t k_mu = PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t k_cv = PTHREAD_COND_INITIALIZER; static char k_dir[400];
static uint32_t sum(const void *p, size_t n) { const unsigned char *b = p; uint32_t h = 2166136261u; while (n--) h = (h ^ *b++) * 16777619u; return h; }
static void *keeper(void *u) {                                     // a card can take its time over a write: the picture never waits for it
  (void)u; static Kept k; Meta m; char p[500];
  pthread_mutex_lock(&k_mu); for (;;) { while (!due && !k_stop) pthread_cond_wait(&k_cv, &k_mu); if (!due) break; due = false; k = kept; m = due_m; pthread_mutex_unlock(&k_mu);
    if (k.j.on) write_atomic(fmts(p, sizeof p, "%s/journey", k_dir), &k, sizeof k); else unlink(fmts(p, sizeof p, "%s/journey", k_dir));
    char t[600]; int n = snprintf(t, sizeof t, "wins=%d\nbest=%d\nbestname=%s\nmusic=%d\nsound=%d\nmaxasc=%d\nasc=%d\nbrisk=%d\nhelp=%d\ntips=%u\n", m.wins, m.best, m.bestname, m.music, m.sound, m.maxasc, m.asc, m.brisk, m.help, m.tips); write_atomic(fmts(p, sizeof p, "%s/player", k_dir), t, (size_t)n); pthread_mutex_lock(&k_mu); }
  pthread_mutex_unlock(&k_mu); return NULL;
}
void save(void) { pthread_mutex_lock(&k_mu); memset(&kept, 0, sizeof kept); kept.magic = 0x41636573; kept.ver = SAVE_V; kept.size = sizeof kept; kept.uid = card_uid; kept.j = J; if (J.r.done || J.r.dead) kept.j.on = false; kept.sum = sum(&kept.uid, sizeof kept - offsetof(Kept, uid)); due_m = M; due = true; pthread_cond_signal(&k_cv); pthread_mutex_unlock(&k_mu); }
static void load(void) {
  const char *x = getenv("XDG_DATA_HOME"), *h = getenv("HOME"); if (x && *x) fmts(k_dir, sizeof k_dir, "%s/aces", x); else fmts(k_dir, sizeof k_dir, "%s/.local/share/aces", h && *h ? h : "/tmp"); mkdirs(k_dir); char p[500]; Kv k = {0};
  if (kv_load(&k, fmts(p, sizeof p, "%s/player", k_dir))) { M.wins = kv_int(&k, "wins", 0); M.best = kv_int(&k, "best", 0); M.music = kv_int(&k, "music", 2) % 3; M.sound = kv_int(&k, "sound", 2) % 3; M.maxasc = kv_int(&k, "maxasc", -1); M.asc = kv_int(&k, "asc", 0); if (M.asc < 0 || M.asc > 2) M.asc = 0; M.brisk = kv_int(&k, "brisk", 0); M.help = kv_int(&k, "help", 0); M.tips = (unsigned)kv_int(&k, "tips", 0); snprintf(M.bestname, sizeof M.bestname, "%s", kv_get(&k, "bestname", "")); } kv_free(&k);
  size_t n; Kept *q = (Kept *)read_all(fmts(p, sizeof p, "%s/journey", k_dir), &n); if (q && n == sizeof *q && q->magic == 0x41636573 && q->ver == SAVE_V && q->size == sizeof *q && q->sum == sum(&q->uid, sizeof *q - offsetof(Kept, uid))) { J = q->j; if (q->uid > card_uid) card_uid = q->uid; } free(q);
  pthread_create(&k_th, NULL, keeper, NULL);
}
static void kept_close(void) { pthread_mutex_lock(&k_mu); k_stop = true; pthread_cond_signal(&k_cv); pthread_mutex_unlock(&k_mu); pthread_join(k_th, NULL); }

// ---- the story's own waiting ----
static void tricks(void);
static void steer(void) { static uint32_t n; n++; if (n % 3 == 0) pad_push(n % 13 == 0 ? B_B : n % 7 == 0 ? B_DOWN : n % 31 == 0 ? B_RIGHT : B_A); }                    // the tests' own hand: it goes everywhere, and buys what it can
void frame(void) { if (pilot) steer(); swapcontext(&story_, &loop_); if (*trick_) tricks(); if (J.on && !in_menu && s_draw && hit(B_START)) { in_menu = true; menu(); in_menu = false; pad_clear(); } }
void wait_ms(float ms) { float left = ms / 1000 * pace(); while (left > 0) { frame(); left -= DT; } }

// ---- frames, buttons, rows ----
void shade_edges(float a) { Col d = alpha(BLACK, a); box2(0, 0, SW, 260, 0, d, 0); box2(0, 760, SW, 320, 0, 0, d); fx_line(0, 540, 420, 540, 540, false, d, 0); fx_line(SW, 540, SW - 420, 540, 540, false, d, 0); }
void heading(const char *s, float cx, float y, float z, float w) { say(F_TITLE, z, cx, y, CENTER, GOLDC, s); put(spr("rule"), cx - w / 2, y + z * .3f, w, w * 36 / 670, WHITE); }
void button_at(float x, float y, float w, float h, const char *s, bool on, bool off, bool red) {
  push(); if (off) fade(.45f); if (on) { soft(x + 6, y + 6, w - 12, h - 12, 12, 26, glow(red ? 0xff5a3aff : 0xf0a53aff, .5f + .12f * sinf(T * 4))); moving = moving || T - touched < 6; } plate(x, y, w, h, red ? 2 : on ? 1 : 0); float z = h > 70 ? 36 : 29, k = textw(F_TITLE, z, s); if (k > w - 48) z *= (w - 48) / k; say(F_TITLE, z, x + w / 2, y + h / 2 + z * .35f, CENTER, on ? 0xfff0c8ff : PARCH, s); pop();
}
void item_row(int it, float x, float y, float w, float h, bool on, bool off, const char *t, const char *sub, const char *right) {
  push(); if (off) fade(.5f); if (on) soft(x + 4, y + 4, w - 8, h - 8, 10, 22, glow(0xf0a53aff, .42f)); box2(x, y, w, h, 8, on ? 0x33281cff : 0x1b1613ff, on ? 0x201811ff : 0x120f0dff); rule(x, y, w, h, 8, on ? 3 : 1.6f, on ? GOLDC : 0x5a4c38ff); float tx = x + 20, rw = 0; char l[300] = "";
  if (it >= 0) { item_icon(it, x + h / 2 + 6, y + h / 2, h - 14, 1); tx = x + h + 18; t = ITEMS[it].name; item_line(it, l, sizeof l); sub = l; }
  if (right) { rw = textw(F_BOLD, 28, right) + 34; say(F_BOLD, 28, x + w - 22, y + h / 2 + 10, RIGHT, on ? GOLDC : PARCH, right); }
  if (sub && *sub) { say(F_BOLD, 29, tx, y + h * .4f, LEFT, it >= 0 ? tier(ITEMS[it].tier) : BONE, t); float z = 23; while (z > 18 && rich(z, 0, 0, w - (tx - x) - rw - 16, 26, PARCH, sub, false) > 27) z -= 1; rich(z, tx, y + h * .4f + 31, w - (tx - x) - rw - 16, 24, 0xb8ab8aff, sub, true); } else say(F_BOLD, 29, tx, y + h / 2 + 10, LEFT, BONE, t); pop();
}
void figure(int cls, float cx, float foot, float h, Col c) { const Tex *t = hero_pic(cls); float w = h * (float)t->w / (float)(t->h ? t->h : 1); if ((c & 255) > 90) fx_cell(C_GLOW, cx, foot - 4, w * .5f, w * .11f, 0, 0x000000d0); pic(t, cx - w / 2, foot - h, w, h, 0, c); }

// ---- a question, or a page, over what is there ----
static bool rowish(const Opt *o) { return o->it >= 0 || o->sub; }
static void draw_dlg(Dlg *d) {
  float k = clampf((T - d->born) / .16f, 0, 1); if (k < 1) moving = true; box(-400, -100, 2720, 1280, 0, alpha(0x000000b8, k)); push(); fade(k); zoom(.96f + .04f * back(k), 960, 540);
  if (d->page) { d->page(); pop(); return; } float w = d->w ? d->w : 1040, iw = w - 110, h = 56; int nb = 0; for (int i = 0; i < d->n; i++) if (rowish(&d->o[i])) h += 100; else nb++; float bh = d->body ? rich(27, 0, 0, iw, 36, PARCH, d->body, false) + 14 : 0; if (d->title) h += 92; h += d->headh + bh + (nb > 4 ? (float)((nb + 1) / 2) * 82 : nb ? 86 : 0) + 34;
  float x = 960 - w / 2, y = 540 - h / 2, cy = y + 52; panel(x, y, w, h, 2); if (d->title) { heading(d->title, 960, cy + 40, 46, w * .72f); cy += 92; } if (d->head) { d->head(960, cy); cy += d->headh; } if (d->body) { rich(27, x + 55, cy + 26, iw, 36, PARCH, d->body, true); cy += bh; }
  for (int i = 0; i < d->n; i++) if (rowish(&d->o[i])) { Opt *o = &d->o[i]; item_row(o->it, x + 44, cy, w - 88, 92, i == d->cur, o->off, o->t, o->sub, o->right); cy += 100; } cy += 10;
  if (nb) { int per = nb > 4 ? 2 : nb, j = 0; float g = 20, bw = (w - 88 - g * (float)(per - 1)) / (float)per; if (bw > 420) bw = 420; for (int i = 0; i < d->n; i++) if (!rowish(&d->o[i])) { float ox = 960 - (bw * (float)per + g * (float)(per - 1)) / 2 + (float)(j % per) * (bw + g); button_at(ox, cy + (float)(j / per) * 82, bw, 70, d->o[i].t, i == d->cur, d->o[i].off, d->o[i].red); j++; } } pop();
}
int ask(Dlg *d) {
  if (nlay >= 6) return d->cancel; d->born = T; lay[nlay++] = d; pad_clear(); sfx("ui_open", 1, 1); int r = 0; if (d->n) while (d->o[d->cur].off && d->cur < d->n - 1) d->cur++;
  for (;;) { frame(); if (d->page) { if (hit(B_A) | hit(B_B) | hit(B_BACK) | hit(B_X)) break; continue; }
    bool two = d->n > 4 && !rowish(&d->o[0]); int s = 0; if (two) { if (hit(B_LEFT) && d->cur % 2) s = -1; if (hit(B_RIGHT) && !(d->cur % 2)) s = 1; if (hit(B_UP)) s = -2; if (hit(B_DOWN)) s = 2; } else s = (hit(B_DOWN) | hit(B_RIGHT)) - (hit(B_UP) | hit(B_LEFT));
    if (s) { int c = d->cur + s; while (c >= 0 && c < d->n && d->o[c].off) c += s; if (c >= 0 && c < d->n && c != d->cur) { d->cur = c; sfx("ui_click", .5f, 1.2f); } }
    if (hit(B_A) && !d->o[d->cur].off) { r = d->cur; break; } if (hit(B_B) && d->cancel >= 0) { r = d->cancel; break; } }
  nlay--; pad_clear(); sfx("ui_click", 1, 1); return r;
}
void page(void (*draw)(void)) { Dlg d = {.page = draw}; ask(&d); }

// ---- the pages ----

static void hands_table(float x, float y, float w, const Perks *p) {
  for (int i = 1; i < 11; i++) { float ty = y + (float)(i - 1) * 39; int b = p ? p->hand[i] : 0; if (i % 2) box(x, ty - 28, w, 39, 4, 0xffffff0c); char s[30]; say(F_TEXT, 27, x + 16, ty, LEFT, BONE, HANDS[i].name); fmts(s, sizeof s, "× %d", HANDS[i].mult + b); say(F_BOLD, 28, x + w - 16, ty, RIGHT, b ? GOOD : GOLDC, s); if (b) { fmts(s, sizeof s, "(+%d)", b); say(F_TEXT, 23, x + w - 84, ty, RIGHT, GOOD, s); } }
}
static void p_help(void) {
  panel(30, 24, 1860, 1032, 2); heading("How to Play", 960, 98, 48, 760); float x = 82, w = 566, y = 176; Col c = PARCH;
  y += rich(25, x, y, w, 32, c, "You and your foe share one deck and one *Slab* of twenty-five stones. Each round *nine cards* are dealt face up on the middle of it. Hands are *hidden*: you see only how many cards your foe holds, and it sees no more of yours.\n\nCards are laid only on the *rim*. Your turn is one strike, and always *two cards*: they go *across the Slab from each other*, on the two ends of a *row, column or long diagonal* through the middle, and bring it to five. The line is read as a poker hand, and you strike with it: your Attack times the hand.\n\nCards stay where they lie, so each one also stands in the lines that cross it. The four lines along the rim fill up as you both play, and when one of your two cards finishes one, it strikes too. Cards that finish *two lines at once* strike with both, each half again as hard. A line that reads as nothing strikes nothing, but it is spent all the same: spoil the line your foe wanted.\n\nWhen the rim is full, or you both pass in a row, the Slab is swept and *dealt anew*.", true);
  x = 690; w = 520; hands_table(x, 180, w, NULL); y = 606; say(F_BOLD, 27, x, y, LEFT, GOLDC, "Runes"); y += 34; y += rich(24, x, y, w, 30, c, "Three or more cards of one suit in a struck line wake its rune (three, four, five: one, two, three steps).", true) + 10;
  static const char *const R[4] = {"the blow lands a quarter harder for each step.", "the struck one burns at the start of its next three turns.", "its next blow lands a quarter lighter (half, at two steps). A flush of Tides freezes a whole turn.", "you mend a quarter of the blow for each step."}; for (int i = 0; i < 4; i++) { char s[260]; put_in(spr("suit%d", i), x + 18, y - 8, 32, mix(SUITS[i].col << 8 | 255, WHITE, .3f)); fmts(s, sizeof s, "*%s · %s*: %s", SUITS[i].name, SUITS[i].rune, R[i]); y += rich(24, x + 46, y, w - 46, 30, c, s, true) + 8; }
  x = 1256; w = 584; rich(25, x, 176, w, 32, c, "*Your foe* has a plan of its own, and a *skill* that comes round every few turns: its panel says which, and when. Mind the lines along the rim: whoever lays a line's last card strikes with it.\n\nLaying cards and striking fills your *Resolve*. Spend it on your calling's skill, before your strike or after it: the turn waits for you while a skill or a needed draught is ready, until you *end it* with RT.\n\n*Redraw* (LT) throws your hand away for a new one and ends your turn; a Rogue plays on.\n\n*Jokers.* The deck holds two, and either of you may draw them. A joker is a *Hollow* card, *wild*: it stands for whatever rank and suit serve its line best. A Redraw never throws it away. On the Slab it serves whoever finishes the lines it lies in. Beside the deck's count, the star says how many you have not yet seen.\n\nEvery fight is begun whole. Fall, and you rise at the roadside to fight that stop again. The foe keeps its bruises, but that stop earns two stars at most. *Three stars* on a champion or a lord bring finer spoils.", true);
  prompt(870, 1012, B_A, "Understood", true);
}
static void p_kit(void) {
  const Run *r = &J.r; Totals t = totals(r); const Class *c = &CLASSES[r->cls]; const Skill *k = &SKILLS[c->skill]; char s[400]; panel(60, 60, 1800, 960, 2); heading(r->name, 960, 136, 48, 700);
  figure(r->cls, 250, 640, 440, WHITE); float x = 420, y = 236; fmts(s, sizeof s, "*Level %d*\n*%d* Life\n*%d* Attack\n%s", r->lvl, t.max, t.atk, ""); rich(30, x, y, 260, 42, BONE, s, true); if (t.armor) { fmts(s, sizeof s, "*%d* Armour", t.armor); rich(30, x, y + 166, 260, 42, BONE, s, true); }
  fmts(s, sizeof s, "*%s.* %s", c->passive, c->ptext); y = 700; y += rich(25, 110, y, 560, 32, PARCH, s, true) + 16; put_in(spr("sk%d", r->cls), 150, y + 26, 80, WHITE); fmts(s, sizeof s, "*%s* ~(%d Resolve)~ %s", k->name, k->cost, k->text); rich(25, 206, y, 470, 32, PARCH, s, true);
  y = 200; static const char *const none[3] = {"No weapon", "No armour", "No charm"}; int g[5] = {r->weapon, r->armour, r->charms[0], r->charms[1], r->charms[2]}; for (int i = 0; i < 5; i++, y += 112) { int slot = i > 2 ? 2 : i; if (g[i] >= 0) item_row(g[i], 716, y, 620, 102, false, false, NULL, NULL, NULL); else { box(716, y, 620, 102, 8, 0x15110fff); rule(716, y, 620, 102, 8, 1.6f, 0x3a3226ff); put_in(spr(slot == 0 ? "slot_weapon" : slot == 1 ? "slot_armour" : "slot_charm"), 766, y + 51, 62, alpha(WHITE, .3f)); say(F_TEXT, 27, 830, y + 60, LEFT, MUTE, none[slot]); } }
  hands_table(1380, 232, 420, &t.perks); char q[200] = ""; int n = 0; for (int i = 0; i < 4; i++) { int b = t.perks.rune[i] + t.perks.runeAll; if (b) n += snprintf(q + n, sizeof q - (size_t)n, "%s%s +%d", n ? ", " : "", SUITS[i].name, b); } if (n) { fmts(s, sizeof s, "Runes a step stronger: *%s*.", q); rich(24, 1390, 660, 410, 31, PARCH, s, true); }
  prompt(890, 976, B_B, "Close", true);
}
void kit(void) { page(p_kit); }
static void vols(void) { volumes((float)M.music / 2, (float)M.sound / 2); }
void menu(void) {
  static const char *const LV[] = {"off", "half", "full"}; char h[200], a[30], b[30]; const Run *r = &J.r; int cur = 5; fmts(h, sizeof h, "~%s, level %d · %s%s%s~", r->name, r->lvl, CHAPTERS[r->chapter].name, r->asc ? " · " : "", r->asc ? ASCENSIONS[r->asc].name : "");
  for (;;) { fmts(a, sizeof a, "Music: %s", LV[M.music]); fmts(b, sizeof b, "Sounds: %s", LV[M.sound]); Dlg d = {.title = "Aces of the Hollow", .body = h, .o = {{-1, a, 0, 0, 0, 0}, {-1, b, 0, 0, 0, 0}, {-1, M.brisk ? "Pace: brisk" : "Pace: steady", 0, 0, 0, 0}, {-1, "Rules", 0, 0, 0, 0}, {-1, "Title", 0, 0, 0, 0}, {-1, "Back", 0, 0, 0, 0}}, .n = 6, .cur = cur, .cancel = 5, .w = 900}; cur = ask(&d);
    if (cur == 0) { M.music = (M.music + 2) % 3; vols(); save(); } else if (cur == 1) { M.sound = (M.sound + 2) % 3; vols(); save(); sfx("ui_click", 1, 1); } else if (cur == 2) { M.brisk = !M.brisk; save(); toast(M.brisk ? "Brisk: the foe plays quicker" : "Steady: every card in its time"); } else if (cur == 3) page(p_help); else if (cur == 4) { save(); go = GO_TITLE; longjmp(home, 1); } else return; }
}

// ---- the title ----
static int tcur, tn; static const char *tlist[4];
static void embers_up(int k) { static float t; if (T > t) { t = T + rf(.12f, .3f); air(k, 0, 700, 1920, 420); } }
static void g_title(void) { wall(4, 0x0a0607d8); push(); fx_cell(C_GLOW, SW / 2, 1120, SW * .62f, 560, 0, glow(0x7a2a10ff, .55f)); fx_cell(C_GLOW, SW / 2, 250, 900, 330, 0, glow(0x40281cff, .5f)); pop(); shade_edges(.75f); }
static void d_title(void) {
  embers_up(0); moving = moving || T - s_since < 1.6f; const Tex *l = one_pic("title"); float k = outc((T - s_since) / .7f); push(); fade(k); pic(l, 960 - 560, 54 - 14 * (1 - k), 1120, 371, 0, WHITE); pop();
  static const char *const F[5] = {"blades_a", "embers_a", "joker_big", "tides_a", "graves_a"}; static const int ord[5] = {0, 1, 2, 3, 4}; for (int j = 0; j < 5; j++) { int i = ord[j]; float q = back((T - s_since - .25f - (float)j * .08f) / .5f), a = ((float)i - 2) * .235f * q + .012f * sinf(T * .7f + (float)i); if (q <= 0) continue; const Tex *t = one_pic(F[i]); push(); fade(clampf(q * 2, 0, 1)); turn(a, 610, 1290 + 90); soft(610 - 146 + 6, 560 + 200 * (1 - q) + 14, 280, 392, 16, 30, 0x000000b0); pic(t, 610 - 140, 556 + 200 * (1 - q), 280, 392, 0, WHITE); pop(); }
  for (int i = 0; i < tn; i++) { float q = outc((T - s_since - .4f - (float)i * .07f) / .4f); push(); fade(q); move(40 * (1 - q), 0); button_at(1120, 500 + (float)i * 104, 520, 86, tlist[i], i == tcur, false, false); pop(); }
  char f[160]; if (M.wins || M.best) { fmts(f, sizeof f, "%s", ""); int n = 0; if (M.wins) n = snprintf(f, sizeof f, "Thrones taken: %d%s%s%s", M.wins, M.maxasc > 0 ? " (" : "", M.maxasc > 0 ? ASCENSIONS[M.maxasc].name : "", M.maxasc > 0 ? ")" : ""); if (M.best) snprintf(f + n, sizeof f - (size_t)n, "%sFurthest: %s", n ? "  ·  " : "", M.bestname); } else fmts(f, sizeof f, "A game of the Velscour deck"); say(F_TEXT, 26, 1380, 1000, CENTER, DIMC, f);
}
static int title(void) {
  J.fighting = J.fighting && J.on; music("title"); scene(d_title, NULL, g_title); tn = 0; if (J.on) tlist[tn++] = "Continue"; tlist[tn++] = "New Journey"; tlist[tn++] = "How to Play"; tlist[tn++] = "Leave the Table"; tcur = 0;
  for (;;) { frame(); int s = hit(B_DOWN) - hit(B_UP); if (s) { tcur = (tcur + s + tn) % tn; sfx("ui_click", .5f, 1.2f); } if (!hit(B_A) && !(tcur == 0 && hit(B_START))) continue; sfx("ui_click", 1, 1); int w = tcur + !J.on;
    if (w == 0) return GO_RESUME; if (w == 2) page(p_help); else if (w == 3 && !pilot) { leaving = true; for (;;) frame(); }
    else if (!J.on) return GO_PICK; else if (w == 1) { Dlg d = {.title = "A new journey?", .body = "The journey you were on will be forgotten.", .o = {{-1, "Keep it", 0, 0, 0, 0}, {-1, "Begin anew", 0, 0, 0, 1}}, .n = 2, .cancel = 0, .w = 860}; if (ask(&d) == 1) return GO_PICK; } }
}

// ---- who walks the road ----
static int pc, pa; static float pk[6];
static void g_pick(void) { wall(0, 0x0b0908d0); shade_edges(.7f); }
static void d_pick(void) {
  heading("Who walks the road?", 960, 84, 46, 760); char s[400]; for (int i = 0; i < 6; i++) { float x = 36 + (float)i * 310, k = ease(&pk[i], i == pc, 12); push(); box2(x + 8, 134, 282, 452, 6, mix(0x14100eff, 0x3a2a18ff, k), 0x0b0908ff); if (k > .01f) fx_cell(C_GLOW, x + 149, 380, 200, 250, 0, glow(0xc07a30ff, .5f * k)); figure(i, x + 149, 566 - 2 * k, 392 + 26 * k, mix(0x6e6a66ff, WHITE, k)); nine(k > .5f ? "frame_grand" : "frame_plain", 30, x, 126, 298, 468, 28, mix(0x8a8078ff, WHITE, k)); pop(); box2(x + 40, 548, 218, 46, 8, 0x1c1613ff, 0x0e0b0aff); rule(x + 40, 548, 218, 46, 8, 1.6f, mix(0x5a4c38ff, GOLDC, k)); say(F_TITLE, 27, x + 149, 580, CENTER, mix(DIMC, 0xfff0c8ff, k), CLASSES[i].name); }
  const Class *c = &CLASSES[pc]; const Skill *k = &SKILLS[c->skill]; panel(36, 616, 1848, 296, 1); say(F_TITLE, 42, 84, 690, LEFT, GOLDC, c->name); put_in(spr("i_heart"), 100, 736, 32, BAD); fmts(s, sizeof s, "%d Life", c->hp); float x = 126 + say(F_BOLD, 28, 126, 746, LEFT, BONE, s) + 40; put_in(spr("e0"), x, 736, 32, BONE); fmts(s, sizeof s, "%d Attack", c->atk); say(F_BOLD, 28, x + 26, 746, LEFT, BONE, s); rich(26, 84, 796, 500, 34, PARCH, c->play, true);
  box(640, 660, 2, 208, 0, 0x5a4c3880); fmts(s, sizeof s, "*%s.* %s", c->passive, c->ptext); rich(27, 676, 696, 510, 37, PARCH, s, true); box(1226, 660, 2, 208, 0, 0x5a4c3880); put_in(spr("slot_on"), 1314, 728, 124, WHITE); put_in(spr("sk%d", pc), 1314, 728, 98, WHITE); fmts(s, sizeof s, "*%s* ~(%d Resolve)~\n%s", k->name, k->cost, k->text); rich(26, 1396, 696, 440, 33, PARCH, s, true);
  say(F_TEXT, 26, 60, 966, LEFT, DIMC, "Ascension"); x = 190; for (int i = 0; i < 3; i++) { fmts(s, sizeof s, "%s%s", ASCENSIONS[i].name, i && M.maxasc >= i ? " ★" : ""); x += chip(x, 943, s, i == pa ? 1 : 0) + 14; } say(F_TEXT, 25, x + 14, 967, LEFT, PARCH, ASCENSIONS[pa].text);
  float px = 60; px = prompt(px, 1034, B_LEFT, "Calling", true); prompt(px, 1034, B_LB, "", true); px = prompt(px + 50, 1034, B_RB, "Ascension", true); px = prompt(px, 1034, B_A, "Begin", true); prompt(px, 1034, B_B, "Back", true);
}
static int pick(void) {
  pa = M.asc; scene(d_pick, NULL, g_pick); memset(pk, 0, sizeof pk);
  for (;;) { frame(); int s = hit(B_RIGHT) - hit(B_LEFT); if (s) { pc = (pc + s + 6) % 6; sfx("ui_click", 1, 1); } s = hit(B_RB) - hit(B_LB); if (s) { pa = (pa + s + 3) % 3; M.asc = pa; sfx("ui_click", .7f, 1.2f); } if (hit(B_B)) { sfx("ui_close", 1, 1); return GO_TITLE; }
    if (hit(B_A) | hit(B_START)) { sfx("equip", 1, 1); memset(&J, 0, sizeof J); J.on = true; J.at = -1; run_new(&J.r, pc, "", (int)((uint32_t)now_ms() * 2654435761u >> 1), pa); save(); return GO_ROAD; } }
}

// ---- the end of the road ----
static struct { char l[12], r[60]; } et[10]; static int en, ecur;
static void g_end(void) { wall(4, 0x0a0607c8); fx_cell(C_GLOW, SW / 2, 420, 1000, 620, 0, glow(0x8a5a1cff, .6f)); shade_edges(.7f); }
static void d_end(void) {
  embers_up(1); embers_up(0); heading("The Table Is Yours", 960, 170, 82, 1000); rich(30, 420, 262, 1080, 40, PARCH, "The last hand lies burning on the Slab, and Castle Velscour has no lord to deal another.", true); figure(J.r.cls, 480, 930, 560, WHITE); panel(760, 330, 760, (float)en * 52 + 70, 2);
  for (int i = 0; i < en; i++) { float y = 398 + (float)i * 52; say(F_TEXT, 30, 812, y, LEFT, DIMC, et[i].l); say(F_BOLD, 31, 1468, y, RIGHT, BONE, et[i].r); } button_at(760, 920, 370, 78, "New Journey", ecur == 0, false, false); button_at(1150, 920, 370, 78, "Title", ecur == 1, false, false);
}
static int ending(void) {
  Run *r = &J.r; if (pilot) vlog("aces: the throne, level %d, %d falls", r->lvl, r->stats.falls); M.wins++; M.best = 60; snprintf(M.bestname, sizeof M.bestname, "the Throne"); if (r->asc > M.maxasc) M.maxasc = r->asc; J.on = false; save(); music("title"); sfx("levelup", 1, 1); en = 0; ecur = 0;
#define ROW(a, ...) (snprintf(et[en].l, sizeof et[en].l, "%s", a), snprintf(et[en].r, sizeof et[en].r, __VA_ARGS__), en++)
  ROW("Calling", "%s, level %d", CLASSES[r->cls].name, r->lvl); if (r->asc) ROW("Ascension", "%s", ASCENSIONS[r->asc].name); ROW("Foes felled", "%d", r->stats.kills); ROW("Stars", "%d of %d", r->stats.stars, r->stats.kills * 3); ROW("Falls", "%d", r->stats.falls); ROW("Lines", "%d", r->stats.lines); ROW("Best blow", "%d", r->stats.best); if (J.hand) ROW("Finest hand", "%s", HANDS[J.hand].name);
  scene(d_end, NULL, g_end); for (;;) { frame(); if (hit(B_LEFT) | hit(B_RIGHT)) { ecur = !ecur; sfx("ui_click", .5f, 1.2f); } if (hit(B_A)) return ecur ? GO_TITLE : GO_PICK; if (hit(B_B)) return GO_TITLE; }
}

// ---- the story ----
static void first_help(void) { if (!M.help) { M.help = true; save(); page(p_help); } } void (*help_once)(void) = first_help;
static int resume(void) { if (J.won) { aside(); return GO_SPOILS; } if (J.at < 0) return GO_ROAD; if (J.fighting) return battle(true); return GO_ENTER; }
static int enter(void) { int t = J.r.map[J.at].type; return t <= ND_BOSS ? battle(false) : t == ND_CAMP ? camp() : t == ND_SHOP ? shop() : shrine(); }
static int leave(void) {
  Run *r = &J.r; int depth = stop_no(r->row + 1); if (depth > M.best) { M.best = depth; snprintf(M.bestname, sizeof M.bestname, "%s, stop %d", CHAPTERS[r->chapter].name, depth); } J.at = -1; J.won = J.fighting = J.taken = false; memset(&J.stop, 0, sizeof J.stop); int how = advance(r); if (pilot) vlog("aces: stop %d, level %d, %d gold, %d falls", depth, r->lvl, r->gold, r->stats.falls); if (how == ON_WON) return GO_END; save(); return how == ON_CHAPTER ? GO_LEAVE : GO_ROAD;
}
static void story(void) {
  setjmp(home); nlay = 0; in_menu = false; fx_clear(); pad_clear();
  for (;;) switch (go) { case GO_PICK: go = pick(); if (go == GO_ROAD) go = road(true); break; case GO_ROAD: go = road(false); break; case GO_ENTER: go = enter(); break; case GO_RESUME: go = resume(); break; case GO_SPOILS: go = spoils(); break; case GO_LEAVE: go = leave(); if (go == GO_LEAVE) go = road(true); break; case GO_END: go = ending(); break; default: go = title(); }
}
static void tricks(void) {                                         // for the tests: a journey set down where it is wanted
  char l[80]; memcpy(l, trick_, sizeof l); *trick_ = 0; int c = 0, s = 7, ch = 0, row = 0, g = 0;
  if (sscanf(l, "run %d %d %d %d %d", &c, &s, &ch, &row, &g) >= 1) { memset(&J, 0, sizeof J); J.on = true; J.at = -1; run_new(&J.r, c, "", s, 0); for (int i = 0; i < ch; i++) { J.r.row = 10; advance(&J.r); J.r.lvl += 2; } J.r.row = row - 1; J.r.gold += g; M.help = true; M.tips = ~0u; go = GO_ROAD; longjmp(home, 1); }
  if (!strcmp(l, "auto")) want_auto = true; else if (!strcmp(l, "pilot")) pilot = true; else if (!strcmp(l, "end")) { go = GO_END; longjmp(home, 1); } else if (!strncmp(l, "say ", 4)) toast("%s", l + 4); else if (!strcmp(l, "tips")) M.tips = 0; else if (J.fighting && sscanf(l, "hp %d %d %d", &J.B.sides[0].hp, &J.B.sides[1].hp, &J.B.sides[0].res) == 3) moving = true;
}

// ---- the loop ----
static void stage(void) { float k = SW < 1920 ? SW / 1920 : 1; move((SW - 1920 * k) / 2, (1080 - 1080 * k) / 2); zoom(k, 0, 0); }
static void ground(void *u) { (void)u; push(); s_ground(); pop(); }
void staged(void (*f)(void)) { push(); stage(); f(); pop(); }
static void draw(void) {
  static Tex bg; static int bw, bh; int w, h; win_size(&w, &h); gfx_begin(w, h, false); float sx, sy; fx_shaken(&sx, &sy);
  if (s_ground) { if (stale || bw != w || bh != h) { gfx_bake(&bg, ground, NULL); stale = false; bw = w; bh = h; } pic(&bg, 0, 0, SW, 1080, 0, WHITE); if (sx != 0 || sy != 0) pic(&bg, sx, sy, SW, 1080, 0, WHITE); }
  push(); stage(); push(); move(sx, sy); if (s_draw) s_draw(); fx_draw(); if (s_over) s_over(); pop(); for (int i = 0; i < nlay; i++) draw_dlg(lay[i]);
  float q = T - toast_t; if (q < 2.2f) { moving = true; push(); fade(clampf(q * 8, 0, 1) * clampf((2.2f - q) * 4, 0, 1)); float tw = textw(F_BOLD, 30, toast_) + 70; panel(960 - tw / 2, 940, tw, 78, 0); say(F_BOLD, 30, 960, 990, CENTER, GOLDC, toast_); pop(); } pop();
  float k = 1 - (T - s_since) / .28f; if (k > 0) { box(0, 0, SW, 1080, 0, alpha(BLACK, k)); moving = true; } gfx_end();
  if (*shot_) { unsigned char *b = malloc((size_t)w * (size_t)h * 4); glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, b); char p[320]; FILE *f = fopen(fmts(p, sizeof p, "%s.tmp", shot_), "wb"); if (f) { fprintf(f, "P6 %d %d 255\n", w, h); for (int y = h - 1; y >= 0; y--) for (int x = 0; x < w; x++) fwrite(b + (y * w + x) * 4, 1, 3, f); fclose(f); rename(p, shot_); } free(b); *shot_ = 0; }
  win_swap();
}
static void on_term(int s) { (void)s; told = 1; }
int main(void) {
  static char d[400]; const char *e = getenv("ACES"); if (e && *e) snprintf(d, sizeof d, "%s", e); else { fmts(d, sizeof d, "%s/../aces/names.txt", dir_share()); if (access(d, R_OK)) snprintf(d, sizeof d, "/usr/share/aces"); else d[strlen(d) - 10] = 0; } dir_aces = d;
  e = getenv("ACES_PACE"); if (e) quick = clampf((float)atof(e), .01f, 1); struct sigaction sa = {.sa_handler = on_term}; sigaction(SIGTERM, &sa, NULL); sigaction(SIGINT, &sa, NULL); signal(SIGPIPE, SIG_IGN); int64_t t0 = now_ms();
  gfx_dir = dir_aces; gfx_fonts[F_TITLE] = "Cinzel-Bold.ttf"; gfx_fonts[F_TEXT] = "AlegreyaSans-Medium.ttf"; gfx_fonts[F_BOLD] = "AlegreyaSans-ExtraBold.ttf"; win_name = "Aces of the Hollow"; win_key = pad_key; if (!win_open(false)) return 1; if (!gfx_init()) { vlog("aces: no way to draw"); return 1; } if (!look_init()) { vlog("aces: its pictures are not in %s", dir_aces); return 1; }
  rules_init(); fx_init(); load(); pad_open(); snd_open(); vols(); if (getenv("ACES_QUICKHELP")) M.help = true; vlog("aces: ready after %d ms", (int)(now_ms() - t0));
  size_t sz = 1 << 20; void *st = malloc(sz); getcontext(&story_); story_.uc_stack.ss_sp = st; story_.uc_stack.ss_size = sz; story_.uc_link = &loop_; makecontext(&story_, story, 0); int64_t last = now_ms(); float drawn = 0; long n = 0; int64_t since = last; bool shown = false; int64_t seen = last;
  while (!told && !leaving) {
    struct pollfd f[12]; int c = 0; f[c++] = (struct pollfd){.fd = win_fd(), .events = POLLIN}; c += pad_fds(f + c, 11); float now = (float)((double)(now_ms() - t0) / 1000), gap = moving || fx_live() ? 0 : now - touched > 90 ? .1f : .031f; int wait = win_ready() ? (int)((drawn + gap - now) * 1000) : 50; if (wait < 0) wait = 0;
    if (poll(f, (nfds_t)c, wait) < 0) continue; if (!win_pump()) break; for (int i = 1; i < c; i++) if (f[i].revents) { touched = now; moving = true; } int64_t ms = now_ms(); if (ms - seen > 1000) t0 += ms - seen; seen = ms;      // (it was frozen, for hours perhaps: that time has not gone by here. T would get so large that it goes on in leaps)
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); double a = (double)ts.tv_sec * 1e3 + (double)ts.tv_nsec * 1e-6 - (double)t0; if (win_ready() && (moving || fx_live())) a = pc_beat(a); T = fmaxf(T, (float)(a / 1000)); pad_poll();      // (while something moves: by the screen's own even pace, games/page/pace.c)
    if (!win_ready() || (T - drawn < gap && !moving)) continue;
    DT = clampf((float)(ms - last) / 1000, 0, .1f); last = ms; drawn = T; moving = false; swapcontext(&loop_, &story_); if (!in_menu) fx_tick(DT); for (int i = 0; pilot && i < 40 && !leaving; i++) { t0 -= 50; T += .05f; DT = .05f; swapcontext(&loop_, &story_); fx_tick(DT); } draw(); if (!shown && n) { shown = true; tell_console("shown"); } n++; if (getenv("ACES_RATE") && ms - since > 5000) { vlog("aces: %.1f pictures a second", (double)n * 1000 / (double)(ms - since)); n = 0; since = ms; }
  }
  save(); snd_close(); kept_close(); win_close(); free(st); return 0;
}
