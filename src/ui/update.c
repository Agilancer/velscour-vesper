// The console's own updates. It looks by itself whether there is a newer version (a moment after there is a network, then four times a day), says so once and keeps a notice on home; the page tells what is
// new, fetches it when asked, shows how far it is, and starts again into it. The work is system/bin/vesper-update's, by way of vesperd (`update`, `update look`, `update stop`): it goes on whatever is
// looked at or played meanwhile, and says how far it is in <run>/update.status. What GitHub says of the version, the notes of the release among it, lies in <run>/update.json.
#define _GNU_SOURCE
#include "ui.h"
#include "../json.h"
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
void busy(float cx, float cy, float r); void restart_now(void); bool booting(void);
static struct { char phase[16], version[24], words[200]; double at, of; long when; } U; static const Page *from = &HOME; static long asked = -1, dead = -1, looked = -9999; static bool by_hand, wants; static float again_at_, frac, speed_t, left_; static double speed_b; static Spr note_;
static bool is(const char *p) { return !strcmp(U.phase, p); }
static bool under_way(void) { return is("fetching") || is("checking") || is("installing") || is("settling"); }
static bool there(void) { return *U.version && !is("newest") && !is("looking"); }
const char *update_new(void) { return there() ? U.version : NULL; } bool update_ready(void) { return is("ready"); }
static long now_s(void) { return (long)(now_ms() / 1000); }

// ---- the notes of the release: its first line, the headings, and the points under them. Whole paragraphs (how to write a card, and the like) are for GitHub's page ----
typedef struct { char *s; int kind; } Note; static Note nt[80]; static int nnt; static char notes_of[24];
static void plain(char *s) {      // without the marks a page would make something of; [words](address) are its words
  char *o = s; for (char *p = s; *p; p++) { if (*p == '*' || *p == '`') continue; if (*p == '[') continue; if (*p == ']' && p[1] == '(') { char *e = strchr(p, ')'); if (e) { p = e; continue; } } if (*p == ' ' && (o == s || o[-1] == ' ')) continue; *o++ = *p; } while (o > s && o[-1] == ' ') o--; *o = 0; }
static void add(int kind, const char *s) { if (nnt >= 80) return; nt[nnt].s = strdup(s); if (!nt[nnt].s) return; nt[nnt].kind = kind; plain(nt[nnt].s); if (*nt[nnt].s) nnt++; else free(nt[nnt].s); }
static void notes_read(void) {
  char p[400], k[60]; size_t n = 0; char *t = read_all(fmts(p, sizeof p, "%s/update.json", dir_run()), &n), *body = t ? calloc(1, n + 1) : NULL; for (int i = 0; i < nnt; i++) free(nt[i].s); nnt = 0; *notes_of = 0; if (!t || !body) { free(t); free(body); return; }
  for (char *q = t; *q; q++) if (*q == '\\' && q[1]) { if (q[1] == 'n') { q[0] = ' '; q[1] = 1; } q++; }      // (json.h makes a space of a line's end: here they count)
  const char *a = js_ws(t); if (*a == '{') a++; while ((a = js_key(a, k, sizeof k))) { if (!strcmp(k, "body")) a = js_val(a, body, n + 1); else if (!strcmp(k, "tag_name")) a = js_val(a, notes_of, sizeof notes_of); else a = js_skip(a); } free(t); if (*notes_of == 'v') memmove(notes_of, notes_of + 1, strlen(notes_of));
  char *s = NULL, point[1200] = ""; for (char *l = strtok_r(body, "\1", &s); l; l = strtok_r(NULL, "\1", &s)) { bool deep = *l == ' ' && l[1] == ' ' && l[2] != ' '; trim(l); size_t m = strlen(l); if (*point && m && *l != '-' && *l != '*' && deep) { size_t o = strlen(point); snprintf(point + o, sizeof point - o, " %s", l); continue; } if (*point) { add(2, point); *point = 0; }
    if (!strncmp(l, "**A new card", 12)) break; if (m > 4 && !strncmp(l, "**", 2) && !strcmp(l + m - 2, "**") && strstr(l + 2, "**") == l + m - 2) add(nnt ? 1 : 0, l); else if (!strncmp(l, "- ", 2)) snprintf(point, sizeof point, "%s", l + 2); } if (*point) add(2, point); free(body); moving = true;
}

