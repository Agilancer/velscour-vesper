#define _GNU_SOURCE
#include "ui.h"
#include <ctype.h>
#include <dirent.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
extern float want_tint[3]; void busy(float cx, float cy, float r); static pid_t adding, scanning; static char launched[104]; static float launch_t; static Game *cur;
static void aim_tint(const float *t) { memcpy(want_tint, t, sizeof want_tint); }
static const float DUSK[3] = {.10f, .02f, .02f}, SEA[3] = {.07f, .045f, .02f};
static void start(Game *g) { cur = g; snprintf(launched, sizeof launched, "%s", g->id); sound(S_LAUNCH); ask("launch %s", g->id); go(&LOADING); }

// ==== home: the lid. What is in hand shows in the eclipse, and its neighbours lie in the crescents' laps; to change it, a dark moon goes across ====
typedef struct { const char *name, *line; int emblem; const Page *to; } App; static App apps[] = {{"Web Player", "Every game, and new ones from GitHub", A_WEB, &LIBRARY}, {"Settings", "Network, controllers, screen and sound", A_GEAR, &SETTINGS}, {"Power", "Turn off, or start again", A_POWER, NULL}};
#define NAPP 3
#define SHELF 6                                          // so many games, the last played first, stand on home; the Web Player has them all
static int hsel; static float hat; static Rows pw; static bool pw_on; static float pw_in;
static struct { int from, to; float t, dir; } ec = {0, 0, 1, 1};    // the moon's crossing
static int nshelf(void) { return (ngames < SHELF ? ngames : SHELF) + NAPP; }
static void home_open(void) { games_load(); int n = nshelf(); const char *l = getenv("VV_LAST"); if (*launched) l = launched; if (l && *l) for (int i = 0; i < n - NAPP; i++) if (!strcmp(games[i].id, l)) hsel = i; if (hsel >= n) hsel = 0; hat = (float)hsel; ec.from = ec.to = hsel; ec.t = 1; }
static void cross(int to, int dir) { if (ec.t >= .5f) { ec.from = ec.to; ec.t = 0; ec.dir = (float)dir; } ec.to = to; }
static void show(int i, float cx, float cy, float r, float lit) { int ng = nshelf() - NAPP; if (i < ng) face(0, &games[i], cx, cy, r, lit); else if (i < ng + NAPP) face(apps[i - ng].emblem, NULL, cx, cy, r, lit); }
static void home_draw(void) {
  int n = nshelf(), ng = n - NAPP; float d = (float)hsel - hat; while (d > (float)n / 2) d -= (float)n; while (d < -(float)n / 2) d += (float)n; float t = hat + d; ease(&hat, t, 11); while (hat < 0) hat += (float)n; while (hat >= (float)n) hat -= (float)n; float in = page_in * (2 - page_in), cx = SW / 2;
  if (ec.to != hsel && ec.t >= 1) ec.to = hsel; aim_tint(hsel < ng ? games[hsel].tint : DUSK); lid_back(0); extern float tint_now[3]; soft(cx - 300, ECL_Y - 300, 600, 600, 300, 210, tint_col(tint_now, .55f));
  // the neighbours, under the crescents: outward from there they leave the screen, inward they go to the eclipse
  for (int i = 0; i < n; i++) { float o = (float)i - hat; while (o > (float)n / 2) o -= (float)n; while (o <= -(float)n / 2) o += (float)n; float ao = fabsf(o), sg = o < 0 ? -1 : 1; if (ao < .3f || ao > 1.98f) continue;
    float s = ao < 1 ? (ao - .3f) / .7f : 1, far = ao > 1 ? ao - 1 : 0, r = 192 * (.62f + .38f * s), x = cx + sg * (690 - 250 * (1 - s) + 420 * far), y = 528; push(); fade(s * (1 - far) * in); soft(x - r + 6, y - r + 14, r * 2 - 12, r * 2 - 8, r - 6, 46, 0x000000c8); show(i, x, y, r, 1); box2(x - r - 1, y - r - 1, r * 2 + 2, r * 2 + 2, r + 1, 0x0e061c40, 0x0e061c98); rule(x - r - 5, y - r - 5, r * 2 + 10, r * 2 + 10, r + 5, 7, 0x5a3a14ff); rule(x - r - 3, y - r - 3, r * 2 + 6, r * 2 + 6, r + 3, 2.4f, 0xd8a94cff); pop(); }
  lid_front(0); if (ec.t < 1) { ec.t += DT * 2.7f; if (ec.t > 1) ec.t = 1; moving = true; } float u = ec.t, e = u * u * (3 - 2 * u); show(e < .5f ? ec.from : ec.to, cx, ECL_Y, ECL_R, 1); if (ec.t < 1) moon(cx, ECL_Y, ECL_R, ec.dir * (1 - 2 * e) * ECL_R * 2.15f, ECL_R * 1.02f, 90, glow(0xff9a50ff, 1)); lid_ring(cx, ECL_Y, 1, 0xffffffff);
  push(); fade(in); const char *nm = hsel < ng ? games[hsel].title : apps[hsel - ng].name, *by = hsel < ng ? games[hsel].by : "", *ln = hsel < ng ? games[hsel].line : apps[hsel - ng].line; float near = 1 - fminf(1, fabsf(d) * 2.4f); push(); fade(near); move(0, (1 - near) * 12); if (*by) { char up[80]; snprintf(up, sizeof up, "%s", by); for (char *c = up; *c; c++) *c = (char)toupper((unsigned char)*c); track = .26f; text_arc(F_BOLD, 25, cx, ECL_Y, 384, GOLD, up); track = 0; } gold(100, cx, 922, 930, CENTER, nm); text(F_TEXT, 27, cx, 980, CENTER, DIM, ln); pop();
  topbar(NULL, 0); static const char *const g[] = {"A", "Play", "Y", "Options", NULL}, *const o[] = {"A", "Open", NULL}; hints(hsel < ng ? g : o); if (!npads) { icon(I_PAD, 66, 1013, 44, alpha(GOLD, .6f + .4f * sinf(T * 3))); text(F_TEXT, 26, 124, 1045, LEFT, IVORY, "Plug in a controller, or press its button if it is paired"); } else if (!N.online && T > 6) { icon(I_GLOBE, 72, 1018, 34, DIM); text(F_TEXT, 26, 120, 1045, LEFT, DIM, "No network"); } pop();
  ease(&pw_in, pw_on, 13); if (pw_in > .01f) { push(); fade(pw_in); box(0, 0, SW, 1080, 0, 0x0a0514a0); pop(); panel(SW - 800, true, pw_in); push(); move((1 - pw_in) * 700, 0); float x = SW - 480; gold(64, x, 380, 400, LEFT, "Power"); pw.n = 0; row(&pw, R_ACT, 1, I_POWER, "Turn off", NULL); row(&pw, R_ACT, 2, I_REFRESH, "Start again", NULL); rows_draw(&pw, x, 440, 380, 240, true); pop(); }
}
static void home_key(int k, bool again) {
  if (pw_on) { if (k == K_B) { pw_on = false; sound(S_BACK); return; } int a = rows_key(&pw, k); if (a == 1 || a == 2) { sound(S_BELL); ask(a == 1 ? "poweroff" : "reboot"); toast(a == 1 ? "Good night" : "Back in a moment"); pw_on = false; } return; }
  int n = nshelf(), ng = n - NAPP; if (k == K_LEFT || k == K_RIGHT) { hsel = (hsel + (k == K_LEFT ? n - 1 : 1)) % n; cross(hsel, k == K_LEFT ? -1 : 1); sound(S_MOVE); return; } if (again) return; if (k == K_START) { if (hsel >= ng) return; k = K_A; }
  if (k == K_A) { if (hsel < ng) start(&games[hsel]); else { App *p = &apps[hsel - ng]; sound(S_OPEN); if (p->to) go(p->to); else { pw_on = true; pw.sel = 0; pw.y = 0; } } } else if (k == K_Y && hsel < ng) sheet_open(&games[hsel]);
}
void on_power(void) { if (page != &HOME) go(&HOME); pw_on = true; pw.sel = 0; }
const Page HOME = {home_open, home_draw, home_key, NULL};

