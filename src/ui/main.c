// vesper-ui: the console's screens. One program for home, the loading screen and the menu over a held game; it is only
// running while it is looked at (see src/vesperd.c). Drawn at the screen's own pace while something moves, at a third of
// it while nothing does, and hardly at all once nobody has touched a button for a while.
//   vesper-ui boot | home | menu
#define _GNU_SOURCE
#include "ui.h"
#include "../systems.h"
#include <dirent.h>
#include <errno.h>
#include <math.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

float T, DT; bool moving; Kv set; Game games[GAMES]; int ngames; PadInfo padi[8]; int npads; const Page *page; float page_in, page_t; static const Page *before; static int ctl = -1; static float touched, lit_ = 1; static bool leaving; static int held = -1, heldpad; static float again_at;

float ease(float *v, float to, float rate) { float d = to - *v; if (fabsf(d) < .0008f + fabsf(to) * .00002f) { *v = to; return to; } *v += d * (1 - expf(-rate * DT)); moving = true; return *v; }
void ask(const char *fmt, ...) { char b[2000]; va_list a; va_start(a, fmt); int n = vsnprintf(b, sizeof b, fmt, a); va_end(a); if (ctl >= 0 && send(ctl, b, (size_t)n, MSG_NOSIGNAL) < 0) vlog("vesperd: %s", strerror(errno)); }
void setting(const char *k, const char *v) { char p[400]; kv_set(&set, k, v); kv_save(&set, fmts(p, sizeof p, "%s/settings.conf", dir_data())); }
void apply_zone(void) { setenv("TZ", kv_get(&set, "zone", "UTC"), 1); tzset(); }
void clock_text(char *o, size_t n) { time_t t = time(NULL); struct tm m; localtime_r(&t, &m); *o = 0; if (m.tm_year < 125) return; strftime(o, n, !strcmp(kv_get(&set, "clock", "12"), "24") ? "%H:%M" : "%l:%M %p", &m); trim(o); }   // (until the network has told the time there is none to show)
void go(const Page *p) { if (p == page) return; before = page; page = p; page_in = page_t = 0; moving = true; if (p->open) p->open(); }
float idle_for(void) { return T - touched; } void leave(int code) { resident_save(); leaving = true; if (code) exit(code); }