// ---- how far it is ----
static void read_(void) {
  char p[400], was[16]; Kv s = {0}; snprintf(was, sizeof was, "%s", U.phase); bool ran = under_way() || (is("looking") && wants); if (!kv_load(&s, fmts(p, sizeof p, "%s/update.status", dir_run()))) { kv_free(&s); return; } long when = atol(kv_get(&s, "at", "0")); const char *ph = kv_get(&s, "phase", ""), *v = kv_get(&s, "version", "");
  bool goes = strcmp(ph, "new") && strcmp(ph, "newest") && strcmp(ph, "ready") && strcmp(ph, "failed"); if (when > looked) looked = when; if (when < asked || (!by_hand && !*U.phase && !strcmp(ph, "looking")) || (!by_hand && (!strcmp(ph, "looking") || (!strcmp(ph, "failed") && !*v)))) { kv_free(&s); return; }      // (one that looked by itself and got no answer says nothing)
  if (goes && (when == dead || now_s() - when > 120)) { ph = "failed"; kv_set(&s, "words", "It stopped before it was done. Try again"); ph = "failed"; }
  snprintf(U.phase, sizeof U.phase, "%s", ph); snprintf(U.version, sizeof U.version, "%s", v); snprintf(U.words, sizeof U.words, "%s", kv_get(&s, "words", "")); U.at = atof(kv_get(&s, "bytes", "0")); U.of = atof(kv_get(&s, "ofbytes", "0")); U.when = when; kv_free(&s);
  if (strcmp(notes_of, *U.version ? U.version : VV_VERSION) && !is("looking")) { static long tried = -1; if (tried != when) { tried = when; notes_read(); } } if (!strcmp(was, U.phase)) { if (under_way()) moving = true; return; }
  moving = true; frac = 0; speed_t = 0; left_ = 0; if (!under_way() && !is("looking")) wants = false;
  if (is("ready") && ran) { sound(S_OK); if (page != &UPDATE) toast("Vesper %s is ready: it is there after a restart", U.version); } else if (is("failed") && ran) { sound(S_NO); if (page != &UPDATE) toast("%s", U.words); } else if (is("failed") && by_hand) sound(S_NO);
}
void update_ended(int code) { read_(); if (code == 127) { snprintf(U.phase, sizeof U.phase, "failed"); snprintf(U.words, sizeof U.words, "Updates are not set up on this machine"); } else if ((under_way() || is("looking")) && U.when) { dead = U.when; read_(); } }
static void look(void) { by_hand = true; asked = now_s(); snprintf(U.phase, sizeof U.phase, "looking"); ask("update look"); }
void update_tick(void) {      // called again and again, whatever page is there
  if (T >= again_at_) { again_at_ = T + (under_way() || is("looking") ? .2f : 1); read_(); } if (page == &BOOT || page == &LOADING || booting() || T < 3) return;
  static bool said; if (!said && page == &HOME) { said = true; if (strcmp(kv_get(&set, "seen", ""), VV_VERSION)) { setting("seen", VV_VERSION); toast("This is Vesper " VV_VERSION); return; } }
  if (is("new") && strcmp(kv_get(&set, "told", ""), U.version)) { setting("told", U.version); if (page != &UPDATE) { sound(S_OPEN); if (page != &HOME) toast("Vesper %s is out: Settings, System", U.version); } }
  static float last = -60; if (N.online && T > 6 && T - last > 60 && !under_way() && !is("ready") && now_s() - looked > (is("newest") || there() ? 6 * 3600 : 900)) { last = T; by_hand = false; ask("update look"); }
}