// ==== the Web Player: all the games, and the two ways to more ====
static int lsel; static float ly; static char filter_[8];
static void lib_open(void) { (void)filter_; games_load(); aim_tint(SEA); if (lsel >= ngames + 2) lsel = 0; }
static void lib_draw(void) {
  float in = page_in * (2 - page_in), w = 384, h = 216, gx = 44, gy = 96, x0 = (SW - (w * 4 + gx * 3)) / 2; lid_back(1); lid_front(0); push(); fade(in); topbar("Web Player", I_GLOBE); int n = ngames + 2, r = lsel / 4; float to = (float)r * (h + gy) - 200; float all = (float)((n + 3) / 4) * (h + gy) - 800; if (to > all) to = all; if (to < 0) to = 0; ease(&ly, to, 14); clip(0, 140, SW, 846); push(); move(0, 176 - ly + (1 - in) * 40);
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < n; i++) { bool s = i == lsel; if (s != pass) continue; float x = x0 + (float)(i % 4) * (w + gx), y = (float)(i / 4) * (h + gy); if (y - ly > 900 || y - ly < -340) continue; push(); if (s) zoom(1.07f, x + w / 2, y + h / 2); if (s) { soft(x, y, w, h, 14, 80, glow(i < ngames ? ((Col)(games[i].tint[0] * 255) << 24 | (Col)(games[i].tint[1] * 255) << 16 | (Col)(games[i].tint[2] * 255) << 8 | 255) : 0x6a1a20ff, 1)); } else soft(x, y + 10, w, h, 14, 40, 0x00000090);
      if (i < ngames) { draw_cover(&games[i], x, y, w, h, 14, s ? 0xffffffff : 0xffffffd8); if (games[i].kept) { box(x + w - 50, y + 12, 38, 38, 19, 0x0b0810d0); icon(I_CHECK, x + w - 43, y + 19, 24, GOLD); } } else { box2(x, y, w, h, 14, 0x150a29ff, 0x0d061bff); rule(x, y, w, h, 14, 2, 0xe9e0ef30); icon(i == ngames ? I_FIND : I_PLUS, x + w / 2 - 38, y + h / 2 - 38, 76, s ? GOLD : DIM); }
      if (s) { rule(x - 6, y - 6, w + 12, h + 12, 20, 6, BRONZE); rule(x - 5, y - 5, w + 10, h + 10, 19, 2.6f, PALE); } pop(); text_fit(F_TEXT, 27, x + w / 2, y + h + (s ? 50 : 42), w, CENTER, s ? IVORY : DIM, i < ngames ? games[i].title : i == ngames ? "Find games on GitHub" : "Add by address"); }
  pop(); unclip(); static const char *const g[] = {"A", "Play", "Y", "Options", "B", "Home", NULL}, *const o[] = {"A", "Open", "B", "Home", NULL}; hints(lsel < ngames ? g : o); if (adding) { text(F_TEXT, 27, 72, 1045, LEFT, GOLD, "Looking at it..."); moving = true; } pop();
}
static void add_at(const char *s) { if (!*s) return; adding = run_web("add", s); toast("Looking for %.80s", s); }
static void scan_who(const char *who) { char s[100]; snprintf(s, sizeof s, "%s", who); if (!*s) return; setting("github", s); scanning = run_web("scan", s); go(&FIND); }
static void lib_key(int k, bool again) {
  int n = ngames + 2, was = lsel; if (k == K_LEFT && lsel % 4) lsel--; else if (k == K_RIGHT && lsel % 4 < 3 && lsel + 1 < n) lsel++; else if (k == K_UP && lsel >= 4) lsel -= 4; else if (k == K_DOWN && lsel / 4 < (n - 1) / 4) { lsel += 4; if (lsel >= n) lsel = n - 1; } if (lsel != was) sound(S_MOVE); if (again) return;
  if (k == K_B) { sound(S_BACK); go(&HOME); } else if (k == K_Y && lsel < ngames) sheet_open(&games[lsel]); else if (k == K_A) { if (lsel < ngames) start(&games[lsel]); else if (lsel == ngames) { const char *g = kv_get(&set, "github", ""); if (*g) scan_who(g); else ask_text("Whose games?", "A GitHub name", "", false, scan_who); } else ask_text("Add a game", "name/repository on GitHub, or any address", "", false, add_at); }
}
const Page LIBRARY = {lib_open, lib_draw, lib_key, NULL};

