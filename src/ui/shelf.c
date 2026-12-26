// The shelf: games that do not come with the console and can be had, each when it is asked for. What there is and the fetching is vesper-web's (`shelf`, `get`, `drop`); here they are looked at, asked for, played and put back.
// What has been asked for stands in <data>/shelf/want, a line each: it goes on by itself, one after another, whenever the screens are there, over a game played in between and over a power cut.
#define _GNU_SOURCE
#include "ui.h"
#include <dirent.h>
#include <math.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/statvfs.h>
#include <unistd.h>
typedef struct { char id[104], title[90], by[160], about[500], players[60], licence[160], from[160], file[120], pic[500]; long long bytes, room; int order; bool here, newer, young; Tex tex; int tried; } Item;      // young: it asks for a later console than this one
void busy(float cx, float cy, float r); enum { MOST = 120, COLS = 3 }; static Item *it; static int n, sel; static Spr lp[MOST]; static float ly; static pid_t look, job; static bool looked, looked_ok; static char want[MOST][104]; static int nwant; static float retry_at; static struct { char id[104], phase[24], step[90]; double at, of; } P;
static char *at(char *o, size_t k, const char *f) { return fmts(o, k, "%s/shelf/%s", dir_data(), f); }

// ---- what there is ----
static int by_order(const void *a, const void *b) { const Item *x = a, *y = b; return x->order != y->order ? x->order - y->order : strcasecmp(x->title, y->title); }
static bool later(const char *a, const char *b) { int p[3] = {0}, q[3] = {0}; sscanf(a, "%d.%d.%d", p, p + 1, p + 2); sscanf(b, "%d.%d.%d", q, q + 1, q + 2); for (int i = 0; i < 3; i++) if (p[i] != q[i]) return p[i] > q[i]; return false; }
static void marks(void) { char p[700]; for (int i = 0; i < n; i++) { Kv k = {0}; bool own = kv_load(&k, fmts(p, sizeof p, "%s/library/%s.game", dir_data(), it[i].id)); const char *f = kv_get(&k, "shelf", ""); it[i].here = own && *f; it[i].newer = it[i].here && strcmp(f, it[i].file); kv_free(&k); } }
static void list_read(void) {
  char d[500], p[800], on[104] = ""; if (!it) it = calloc(MOST, sizeof *it); if (!it) return; if (sel < n) snprintf(on, sizeof on, "%s", it[sel].id); for (int i = 0; i < n; i++) tex_free(&it[i].tex); n = 0; DIR *q = opendir(at(d, sizeof d, ".list")); struct dirent *e;
  while (q && (e = readdir(q)) && n < MOST) { size_t l = strlen(e->d_name); if (l < 7 || l > 100 || strcmp(e->d_name + l - 6, ".shelf")) continue; Kv k = {0}; if (!kv_load(&k, fmts(p, sizeof p, "%s/%s", d, e->d_name))) continue; Item *x = &it[n++]; memset(x, 0, sizeof *x); snprintf(x->id, sizeof x->id, "%.*s", (int)(l - 6), e->d_name);
    struct { const char *k; char *o; size_t c; } w[] = {{"title", x->title, sizeof x->title}, {"by", x->by, sizeof x->by}, {"about", x->about, sizeof x->about}, {"players", x->players, sizeof x->players}, {"licence", x->licence, sizeof x->licence}, {"from", x->from, sizeof x->from}, {"file", x->file, sizeof x->file}}; for (size_t i = 0; i < sizeof w / sizeof *w; i++) snprintf(w[i].o, w[i].c, "%s", kv_get(&k, w[i].k, ""));
    x->bytes = atoll(kv_get(&k, "bytes", "0")); x->room = atoll(kv_get(&k, "room", "0")); x->order = kv_int(&k, "order", 500); x->young = later(kv_get(&k, "needs", "0"), VV_VERSION); fmts(x->pic, sizeof x->pic, "%.380s/%.100s.png", d, x->id); kv_free(&k); if (!safe_id(x->id) || !*x->title || !*x->file) n--; }
  if (q) closedir(q); qsort(it, (size_t)n, sizeof *it, by_order); marks(); if (sel >= n) sel = 0; for (int i = 0; *on && i < n; i++) if (!strcmp(it[i].id, on)) sel = i; moving = true; }