// ---- the notice on home ----
void update_notice(void) {
  bool on = there(); float p = spr(&note_, on, 160, .72f); if (p < .01f) return; char a[60], b[60]; float w = 470, h = 96, x = SW - 72 - w + (1 - p) * (w + 120), y = 132; bool f = is("fetching") && U.of > 0; static char v[24]; if (on) snprintf(v, sizeof v, "%s", U.version);
  push(); fade(fminf(1, p)); soft(x, y + 6, w, h, 18, 40, 0x000000a0); glass(x, y, w, h, 18, 0x140c20d8); box2(x, y, w, h, 18, 0xffffff14, 0xffffff05); rule2(x, y, w, h, 18, 1.8f, alpha(PALE, .7f), alpha(BRONZE, .6f)); box2(x + 18, y + 18, 60, 60, 30, GOLD, BRONZE); icon(under_way() ? I_DOWN : is("ready") ? I_REFRESH : I_DOWN, x + 31, y + 31, 34, 0x1a0c10ff);
  bool in = is("installing") && U.of > 0; float k = f || in ? fminf(1, (float)(U.at / U.of)) : 1; if (f || in) snprintf(b, sizeof b, "%s %d%%", f ? "Downloading" : "Installing", (int)(k * 100)); else snprintf(b, sizeof b, "Installing");
  text_fit(F_BOLD, 28, x + 98, y + 42, w - 190, LEFT, IVORY, under_way() ? b : fmts(a, sizeof a, is("ready") ? "Vesper %s is ready" : "Vesper %s is out", v));
  if (under_way()) { box(x + 98, y + 62, w - 186, 8, 4, 0xffffff20); box2(x + 98, y + 62, fmaxf(8, (w - 186) * k), 8, 4, PALE, GOLD); }
  else text_fit(F_TEXT, 24, x + 98, y + 72, w - 190, LEFT, DIM, is("ready") ? "Restart, and it is there" : is("failed") ? "It did not come through yet" : "An update for the console");
  button("X", x + w - 62, y + h / 2, 38, IVORY); pop();
}

// ---- the page ----
void update_from(const Page *p) { from = p; }
static float scr, scr_to, tall;
static void up_open(void) { scr = scr_to = 0; notes_read(); if (!under_way() && !is("ready") && !(there() && now_s() - looked < 600)) look(); }
static void arc(float cx, float cy, float r, float th, float k) {      // round from the top, a bead of light at its head
  int n = 120, m = (int)ceilf(k * (float)n); float w = 6.2832f * r / (float)n + 2; for (int i = 0; i < m; i++) { float a = ((float)i + .5f) / (float)n; if (i == m - 1) a = fmaxf(k - .5f / (float)n, 0); push(); turn(a * 6.2832f, cx, cy); box(cx - w / 2, cy - r - th / 2, w, th, 1, mix(EMBER, PALE, fminf(1, .35f + a * .75f))); pop(); }
  if (k > .002f && k < 1) { float a = k * 6.2832f, x = cx + sinf(a) * r, y = cy - cosf(a) * r; soft(x - 5, y - 5, 10, 10, 5, 34, glow(PALE, .9f)); box(x - 8, y - 8, 16, 16, 8, 0xfff6dcff); } }
static void steps(float cx, float y) {
  static const char *const S[] = {"Download", "Check", "Install", "Restart"}; int at = is("fetching") || (is("looking") && wants) ? 0 : is("checking") ? 1 : is("installing") || is("settling") ? 2 : is("ready") ? 3 : -1; float d = 176, x = cx - d * 1.5f; for (int i = 0; i < 3; i++) box(x + (float)i * d + 26, y - 1.5f, d - 52, 3, 1.5f, i < at ? GOLD : HAIR);
  for (int i = 0; i < 4; i++) { float q = x + (float)i * d; bool done = i < at, now = i == at; if (now) soft(q - 15, y - 15, 30, 30, 15, 30, glow(GOLD, .3f + .25f * sinf(T * 3.4f))); if (done) { box2(q - 15, y - 15, 30, 30, 15, PALE, GOLD); icon(I_CHECK, q - 10, y - 10, 20, 0x1a0c10ff); } else { box(q - 15, y - 15, 30, 30, 15, 0x0b0810d0); rule(q - 15, y - 15, 30, 30, 15, 2, now ? GOLD : FAINT); if (now) box(q - 5, y - 5, 10, 10, 5, GOLD); } text(now ? F_BOLD : F_TEXT, 24, q, y + 54, CENTER, now ? IVORY : done ? DIM : FAINT, S[i]); }
  if (at >= 0 && at < 3) moving = true; }