// ==== a GitHub name's published games ====
static struct { char repo[160], about[240]; int have; } hit[200]; static int nhit; static Rows fr; static pid_t adding_all;
static void find_read(void) { nhit = 0; char p[400]; char *t = read_all(fmts(p, sizeof p, "%s/web/scan.list", dir_run()), NULL), *s = NULL; if (!t) return; for (char *l = strtok_r(t, "\n", &s); l && nhit < 200; l = strtok_r(NULL, "\n", &s)) { char *b = strchr(l, '\t'); if (!b) continue; *b = 0; snprintf(hit[nhit].repo, 160, "%s", l); snprintf(hit[nhit].about, 240, "%s", b + 1); hit[nhit++].have = 0; } free(t); }
static void find_marks(void) { for (int i = 0; i < nhit; i++) hit[i].have = 0; for (int g = 0; g < ngames; g++) { Kv k = {0}; if (game_load(&k, games[g].id)) for (int i = 0; i < nhit; i++) if (!strcasecmp(hit[i].repo, kv_get(&k, "repo", ""))) hit[i].have = 1; kv_free(&k); } }
static void find_open(void) { memset(&fr, 0, sizeof fr); nhit = 0; (void)adding_all; }
static void find_draw(void) {
  float in = page_in * (2 - page_in); char t[140]; lid_back(1); lid_front(0); push(); fade(in); topbar(fmts(t, sizeof t, "Games by %s", kv_get(&set, "github", "")), I_FIND); int s = fr.sel; fr.n = 0;
  if (scanning) { float x = SW / 2; busy(x, 480, 110); text(F_TEXT, 30, x, 660, CENTER, DIM, "Asking GitHub"); }
  else if (!nhit) { gold(56, SW / 2, 500, 900, CENTER, "Nothing found"); text(F_TEXT, 30, SW / 2, 556, CENTER, DIM, "Only repositories with a GitHub Pages site can be played"); }
  else { for (int i = 0; i < nhit && fr.n < 78; i++) { const char *n = strchr(hit[i].repo, '/'); Row *r = row(&fr, R_ACT, 10 + i, hit[i].have ? I_CHECK : I_PLUS, n ? n + 1 : hit[i].repo, "%s", hit[i].have == 2 ? "Adding..." : hit[i].have ? "In the library" : hit[i].about); r->tone = hit[i].have == 1 ? DIM : IVORY; } fr.sel = s; rows_draw(&fr, 200, 170, SW - 400, 780, true); }
  static const char *const h[] = {"A", "Add", "Y", "Another name", "B", "Back", NULL}, *const e[] = {"Y", "Another name", "B", "Back", NULL}; hints(nhit ? h : e); pop();
}
static void find_key(int k, bool again) { if (!again && k == K_B) { sound(S_BACK); go(&LIBRARY); return; } if (!again && k == K_Y) { ask_text("Whose games?", "A GitHub name", kv_get(&set, "github", ""), false, scan_who); return; } int a = rows_key(&fr, k); if (again || a < 10 || a >= 1000) return; int i = a - 10; if (hit[i].have) return; if (adding) { toast("One at a time"); return; } hit[i].have = 2; adding = run_web("add", hit[i].repo); sound(S_OK); }
const Page FIND = {find_open, find_draw, find_key, NULL};
void on_child(pid_t p, int code) {
  Kv s = {0}; if (p == adding) { adding = 0; web_status("add", &s); const char *e = kv_get(&s, "error", ""); if (code) { char m[120]; snprintf(m, sizeof m, "%s", *e ? e : "It could not be added"); toast("%s", m); sound(S_NO); for (int i = 0; i < nhit; i++) if (hit[i].have == 2) hit[i].have = 0; } else { games_load(); for (int i = 0; i < ngames; i++) if (!strcmp(games[i].id, e)) { toast("%s is in the library", games[i].title); if (page == &LIBRARY) lsel = i; } sound(S_OK); find_marks(); } }
  else if (p == scanning) { scanning = 0; web_status("scan", &s); const char *e = kv_get(&s, "error", ""); if (code) { char m[120]; snprintf(m, sizeof m, "%s", *e ? e : "GitHub gave no answer"); toast("%s", m); sound(S_NO); } else { find_read(); find_marks(); } } else { games_load(); if (code == 0) { } else toast("Not everything could be fetched"); } kv_free(&s); moving = true;
}