// ---- what has been asked for ----
static void want_save(void) { char p[500], b[MOST * 105] = ""; size_t o = 0; for (int i = 0; i < nwant; i++) o += (size_t)snprintf(b + o, sizeof b - o, "%s\n", want[i]); if (o) write_atomic(at(p, sizeof p, "want"), b, o); else unlink(at(p, sizeof p, "want")); }
static void want_read(void) { char p[500], *t = read_all(at(p, sizeof p, "want"), NULL), *s = NULL; nwant = 0; for (char *l = t ? strtok_r(t, "\n", &s) : NULL; l && nwant < MOST; l = strtok_r(NULL, "\n", &s)) if (safe_id(l) && strlen(l) < 104) snprintf(want[nwant++], 104, "%s", l); free(t); }
static int wanted(const char *id) { for (int i = 0; i < nwant; i++) if (!strcmp(want[i], id)) return i; return -1; }
static void want_drop(int i) { if (i < 0) return; memmove(want[i], want[i + 1], sizeof want[0] * (size_t)(nwant - i - 1)); nwant--; want_save(); }
static void want_add(const char *id) { if (wanted(id) >= 0 || nwant >= MOST) return; snprintf(want[nwant++], 104, "%s", id); want_save(); retry_at = 0; }
void shelf_tick(void) {                                                        // called again and again, whatever page is there
  static bool been; if (!been) { been = true; want_read(); } if (job || !nwant || T < 4 || T < retry_at || !N.online) return; memset(&P, 0, sizeof P); snprintf(P.id, sizeof P.id, "%s", want[0]); job = run_web("get", want[0]); }
static const char *title_of(const char *id) { for (int i = 0; i < n; i++) if (!strcmp(it[i].id, id)) return it[i].title; for (int i = 0; i < ngames; i++) if (!strcmp(games[i].id, id)) return games[i].title; return "The game"; }
bool shelf_child(pid_t p, int code) {
  if (look && p == look) { look = 0; looked = true; looked_ok = !code; if (!code) list_read(); else { Kv s = {0}; web_status("shelf", &s); if (page == &SHOP) { toast("%s", kv_get(&s, "error", "No answer. Is the network up?")); if (!n) sound(S_NO); } kv_free(&s); } return true; }
  if (!job || p != job) return false; job = 0; int i = wanted(P.id); if (i < 0) { moving = true; return true; }      // (it was stopped)
  if (!code) { want_drop(i); games_load(); marks(); toast("%s is here. Play!", title_of(P.id)); sound(S_OK); return true; }
  Kv s = {0}; web_status(P.id, &s); if (code == 3 && !N.online) retry_at = T + 20; else { toast("%s: %s", title_of(P.id), kv_get(&s, "error", "It could not be fetched")); sound(S_NO); want_drop(i); } kv_free(&s); return true; }
static void stop(const char *id) { int i = wanted(id); if (i < 0) return; bool now = job && !strcmp(P.id, id); want_drop(i); if (now) kill(job, SIGTERM); toast("%s: stopped", title_of(id)); sound(S_BACK); }      // (what has come of it stays, and it goes on from there when it is asked for again)

