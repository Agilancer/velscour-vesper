// vesperd: the one part of the console that never stops. It is small on purpose (about a megabyte), because it is all
// of the console's own that stays in memory while a game runs: the screens (vesper-ui) are a program of their own that
// leaves as soon as a game is up, and comes back when the guide button is pressed or the game ends.
//
//   systemd > vesperd (root) > cage (the compositor)
//                            > vesper-ui    home, the loading screen, or the menu over a held game
//                            > the game     in a cgroup of its own: held, let go and ended as one
//
// It listens on <run>/ctl (a SEQPACKET socket, a line of text a message; the verbs are in on_message below).
//   vesperd              the console        vesperd ctl <words>   say something to a running one, print what it answers
//   vesperd anchor       what cage is given to run: it leaves word of the display's name and sleeps
#define _GNU_SOURCE
#include "common.h"
#include "pads.h"
#include <errno.h>
#include <fcntl.h>
#include <grp.h>
#include <poll.h>
#include <pwd.h>
#include <signal.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/signalfd.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <unistd.h>

enum { M_NONE, M_LOADING, M_PLAYING, M_HELD };           // where the game is: none, coming up behind the loading screen, played, held under the menu
static struct { pid_t cage, ui, game, job, renew, ahead, files; int mode; char id[104], cg[300]; bool stopping, booted, off, sized, up, ever, lost, radios, fell, looks, then, rest; int64_t ui_at, cage_at, born, later; int ui_falls, cage_falls; } V;   // up: the screens have shown a picture since they were started; ever: since the power came
static int lsock = -1, cl[12]; static int ncl; static uid_t uid; static gid_t gid; static bool root; static char wdisplay[64];