// ==== the loading screen; share/boot.html is the same picture in the browser's hands ====
static void load_open(void) { launch_t = T; if (cur) aim_tint(cur->tint); }
void busy(float cx, float cy, float r) {                // something is being waited for: a small sun goes round the eclipse
  float k = r / ECL_R, R = 312 * k, a = T * 2.6f; lid_ring(cx, cy, k, 0xffffffff); for (int i = 0; i < 14; i++) { float q = a - (float)i * .085f, f = 1 - (float)i / 14, s = (26 - (float)i) * k; soft(cx + R * sinf(q) - 1, cy - R * cosf(q) - 1, 2, 2, 1, s * 2.4f, glow(mix(EMBER, 0xffe2a0ff, f * f), .75f * f * f)); } moving = true;
}
static void load_draw(void) {
  float in = page_in * (2 - page_in), cx = SW / 2, w = T - launch_t; lid_back(0); box(0, 0, SW, 1080, 0, alpha(0x07040dff, .80f * in)); push(); fade(in); lid_front(0); box(0, 0, SW, 1080, 0, 0x07040d70); pop(); if (cur) { face(0, cur, cx, ECL_Y, ECL_R, 1); busy(cx, ECL_Y, ECL_R); gold(100, cx, 922, 930, CENTER, cur->title); }
  push(); fade(in); if (w > 6) { Kv s = {0}; if (cur && web_status(cur->id, &s)) { double b = atof(kv_get(&s, "bytes", "0")); if (b > 1e5) { char m[60]; text(F_TEXT, 27, cx, 980, CENTER, DIM, fmts(m, sizeof m, "%.1f MB fetched", b / 1e6)); } } kv_free(&s); } if (w > 2) { static const char *const h[] = {"B", "Cancel", NULL}; push(); fade(fminf(1, w - 2)); hints(h); pop(); } pop(); moving = true;
}
static float out_at; static void load_tick(void) {   // the browser stands ready with the same picture: go, and leave the memory to the game
  static float looked; if (out_at) { if (T > out_at) { ask("shown"); leave(0); } return; } if (T - looked < .1f || !cur) return; looked = T; Kv s = {0}; if (cur->web && web_status(cur->id, &s) && !strcmp(kv_get(&s, "phase", ""), "page")) { out_at = T + .12f; } else if ((T - launch_t > 3 && win_waiting() > 1500) || (!cur->web && T - launch_t > 10)) out_at = T; kv_free(&s);   // (a native game says "shown" itself; one that does not has covered us, or has had its ten seconds)
}
static void load_key(int k, bool again) { if (!again && (k == K_B || k == K_GUIDE)) { sound(S_BACK); ask("quit"); go(&HOME); } }
const Page LOADING = {load_open, load_draw, load_key, load_tick};
static bool restarting(void);
void on_ended(const char *id, int code) {
  snprintf(launched, sizeof launched, "%s", id); if (page == &MENU && restarting()) { net_open(); sound_open(); for (int i = 0; i < ngames; i++) if (!strcmp(games[i].id, id)) { start(&games[i]); return; } go(&HOME); return; } if (page != &LOADING) { games_load(); return; } out_at = 0; go(&HOME); if (!code) return; Kv s = {0}; web_status(id, &s); const char *e = kv_get(&s, "error", ""); if (*e) { char m[200]; snprintf(m, sizeof m, "%s", e); toast("%s", m); } else toast("It would not start"); sound(S_NO); kv_free(&s);
}
void say_fell(void) { toast("The game stopped unexpectedly"); }