// ---- the library ----
bool own_first; static int by_played(const void *a, const void *b) { const Game *x = a, *y = b; if (own_first && x->own != y->own) return x->own ? -1 : 1; return x->played != y->played ? (x->played < y->played ? 1 : -1) : x->order != y->order ? x->order - y->order : strcasecmp(x->title, y->title); }
static void where_is(char *o, size_t n, const char *f) { *o = 0; if (!f || !*f) return; if (*f == '/') { snprintf(o, n, "%s", f); return; } if (access(fmts(o, n, "%s/library/%s", dir_data(), f), R_OK)) fmts(o, n, "%s/library/%s", dir_share(), f); }
void games_load(void) {
  static Game old[GAMES]; int no = ngames; memcpy(old, games, sizeof old); ngames = 0; char p[400]; const char *dirs[2] = {dir_data(), dir_share()}; bool had[GAMES] = {0};
  for (int d = 0; d < 2; d++) { DIR *q = opendir(fmts(p, sizeof p, "%s/library", dirs[d])); struct dirent *e; if (!q) continue; while ((e = readdir(q)) && ngames < GAMES) { char id[104]; snprintf(id, sizeof id, "%.100s", e->d_name); size_t l = strlen(id); if (l < 6 || strcmp(id + l - 5, ".game")) continue; id[l - 5] = 0; bool seen = false; for (int i = 0; i < ngames; i++) seen |= !strcmp(games[i].id, id); Kv k = {0}; if (seen || !game_load(&k, id) || (sys_get(id) && !sys_there(sys_get(id)))) { kv_free(&k); continue; }
      Game *g = &games[ngames++]; memset(g, 0, sizeof *g); snprintf(g->id, sizeof g->id, "%s", id); for (int i = 0; i < no; i++) if (!strcmp(old[i].id, id)) { g->tex = old[i].tex; g->round = old[i].round; g->tried = old[i].tried; had[i] = true; }
      { char at[500]; g->ships = !access(fmts(at, sizeof at, "%s/library/%s.game", dir_share(), id), R_OK); }
      snprintf(g->title, sizeof g->title, "%s", kv_get(&k, "title", id)); snprintf(g->by, sizeof g->by, "%s", kv_get(&k, "by", "")); where_is(g->cover, sizeof g->cover, kv_get(&k, "cover", "")); where_is(g->icon, sizeof g->icon, kv_get(&k, "icon", "")); where_is(g->face, sizeof g->face, kv_get(&k, "face", "")); if (!*g->face) snprintf(g->face, sizeof g->face, "%s", *g->icon ? g->icon : g->cover); where_is(g->hero, sizeof g->hero, kv_get(&k, "hero", "")); g->web = !strcmp(kv_get(&k, "type", "web"), "web"); g->both = *kv_get(&k, "exec", "") && *kv_get(&k, "url", ""); g->renews = !g->web && *kv_get(&k, "build", "") && *kv_get(&k, "repo", ""); if (g->renews) { char q[3][500]; g->absent = access(fmts(q[0], 500, "%s/../%s/version", dir_share(), id), R_OK) && access(fmts(q[1], 500, "/usr/share/%s/version", id), R_OK) && access(fmts(q[2], 500, "%s/games/%s/current/version", dir_data(), id), R_OK); } g->kept = *kv_get(&k, "kept", ""); g->played = atoll(kv_get(&k, "played", "0")); g->fresh = !g->played; g->sys = !strcmp(kv_get(&k, "type", ""), "system"); g->order = kv_int(&k, "order", 0); { const char *me = kv_get(&set, "github", ""), *r = kv_get(&k, "repo", ""); size_t l = strlen(me); g->own = kv_int(&k, "own", 0) || (l && (!strcasecmp(g->by, me) || (!strncasecmp(r, me, l) && r[l] == '/'))); } g->port = !g->own && !g->sys && !g->web;
      unsigned c = 0x7a2a26; const char *t = kv_get(&k, "tint", ""); if (*t == '#' && strlen(t) == 7) c = (unsigned)strtoul(t + 1, NULL, 16); float m = 1; for (int i = 0; i < 3; i++) { g->tint[i] = (float)(c >> (16 - 8 * i) & 255) / 255; if (g->tint[i] > m) m = g->tint[i]; } float top = fmaxf(g->tint[0], fmaxf(g->tint[1], g->tint[2])); if (top < .16f) { g->tint[0] = .48f; g->tint[1] = .16f; g->tint[2] = .15f; } else for (int i = 0; i < 3; i++) g->tint[i] *= .55f / top; for (int i = 0; i < 3; i++) g->tint[i] *= g->tint[i];
      snprintf(g->line, sizeof g->line, "%s", g->absent ? "Has yet to be fetched" : !g->web ? "On this console" : g->kept ? "Kept on this console" : g->played ? "Streamed, then remembered" : "Streams from GitHub"); if (!*kv_get(&k, "repo", "") && g->web && !g->kept) snprintf(g->line, sizeof g->line, "Streams from its own address"); if (g->sys) { int c = roms_count(id); if (c) snprintf(g->line, sizeof g->line, c == 1 ? "1 game on this console" : "%d games on this console", c); else snprintf(g->line, sizeof g->line, "Bring your own games: A shows how"); } kv_free(&k); } closedir(q); }
  for (int i = 0; i < no; i++) if (!had[i]) { tex_free(&old[i].tex); tex_free(&old[i].round); } own_first = strcmp(kv_get(&set, "own_first", "on"), "off"); qsort(games, (size_t)ngames, sizeof *games, by_played); home_list(); moving = true;
}
static bool one_now(void) { static float last = -1; if (T == last) return false; last = T; moving = true; return true; }                 // one a frame: no hitch as a shelf fills
static Tex *got(Game *g, int bit, Tex *t, const char *f) { if (g->tried & bit) return t; if (!(g->tried & bit << 2)) { g->tried |= bit << 2; if (*f) tex_ahead(f, 1024); } moving = true; if (!tex_waiting(f) && one_now()) { g->tried |= bit; if (*f) *t = tex_load(f); } return t; }
Tex *game_tex(Game *g) { return got(g, 1, &g->tex, *g->cover ? g->cover : g->icon); }
Tex *game_face(Game *g) { return got(g, 2, &g->round, g->face); }
void draw_cover(Game *g, float x, float y, float w, float h, float r, Col c) {
  static Tex blank; if (!blank.id) { char p[400]; blank = tex_load(fmts(p, sizeof p, "%s/art/blank.png", dir_share())); } Tex *t = game_tex(g); if (*g->cover && t->id) { pic_fill(t, x, y, w, h, r, c); return; } if (*g->cover && !(g->tried & 1)) { box(x, y, w, h, r, 0x140e18ff); return; }
  pic_fill(&blank, x, y, w, h, r, c); if (t->id) { float s = h * .46f; pic(t, x + (w - s) / 2, y + h * .13f, s, s, s * .2f, c); } text_fit(F_TITLE, h * .125f, x + w / 2, y + h * (t->id ? .80f : .62f), w * .86f, CENTER, alpha(IVORY, (float)(c & 255) / 255), g->title);
}
pid_t run_web(const char *verb, const char *arg) { char p[400]; fmts(p, sizeof p, "%s/web/%s.status", dir_run(), !strcmp(verb, "scan") || !strcmp(verb, "add") ? verb : arg); unlink(p); fmts(p, sizeof p, "%s/vesper-web", dir_lib()); pid_t k = fork(); if (!k) { execl(p, p, verb, arg, (char *)NULL); _exit(127); } return k > 0 ? k : 0; }
bool web_status(const char *id, Kv *o) { char p[400]; return kv_load(o, fmts(p, sizeof p, "%s/web/%s.status", dir_run(), id)); }