// ---- saying things ----
static void drop(int i) { close(cl[i]); cl[i] = cl[--ncl]; }
static void say(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void say(const char *fmt, ...) { char b[4000]; va_list ap; va_start(ap, fmt); int n = vsnprintf(b, sizeof b, fmt, ap); va_end(ap); if (n >= (int)sizeof b) n = sizeof b - 1; for (int i = ncl - 1; i >= 0; i--) if (send(cl[i], b, (size_t)n, MSG_DONTWAIT | MSG_NOSIGNAL) < 0 && errno != EAGAIN) drop(i); }
static void say_pads(void) { char b[2000], f[400], w[SLOTS + 1]; write_atomic(fmts(f, sizeof f, "%s/pads", dir_run()), pads_makes(w), SLOTS);      // (whose names the buttons bear, for a game that wants to call them so)
  say("pads %d\n%s", pads_count(), pads_list(b, sizeof b)); }

// ---- starting things ----
static void as_player(void) { if (!root) return; if (initgroups(VV_USER, gid) || setgid(gid) || setuid(uid)) _exit(126); }   // (the player's groups leave out "input": a game sees the virtual pads alone)
static void put(const char *path, const char *text) { int fd = open(path, O_WRONLY | O_CLOEXEC); if (fd < 0) return; if (write(fd, text, strlen(text)) < 0) { /* not offered by this kernel */ } close(fd); }
static pid_t spawn(char *const argv[], bool player, const char *cgroup, const char *const *env) {
  pid_t p = fork(); if (p) { if (p < 0) vlog("fork: %s", strerror(errno)); return p; }
  sigset_t none; sigemptyset(&none); sigprocmask(SIG_SETMASK, &none, NULL); signal(SIGPIPE, SIG_DFL); setsid();
  char me[24]; if (cgroup && *cgroup) { char f[340]; put(fmts(f, sizeof f, "%s/cgroup.procs", cgroup), fmts(me, sizeof me, "%d", (int)getpid())); }
  if (root) put("/proc/self/oom_score_adj", !player || !strcmp(argv[0], "cage") ? "-500" : "0");          // (vesperd itself is the last to go when memory runs out)
  if (player) { as_player(); char h[300]; setenv("HOME", fmts(h, sizeof h, "%s/home", dir_data()), 1); if (chdir(h)) { /* the root will do */ } setenv("USER", VV_USER, 1); setenv("XDG_RUNTIME_DIR", fmts(h, sizeof h, "%s/xdg", dir_run()), 1); if (*wdisplay) setenv("WAYLAND_DISPLAY", wdisplay, 1); }
  if (player) { Kv st = {0}; char f[340]; kv_load(&st, fmts(f, sizeof f, "%s/settings.default", dir_share())); kv_load(&st, fmts(f, sizeof f, "%s/settings.conf", dir_data())); setenv("TZ", kv_get(&st, "zone", "UTC"), 1); if (!getenv("VV_ARROW")) { setenv("XCURSOR_THEME", "default", 1); setenv("XCURSOR_PATH", fmts(f, sizeof f, "%s/cursors", dir_share()), 1); } }      // (every arrow there is an empty picture: a mouse, or a pad's touchpad, is never seen)
  for (; env && *env; env += 2) if (env[1]) setenv(env[0], env[1], 1); else unsetenv(env[0]);
  if (player && !V.fell) { char g[300]; if (!access(fmts(g, sizeof g, "%s/gl", dir_lib()), F_OK)) setenv("LD_LIBRARY_PATH", g, 1); }    // (Mesa without LLVM: tools/no_llvm.sh. Once anything has fallen, with it, to be sure)
  execvp(argv[0], argv); vlog("cannot run %s: %s", argv[0], strerror(errno)); _exit(127);
}
static void start_ui(const char *how, const char *why) {
  if (V.ui || V.off) return; char p[400]; char *argv[] = {fmts(p, sizeof p, "%s/vesper-ui", dir_lib()), (char *)how, NULL};
  const char *env[] = {"VV_LAST", V.id[0] ? V.id : NULL, "VV_WHY", why, V.ui_falls > 2 ? "LIBGL_ALWAYS_SOFTWARE" : NULL, "1", NULL}; V.up = false; V.ui = spawn(argv, true, NULL, env); V.ui_at = now_ms(); if (V.ui < 0) V.ui = 0;   // (three falls: perhaps it is the graphics chip, so without it)
}
static void start_cage(void) {
  char d[300], self[300]; unlink(fmts(d, sizeof d, "%s/xdg/display", dir_run())); *wdisplay = 0; ssize_t r = readlink("/proc/self/exe", self, sizeof self - 1); if (r <= 0) return; self[r] = 0;
  char *argv[] = {"cage", "-d", "-m", "last", "--", self, "anchor", NULL}; const char *env[] = {"WLR_LIBINPUT_NO_DEVICES", "1", "XCURSOR_SIZE", "24", V.cage_falls > 2 ? "WLR_RENDERER" : NULL, "pixman", NULL}; if (!V.lost) note(V.cage_falls ? "The screens did not come up. Trying again" : "Starting the screens"); V.up = false; V.cage_at = now_ms(); V.cage = spawn(argv, true, NULL, env); if (V.cage < 0) V.cage = 0;
}

// ---- the game: one cgroup, so that every process of it is held, let go and ended together ----
static void cg_setup(void) {                             // ours is /sys/fs/cgroup/<...>/vesper.service, delegated: we move into a leaf of it, the game gets the other
  char *t = read_all("/proc/self/cgroup", NULL), *p = t ? strstr(t, "0::") : NULL; if (!p) { free(t); return; } p += 3; p[strcspn(p, "\n")] = 0;
  char base[220], sys[300], b[360], me[24]; snprintf(base, sizeof base, "/sys/fs/cgroup%.180s", strcmp(p, "/") ? p : ""); free(t);
  if (access(fmts(b, sizeof b, "%s/cgroup.kill", base), F_OK) || (mkdir(fmts(sys, sizeof sys, "%s/console", base), 0755) && errno != EEXIST)) return;
  put(fmts(b, sizeof b, "%s/cgroup.procs", sys), fmts(me, sizeof me, "%d", (int)getpid())); put(fmts(b, sizeof b, "%s/cgroup.subtree_control", base), "+cpu");
  fmts(V.cg, sizeof V.cg, "%s/game", base); if (mkdir(V.cg, 0755) && errno != EEXIST) { V.cg[0] = 0; return; } put(fmts(b, sizeof b, "%s/cpu.weight", V.cg), "800");
}
static void hold(bool on) { char b[340]; if (!V.game) return; if (V.cg[0]) put(fmts(b, sizeof b, "%s/cgroup.freeze", V.cg), on ? "1" : "0"); else killpg(V.game, on ? SIGSTOP : SIGCONT); }
static void sweep_game(void) { char b[340]; if (V.cg[0]) { put(fmts(b, sizeof b, "%s/cgroup.kill", V.cg), "1"); put(fmts(b, sizeof b, "%s/cgroup.freeze", V.cg), "0"); } else if (V.game) { killpg(V.game, SIGKILL); } }
static void ending(void) {                               // asked to stop, politely first: a browser writes its saves on the way out
  char b[340]; if (!V.game || V.stopping) return; V.stopping = true; hold(false);
  if (V.cg[0]) { char *t = read_all(fmts(b, sizeof b, "%s/cgroup.procs", V.cg), NULL), *sv = NULL; if (t) for (char *l = strtok_r(t, "\n", &sv); l; l = strtok_r(NULL, "\n", &sv)) if (atoi(l) == V.game) kill(atoi(l), SIGTERM); free(t); } else kill(V.game, SIGTERM);
  alarm(4);                                              // and then not politely (SIGALRM)
}
static void screen(const char *size) { char p[400]; char *a[] = {fmts(p, sizeof p, "%s/vesper-screen", dir_lib()), (char *)size, NULL}; if (!access(p, X_OK)) spawn(a, true, NULL, NULL); }   // the picture's size, for one game or (NULL) as it was
static void launch(const char *id) {
  Kv g = {0}; if (V.game || !game_load(&g, id)) { say("ended %s 1", id); kv_free(&g); return; }
  snprintf(V.id, sizeof V.id, "%s", id); char p[400]; const char *type = kv_get(&g, "type", "web"); V.stopping = false;
  const char *pic = kv_get(&g, "picture", ""); if (*pic) { V.sized = true; screen(pic); }
  if (!strcmp(type, "web")) { char *a[] = {fmts(p, sizeof p, "%s/vesper-web", dir_lib()), "play", V.id, NULL}; V.game = spawn(a, true, V.cg, NULL); }
  else { char *a[] = {"/bin/sh", "-c", (char *)kv_get(&g, "exec", "false"), NULL}; V.game = spawn(a, true, V.cg, NULL); }   // a native game: any program that speaks Wayland
  kv_free(&g); if (V.game < 0) V.game = 0; V.mode = V.game ? M_LOADING : M_NONE; vlog("launch %s", id); if (!V.game) say("ended %s 1", id);
}
static void speed(const char *governor) { if (!root) return; for (int i = 0; i < 8; i++) { char p[100]; put(fmts(p, sizeof p, "/sys/devices/system/cpu/cpufreq/policy%d/scaling_governor", i), governor); }
  if (*governor == 'o') { put("/sys/devices/system/cpu/cpufreq/ondemand/up_threshold", "50"); put("/sys/devices/system/cpu/cpufreq/ondemand/sampling_down_factor", "50"); } }
static int64_t touched; static void tempo(void) { static int was = -1; int fast = V.mode == M_PLAYING || V.mode == M_LOADING || now_ms() - touched < 120000; if (fast != was) { was = fast; speed(fast ? "performance" : "ondemand"); } }   // full speed while a game is played or somebody is at the controls; what is needed when nobody has been for two minutes
static void play(void) { hold(false); V.mode = M_PLAYING; pads_route(true); }
static void menu(const char *why) { if (V.mode != M_PLAYING || V.ui || V.stopping) return; pads_route(false); hold(true); touched = now_ms(); V.mode = M_HELD; start_ui("menu", why); }

static bool job(const char *what, const char *arg) {     // the console's own errands: report, display... each a script in <lib>
  if (V.job) return false; char p[400]; char *a[] = {fmts(p, sizeof p, "%s/vesper-%s", dir_lib(), what), (char *)arg, NULL}; if (access(p, X_OK)) { say("job %s 127", what); return true; } V.job = spawn(a, false, NULL, NULL); return V.job > 0;
}
static void renew(const char *how) {                    // the console's own newest version: `look` whether there is one, fetch it, or `stop`. It takes minutes, so it is no `job`; how far it is stands in <run>/update.status (system/bin/vesper-update)
  if (!strcmp(how, "stop")) { V.then = false; if (V.renew) kill(-V.renew, SIGTERM); return; } bool look = !strcmp(how, "look"); if (V.renew) { V.then |= V.looks && !look; return; }
  char p[400]; char *a[] = {fmts(p, sizeof p, "%s/vesper-update", dir_lib()), look ? "look" : NULL, NULL}; V.looks = look; V.renew = spawn(a, false, NULL, NULL); if (V.renew < 0) V.renew = 0;
}
static void power(const char *what) { if (V.off) return; V.off = true; sweep_game(); sync(); vlog("power %s", what); if (!root) { say("power %s", what); return; } char *a[] = {"systemctl", (char *)what, NULL}; spawn(a, false, NULL, NULL); }

static void on_message(int i, char *m) {
  char *arg = strchr(m, ' '); if (arg) *arg++ = 0; else arg = m + strlen(m);
  if (!strcmp(m, "hello")) { char b[3000], l[2000]; int n = snprintf(b, sizeof b, "pads %d\n%s", pads_count(), pads_list(l, sizeof l)); if (send(cl[i], b, (size_t)n, MSG_NOSIGNAL) < 0) drop(i); }
  else if (!strcmp(m, "launch")) launch(arg);
  else if (!strcmp(m, "shown") && V.mode == M_LOADING) { play(); say("shown"); }            // the game's picture is up, by the loading screen's word or its own: the screens are on their way out
  else if (!strcmp(m, "up")) { if (!V.ever) V.later = now_ms() + 2500; V.up = V.ever = true; V.lost = false; note("."); }                     // the screens have shown their first picture
  else if (!strcmp(m, "resume") && V.mode == M_HELD) play();
  else if (!strcmp(m, "quit")) { V.mode = V.mode == M_HELD || V.mode == M_LOADING ? V.mode : M_NONE; ending(); }
  else if (!strcmp(m, "menu")) menu("asked");
  else if (!strcmp(m, "poweroff") || !strcmp(m, "reboot")) power(m);
  else if (!strcmp(m, "update")) renew(arg);
  else if (!strcmp(m, "report") || !strcmp(m, "apply")) { if (!job(m, *arg ? arg : NULL)) say("busy"); }
  else if (!strcmp(m, "sticks")) { if (root) { char p[400]; char *a[] = {fmts(p, sizeof p, "%s/vesper-sticks", dir_lib()), NULL}; spawn(a, false, NULL, NULL); } }      // what is on the USB sticks laid out to be read
  else if (!strcmp(m, "files")) { char p[400]; char *a[] = {fmts(p, sizeof p, "%s/vesper-files", dir_lib()), NULL}; if (!strcmp(arg, "stop")) { if (V.files) kill(-V.files, SIGTERM); } else if (V.files || V.mode != M_NONE || (V.files = spawn(a, false, NULL, NULL)) <= 0) { if (V.files < 0) V.files = 0; say("filed 5"); } }      // what the page Files asks for (src/files.c does it, and goes on if a game is started meanwhile); never begun while a game is there
  else if (!strcmp(m, "tell")) { if (V.game && !V.stopping) kill(V.game, !strcmp(arg, "keep") ? SIGUSR1 : !strcmp(arg, "back") ? SIGUSR2 : SIGHUP); }                   // a word to a console of old (games/retro): it hears it once it is let go on
  else if (!strcmp(m, "learn")) pads_learn(!strcmp(arg, "on"));
  else if (!strcmp(m, "teach")) { char *s = strchr(arg, ' '); if (s) { *s = 0; say("taught %d", pads_teach(atoi(arg), s + 1)); } }
  else if (!strcmp(m, "press")) { if (V.mode == M_PLAYING) { if (!strcmp(arg, "guide")) menu("guide"); } else { say("key %s 1 0", arg); say("key %s 0 0", arg); } }   // (for tests: a button from nowhere)
  else if (!strcmp(m, "hold")) { char *s = strchr(arg, ' '); if (s) { *s = 0; say("key %s %d 0", arg, atoi(s + 1)); } }
  else if (!strcmp(m, "type")) say("text %s", arg);
  else if (!strcmp(m, "state")) { static const char *const N[] = {"home", "loading", "playing", "held"}; char b[300]; int n = snprintf(b, sizeof b, "state %s %s ui=%d game=%d pads=%d", N[V.mode], V.id[0] ? V.id : "-", (int)V.ui, (int)V.game, pads_count()); if (send(cl[i], b, (size_t)n, MSG_NOSIGNAL) < 0) drop(i); }
}

static void later(void) {                                // what was put off for the sake of the first picture: the radios and the network after a moment, and when the home screen has been up for a while, the games read into memory
  if (!V.later || !root) return; int64_t t = now_ms() - V.later;
  if (!V.radios) { if (t < 0) return; V.radios = true; char *a[] = {"systemctl", "start", "--no-block", "vesper-later.target", NULL}; spawn(a, false, NULL, NULL); }
  if (V.game || V.mode != M_NONE || V.off) { V.later = 0; if (V.ahead) kill(V.ahead, SIGKILL); }                    // a game is wanted now: the card is all its own
  else if (t > 12000 && !V.rest) { V.rest = true; char p[400], q[400], u[400]; if (machine()->gen != 3 && !access(fmts(p, sizeof p, "%s/rest.due", dir_share()), F_OK) && access(fmts(q, sizeof q, "%s/rest.here", dir_share()), F_OK)) { char *a[] = {fmts(u, sizeof u, "%s/vesper-update", dir_lib()), "rest", NULL}; spawn(a, false, NULL, NULL); } }      // (an older updater brought this version here, and only the half of it that it could carry: the later emulators come now)
  else if (t > 16000 && !V.ahead) { V.ahead = read_ahead("warm-2"); if (V.ahead <= 0) V.later = 0; }
}
static void lost_cause(void) {                           // the screens will not come up, or are far too long about it: say so, and leave a report on the card
  bool slow = !V.ever && now_ms() - V.born > 75000; if (V.lost || V.off || (V.ui_falls < 4 && V.cage_falls < 4 && !slow)) return; if (!job("report", NULL)) return; V.lost = true; vlog("the screens do not come up%s", slow ? ": nothing to be seen after 75 seconds" : "");
  note("The screens will not start. What went wrong is on the card, in vesper-report.txt");
}
static void reaped(pid_t p, int st) {
  int code = WIFEXITED(st) ? WEXITSTATUS(st) : 128 + WTERMSIG(st);
  if (code && code != 128 + SIGTERM && code != 128 + SIGKILL && (p == V.cage || p == V.ui || (p == V.game && !V.stopping))) V.fell = true;
  if (p == V.cage) { V.cage = 0; V.cage_falls = !V.up || now_ms() - V.cage_at < 8000 ? V.cage_falls + 1 : 0; if (!V.lost && !V.off) note("The screens went away. Starting them again"); vlog("the compositor ended (%d)", code); if (V.ui) kill(V.ui, SIGKILL); sweep_game(); lost_cause(); }
  else if (p == V.ui) {
    V.ui = 0; if (code) vlog("the screens ended (%d)", code); V.ui_falls = code && (!V.up || now_ms() - V.ui_at < 5000) ? V.ui_falls + 1 : 0; lost_cause();
    if (V.mode == M_LOADING || V.mode == M_HELD) { if (V.stopping) return; play(); }                    // they went without a word: the game is what is left to look at
  } else if (p == V.game) {
    alarm(0); vlog("%s ended (%d)", V.id, code); sweep_game(); V.game = 0; touched = now_ms(); if (V.sized) { V.sized = false; screen(NULL); } int was = V.mode; V.mode = M_NONE; pads_route(false); bool asked = V.stopping; V.stopping = false;
    say("ended %s %d", V.id, asked ? 0 : code); if (!V.ui && was != M_NONE) start_ui("home", asked || !code ? "ended" : "fell");
  } else if (p == V.ahead) { V.ahead = 0; V.later = 0; }
  else if (p == V.renew) { V.renew = 0; say("updated %d", code); if (V.then) { V.then = false; renew(""); } }
  else if (p == V.job) { V.job = 0; say("job done %d", code); }
  else if (p == V.files) { V.files = 0; say("filed %d", code); }
}

// ---- hooks from the controllers ----
static void h_key(int pad, int k, bool down) {
  touched = now_ms();
  if (k == K_N) { if (down) { if (V.mode == M_PLAYING) menu("power"); else say("power button"); } return; }           // the power button of a Pi 5, or a keyboard's
  if (k == K_GUIDE && V.mode == M_PLAYING) { if (down) menu("guide"); return; }
  say("key %s %d %d", KEYS[k], down, pad);
}
static void h_text(const char *t) { say("text %s", t); }
static void h_lost(int slot) { (void)slot; menu("lost"); }
static void h_raw(int pad, const char *w) { say("raw %d %s", pad, w); }

static int tell(int argc, char **argv) {                 // vesperd ctl <words>
  char m[2000] = "", b[4000]; for (int i = 0; i < argc; i++) { size_t n = strlen(m); snprintf(m + n, sizeof m - n, "%s%s", i ? " " : "", argv[i]); }
  int s = socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0); struct sockaddr_un a = {.sun_family = AF_UNIX}; snprintf(a.sun_path, sizeof a.sun_path, "%.90s/ctl", dir_run());
  if (connect(s, (struct sockaddr *)&a, sizeof a)) { perror("vesperd is not running"); return 1; }
  if (send(s, m, strlen(m), 0) < 0) return 1; struct pollfd p = {.fd = s, .events = POLLIN}; bool ask = !strcmp(m, "state") || !strcmp(m, "hello");
  while (poll(&p, 1, ask ? 1000 : 30) > 0) { ssize_t n = recv(s, b, sizeof b - 1, 0); if (n <= 0) break; b[n] = 0; puts(b); if (ask) break; } return 0;
}