// ==== the menu over a held game ====
static Rows mr; static float mout; static int mdo; static Game *held_game; static char mwhy[20];
static void menu_open(void) { const char *l = getenv("VV_LAST"), *w = getenv("VV_WHY"); snprintf(mwhy, sizeof mwhy, "%s", w ? w : ""); for (int i = 0; l && i < ngames; i++) if (!strcmp(games[i].id, l)) held_game = &games[i]; if (l) snprintf(launched, sizeof launched, "%s", l); if (held_game) aim_tint(held_game->tint); }
static void menu_draw(void) {
  if (mdo) ease(&mout, 1, 16); float in = page_in * (2 - page_in) * (1 - mout); push(); fade(in); box2(0, 0, SW, 1080, 0, 0x0a051498, 0x0a0514c4); pop(); panel(820, false, in); push(); move((1 - in) * -900, 0); track = .22f; text(F_BOLD, 22, 96, 236, LEFT, GOLD, !strcmp(mwhy, "lost") ? "CONTROLLER LOST" : "PAUSED"); track = 0; if (held_game) gold(64, 94, 308, 430, LEFT, held_game->title);
  int s = mr.sel; float y = mr.y, g = mr.glow; mr.n = 0; row(&mr, R_ACT, 1, I_PLAY, "Go on playing", NULL); int v = kv_int(&set, "volume", 70); row(&mr, R_SLIDE, 2, I_SOUND, "", "%d", v)->at = (float)v / 100; row(&mr, R_ACT, 3, I_REFRESH, "Start it again", NULL); row(&mr, R_ACT, 4, I_OUT, "Leave the game", NULL); mr.sel = s; mr.y = y; mr.glow = g; rows_draw(&mr, 96, 376, 420, 330, true); char t[24]; clock_text(t, sizeof t); text(F_TEXT, 30, 96, 986, LEFT, DIM, t); float x = 96 + (*t ? textw(F_TEXT, 30, t) + 28 : 0); for (int i = 0; i < npads; i++) { icon(I_PAD, x, 956, 38, DIM); x += 44; if (padi[i].bat >= 0) { char b[12]; x += text(F_TEXT, 26, x, 985, LEFT, padi[i].bat < 15 ? 0xe05a50ff : DIM, fmts(b, sizeof b, "%d%%", padi[i].bat)) + 20; } } pop();
  if (mdo == 1 && mout > .97f) { ask("resume"); leave(0); }
}
static void again(void) { if (held_game) { ask("quit"); mdo = 3; } }   // (on_ended takes it from there)
static void menu_key(int k, bool rep) {
  if (mdo) return; if (!rep && (k == K_B || k == K_GUIDE || k == K_START)) { mdo = 1; return; } int a = rows_key(&mr, k); if (a == 1) mdo = 1; else if (a == 1002 || a == 2002) { int v = kv_int(&set, "volume", 70) + (a == 1002 ? 5 : -5); v = v < 0 ? 0 : v > 100 ? 100 : v; char t[8]; setting("volume", fmts(t, sizeof t, "%d", v)); volume_set(v); } else if (a == 3 && !rep) again(); else if (a == 4 && !rep) { ask("quit"); mdo = 4; }
}
static void menu_tick(void) { if (mdo != 4) return; mdo = 0; net_open(); sound_open(); go(&HOME); }   // home is there at once, over a game that is still putting its things away
static bool restarting(void) { return mdo == 3; }
const Page MENU = {menu_open, menu_draw, menu_key, menu_tick};