// ---- the page ----
static long long left(void) { char p[500]; struct statvfs s; return statvfs(at(p, sizeof p, ""), &s) && statvfs(dir_data(), &s) ? 0 : (long long)s.f_bavail * (long long)s.f_frsize; }
static const char *mb(char *o, size_t k, long long b) { if (b >= 1000000000LL) return fmts(o, k, "%.1f GB", (double)b / 1e9); return fmts(o, k, "%lld MB", b < 1000000 ? 1 : (b + 500000) / 1000000); }
static void shop_open(void) { if (!n) list_read(); else marks(); if (!look && !looked_ok) look = run_web("shelf", "list"); }
static const Page *back_to = &HOME; void shop_from(const Page *p) { back_to = p; }
static void bar(float x, float y, float w, float k) { box(x, y, w, 10, 5, 0xffffff20); if (k > 0) { box(x, y, fmaxf(10, w * fminf(1, k)), 10, 5, GOLD); soft(x, y, fmaxf(10, w * fminf(1, k)), 10, 5, 18, glow(0xe8bc55ff, .35f)); } }
static void shop_draw(void) {
  static int had = -1; if (had != ngames) { had = ngames; marks(); } char a[40], b[40], t[300]; topbar("More games"); float w = 340, h = 191, gx = 30, gy = 84, x0 = 96;
  if (!n) { if (look || !looked) { busy(SW / 2, 480, 60); text(F_TEXT, 30, SW / 2, 600, CENTER, DIM, "Looking at what there is"); } else { name(F_TITLE, 56, SW / 2, 500, 900, CENTER, IVORY, "Nothing to show"); text(F_TEXT, 30, SW / 2, 556, CENTER, DIM, N.online ? "The shelf gave no answer. Try again in a while" : "It needs the network: Settings, Network"); } static const char *const e[] = {"X", "Try again", "B", "Back", NULL}; hints(e); return; }
  if (job) { static float read_at; if (T - read_at > .25f || T < read_at) { read_at = T; Kv s = {0}; if (web_status(P.id, &s)) { snprintf(P.phase, sizeof P.phase, "%s", kv_get(&s, "phase", "")); snprintf(P.step, sizeof P.step, "%s", kv_get(&s, "step", "")); P.at = atof(kv_get(&s, "bytes", "0")); P.of = atof(kv_get(&s, "ofbytes", "0")); } kv_free(&s); } moving = true; }
  int rows = (n + COLS - 1) / COLS; float to = (float)(sel / COLS) * (h + gy) - 240, all = (float)rows * (h + gy) - 790; if (to > all) to = all; if (to < 0) to = 0; ease(&ly, to, 12); clip(0, 136, 1200, 850); push(); move(0, 176 - ly);
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < n; i++) { bool s = i == sel; if (s != pass) continue; Item *g = &it[i]; float p = spr(&lp[i], s, 420, .62f), x = x0 + (float)(i % COLS) * (w + gx), y = (float)(i / COLS) * (h + gy); if (y - ly > 900 || y - ly < -340) continue;
      if (!(g->tried & 1)) { g->tried |= 1; tex_ahead(g->pic, 1024); } if (!(g->tried & 2)) { static float last = -1; if (!tex_waiting(g->pic) && T != last) { last = T; g->tried |= 2; g->tex = tex_load(g->pic); } moving = true; }
      push(); zoom(1 + .05f * p, x + w / 2, y + h / 2); soft(x, y + 12, w, h, 14, 40, 0x000000a8); if (p > .02f) soft(x, y, w, h, 14, 80, glow(0xa04028ff, .8f * fminf(1, p))); box(x, y, w, h, 14, 0x140e18ff); bool mine = g->here || (job && !strcmp(P.id, g->id)); if (g->tex.id) pic_fill(&g->tex, x, y, w, h, 14, mine || s ? 0xffffffff : 0xd8d2dcff);
      int q = wanted(g->id); if (g->here && !g->newer && q < 0) { box(x + w - 48, y + 10, 38, 38, 19, 0x0b0810d0); icon(I_CHECK, x + w - 41, y + 17, 24, GOLD); } else if (g->newer && q < 0) { box(x + w - 48, y + 10, 38, 38, 19, 0x0b0810d0); icon(I_REFRESH, x + w - 41, y + 17, 24, GOLD); }
      if (q >= 0) { box(x, y, w, h, 14, 0x08050cb0); if (job && !strcmp(P.id, g->id)) { bool f = !strcmp(P.phase, "fetching") && P.of > 0; text(F_BOLD, 40, x + w / 2, y + h / 2 + 6, CENTER, IVORY, f ? fmts(t, sizeof t, "%d%%", (int)(P.at * 100 / P.of)) : "..."); bar(x + 30, y + h - 40, w - 60, f ? (float)(P.at / P.of) : 1); } else icon(I_CLOCK, x + w / 2 - 24, y + h / 2 - 24, 48, IVORY); }
      rule(x, y, w, h, 14, 1.2f, 0xffffff26); if (p > .02f) rule2(x - 5, y - 5, w + 10, h + 10, 19, 4, alpha(PALE, fminf(1, p)), alpha(0xd89a3cff, fminf(1, p))); pop(); text_fit(F_TEXT, 25, x + w / 2, y + h + 40, w, CENTER, s ? IVORY : DIM, g->title); if (s) from_at(x, y + 176 - ly, w, h, 14); }
  pop(); unclip();
  Item *g = &it[sel]; float x = 1250, wide = SW - 96 - x, y = 236; static int was = -1; static float in; if (was != sel) { was = sel; in = 0; } ease(&in, 1, 9); push(); fade(in); move((1 - in) * 24, 0);
  name(F_TITLE, 58, x, y, wide, LEFT, IVORY, g->title); text_fit(F_TEXT, 26, x, y + 46, wide, LEFT, GOLD, g->by); y += 104; y += (float)text_wrap(F_TEXT, 28, x, y, wide, 40, LEFT, 0xf3eef0e0, g->about) * 40 + 22;
  struct { int i; const char *s; } L[4]; char s1[80], s2[220]; int k = 0; if (*g->players) L[k].i = I_PAD, L[k++].s = g->players; L[k].i = I_DOWN; L[k++].s = fmts(s1, sizeof s1, "%s to fetch, %s on the card", mb(a, sizeof a, g->bytes), mb(b, sizeof b, g->room)); if (*g->licence) L[k].i = I_CHECK, L[k++].s = fmts(s2, sizeof s2, "Free: %s", g->licence); if (*g->from) L[k].i = I_GLOBE, L[k++].s = g->from;
  for (int i = 0; i < k; i++, y += 46) { icon(L[i].i, x, y - 25, 30, DIM); text_fit(F_TEXT, 25, x + 46, y, wide - 46, LEFT, DIM, L[i].s); } y += 26; int q = wanted(g->id); bool now = job && !strcmp(P.id, g->id);
  const char *say = now ? !strcmp(P.phase, "fetching") && P.of > 0 ? fmts(t, sizeof t, "Fetching: %.0f of %.0f MB", P.at / 1e6, P.of / 1e6) : *P.step ? P.step : "Asking for it" : q >= 0 ? N.online ? "It waits for its turn" : "It waits for the network" : g->newer ? "A newer one is there: X fetches it" : g->here ? "It is on this console" : g->young ? "It asks for a newer console: Settings, System" : ""; if (*say) text_fit(F_BOLD, 28, x, y, wide, LEFT, g->here || q >= 0 ? GOLD : IVORY, say);
  pop(); text(F_TEXT, 24, SW - 96, 960, RIGHT, FAINT, fmts(t, sizeof t, "%s free on the card", mb(a, sizeof a, left())));
  static const char *const hg[] = {"A", "Get it", "START", "Get them all", "B", "Back", NULL}, *const hs[] = {"A", "Stop", "B", "Back", NULL}, *const hp[] = {"A", "Play", "Y", "Remove", "B", "Back", NULL}, *const hn[] = {"A", "Play", "X", "Fetch the newer one", "Y", "Remove", "B", "Back", NULL}; hints(q >= 0 ? hs : g->newer ? hn : g->here ? hp : hg);
}
static bool fits(long long more) { long long need = more + (100LL << 20); for (int i = 0; i < n; i++) if (wanted(it[i].id) >= 0) need += it[i].bytes + it[i].room; if (need <= left()) return true; toast("There is not enough room on the card"); sound(S_NO); return false; }
static void ask_for(Item *g) { if (g->young) { toast("Update the console first: Settings, System"); sound(S_NO); return; } if (!fits(g->bytes + g->room)) return; want_add(g->id); sound(S_OK); if (!N.online) toast("It comes as soon as there is a network"); }
static void all_of_them(void) { for (int i = 0; i < n; i++) if ((!it[i].here || it[i].newer) && !it[i].young) want_add(it[i].id); sound(S_OK); }
static char gone[104]; static void put_back(void) { for (int i = 0; i < ngames; i++) if (!strcmp(games[i].id, gone)) { game_away(&games[i]); break; } marks(); }
static void shop_key(int k, bool again) {
  int was = sel; if (k == K_LEFT && sel % COLS) sel--; else if (k == K_RIGHT && sel % COLS < COLS - 1 && sel + 1 < n) sel++; else if (k == K_UP && sel >= COLS) sel -= COLS; else if (k == K_DOWN && n && sel / COLS < (n - 1) / COLS) { sel += COLS; if (sel >= n) sel = n - 1; } if (sel != was) sound(S_MOVE); if (again) return;
  if (k == K_B) { sound(S_BACK); go(back_to); return; } if (!n) { if (k == K_X && !look) { sound(S_OK); looked = false; look = run_web("shelf", "list"); } return; } Item *g = &it[sel]; int q = wanted(g->id); char b[300], c[40], d[40], e[40];
  if (k == K_A) { if (q >= 0) stop(g->id); else if (g->here) { for (int i = 0; i < ngames; i++) if (!strcmp(games[i].id, g->id)) { start(&games[i]); return; } } else ask_for(g); }
  else if (k == K_X && g->newer && q < 0) ask_for(g);
  else if (k == K_Y && g->here && q < 0) { snprintf(gone, sizeof gone, "%s", g->id); ask_yes("Remove this game?", fmts(b, sizeof b, "%s leaves the card and can be fetched again. What you have saved in it stays.", g->title), "Remove", put_back); }
  else if (k == K_START) { long long get = 0, room = 0; int m = 0; for (int i = 0; i < n; i++) if ((!it[i].here || it[i].newer) && !it[i].young && wanted(it[i].id) < 0) { m++; get += it[i].bytes; room += it[i].room; } if (!m) { toast("They are all here, or on their way"); return; } if (!fits(get + room)) return;
    ask_yes("Get them all?", fmts(b, sizeof b, "%d games: %s to fetch, %s on the card, where %s are free. It goes on by itself, whenever no game is played.", m, mb(c, sizeof c, get), mb(d, sizeof d, room), mb(e, sizeof e, left())), "Get them", all_of_them); }
}
const Page SHOP = {shop_open, shop_draw, shop_key, NULL, 1, .92f, .62f, .5f, .3f, true, false};