static void up_draw(void) {
  char a[90], b[120]; topbar("Update"); float cx = 500, cy = 440, r = 196; bool run = under_way() || (is("looking") && wants), bar = (is("fetching") || is("installing")) && U.of > 0; float to = is("ready") || is("newest") ? 1 : bar ? (float)fmin(1, U.at / U.of) : 0; ease(&frac, to, is("ready") || is("newest") ? 3 : 6);
  // the ring
  soft(cx - r, cy - r, r * 2, r * 2, r, 120, 0x00000090); box(cx - r, cy - r, r * 2, r * 2, r, 0x0a0612b0); rule(cx - r - 7, cy - r - 7, r * 2 + 14, r * 2 + 14, r + 7, 14, 0xffffff16); bool bad = is("failed"), idle = is("new") || bad; if (is("ready")) { soft(cx - r, cy - r, r * 2, r * 2, r, 90, glow(GOLD, .22f + .12f * sinf(T * 2))); moving = true; }
  if (frac > .001f) arc(cx, cy, r, 14, frac); if ((is("looking") || is("checking") || is("settling") || (run && !bar))) busy(cx, cy, r);
  if (bar) { float n = textw(F_TITLE, 120, fmts(a, sizeof a, "%d", (int)(to * 100))); text(F_TITLE, 120, cx - 22, cy + 40, CENTER, IVORY, a); text(F_TEXT, 48, cx - 22 + n / 2 + 10, cy + 38, LEFT, GOLD, "%"); }
  else { float s = bad ? 150 : 210; if (bad) icon(I_WARN, cx - s / 2, cy - s / 2, s, 0xe8705aff); else pic(mark(), cx - s / 2, cy - s / 2, s, s, 0, idle || is("looking") ? 0xffffffc0 : 0xffffffff); }
  // in words
  double mb = U.of / 1e6; const char *big = bad ? "It did not work" : is("newest") ? "You have the newest" : is("new") ? "Update available" : is("ready") ? "Ready to restart" : is("checking") ? "Checking it" : is("installing") ? "Installing" : is("settling") ? "Writing the last of it" : is("fetching") || wants ? "Downloading" : "Looking for an update", *sub = "";
  if (is("fetching")) { if (*U.words) sub = U.words; else { if (!speed_t || U.at < speed_b) { speed_t = T; speed_b = U.at; } else if (T - speed_t > 3 && U.at > speed_b) { float l = (float)((U.of - U.at) / ((U.at - speed_b) / (double)(T - speed_t))); if (!left_) left_ = l; ease(&left_, l, .6f); } sub = U.of > 0 ? fmts(b, sizeof b, left_ <= 0 ? "%.0f of %.0f MB" : left_ < 50 ? "%.0f of %.0f MB   \xc2\xb7   less than a minute" : left_ < 100 ? "%.0f of %.0f MB   \xc2\xb7   about a minute" : "%.0f of %.0f MB   \xc2\xb7   about %.0f minutes", U.at / 1e6, mb, ceilf(left_ / 60)) : fmts(b, sizeof b, "%.0f MB so far", U.at / 1e6); } }
  else if (is("new")) sub = *U.words ? U.words : U.at > 0 && U.of > 0 ? fmts(b, sizeof b, "%.0f of its %.0f MB are here already", U.at / 1e6, mb) : U.of > 0 ? fmts(b, sizeof b, "%.0f MB to download", mb) : ""; else if (is("ready")) sub = "It takes over when the console restarts"; else if (is("checking")) sub = "Is it whole, and what it should be?"; else if (is("installing") || is("settling")) sub = "It is laid beside the one that runs now"; else if (is("newest")) sub = "It looks by itself, too, and says so on Home";
  name(F_TITLE, 56, cx, cy + r + 96, 800, CENTER, IVORY, big); if (bad) text_wrap(F_TEXT, 27, cx, cy + r + 142, 760, 38, CENTER, DIM, U.words); else text_fit(F_TEXT, 27, cx, cy + r + 142, 800, CENTER, DIM, sub); if (!bad && !is("newest") && !(is("looking") && !wants)) steps(cx, cy + r + 222);
  // what is new in it
  const char *v = there() || is("ready") ? U.version : *notes_of && !strcmp(notes_of, VV_VERSION) ? VV_VERSION : ""; float x = 1010, w = SW - 96 - x, y0 = 342, h = 590; if (*v) { bool other = strcmp(v, VV_VERSION); name(F_TITLE, 72, x - 2, 232, w, LEFT, IVORY, fmts(a, sizeof a, "Vesper %s", v)); text(F_TEXT, 26, x, 278, LEFT, other ? GOLD : DIM, other ? "You have " VV_VERSION " now" : "The one you have"); }
  else if (!is("looking")) { name(F_TITLE, 72, x - 2, 232, w, LEFT, IVORY, "Vesper " VV_VERSION); text(F_TEXT, 26, x, 278, LEFT, DIM, "The one you have"); }
  if (*v && nnt && !strcmp(notes_of, v)) { ease(&scr, scr_to, 14); clip(x - 10, y0 - 30, w + 20, h + 30); push(); move(0, -scr); float y = y0 + 4; for (int i = 0; i < nnt; i++) { if (nt[i].kind == 0) y += (float)text_wrap(F_BOLD, 30, x, y, w, 42, LEFT, IVORY, nt[i].s) * 42 + 14; else if (nt[i].kind == 1) { char c[90]; snprintf(c, sizeof c, "%s", nt[i].s); for (char *q = c; *q; q++) *q = (char)toupper((unsigned char)*q); y += i ? 18 : 0; track = .14f; text(F_BOLD, 21, x, y, LEFT, alpha(GOLD, .85f), c); track = 0; y += 42; } else { box(x + 4, y - 12, 8, 8, 4, GOLD); y += (float)text_wrap(F_TEXT, 26, x + 30, y, w - 30, 36, LEFT, 0xf3eef0d8, nt[i].s) * 36 + 12; } } tall = y - y0; pop(); unclip();
    float over = tall - h + 20; if (over > 0) { float k = h / tall; box(x + w + 26, y0 - 20, 4, h, 2, HAIR); box(x + w + 26, y0 - 20 + (h - h * k) * fminf(1, scr / over), 4, h * k, 2, alpha(GOLD, .8f)); if (scr_to > over) scr_to = over; } else scr_to = 0; }
  static const char *const hl[] = {"B", "Back", NULL}, *const hw[] = {"A", "Install", "B", "Later", NULL}, *const hf[] = {"X", "Stop", "B", "Go on in the background", NULL}, *const hi[] = {"B", "Go on in the background", NULL}, *const hr[] = {"A", "Restart now", "B", "Later", NULL}, *const hn[] = {"A", "Look again", "B", "Back", NULL}, *const hb[] = {"A", "Try again", "B", "Back", NULL};
  hints(is("new") ? hw : is("fetching") ? hf : run ? hi : is("ready") ? hr : is("newest") ? hn : bad ? hb : hl);
}
static void up_key(int k, bool again) {
  static bool gone; if (gone) return; if (k == K_UP || k == K_DOWN) { float was = scr_to; scr_to = fmaxf(0, scr_to + (k == K_UP ? -110 : 110)); if (tall < 620) scr_to = 0; else if (scr_to > tall - 580) scr_to = tall - 580; if (scr_to != was) sound(S_MOVE); moving = true; return; } if (again) return;
  if (k == K_B) { sound(S_BACK); go(from); return; } if (k == K_X && is("fetching")) { asked = now_s(); wants = false; ask("update stop"); sound(S_BACK); return; }
  if (k != K_A) return; if (is("ready")) { gone = true; restart_now(); } else if (is("newest") || (is("failed") && !*U.version)) { sound(S_OK); look(); } else if (is("new") || is("failed")) { sound(S_OK); by_hand = wants = true; asked = now_s(); snprintf(U.phase, sizeof U.phase, "looking"); frac = 0; ask("update"); }
}
const Page UPDATE = {up_open, up_draw, up_key, NULL, 2, 1, .5f, .4f, .3f, true, false};