// ---- vesperd's side of things ----
extern void on_ended(const char *id, int code); extern void on_child(pid_t p, int code); extern void on_job(int code); extern void on_power(void); extern void been_played(void);
static void press(int k, bool down, int pad) {
  if (down || touched > -1e5f) touched = T;              // (letting go of the button that called for the screensaver does not end it)
  moving = true; bool asleep = lit_ < .5f; if (!down) { if (held == k && heldpad == pad) held = -1; return; } if (asleep) return; held = k; heldpad = pad; again_at = T + .36f; if (leaving) return; if (modal()) modal_key(k, false, pad); else if (page->key) page->key(k, false); }
static void hear(char *m) {
  if (!strncmp(m, "key ", 4)) { char k[16]; int d, p; if (sscanf(m + 4, "%15s %d %d", k, &d, &p) == 3 && key_named(k) >= 0) press(key_named(k), d, p); } else if (!strncmp(m, "text ", 5)) { touched = T; moving = true; if (modal()) modal_text(m + 5); }
  else if (!strncmp(m, "pads ", 5)) { int was = npads, n = 0; char *s = NULL; for (char *l = strtok_r(m, "\n", &s); l; l = strtok_r(NULL, "\n", &s)) { PadInfo p = {0}; char how[12] = ""; if (n < 8 && sscanf(l, "%d|%79[^|]|%d|%11[^|]|%11s", &p.slot, p.name, &p.bat, how, p.id) == 5) { p.guessed = !strcmp(how, "guessed"); padi[n++] = p; } } npads = n; moving = true; if (n > was && T > 1 && page != &BOOT) { toast(padi[n - 1].guessed ? "%s: set its buttons up under Settings" : "%s connected", padi[n - 1].name); sound(S_OK); } else if (n < was) toast("Controller disconnected"); }
  else if (!strncmp(m, "ended ", 6)) { char id[104]; int c = 0; if (sscanf(m + 6, "%103s %d", id, &c) == 2) on_ended(id, c); } else if (!strncmp(m, "raw ", 4)) { int d; char w[16]; if (learning_now() && sscanf(m + 4, "%d %15s", &d, w) == 2) learn_raw(d, w); } else if (!strncmp(m, "updated ", 8)) update_ended(atoi(m + 8)); else if (!strncmp(m, "filed ", 6)) files_ended(atoi(m + 6)); else if (!strncmp(m, "job ", 4)) { char w[20]; int c; if (sscanf(m + 4, "%19s %d", w, &c) == 2) on_job(c); } else if (!strcmp(m, "shown")) { been_played(); leave(0); } else if (!strcmp(m, "power button")) on_power(); }
static void reach(void) { ctl = socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0); struct sockaddr_un a = {.sun_family = AF_UNIX}; snprintf(a.sun_path, sizeof a.sun_path, "%.90s/ctl", dir_run()); if (connect(ctl, (struct sockaddr *)&a, sizeof a)) { vlog("vesperd is not there: %s", strerror(errno)); close(ctl); ctl = -1; } else ask("hello"); }