int main(int argc, char **argv) {
  if (machine()->gen >= 5) setenv("VS_HANDS", "3", 0);      // (a Pi 5: three of its cores draw for the games that paint by themselves, games/page/canvas.c, where a Pi 3 or 4 gives two; said here, so that the games on the shelf hear it as they are)
  if (argc > 1 && !strcmp(argv[1], "ctl")) return tell(argc - 2, argv + 2);
  if (argc > 1 && !strcmp(argv[1], "anchor")) { prctl(PR_SET_PDEATHSIG, SIGTERM); char p[300]; const char *d = getenv("WAYLAND_DISPLAY"); if (!d || !write_atomic(fmts(p, sizeof p, "%s/xdg/display", dir_run()), d, strlen(d))) return 1; for (;;) pause(); }
  setvbuf(stderr, NULL, _IOLBF, 0); root = !geteuid() && !getenv("VV_DEV"); struct passwd *pw = root ? getpwnam(VV_USER) : NULL; if (root && !pw) { vlog("no user '%s'", VV_USER); return 1; } uid = pw ? pw->pw_uid : getuid(); gid = pw ? pw->pw_gid : getgid();
  static const char *const own[] = {"", "/home", "/library", "/web", "/pads"}; char p[340];
  for (size_t i = 0; i < sizeof own / sizeof *own; i++) { mkdirs(fmts(p, sizeof p, "%s%s", dir_data(), own[i])); if (root && chown(p, uid, gid)) vlog("chown %s: %s", p, strerror(errno)); }
  mkdirs(dir_run()); mkdirs(fmts(p, sizeof p, "%s/xdg", dir_run())); chmod(p, 0700); if (root && chown(p, uid, gid)) vlog("chown %s: %s", p, strerror(errno)); mkdirs(fmts(p, sizeof p, "%s/web", dir_run())); if (root && chown(p, uid, gid)) vlog("chown %s: %s", p, strerror(errno));
  prctl(PR_SET_CHILD_SUBREAPER, 1); if (root) put("/proc/sys/net/ipv4/ip_unprivileged_port_start", "80");      // (vesper-drop, which is nobody in particular, answers a browser where one asks first)
  cg_setup();

  struct sockaddr_un a = {.sun_family = AF_UNIX}; snprintf(a.sun_path, sizeof a.sun_path, "%.90s/ctl", dir_run()); unlink(a.sun_path); lsock = socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
  if (lsock < 0 || bind(lsock, (struct sockaddr *)&a, sizeof a) || listen(lsock, 8)) { vlog("socket: %s", strerror(errno)); return 1; } if (root && chown(a.sun_path, uid, gid)) vlog("chown: %s", strerror(errno)); chmod(a.sun_path, 0600);
  sigset_t ss; sigemptyset(&ss); int sg[] = {SIGCHLD, SIGTERM, SIGINT, SIGALRM}; for (int i = 0; i < 4; i++) sigaddset(&ss, sg[i]); sigprocmask(SIG_BLOCK, &ss, NULL); int sfd = signalfd(-1, &ss, SFD_CLOEXEC | SFD_NONBLOCK); signal(SIGPIPE, SIG_IGN);
  PadHooks h = {h_key, h_text, say_pads, h_lost, h_raw}; pads_init(&h); V.born = touched = now_ms(); tempo(); start_cage();

  for (bool on = true; on;) {
    struct pollfd f[64]; f[0] = (struct pollfd){.fd = sfd, .events = POLLIN}; f[1] = (struct pollfd){.fd = lsock, .events = POLLIN}; int n = 2, nc = ncl, c0 = n; for (int i = 0; i < nc; i++) f[n++] = (struct pollfd){.fd = cl[i], .events = POLLIN}; int p0 = n; n += pads_pollfds(f + n, 64 - n);
    bool waiting = !V.cage || (!*wdisplay && V.cage) || (!V.ui && V.mode == M_NONE && !V.off); int r = poll(f, (nfds_t)n, waiting ? 100 : pads_count() || !V.ever || V.later ? 500 : 30000); tempo(); later(); if (!V.ever) lost_cause(); if (r < 0 && errno != EINTR) break;
    pads_handle(f + p0, n - p0);
    if (f[1].revents) { int c = accept4(lsock, NULL, NULL, SOCK_CLOEXEC); if (c >= 0) { if (ncl < 12) cl[ncl++] = c; else close(c); } }
    for (int i = nc - 1; i >= 0; i--) if (f[c0 + i].revents && i < ncl && cl[i] == f[c0 + i].fd) { char b[4000]; ssize_t k = recv(cl[i], b, sizeof b - 1, MSG_DONTWAIT); if (k <= 0) { if (k == 0 || errno != EAGAIN) drop(i); } else { b[k] = 0; on_message(i, b); } }
    if (f[0].revents) { struct signalfd_siginfo si; while (read(sfd, &si, sizeof si) == sizeof si) { if (si.ssi_signo == SIGALRM) sweep_game(); else if (si.ssi_signo != SIGCHLD) on = false; } int st; pid_t q; while ((q = waitpid(-1, &st, WNOHANG)) > 0) reaped(q, st); }
    if (!V.cage) { if (now_ms() - V.cage_at > 1500 && !V.off && !V.ui && !V.game) start_cage(); continue; }
    if (!*wdisplay && read_line(fmts(p, sizeof p, "%s/xdg/display", dir_run()), wdisplay, sizeof wdisplay) > 0) { unlink(p); vlog("display %s after %d ms", wdisplay, (int)(now_ms() - V.cage_at)); char q[400]; char *sc[] = {fmts(q, sizeof q, "%s/vesper-screen", dir_lib()), NULL}; if (!V.cage_falls && !access(q, X_OK)) { pid_t k = spawn(sc, true, NULL, NULL); int st; if (k > 0) waitpid(k, &st, 0); } }   // the picture's size is settled before anything is drawn (but if the compositor has just died of it, the screen's own is good enough)
    if (*wdisplay && !V.ui && V.mode == M_NONE && !V.game && !V.off && now_ms() - V.ui_at > (V.ui_falls ? 1500 : 0)) { start_ui(V.booted ? "home" : "boot", V.ui_falls ? "again" : NULL); V.booted = true; }
  }
  sweep_game(); if (V.ui) kill(V.ui, SIGTERM); if (V.cage) kill(V.cage, SIGTERM); pads_quit(); unlink(a.sun_path); return 0;
}