// ==== settings ====
static const struct { const char *name; int icon; } SEC[] = {{"Network", I_WIFI3}, {"Controllers", I_PAD}, {"Screen", I_SCREEN}, {"Sound", I_SOUND}, {"System", I_CHIP}}; static int ssel; static bool sin_; static Rows st; static float sglow, applied; static char ident[80]; static WifiNet joining;
static void set_open(void) { aim_tint(SEA); sin_ = false; memset(&st, 0, sizeof st); }
static const char *const SIZES[] = {"auto", "720", "1080", NULL}, *const OUTS[] = {"auto", "hdmi", "headphones", NULL}, *const ONOFF[] = {"on", "off", NULL}, *const LOW[] = {"auto", "on", "off", NULL}, *const RESTS[] = {"2", "5", "10", "30", "0", NULL};
static const char *const ZONES[] = {"UTC", "Pacific/Honolulu", "America/Anchorage", "America/Los_Angeles", "America/Phoenix", "America/Denver", "America/Chicago", "America/Mexico_City", "America/New_York", "America/Toronto", "America/Halifax", "America/St_Johns", "America/Sao_Paulo", "America/Argentina/Buenos_Aires", "Atlantic/Reykjavik", "Europe/London", "Europe/Dublin", "Europe/Lisbon", "Europe/Paris", "Europe/Berlin", "Europe/Madrid", "Europe/Rome", "Europe/Stockholm", "Europe/Warsaw", "Europe/Athens", "Europe/Helsinki", "Europe/Kyiv", "Europe/Istanbul", "Africa/Johannesburg", "Africa/Lagos", "Asia/Dubai", "Asia/Karachi", "Asia/Kolkata", "Asia/Dhaka", "Asia/Bangkok", "Asia/Singapore", "Asia/Manila", "Asia/Shanghai", "Asia/Hong_Kong", "Asia/Seoul", "Asia/Tokyo", "Australia/Perth", "Australia/Adelaide", "Australia/Brisbane", "Australia/Sydney", "Pacific/Auckland", NULL};
static void spin(const char *key, const char *def, const char *const *o, int d) { const char *v = kv_get(&set, key, def); int n = 0, i = 0; while (o[n]) { if (!strcmp(o[n], v)) i = n; n++; } setting(key, o[(i + d + n) % n]); }
static const char *zone_say(void) { static char b[80]; const char *z = kv_get(&set, "zone", "UTC"), *s = strrchr(z, '/'); snprintf(b, sizeof b, "%s", s ? s + 1 : z); for (char *c = b; *c; c++) if (*c == '_') *c = ' '; return b; }
static void set_rows(void) {
  Rows *l = &st; l->n = 0; char b[100]; const char *v;
  if (ssel == 0) { row(l, R_INFO, 0, I_CABLE, "Cable", "%s", N.wired ? N.ip : "Not plugged in"); row(l, R_INFO, 0, I_WIFI3, "Wi-Fi", "%s", !N.wifi ? "No Wi-Fi here" : N.ssid[0] ? N.ssid : !strcmp(N.state, "connecting") ? "Joining" : "Not joined"); if (N.wifi) { row(l, R_HEAD, 0, -1, N.scanning ? "LOOKING FOR NETWORKS" : "NETWORKS IN REACH", NULL); for (int i = 0; i < N.nnets && i < 40; i++) { WifiNet *w = &N.nets[i]; row(l, R_ACT, 100 + i, w->dbm > -58 ? I_WIFI3 : w->dbm > -70 ? I_WIFI2 : w->dbm > -80 ? I_WIFI1 : I_WIFI0, w->name, "%s", w->on ? "Joined" : w->known ? "Known" : !strcmp(w->type, "open") ? "Open" : !strcmp(w->type, "8021x") ? "Needs a company login" : "Password")->tone = w->on ? GOLD : IVORY; } row(l, R_ACT, 1, I_REFRESH, "Look again", NULL); } }
  else if (ssel == 1) { for (int i = 0; i < npads; i++) { PadInfo *p = &padi[i]; row(l, R_ACT, 200 + i, I_PAD, p->name, p->bat >= 0 ? "Player %d   %d%%" : "Player %d", p->slot + 1, p->bat); } if (!npads) row(l, R_INFO, 0, I_PAD, "No controller connected", NULL); row(l, R_ACT, 2, I_PAD, "Set up a controller's buttons", NULL); row(l, R_HEAD, 0, -1, "BLUETOOTH", NULL); if (!N.bt) row(l, R_INFO, 0, I_BLUE, "No Bluetooth here", NULL); else { row(l, R_ACT, 3, I_BLUE, N.finding ? "Looking. Hold the controller's pairing button" : "Add a controller", "%s", N.finding ? "Stop" : ""); for (int i = 0; i < N.ndevs && i < 30; i++) { BtDev *d = &N.devs[i]; if (d->paired || N.finding) row(l, R_ACT, 300 + i, d->pad ? I_PAD : I_BLUE, d->name, "%s", d->busy ? "Pairing..." : d->on ? "Connected" : d->paired ? "Paired" : "New")->tone = d->on ? GOLD : IVORY; } if (N.finding) moving = true; } }
  else if (ssel == 2) { int w, h; win_size(&w, &h); v = kv_get(&set, "screen", "auto"); row(l, R_PICK, 10, I_SCREEN, "Picture size", "%s", !strcmp(v, "auto") ? "Automatic" : !strcmp(v, "720") ? "1280 x 720" : "1920 x 1080"); row(l, R_INFO, 0, -1, "Shown now", "%d x %d", w, h); v = kv_get(&set, "rest", "5"); row(l, R_PICK, 11, I_CLOCK, "Dim when nobody is here", "%s", !strcmp(v, "0") ? "Never" : fmts(b, sizeof b, "After %s minutes", v)); row(l, R_HEAD, 0, -1, "GAMES", NULL); v = kv_get(&set, "low_memory", "auto"); row(l, R_PICK, 12, I_CHIP, "Low-memory mode", "%s", !strcmp(v, "auto") ? machine()->ram_mb && machine()->ram_mb < 1500 ? "Automatic: on" : "Automatic: off" : !strcmp(v, "on") ? "On" : "Off"); }
  else if (ssel == 3) { int q = kv_int(&set, "volume", 70); row(l, R_SLIDE, 20, I_SOUND, "Volume", "%d", q)->at = (float)q / 100; v = kv_get(&set, "sound_out", "auto"); row(l, R_PICK, 21, I_SCREEN, "Heard from", "%s", !strcmp(v, "auto") ? "Automatic" : !strcmp(v, "hdmi") ? "HDMI" : "Headphone socket"); row(l, R_PICK, 22, I_SOUND, "The console's own sounds", "%s", !strcmp(kv_get(&set, "ui_sounds", "on"), "on") ? "On" : "Off"); }
  else { static int64_t at; static long used, all; static int hot; static double room; if (now_ms() - at > 1500) { at = now_ms(); char *t = read_all("/proc/meminfo", NULL); long av = 0; if (t) { char *q = strstr(t, "MemTotal:"); if (q) all = atol(q + 9) / 1024; q = strstr(t, "MemAvailable:"); if (q) av = atol(q + 13) / 1024; free(t); } used = all - av; hot = read_line("/sys/class/thermal/thermal_zone0/temp", b, sizeof b) > 0 ? atoi(b) / 1000 : 0; struct statvfs f; room = statvfs(dir_data(), &f) ? 0 : (double)f.f_bavail * (double)f.f_frsize / 1e9; }
    row(l, R_ACT, 30, I_REFRESH, "Look for an update", "%s", "Vesper " VV_VERSION); row(l, R_PICK, 31, I_CLOCK, "Time zone", "%s", zone_say()); row(l, R_PICK, 32, I_CLOCK, "Clock", "%s", !strcmp(kv_get(&set, "clock", "12"), "24") ? "24 hours" : "12 hours"); row(l, R_ACT, 33, I_DOWN, "Write a report to the card", "For when something is wrong"); row(l, R_HEAD, 0, -1, "THIS CONSOLE", NULL); row(l, R_INFO, 0, I_CHIP, machine()->name, NULL); row(l, R_INFO, 0, I_METER, "Memory in use", "%ld of %ld MB", used, all); if (hot) row(l, R_INFO, 0, I_WARN, "Temperature", "%d \xc2\xb0""C", hot); row(l, R_INFO, 0, I_DOWN, "Room on the card", "%.1f GB", room); (void)ident; }
}
static void set_draw(void) {
  float in = page_in * (2 - page_in); lid_back(1); lid_front(0); push(); fade(in); topbar("Settings", I_CHIP); float x = 176, y = 210; ease(&sglow, (float)ssel * 84, 22); vent(x - 28, y + sglow, 400, 74, sin_ ? .3f : 1); for (int i = 0; i < 5; i++) { bool s = i == ssel; icon(SEC[i].icon, x, y + (float)i * 84 + 18, 38, s ? GOLD : FAINT); text(F_TEXT, 34, x + 62, y + (float)i * 84 + 49, LEFT, s ? IVORY : DIM, SEC[i].name); }
  box2(622, 200, 3, 740, 1.5f, alpha(PALE, .7f), alpha(BRONZE, .15f)); set_rows(); rows_draw(&st, 700, 200, SW - 700 - 170, 780, sin_); static const char *const h[] = {"A", "Choose", "B", "Home", NULL}, *const g[] = {"A", "Choose", "X", "Forget", "B", "Back", NULL}, *const o[] = {"A", "Choose", "B", "Back", NULL}; int id = st.n && st.sel < st.n ? st.r[st.sel].id : 0; bool old = (id >= 100 && id < 100 + N.nnets && N.nets[id - 100].known) || (id >= 300 && id < 300 + N.ndevs && N.devs[id - 300].paired); hints(!sin_ ? h : old ? g : o); pop();
}
static void join_with(const char *p) { if (strlen(p) < 8) { toast("A Wi-Fi password has eight letters or more"); sound(S_NO); return; } wifi_join(&joining, p); }
static void set_tick(void) { if (applied && T > applied) { applied = 0; ask("apply"); } static float s; if (page == &SETTINGS && ssel == 0 && T - s > 14) { s = T; wifi_scan(); } }
static void set_key(int k, bool again) {
  if (!sin_) { if (k == K_B && !again) { sound(S_BACK); go(&HOME); } else if (k == K_UP || k == K_DOWN) { ssel = (ssel + (k == K_UP ? 4 : 1)) % 5; memset(&st, 0, sizeof st); sound(S_MOVE); } else if ((k == K_A || k == K_RIGHT) && !again) { sin_ = true; st.sel = 0; sound(S_OK); } return; }
  int kind = st.n ? (int)st.r[st.sel].kind : R_INFO; if (!again && (k == K_B || (k == K_LEFT && kind == R_ACT))) { sin_ = false; if (N.finding) bt_find(false); sound(S_BACK); return; } int a = rows_key(&st, k); if (a < 0) return; bool x = a >= 3000; int d = a >= 2000 ? -1 : 1, i = a % 1000; if (again && a < 1000) return;
  if (x) { if (i >= 100 && i < 100 + N.nnets && N.nets[i - 100].known) { wifi_forget(&N.nets[i - 100]); toast("Forgotten"); } else if (i >= 300 && i < 300 + N.ndevs && N.devs[i - 300].paired) { bt_forget(&N.devs[i - 300]); toast("Forgotten"); } return; }
  if (i >= 300 && i < 300 + N.ndevs) { bt_join(&N.devs[i - 300]); sound(S_OK); return; } if (i >= 200 && i < 300) { learn_open(); return; } if (i >= 100 && i < 100 + N.nnets) { joining = N.nets[i - 100]; sound(S_OK); if (joining.on) return; if (joining.known || !strcmp(joining.type, "open")) wifi_join(&joining, NULL); else if (!strcmp(joining.type, "8021x")) toast("Networks with a company login are not supported"); else { char t[110]; ask_text(fmts(t, sizeof t, "Join %.60s", joining.name), "Its password", "", true, join_with); } return; }
  char t[12]; switch (i) { case 1: wifi_scan(); sound(S_OK); break; case 2: learn_open(); break; case 3: bt_find(!N.finding); sound(S_OK); break; case 10: spin("screen", "auto", SIZES, d); applied = T + 1.6f; toast("The picture will change in a moment"); break; case 11: spin("rest", "5", RESTS, d); break; case 12: spin("low_memory", "auto", LOW, d); break;
    case 20: { int v = kv_int(&set, "volume", 70) + (d > 0 ? 5 : -5); v = v < 0 ? 0 : v > 100 ? 100 : v; setting("volume", fmts(t, sizeof t, "%d", v)); volume_set(v); break; } case 21: spin("sound_out", "auto", OUTS, d); applied = T + .5f; break; case 22: spin("ui_sounds", "on", ONOFF, d); break;
    case 30: ask("update"); toast("Looking for an update"); snprintf(ident, sizeof ident, "update"); break; case 31: spin("zone", "UTC", ZONES, d); apply_zone(); break; case 32: setting("clock", !strcmp(kv_get(&set, "clock", "12"), "24") ? "12" : "24"); break; case 33: ask("report"); toast("Writing it"); snprintf(ident, sizeof ident, "report"); break; default: break; }
}
void on_job(int code) { if (!strcmp(ident, "update")) toast(code == 0 ? "Updated. It is there from the next start" : code == 10 ? "This is the newest there is" : code == 11 ? "The newest one needs a freshly written card" : code == 127 ? "Updates are not set up on this machine" : "No update could be fetched"); else if (!strcmp(ident, "report")) toast(code ? "The report could not be written" : "Written to the card: vesper-report.txt"); else { sound_close(); sound_open(); } *ident = 0; }
const Page SETTINGS = {set_open, set_draw, set_key, set_tick};