// A film of itself, for the desk: VV_FILM=<file> VV_KEYS="6.2:right 7:a" VV_FOR=<seconds>. Every picture is a sixtieth after the last however long it takes; pictures go down a pipe, and the sound beside them.
static const char *film; static int64_t film_n, film_r = 60; static FILE *fv, *fa; bool filming(void) { return film != NULL; } static int64_t now_(void) { return film ? film_n * 1000 / film_r : now_ms(); }
static void film_one(void) {
  int w, h; win_size(&w, &h); char p[600]; static int settle_; if (settle_++ < 6) return; if (!fv) { snprintf(p, sizeof p, "ffmpeg -v error -y -f rawvideo -pix_fmt rgba -s %dx%d -r %d -i - -vf vflip -c:v libx264 -preset veryfast -crf 14 -pix_fmt yuv420p '%s.mp4'", w, h, (int)film_r, film); fv = popen(p, "w"); snprintf(p, sizeof p, "%s.raw", film); fa = fopen(p, "wb"); } static unsigned char *b; if (!b) b = malloc((size_t)w * (size_t)h * 4); gfx_read(b, w, h); fwrite(b, 4, (size_t)(w * h), fv); static int16_t s[96000]; sound_film(s, (int)(48000 / film_r)); fwrite(s, 4, (size_t)(48000 / film_r), fa); film_n++;
  if ((double)film_n / (double)film_r > atof(getenv("VV_FOR") ? getenv("VV_FOR") : "8")) { pclose(fv); fclose(fa); exit(0); } const char *k = getenv("VV_KEYS"); static double done_; double t = (double)film_n / (double)film_r, at; char q[20]; int n; while (k && sscanf(k, " %lf:%19s%n", &at, q, &n) == 2) { k += n; if (at > done_ && at <= t && key_named(q) >= 0) { press(key_named(q), true, 0); press(key_named(q), false, 0); } } done_ = t;
}
static float back_[4] = {0, 1, .35f, .3f}, bar_; static float saver_at = -1; void saver_now(void) { saver_at = T; touched = -1e6f; }
static bool resting(void) {                                                    // nobody has been here for a while: the lights go down, and the theatre opens (show.c). After an hour of it, or where there is none, the mark alone wanders in the dark
  float idle = T - touched, rest = (float)kv_int(&set, "rest", 5) * 60; bool on = page != &MENU && page != &LOADING && page != &BOOT && ((rest > 0 && idle > rest) || touched < -1e5f), show = on && T - saver_at < 3600 && strcmp(kv_get(&set, "saver", "show"), "mark"); if (!on) saver_at = T; ease(&lit_, on ? 0 : 1, on ? 3 : 9); static float up;
  if (show && lit_ < .02f && !show_begin()) show = false; if (!show_ready()) { up = 0; return false; } ease(&up, show && lit_ < .03f ? 1 : 0, show ? 2 : 14); if (!show && up < .03f) { show_end(); return false; } int w, h; win_size(&w, &h); gfx_begin(w, h, false); show_draw(up); gfx_end(); if (film) film_one(); win_swap(); return true;
}
static void draw(void) {
  if (resting()) return; int w, h; win_size(&w, &h); bool over = page == &MENU; gfx_begin(w, h, over); ease(&page_in, 1, page == &BOOT ? 30 : 8); page_t += DT; if (page_t < .6f && !over) moving = true; if (page_in > .995f) { page_in = 1; before = NULL; } float e = page_in, in = 1 - (1 - e) * (1 - e);
  if (!over && page != &BOOT) { const float *to = &page->blur; if (before == &MENU || before == &BOOT) memcpy(back_, to, sizeof back_); for (int i = 0; i < 4; i++) ease(&back_[i], to[i], 6.5f); float m = modal() ? .75f : 0; static float mm; ease(&mm, m, 9); scene_draw(fmaxf(back_[0], mm), back_[1] * (1 - mm * .45f), back_[2] * (1 - mm * .35f), back_[3]); boot_over(); if (film && getenv("VV_BARE")) { gfx_end(); film_one(); win_swap(); return; } if (before == &MENU) box(0, 0, SW, 1080, 0, alpha(0x000000ff, 1 - in)); }
  // from one page to the next: what goes slides off to one side as what comes slides in from the other, the background staying where it is
  float dir = before && before->deep >= 0 && page->deep >= 0 ? (page->deep > before->deep ? 1 : -1) : 0;
  if (before && !(before->own && before != &HOME) && e < .55f) { float k = page_in; page_in = 1; float pt = page_t; page_t = 99; push(); fade(1 - e * 1.9f); move(-dir * 150 * in, 0); before->draw(); pop(); page_in = k; page_t = pt; }
  push(); if (!page->own) { fade(in); move(dir * 190 * (1 - in), 0); } page->draw(); pop(); if (dir != 0 && !page->own) sweep(page_t / .55f, dir); sparks_draw(); { extern bool booting(void); ease(&bar_, page->bar && !booting(), 7); } if (bar_ > .01f && !over) status(bar_); modal_draw(); toasts(); { extern void off_draw(void); off_draw(); } if (leaving) box(0, 0, SW, 1080, 0, INK);
  if (lit_ < .999f) { box(0, 0, SW, 1080, 0, alpha(0x000000ff, 1 - lit_)); float a = T - saver_at > 9 ? (1 - lit_) * (.40f + .12f * sinf(T * .5f)) : 0, q = T * .021f; if (a > 0) pic(mark(), (SW - 200) * (.5f + .5f * sinf(q * 2.3f)), 880 * (.5f + .5f * sinf(q * 3.1f + 1)), 200, 200, 0, alpha(0xffffffff, a)); }      // (so that nothing is burnt into the glass)
  gfx_end(); if (film) film_one(); win_swap();
}
static void stop(int s) { (void)s; _exit(0); }
int main(int argc, char **argv) {
  const char *how = argc > 1 ? argv[1] : "home"; setvbuf(stderr, NULL, _IOLBF, 0); signal(SIGTERM, stop); signal(SIGPIPE, SIG_IGN); char p[400]; film = getenv("VV_FILM"); if (getenv("VV_RATE")) film_r = atoi(getenv("VV_RATE")) > 0 ? atoi(getenv("VV_RATE")) : 60; int64_t t0 = now_(), last = t0; kv_load(&set, fmts(p, sizeof p, "%s/settings.default", dir_share())); kv_load(&set, fmts(p, sizeof p, "%s/settings.conf", dir_data())); apply_zone(); reach();
  bool menu = !strcmp(how, "menu"); if (!win_open(menu)) return 1; vlog("a window after %d ms", (int)(now_() - t0)); if (menu) { games_load(); page = &MENU; } else { net_open(!strcmp(how, "boot") ? 2500 : 0); sound_open(); games_load(); page = !strcmp(how, "boot") && !getenv("VV_NOINTRO") ? &BOOT : &HOME; const char *l = getenv("VV_LAST"); if (page == &HOME && l) page = page_of(l); } if (page->open) page->open(); page_in = page == &BOOT ? 1 : 0; bool first = true; float drawn = -1;
  if (getenv("VV_SHOW")) saver_now(); const char *why = getenv("VV_WHY"); if (why && !strcmp(why, "fell")) { extern void say_fell(void); say_fell(); } else if (why && !strcmp(why, "again")) toast("The screens had to start again");
  while (!leaving) {
    struct pollfd f[4]; int n = 0; f[n++] = (struct pollfd){.fd = win_fd(), .events = POLLIN}; int ci = -1, bi = -1; if (ctl >= 0) { ci = n; f[n++] = (struct pollfd){.fd = ctl, .events = POLLIN}; } if (net_poll(&f[n])) bi = n++;
    float now = (float)(now_() - t0) / 1000, idle = now - touched, gap = moving ? 0 : lit_ < .5f ? .2f : page == &MENU ? .25f : !strcmp(kv_get(&set, "motion", "on"), "off") ? .1f : idle > 60 ? .066f : .033f; int wait = win_ready() ? (int)((drawn + gap - now) * 1000) : 50; if (wait < 0) wait = 0; if (held >= 0 && wait > 20) wait = 20; if (poll(f, (nfds_t)n, wait) < 0 && errno != EINTR) break; if (!win_pump()) return 0;
    if (ci >= 0 && f[ci].revents) for (;;) { char b[4100]; ssize_t k = recv(ctl, b, sizeof b - 1, MSG_DONTWAIT); if (k < 0) break; if (!k) { close(ctl); ctl = -1; break; } b[k] = 0; T = (float)(now_() - t0) / 1000; hear(b); }
    (void)bi; net_pump(); static float ears; if (page != &MENU && T - ears > (T < 30 ? .5f : 3)) { ears = T; if (page != &BOOT) sound_follow(); sound_open(); }   // (a sound card may turn up a moment after we do)
    int st; pid_t c; while ((c = waitpid(-1, &st, WNOHANG)) > 0) on_child(c, WIFEXITED(st) ? WEXITSTATUS(st) : 1);
    int64_t ms = now_(); T = (float)(ms - t0) / 1000; if (held >= 0 && T > again_at) { again_at = T + (held == K_UP || held == K_DOWN || held == K_LEFT || held == K_RIGHT ? .085f : .07f); if (modal()) modal_key(held, true, heldpad); else if (page->key) page->key(held, true); moving = true; }
    if (page != &MENU && page != &BOOT) shelf_tick(); if (page != &MENU) update_tick(); if (page->tick) page->tick(); if (!win_ready() || (T - drawn < gap && !moving && !film)) continue; DT = (float)(ms - last) / 1000; if (DT > .05f) DT = .05f; last = ms; moving = false; drawn = T; draw(); if (first) { first = false; ask("up"); vlog("the first picture after %d ms", (int)(now_() - t0)); }
  }
  sound_close(); net_close(); win_close(); return 0;
}