// ==== switching on: the star is lit, the mark comes down out of it, and the bell is heard once ====
static bool rung; static void boot_open(void) { aim_tint(DUSK); lid_v_set(1); }
static float seg(float a, float b) { float t = (T - .15f - a) / (b - a); t = t < 0 ? 0 : t > 1 ? 1 : t; return t * t * (3 - 2 * t); }
static void boot_draw(void) {                            // the console is put together: the V alone in the dark (the kernel's own first picture), the fire behind it, the ring let down round it, the crescents closing in
  float cx = SW / 2, fire = seg(.1f, .8f), ring = seg(.35f, .85f), light = seg(.6f, 1.5f), nm = seg(1.15f, 1.7f) * (1 - seg(2.45f, 2.75f)), hit = T > 1 ? expf(-(T - 1) * 4.2f) : 0; if (!rung && T > .92f) { rung = true; sound(S_BELL); }
  lid_back(0); box(0, 0, SW, 1080, 0, alpha(0x000000ff, 1 - light)); push(); fade(light); lid_front(620 * (1 - seg(.55f, 1.45f))); pop();
  push(); fade(fire); lid_grille(cx, ECL_Y, ECL_R * 1.03f, 0xffffffff); soft(cx - 200, ECL_Y - 200, 400, 400, 200, 260, glow(0xc01c18ff, .5f * fire * (1 - light) + .35f * hit)); pop();
  if (ring > 0) { push(); fade(fminf(1, ring * 1.6f)); lid_ring(cx, ECL_Y, 1 + .55f * (1 - ring) * (1 - ring), 0xffffffff); if (hit > 0) soft(cx - 300, ECL_Y - 300, 600, 600, 300, 150, glow(0xffd070ff, .55f * hit)); pop(); }
  lid_v(1); if (nm > 0) { push(); fade(nm); pic(art(A_NAME), cx - 380, 690 + (1 - seg(1.15f, 1.7f)) * 26, 760, 360, 0, 0xffffffff); pop(); } moving = true; if (T > 2.75f) go(&HOME);
}
static void boot_key(int k, bool again) { (void)k; if (!again && T > .6f) go(&HOME); }
const Page BOOT = {boot_open, boot_draw, boot_key, NULL};
