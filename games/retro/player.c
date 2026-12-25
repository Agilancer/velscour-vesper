// The player for the consoles of old: `retro <system>`, with the game's file in $VV_ROM. The consoles themselves are libretro cores (tools/cores.sh), a file each in <lib>/cores, opened when asked for;
// this gives them what they ask of a house: a picture, a sound, pads, a place for their saves. One picture of the game to one of the screen where the two agree nearly (the sound is stretched by the
// odd half hundredth to fit), else by the clock. What a game saves is written a second after it did so. SIGUSR1 keeps this very moment, SIGUSR2 goes back to it, SIGHUP puts the next disc in, SIGTERM ends it.
// For the tests: RT_DRIVE=1, and lines of text (drive(), below); RT_STATS=1 says how long things take; RT_CORE another core.
#define _GNU_SOURCE
#include "../../src/systems.h"
#include "../../src/ui/window.h"
#include <GLES2/gl2.h>
#include <alsa/asoundlib.h>
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <math.h>
#include <pthread.h>
#include <signal.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <zlib.h>

// ---- what a core and its house say to one another (libretro's own numbers) ----
typedef bool (*Env)(unsigned, void *); typedef void (*Video)(const void *, unsigned, unsigned, size_t); typedef void (*Sample)(int16_t, int16_t); typedef size_t (*Batch)(const int16_t *, size_t); typedef void (*Poll)(void); typedef int16_t (*State)(unsigned, unsigned, unsigned, unsigned);
typedef struct { const char *name, *version, *ext; bool fullpath, block; } Info; typedef struct { const char *path; const void *data; size_t size; const char *meta; } Content; typedef struct { const char *path, *archive, *inside, *dir, *name, *ext, *meta; const void *data; size_t size; bool packed, stays; } ContentExt; typedef struct { const char *key, *value; } Var;
typedef struct { unsigned w, h, mw, mh; float aspect; } Shape; typedef struct { double fps, rate; } Pace; typedef struct { Shape g; Pace t; } Av; typedef struct { const char *desc; unsigned id; } Kind_; typedef struct { const Kind_ *types; unsigned n; } Port;
typedef struct { bool (*eject)(bool); bool (*ejected)(void); unsigned (*at)(void); bool (*put)(unsigned); unsigned (*count)(void); void *more[2]; } Discs;
enum { E_OVERSCAN = 2, E_DUPE, E_MESSAGE = 6, E_SHUTDOWN, E_LEVEL, E_SYSDIR, E_PIXELS, E_DISCS = 13, E_HW, E_VAR, E_VARS, E_VARNEW, E_NOGAME, E_RUMBLE = 23, E_LOG = 27, E_SAVEDIR = 31, E_AV, E_PORTS = 35, E_SHAPE = 37, E_LANGUAGE = 39, E_AVON = 47 | 0x10000, E_FAST = 49 | 0x10000, E_BITS = 51 | 0x10000, E_OPTVER = 52, E_DISCVER = 57, E_DISCS2, E_MESSAGE2 = 60, E_OVERRIDE = 65, E_INFO };
enum { R_B, R_Y, R_SELECT, R_START, R_UP, R_DOWN, R_LEFT, R_RIGHT, R_A, R_X, R_L, R_R, R_L2, R_R2, R_L3, R_R3, R_MASK = 256 };
static struct { void *so; void (*init)(void), (*deinit)(void), (*run)(void), (*reset)(void), (*unload)(void), (*env)(Env), (*video)(Video), (*sample)(Sample), (*batch)(Batch), (*poll)(Poll), (*state)(State), (*info)(Info *), (*av)(Av *), (*port)(unsigned, unsigned); bool (*load)(const Content *), (*keep)(void *, size_t), (*back)(const void *, size_t); size_t (*size)(void), (*msize)(unsigned); void *(*mem)(unsigned); } C;
static const Sys *sys; static char rom[1000], name_[300], keep_[700], home_[600], bios_[500]; static Av av; static int pixels; static volatile sig_atomic_t over, keep_now, back_now, disc_now; static bool drive_, wants = true, fast; static Discs discs; static int stick = -1; static ContentExt ext_; static char why[200];
static double ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec * 1000 + (double)t.tv_nsec / 1e6; }
static bool opt(const char *k) { char b[60]; const char *v = getenv(fmts(b, sizeof b, "RT_%s", k)); return v && *v; }

// ---- a word on the picture ----
static char said[160]; static double said_at = -1e9; static void say(const char *f, ...) { va_list a; va_start(a, f); vsnprintf(said, sizeof said, f, a); va_end(a); said_at = ms(); vlog("retro: %s", said); }

// ---- a core's own settings: what it offers comes as "what it is; the usual one|another|..." ----
static const struct { const char *k, *v; } SET[] = {{"fceumm_sndquality", "High"}, {"fceumm_overscan_v_top", "8"}, {"fceumm_overscan_v_bottom", "8"}, {"mgba_skip_bios", "ON"}, {"mgba_frameskip", "disabled"}, {"genesis_plus_gx_blargg_ntsc_filter", "disabled"}, {"pcsx_rearmed_show_bios_bootlogo", "disabled"}, {"pcsx_rearmed_dithering", "enabled"}, {"pcsx_rearmed_drc", "enabled"}, {"pcsx_rearmed_frameskip_type", "auto"}, {"yabause_numthreads", "4"}, {"yabause_addon_cartridge", "4M_ram"}};
static struct { char k[80], v[120]; } vars[300]; static int nvars;
static void offered(const Var *v) { for (; v && v->key; v++) { int i = 0; while (i < nvars && strcmp(vars[i].k, v->key)) i++; if (i == nvars) { if (nvars == 300) return; nvars++; } snprintf(vars[i].k, 80, "%s", v->key); const char *s = v->value ? strstr(v->value, "; ") : NULL; s = s ? s + 2 : ""; snprintf(vars[i].v, 120, "%.*s", (int)strcspn(s, "|"), s);
    for (size_t j = 0; j < sizeof SET / sizeof *SET; j++) if (!strcmp(SET[j].k, v->key)) { const char *p = strstr(s, SET[j].v); size_t l = strlen(SET[j].v); if (p && (p[l] == '|' || !p[l])) snprintf(vars[i].v, 120, "%s", SET[j].v); else vlog("retro: %s has no %s any more: %s", v->key, SET[j].v, s); } } }
static void corelog(int level, const char *f, ...) { if (level < (opt("STATS") ? 1 : 2)) return; char b[400]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); trim(b); if (*b) vlog("%s: %s", sys->core, b); }

// ---- the pads: the console hands every game the same ones ("Velscour Vesper Pad 1" to 4, each an Xbox 360 one) ----
enum { P_A, P_B, P_X, P_Y, P_LB, P_RB, P_BACK, P_START, P_LT, P_RT, P_L3, P_R3, P_UP, P_DOWN, P_LEFT, P_RIGHT, P_N };
static const int8_t MAP[][P_N] = {      // whose job each button has
  [TWO] = {R_A, R_B, R_B, R_A, R_L, R_R, R_SELECT, R_START, -1, -1, -1, -1, R_UP, R_DOWN, R_LEFT, R_RIGHT}, [FOUR] = {R_B, R_A, R_Y, R_X, R_L, R_R, R_SELECT, R_START, -1, -1, -1, -1, R_UP, R_DOWN, R_LEFT, R_RIGHT},
  [SEGA2] = {R_B, R_A, R_B, R_A, -1, -1, -1, R_START, -1, -1, -1, -1, R_UP, R_DOWN, R_LEFT, R_RIGHT}, [SEGA6] = {R_B, R_A, R_Y, R_X, R_L, R_R, R_SELECT, R_START, -1, -1, -1, -1, R_UP, R_DOWN, R_LEFT, R_RIGHT},
  [DISC] = {R_B, R_A, R_Y, R_X, R_L, R_R, R_SELECT, R_START, R_L2, R_R2, R_L3, R_R3, R_UP, R_DOWN, R_LEFT, R_RIGHT}};
static struct { int fd, no, port, ff, was; bool d[P_N], st[4]; int16_t ax[4]; } P[8]; static bool typed[P_N]; static int nw = -1; static unsigned bits[4]; static int16_t axes[4][4];
static void look(void) {
  DIR *d = opendir("/dev/input"); struct dirent *e; if (!d) return; while ((e = readdir(d))) { int no; if (sscanf(e->d_name, "event%d", &no) != 1) continue; int k = -1; for (int i = 0; i < 8; i++) { if (P[i].fd > 0 && P[i].no == no) { k = -2; break; } if (P[i].fd <= 0 && k == -1) k = i; } if (k < 0) continue;
    char p[60], n[80] = ""; int fd = open(fmts(p, sizeof p, "/dev/input/event%d", no), O_RDWR | O_NONBLOCK | O_CLOEXEC); if (fd < 0) continue; unsigned char kb[KEY_CNT / 8 + 1] = {0}; ioctl(fd, EVIOCGNAME(sizeof n), n); ioctl(fd, EVIOCGBIT(EV_KEY, sizeof kb), kb); if (!(kb[BTN_SOUTH / 8] >> (BTN_SOUTH % 8) & 1)) { close(fd); continue; }
    memset(&P[k], 0, sizeof P[k]); P[k].fd = fd; P[k].no = no; P[k].ff = -1; const char *q = strrchr(n, ' '); int port = q ? atoi(q + 1) : 0; P[k].port = port >= 1 && port <= 4 ? port - 1 : k & 3; } closedir(d);
}
static void key(int c, bool d) { static const struct { short c, b; } K[] = {{KEY_X, P_A}, {KEY_Z, P_X}, {KEY_C, P_B}, {KEY_S, P_Y}, {KEY_A, P_LB}, {KEY_D, P_RB}, {KEY_ENTER, P_START}, {KEY_SPACE, P_START}, {KEY_BACKSPACE, P_BACK}, {KEY_RIGHTSHIFT, P_BACK}, {KEY_TAB, P_RT}, {KEY_Q, P_LT}, {KEY_UP, P_UP}, {KEY_DOWN, P_DOWN}, {KEY_LEFT, P_LEFT}, {KEY_RIGHT, P_RIGHT}}; for (size_t i = 0; i < sizeof K / sizeof *K; i++) if (K[i].c == c) typed[K[i].b] = d; }
static void gather(void) {
  char b[4096]; if (nw >= 0 && read(nw, b, sizeof b) > 0) look(); memset(bits, 0, sizeof bits); memset(axes, 0, sizeof axes); bool rush = typed[P_RT];
  for (int i = 0; i < 8; i++) { if (P[i].fd <= 0) continue; struct input_event e; ssize_t r; while ((r = read(P[i].fd, &e, sizeof e)) == sizeof e) {
      if (e.type == EV_KEY) { static const struct { short c, b; } K[] = {{BTN_SOUTH, P_A}, {BTN_EAST, P_B}, {BTN_NORTH, P_X}, {BTN_WEST, P_Y}, {BTN_TL, P_LB}, {BTN_TR, P_RB}, {BTN_SELECT, P_BACK}, {BTN_START, P_START}, {BTN_THUMBL, P_L3}, {BTN_THUMBR, P_R3}}; for (int k = 0; k < 10; k++) if (K[k].c == e.code) P[i].d[K[k].b] = e.value != 0; }
      else if (e.type == EV_ABS) { if (e.code == ABS_HAT0X) { P[i].d[P_LEFT] = e.value < 0; P[i].d[P_RIGHT] = e.value > 0; } else if (e.code == ABS_HAT0Y) { P[i].d[P_UP] = e.value < 0; P[i].d[P_DOWN] = e.value > 0; } else if (e.code == ABS_Z || e.code == ABS_RZ) { bool *q = &P[i].d[e.code == ABS_Z ? P_LT : P_RT]; *q = e.value > (*q ? 60 : 110); }
        else { static const short A[] = {ABS_X, ABS_Y, ABS_RX, ABS_RY}; for (int a = 0; a < 4; a++) if (A[a] == e.code) { P[i].ax[a] = (int16_t)(e.value < -32767 ? -32767 : e.value > 32767 ? 32767 : e.value); if (a < 2) for (int s = 0; s < 2; s++) { bool *q = &P[i].st[a * 2 + s]; int v = s ? e.value : -e.value; *q = v > (*q ? 12000 : 16000); } } } } }
    if (r < 0 && errno == ENODEV) { close(P[i].fd); P[i].fd = 0; continue; }
    int p = P[i].port; for (int k = 0; k < P_N; k++) if (P[i].d[k] && MAP[sys->pad][k] >= 0) bits[p] |= 1u << MAP[sys->pad][k]; if (sys->pad != DISC) { if (P[i].st[0]) bits[p] |= 1 << R_LEFT; if (P[i].st[1]) bits[p] |= 1 << R_RIGHT; if (P[i].st[2]) bits[p] |= 1 << R_UP; if (P[i].st[3]) bits[p] |= 1 << R_DOWN; rush |= P[i].d[P_RT]; } for (int a = 0; a < 4; a++) if (abs(P[i].ax[a]) > abs(axes[p][a])) axes[p][a] = P[i].ax[a]; }
  for (int k = 0; k < P_N; k++) if (typed[k] && MAP[sys->pad][k] >= 0) bits[0] |= 1u << MAP[sys->pad][k]; fast = rush && sys->pad != DISC;      // (the right trigger: faster, for whoever has seen this part before)
}
static bool shiver(unsigned port, unsigned effect, uint16_t much) {      // (the strong one and the weak one are felt together)
  static uint16_t f[4][2]; if (port > 3 || effect > 1 || f[port][effect] == much) return true; f[port][effect] = much; for (int i = 0; i < 8; i++) if (P[i].fd > 0 && P[i].port == (int)port) { struct ff_effect e = {.type = FF_RUMBLE, .id = (short)P[i].ff, .replay.length = 1000}; e.u.rumble.strong_magnitude = f[port][0]; e.u.rumble.weak_magnitude = f[port][1]; if (ioctl(P[i].fd, EVIOCSFF, &e) < 0) continue; P[i].ff = e.id; struct input_event v = {.type = EV_FF, .code = (uint16_t)e.id, .value = f[port][0] || f[port][1]}; if (write(P[i].fd, &v, sizeof v) < 0) P[i].ff = -1; } return true;
}
static void polled(void) {}
static int16_t pressed(unsigned port, unsigned dev, unsigned index, unsigned id) {
  if (port > 3) return 0; dev &= 255; if (dev == 1) return id == R_MASK ? (int16_t)bits[port] : id < 16 ? (int16_t)(bits[port] >> id & 1) : 0; if (dev == 5 && index < 2 && id < 2) return axes[port][index * 2 + id]; if (dev == 5 && index == 2 && id < 16) return bits[port] >> id & 1 ? 0x7fff : 0; return 0; }

// ---- the sound: the core's own rate made into 48 kHz, a little faster or slower as the store of it runs full or low ----
#define RATE 48000
#define STORE 16384
static int16_t ring[STORE][2]; static unsigned r_in, r_out; static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER; static pthread_t th; static bool s_on, s_up; static double step = 1, pos, speed_ = 1; static float hist[4][2]; static FILE *wav; static float volume_ = 1; static long heard;
static void *sounding(void *u) {
  (void)u; snd_pcm_t *p = NULL; int e = snd_pcm_open(&p, "default", SND_PCM_STREAM_PLAYBACK, 0); if (e >= 0) e = snd_pcm_set_params(p, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED, 2, RATE, 1, 40000); if (e < 0) { vlog("retro: no sound device: %s", snd_strerror(e)); s_up = false; return NULL; }
  static int16_t o[256][2]; float l = 0, r = 0; bool dry = true; while (s_on) { pthread_mutex_lock(&mu); unsigned have = r_in - r_out; if (dry && have > 1400) dry = false; int n = dry ? 0 : have > 256 ? 256 : (int)have; for (int i = 0; i < n; i++) { l = ring[(r_out + (unsigned)i) % STORE][0]; r = ring[(r_out + (unsigned)i) % STORE][1]; o[i][0] = (int16_t)l; o[i][1] = (int16_t)r; } r_out += (unsigned)n; pthread_mutex_unlock(&mu); if (n < 256) dry = true;
    for (int i = n; i < 256; i++) { l *= .985f; r *= .985f; o[i][0] = (int16_t)l; o[i][1] = (int16_t)r; } snd_pcm_sframes_t w = snd_pcm_writei(p, o, 256); if (w < 0 && snd_pcm_recover(p, (int)w, 1) < 0) break; }      // (what is not there in time dies away; it does not click)
  snd_pcm_close(p); s_up = false; return NULL;
}
static void sample(int16_t l, int16_t r) {
  memmove(hist, hist + 1, sizeof *hist * 3); hist[3][0] = l; hist[3][1] = r; while (pos < 1) { float t = (float)pos, o[2]; for (int c = 0; c < 2; c++) { float a = hist[0][c], b = hist[1][c], d = hist[2][c], e = hist[3][c]; o[c] = b + .5f * t * (d - a + t * (2 * a - 5 * b + 4 * d - e + t * (3 * (b - d) + e - a))); o[c] = fmaxf(-32767, fminf(32767, o[c] * volume_)); }
    int16_t q[2] = {(int16_t)o[0], (int16_t)o[1]}; if (wav) fwrite(q, 4, 1, wav); heard++; if (!drive_) { pthread_mutex_lock(&mu); if (r_in - r_out < STORE - 1) memcpy(ring[r_in++ % STORE], q, 4); pthread_mutex_unlock(&mu); } pos += step; } pos -= 1;
}
static size_t batch(const int16_t *d, size_t n) { for (size_t i = 0; i < n; i++) sample(d[i * 2], d[i * 2 + 1]); return n; }
static void tune(void) { double k = av.t.rate / RATE * speed_; if (!drive_) { pthread_mutex_lock(&mu); double have = (double)(r_in - r_out); pthread_mutex_unlock(&mu); double off = (have - 2600) / 2600; k *= 1 + .006 * (off < -1 ? -1 : off > 1 ? 1 : off); } step = k > .05 ? k : 1; if (fast) step *= 4; }

// ---- the picture ----
static uint8_t *px; static int pw, ph, lines_; static bool fresh, glow_ = true, blank_ = true; static float ratio;
static void picture(const void *d, unsigned w, unsigned h, size_t pitch) {
  if (!d || d == (void *)-1 || !w || !h || !wants) return; int b = pixels == 1 ? 4 : 2; static size_t room; size_t need = (size_t)w * h * (size_t)b; if (need > room) { free(px); px = malloc(need); room = px ? need : 0; if (!px) return; } pw = (int)w; ph = (int)h;
  if (pixels) for (unsigned y = 0; y < h; y++) memcpy(px + y * w * (size_t)b, (const uint8_t *)d + y * pitch, w * (size_t)b); else for (unsigned y = 0; y < h; y++) { const uint16_t *s = (const uint16_t *)(const void *)((const uint8_t *)d + y * pitch); uint16_t *o = (uint16_t *)(void *)px + y * w; for (unsigned x = 0; x < w; x++) o[x] = (uint16_t)((s[x] & 0x7fe0) << 1 | (s[x] >> 4 & 0x20) | (s[x] & 31)); } fresh = true; blank_ = false;
}
static void dot(int x, int y, float c[3]) { size_t i = (size_t)y * (size_t)pw + (size_t)x; if (pixels == 1) { uint32_t v; memcpy(&v, px + i * 4, 4); c[0] = (float)(v >> 16 & 255); c[1] = (float)(v >> 8 & 255); c[2] = (float)(v & 255); } else { uint16_t v; memcpy(&v, px + i * 2, 2); c[0] = (float)(v >> 11) * 8.2f; c[1] = (float)(v >> 5 & 63) * 4.05f; c[2] = (float)(v & 31) * 8.2f; } }
static GLuint prog, soft_, tex[3], glow_t; static int tw[3], th_[3], which; static GLint u_b, u_n, u_k, u_s, u_l, v_b, v_a;
static GLuint shader(GLenum k, const char *s) { GLuint i = glCreateShader(k); glShaderSource(i, 1, &s, NULL); glCompileShader(i); GLint good; glGetShaderiv(i, GL_COMPILE_STATUS, &good); if (!good) { char b[400]; glGetShaderInfoLog(i, sizeof b, NULL, b); vlog("retro: %s", b); } return i; }
static GLuint program(const char *f) { GLuint p = glCreateProgram(); glAttachShader(p, shader(GL_VERTEX_SHADER, "attribute vec2 p; uniform vec4 b; varying vec2 t; void main() { t = p; gl_Position = vec4(b.xy + p * b.zw, 0., 1.); }")); glAttachShader(p, shader(GL_FRAGMENT_SHADER, f)); glBindAttribLocation(p, 0, "p"); glLinkProgram(p); return p; }
static bool gl_open(void) {      // a dot of the game is a clean square of the screen's, softened only along its edge where the two do not meet
  prog = program("#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\nvarying vec2 t; uniform sampler2D s; uniform vec2 n, k; uniform float w, l; void main() { vec2 p = t * n, i = floor(p), c = p - i - .5, r = .5 - .5 / k; vec4 q = texture2D(s, (i + (c - clamp(c, -r, r)) * k + .5) / n); q.rgb = mix(q.rgb, q.bgr, w); gl_FragColor = vec4(q.rgb * (1. - l * abs(c.y) * 1.1), 1.); }");
  soft_ = program("precision mediump float; varying vec2 t; uniform sampler2D s; uniform float a; void main() { gl_FragColor = vec4(texture2D(s, t).rgb * a, 1.); }"); u_b = glGetUniformLocation(prog, "b"); u_n = glGetUniformLocation(prog, "n"); u_k = glGetUniformLocation(prog, "k"); u_s = glGetUniformLocation(prog, "w"); u_l = glGetUniformLocation(prog, "l"); v_b = glGetUniformLocation(soft_, "b"); v_a = glGetUniformLocation(soft_, "a"); glGenTextures(3, tex); glGenTextures(1, &glow_t); return glGetError() == GL_NO_ERROR;
}
static void smooth(GLuint t) { glBindTexture(GL_TEXTURE_2D, t); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); }
static void around(void) {                               // the walls of the room catch the light of the game: sixteen by nine patches of it, slow to change
  static float g[9][16][3]; static int n; if (fresh && n++ % 3 == 0) { static uint8_t o[9][16][4]; for (int y = 0; y < 9; y++) for (int x = 0; x < 16; x++) { float s[3] = {0}, c[3]; for (int k = 0; k < 12; k++) { dot((x * 12 + k * 5 % 12) * pw / 192, (y * 12 + k) * ph / 108, c); for (int i = 0; i < 3; i++) s[i] += c[i] / 12; } for (int i = 0; i < 3; i++) { g[y][x][i] += (s[i] - g[y][x][i]) * .12f; o[y][x][i] = (uint8_t)g[y][x][i]; } o[y][x][3] = 255; } smooth(glow_t); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 16, 9, 0, GL_RGBA, GL_UNSIGNED_BYTE, o); }
}
static void present(void) {
  int W, H; win_size(&W, &H); float fw = (float)W, fh = (float)H, a = ratio > .1f ? ratio : av.g.aspect > .1f ? av.g.aspect : ph ? (float)pw / (float)ph : 4 / 3.f, h = fh, w = fh * a; if (w > fw) { w = fw; h = fw / a; } w = roundf(w); h = roundf(h); float x = floorf((fw - w) / 2), y = floorf((fh - h) / 2); bool talk = ms() - said_at < 2600;
  SW = 1080 * fw / fh; glViewport(0, 0, W, H); glDisable(GL_BLEND); glDisable(GL_SCISSOR_TEST); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); glBindBuffer(GL_ARRAY_BUFFER, 0); glActiveTexture(GL_TEXTURE0); static const GLfloat q[] = {0, 0, 1, 0, 0, 1, 1, 1}; for (GLuint i = 1; i < 6; i++) glDisableVertexAttribArray(i); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, q);
  if (px && !blank_) { if (glow_ && w < fw - 8) { around(); glUseProgram(soft_); glBindTexture(GL_TEXTURE_2D, glow_t); glUniform1f(v_a, .34f); glUniform4f(v_b, -1.25f, 1.25f, 2.5f, -2.5f); glEnable(GL_SCISSOR_TEST); int side = (int)x + 1; glScissor(0, 0, side, H); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); glScissor(W - side, 0, side, H); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); glDisable(GL_SCISSOR_TEST); }
    if (fresh) { which = (which + 1) % 3; GLenum f = pixels == 1 ? GL_RGBA : GL_RGB, t = pixels == 1 ? GL_UNSIGNED_BYTE : GL_UNSIGNED_SHORT_5_6_5; glPixelStorei(GL_UNPACK_ALIGNMENT, pixels == 1 ? 4 : 2); smooth(tex[which]); if (tw[which] != pw || th_[which] != ph) { glTexImage2D(GL_TEXTURE_2D, 0, (GLint)f, pw, ph, 0, f, t, px); tw[which] = pw; th_[which] = ph; } else glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, pw, ph, f, t, px); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); fresh = false; }
    glUseProgram(prog); glBindTexture(GL_TEXTURE_2D, tex[which]); glUniform2f(u_n, (float)tw[which], (float)th_[which]); glUniform2f(u_k, fmaxf(1, w / (float)tw[which]), fmaxf(1, h / (float)th_[which])); glUniform1f(u_s, pixels == 1); glUniform1f(u_l, lines_ && h / (float)th_[which] >= 2.5f ? .5f : 0); glUniform4f(u_b, x / fw * 2 - 1, 1 - y / fh * 2, w / fw * 2, -h / fh * 2); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); }
  if (talk) { float t = (float)(ms() - said_at) / 1000, f = fminf(1, t * 6) * fminf(1, (2.6f - t) * 3), v = textw(F_TEXT, 28, said) + 76, l = (SW - v) / 2; gfx_over(W, H); push(); fade(f); soft(l, 42, v, 64, 32, 40, 0x000000a0); box2(l, 42, v, 64, 32, 0x2a2133fa, 0x17111ffa); rule2(l, 42, v, 64, 32, 1.8f, 0xf4dca0c0, 0x8a5a2cc0); text(F_TEXT, 28, SW / 2, 84, CENTER, 0xf4ecdcff, said); pop(); gfx_end(); } win_swap();
}

// ---- what a core asks for ----
static bool environment(unsigned c, void *d) {
  switch (c) { case E_OVERSCAN: *(bool *)d = false; return true; case E_DUPE: *(bool *)d = true; return true; case E_SHUTDOWN: over = 1; return true; case E_LEVEL: case E_NOGAME: return true; case E_SYSDIR: *(const char **)d = bios_; return true; case E_SAVEDIR: *(const char **)d = home_; return true;
    case E_PIXELS: pixels = *(int *)d; return pixels >= 0 && pixels <= 2; case E_VARS: offered(d); return true; case E_VAR: { Var *v = d; v->value = NULL; for (int i = 0; i < nvars; i++) if (!strcmp(vars[i].k, v->key)) { v->value = vars[i].v; return true; } return false; } case E_VARNEW: *(bool *)d = false; return true; case E_OPTVER: *(unsigned *)d = 0; return true;
    case E_LOG: *(void (**)(int, const char *, ...))d = corelog; return true; case E_RUMBLE: *(bool (**)(unsigned, unsigned, uint16_t))d = shiver; return true; case E_AV: av = *(Av *)d; tune(); return true; case E_SHAPE: { Shape *g = d; av.g.w = g->w; av.g.h = g->h; av.g.aspect = g->aspect; return true; } case E_LANGUAGE: *(unsigned *)d = 0; return true;
    case E_AVON: if (d) *(int *)d = wants ? 3 : 2; return true; case E_FAST: *(bool *)d = fast; return true; case E_BITS: return true; case E_DISCVER: *(unsigned *)d = 1; return true; case E_DISCS: case E_DISCS2: if (d) memcpy(&discs, d, sizeof(void *) * 7); return true; case E_INFO: if (!ext_.data) return false; *(const ContentExt **)d = &ext_; return true; case E_OVERRIDE: return true;
    case E_MESSAGE: corelog(2, "%s", *(const char **)d); return true; case E_MESSAGE2: return true;
    case E_PORTS: for (const Port *p = d; p && p->types; p++) for (unsigned i = 0; i < p->n && p == d; i++) if (p->types[i].desc && strcasestr(p->types[i].desc, "dualshock")) stick = (int)p->types[i].id; return true;      // (the first way in speaks for all)
    default: return false; }      // (E_HW too: whoever wants to draw with the chip itself is told to draw a picture)
}

// ---- the game's file, and what is saved ----
static uint32_t le(const uint8_t *p, int n) { uint32_t v = 0; for (int i = n; i--;) v = v << 8 | p[i]; return v; }
static uint8_t *unzip(const uint8_t *z, size_t n, size_t *len, char *inner, size_t ni) {      // the first of its files that is a game of this console's
  if (n < 22) return NULL; size_t e = n - 22; while (e && le(z + e, 4) != 0x06054b50) { if (n - e > 66000) return NULL; e--; } if (le(z + e, 4) != 0x06054b50) return NULL; size_t at = le(z + e + 16, 4); int count = (int)le(z + e + 10, 2);
  for (int i = 0; i < count && at + 46 <= n && le(z + at, 4) == 0x02014b50; i++) { size_t cs = le(z + at + 20, 4), us = le(z + at + 24, 4), nl = le(z + at + 28, 2), lo = le(z + at + 42, 4); int how = (int)le(z + at + 10, 2); if (at + 46 + nl > n) return NULL; char f[300]; snprintf(f, sizeof f, "%.*s", (int)(nl > 299 ? 299 : nl), (const char *)z + at + 46); at += 46 + nl + le(z + at + 30, 2) + le(z + at + 32, 2);
    if (!sys_takes(sys, f, true) || strstr(f, "__MACOSX") || us < 16 || us > 80u << 20 || lo + 30 > n) continue; size_t s = lo + 30 + le(z + lo + 26, 2) + le(z + lo + 28, 2); if (s + cs > n) return NULL; uint8_t *o = malloc(us + 1); if (!o) return NULL; bool good = false; if (!how && cs == us) { memcpy(o, z + s, us); good = true; } else if (how == 8) { z_stream q = {.next_in = (Bytef *)(uintptr_t)(z + s), .avail_in = (uInt)cs, .next_out = o, .avail_out = (uInt)us}; if (inflateInit2(&q, -15) == Z_OK) { good = inflate(&q, Z_FINISH) == Z_STREAM_END && q.total_out == us; inflateEnd(&q); } }
    if (!good) { free(o); return NULL; } *len = us; const char *b = strrchr(f, '/'); snprintf(inner, ni, "%s", b ? b + 1 : f); return o; } return NULL;
}
static uint8_t *shadow[2]; static size_t shadow_n[2]; static const char *const KEEP[2] = {"srm", "rtc"};
static void saves_load(void) { for (int k = 0; k < 2; k++) { size_t n = C.msize((unsigned)k), l = 0; void *m = C.mem((unsigned)k); if (!m || !n) continue; char p[720]; char *f = read_all(fmts(p, sizeof p, "%s.%s", keep_, KEEP[k]), &l); if (f) memcpy(m, f, l < n ? l : n); free(f); shadow[k] = malloc(n); if (shadow[k]) { memcpy(shadow[k], m, n); shadow_n[k] = n; } } }
static void saves_write(void) { for (int k = 0; k < 2; k++) { size_t n = C.msize ? C.msize((unsigned)k) : 0; void *m = n ? C.mem((unsigned)k) : NULL; if (!m) continue; if (n != shadow_n[k]) { free(shadow[k]); shadow[k] = calloc(1, n); shadow_n[k] = shadow[k] ? n : 0; if (!shadow[k]) continue; } if (!memcmp(shadow[k], m, n)) continue; memcpy(shadow[k], m, n); char p[720]; if (!write_atomic(fmts(p, sizeof p, "%s.%s", keep_, KEEP[k]), shadow[k], n)) say("The game's own save could not be written"); } }
static bool moment(bool keep) {                          // the whole console as it is now, or as it was
  size_t n = C.size(), l = 0; char p[720]; fmts(p, sizeof p, "%s.moment", keep_); if (keep) { void *b = n ? malloc(n) : NULL; bool good = b && C.keep(b, n) && write_atomic(p, b, n); free(b); say(good ? "This moment is kept" : "This game cannot be kept like that"); return good; }
  char *f = read_all(p, &l); bool good = f && C.back(f, l); free(f); say(good ? "Back at the moment you kept" : l ? "That moment is of another version: it does not fit" : "No moment has been kept yet"); return good;
}
static void next_disc(void) { unsigned n = discs.count ? discs.count() : 0; if (n < 2 || !discs.eject || !discs.put || !discs.at) { say("There is no other disc"); return; } unsigned k = (discs.at() + 1) % n; discs.eject(true); discs.put(k); discs.eject(false); say("Disc %u of %u is in", k + 1, n); }
static bool sorry(const char *f, ...) { va_list a; va_start(a, f); vsnprintf(why, sizeof why, f, a); va_end(a); vlog("retro: %s", why); if (drive_) return false; Kv k = {0}; char p[400]; mkparent(fmts(p, sizeof p, "%s/web/%s.status", dir_run(), sys->id)); kv_set(&k, "error", why); kv_save(&k, p); kv_free(&k); return false; }
static const Sys ALONE[] = {{"mrboom", "Mr. Boom", "mrboom", NULL, "", "", NULL, FOUR, false, false}};      // games that are a core and nothing else: no file of theirs is asked for (their tiles: share/library, `exec=... retro <id>`)
static const Sys *alone(const char *id) { for (size_t i = 0; i < sizeof ALONE / sizeof *ALONE; i++) if (!strcmp(ALONE[i].id, id)) return &ALONE[i]; return NULL; }
static bool begin(void) {
  const char *want = getenv("RT_CORE"), *use = want && *want ? want : sys->small && machine()->gen == 3 ? sys->small : sys->core; char p[600]; C.so = dlopen(fmts(p, sizeof p, "%s/cores/%s.so", getenv("RT_CORES") ? getenv("RT_CORES") : dir_lib(), use), RTLD_NOW | RTLD_LOCAL); if (!C.so && getenv("RT_CORES")) C.so = dlopen(fmts(p, sizeof p, "%s/%s.so", getenv("RT_CORES"), use), RTLD_NOW | RTLD_LOCAL); if (!C.so) { vlog("retro: %s", dlerror()); return sorry("%s is not on this console", sys->name); }
  static const struct { const char *n; void **p; } F[] = {{"init", (void **)&C.init}, {"deinit", (void **)&C.deinit}, {"run", (void **)&C.run}, {"reset", (void **)&C.reset}, {"unload_game", (void **)&C.unload}, {"set_environment", (void **)&C.env}, {"set_video_refresh", (void **)&C.video}, {"set_audio_sample", (void **)&C.sample}, {"set_audio_sample_batch", (void **)&C.batch}, {"set_input_poll", (void **)&C.poll}, {"set_input_state", (void **)&C.state}, {"get_system_info", (void **)&C.info}, {"get_system_av_info", (void **)&C.av}, {"set_controller_port_device", (void **)&C.port}, {"load_game", (void **)&C.load}, {"serialize", (void **)&C.keep}, {"unserialize", (void **)&C.back}, {"serialize_size", (void **)&C.size}, {"get_memory_size", (void **)&C.msize}, {"get_memory_data", (void **)&C.mem}};
  for (size_t i = 0; i < sizeof F / sizeof *F; i++) { char n[60]; *F[i].p = dlsym(C.so, fmts(n, sizeof n, "retro_%s", F[i].n)); if (!*F[i].p) return sorry("%s has no %s", use, n); }
  Info in = {0}; C.info(&in); C.env(environment); C.video(picture); C.sample(sample); C.batch(batch); C.poll(polled); C.state(pressed); C.init(); Content g = {.path = rom}; char inner[300], path[1100]; size_t n = 0; const char *e = strrchr(rom, '.'); bool zip = e && !strcasecmp(e, ".zip");
  if (*rom && !sys->disc) { uint8_t *b = (uint8_t *)read_all(rom, &n); if (!b) return sorry("%s cannot be read", name_); if (zip) { size_t l = 0; uint8_t *o = unzip(b, n, &l, inner, sizeof inner); free(b); if (!o) return sorry("There is no %s game in that .zip", sys->name); b = o; n = l; const char *s = strrchr(rom, '/'); fmts(path, sizeof path, "%.*s%s", (int)(s ? s + 1 - rom : 0), rom, inner); g.path = path; } g.data = b; g.size = n;
    static char dir[1100], nm[300], ex[12]; const char *s = strrchr(g.path, '/'), *q = strrchr(g.path, '.'); fmts(dir, sizeof dir, "%.*s", s ? (int)(s - g.path) : 1, s ? g.path : "."); s = s ? s + 1 : g.path; fmts(nm, sizeof nm, "%.*s", q && q > s ? (int)(q - s) : 299, s); fmts(ex, sizeof ex, "%.10s", q ? q + 1 : ""); for (char *c = ex; *c; c++) if (*c >= 'A' && *c <= 'Z') *c = (char)(*c + 32); ext_ = (ContentExt){.path = strdup(g.path), .dir = dir, .name = nm, .ext = ex, .data = b, .size = n, .stays = true}; g.path = ext_.path; }      // (it is never given back: some cores go on reading it)
  if (!C.load(*rom ? &g : NULL)) return sorry(sys->disc ? "%s would not start. Is the whole disc there?" : "%s would not start", name_); C.av(&av); for (unsigned k = 0; k < 2; k++) C.port(k, stick >= 0 ? (unsigned)stick : 1);      // (one of them takes no pad for plugged in unless it is told)
  saves_load(); vlog("retro: %s %s, %ux%u, %.2f a second, sound %.0f", in.name, in.version, av.g.w, av.g.h, av.t.fps, av.t.rate); if (av.t.fps < 10 || av.t.fps > 200) av.t.fps = 60; if (av.t.rate < 4000) av.t.rate = 44100; return true;
}

// ---- for the tests ----
static FILE *talk_; static void told(const char *s) { fprintf(talk_, "%s\n", s); fflush(talk_); } static void tell(const char *f, ...) { va_list a; va_start(a, f); vfprintf(talk_, f, a); va_end(a); fflush(talk_); }
static void drive(void) {
  static char l[2000]; long frames = 0; double took = 0, most = 0; speed_ = 1; tune(); tell("ready %s %.3f\n", sys->core, av.t.fps);
  while (fgets(l, sizeof l, stdin)) { trim(l); char *a = strchr(l, ' '); if (a) *a++ = 0; else a = l + strlen(l);
    if (!strcmp(l, "frames")) { for (int i = atoi(a); i > 0 && !over; i--) { double t = ms(); C.run(); t = ms() - t; took += t; if (t > most) most = t; frames++; } tell("ok %ld\n", frames); }
    else if (!strcmp(l, "pad")) { int p, b, v; if (sscanf(a, "%d %d %d", &p, &b, &v) == 3 && p >= 0 && p < 4 && b >= 0 && b < P_N && MAP[sys->pad][b] >= 0) { unsigned m = 1u << MAP[sys->pad][b]; bits[p] = v ? bits[p] | m : bits[p] & ~m; } told("ok"); }
    else if (!strcmp(l, "shot")) { FILE *f = px ? fopen(a, "wb") : NULL; if (f) { fprintf(f, "P6\n%d %d\n255\n", pw, ph); for (int y = 0; y < ph; y++) for (int x = 0; x < pw; x++) { float c[3]; dot(x, y, c); for (int i = 0; i < 3; i++) fputc((int)fminf(255, c[i]), f); } fclose(f); } told(f ? "ok" : "no"); }
    else if (!strcmp(l, "colour")) { float c[3], s[3] = {0}; for (int i = 0; px && i < 256; i++) { dot(pw / 4 + i % 16 * pw / 32, ph / 4 + i / 16 * ph / 32, c); for (int k = 0; k < 3; k++) s[k] += c[k] / 256; } tell("%d %d %.0f %.0f %.0f\n", pw, ph, s[0], s[1], s[2]); }
    else if (!strcmp(l, "wav")) { if (wav) fclose(wav); wav = *a ? fopen(a, "wb") : NULL; told("ok"); } else if (!strcmp(l, "heard")) tell("%ld\n", heard); else if (!strcmp(l, "keep")) told(moment(true) ? "ok" : "no"); else if (!strcmp(l, "back")) told(moment(false) ? "ok" : "no"); else if (!strcmp(l, "save")) { saves_write(); tell("%zu\n", C.msize(0)); } else if (!strcmp(l, "reset")) { C.reset(); told("ok"); } else if (!strcmp(l, "disc")) { next_disc(); told(said); }
    else if (!strcmp(l, "time")) { tell("%ld pictures, %.2f ms each, at most %.1f\n", frames, took / fmax(1, (double)frames), most); took = most = 0; frames = 0; } else if (!strcmp(l, "quit")) break; else told("what?"); }
}
static void on_signal(int s) { if (s == SIGUSR1) keep_now = 1; else if (s == SIGUSR2) back_now = 1; else if (s == SIGHUP) disc_now = 1; else over = 1; }
int main(int c, char **v) {
  const char *id = c > 1 ? v[1] : ""; bool file = !(sys = alone(id)); if (file) sys = sys_get(id); const char *r = c > 2 ? v[2] : getenv("VV_ROM"), *x = getenv("XDG_DATA_HOME"), *h = getenv("HOME"); static Kv own; if (!file) r = ""; else if (sys && (!r || !*r) && game_load(&own, sys->id)) r = kv_get(&own, "rom", ""); if (!sys || !r || (file && !*r)) { fprintf(stderr, "retro <system> <a game's file>, or retro mrboom\n"); return 2; } snprintf(rom, sizeof rom, "%s", r); if (file) sys_clean(name_, sizeof name_, rom); else snprintf(name_, sizeof name_, "%s", sys->name); drive_ = opt("DRIVE"); double t0 = ms();
  if (x && *x) fmts(home_, sizeof home_, "%s/retro/%s", x, sys->id); else fmts(home_, sizeof home_, "%s/.local/share/retro/%s", h && *h ? h : "/tmp", sys->id); mkdirs(home_); { const char *b = strrchr(rom, '/'); b = !file ? sys->id : b ? b + 1 : rom; const char *e = strrchr(b, '.'); fmts(keep_, sizeof keep_, "%s/%.*s", home_, (int)(e ? e - b : (long)strlen(b)), b); } fmts(bios_, sizeof bios_, "%s/roms/bios", dir_data());
  struct sigaction sa = {.sa_handler = on_signal}; int S[] = {SIGTERM, SIGINT, SIGUSR1, SIGUSR2, SIGHUP}; for (int i = 0; i < 5; i++) sigaction(S[i], &sa, NULL); signal(SIGPIPE, SIG_IGN);
  { Kv o = {0}; char p[400]; kv_load(&o, fmts(p, sizeof p, "%s/settings.default", dir_share())); kv_load(&o, fmts(p, sizeof p, "%s/settings.conf", dir_data())); lines_ = !strcmp(kv_get(&o, "retro_lines", "off"), "on"); glow_ = strcmp(kv_get(&o, "retro_sides", "glow"), "black"); const char *q = kv_get(&o, "retro_shape", "right"); ratio = !strcmp(q, "wide") ? 16 / 9.f : 0; kv_free(&o); }
  if (drive_) { talk_ = fdopen(dup(1), "w"); dup2(2, 1); if (!begin()) { tell("sorry %s\n", why); return 1; } drive(); saves_write(); _exit(0); }      // (some cores talk on their own: not into our answers)
  static char title[330]; win_name = fmts(title, sizeof title, "%s", name_); win_key = key; if (!win_open(false) || !gl_open()) return 1; if (!begin()) { win_close(); return 1; } nw = inotify_init1(IN_NONBLOCK | IN_CLOEXEC); if (nw >= 0) inotify_add_watch(nw, "/dev/input", IN_CREATE | IN_ATTRIB); look(); s_on = s_up = true; if (pthread_create(&th, NULL, sounding, NULL)) s_on = s_up = false; vlog("retro: ready after %d ms", (int)(ms() - t0));
  double last = ms(), hz = 60, debt = 0, saved = last, run = 0, most = 0, draw = 0; int shown = 0, ran = 0, skipped = 0; bool first = true, stats = opt("STATS");
  while (!over) { if (!win_pump()) break; if (!win_ready()) { struct pollfd p = {.fd = win_fd(), .events = POLLIN}; if (poll(&p, 1, 100) < 0 && errno != EINTR) break; continue; }
    double t = ms(), dt = t - last; last = t; if (dt > 8 && dt < 25) hz += (1000 / dt - hz) * .02; if (keep_now) { keep_now = 0; moment(true); } if (back_now) { back_now = 0; moment(false); } if (disc_now) { disc_now = 0; next_disc(); } gather();
    bool one = fabs(av.t.fps / hz - 1) < .025; int n; if (one) { n = dt > 1500 / hz && dt < 200 ? 2 : 1; debt = 0; speed_ = hz / av.t.fps; } else { debt += fmin(dt, 200) * av.t.fps / 1000; n = (int)debt; if (n > 3) n = 3; debt -= n; if (debt > 1) debt = 1; speed_ = 1; } if (fast) n = 4; tune(); double a = ms();
    for (int i = 0; i < n && !over; i++) { wants = i == n - 1; C.run(); ran++; if (!wants) skipped++; } wants = true; double b = ms(); present(); double d = ms(); run += b - a; draw += d - b; if (b - a > most) most = b - a; shown++; if (first && !blank_) { first = false; tell_console("shown"); vlog("retro: the first picture after %d ms", (int)(d - t0)); }
    if (d - saved > 1000) { saves_write(); saved = ms(); } if (stats && shown == 300) { vlog("retro: %.1f pictures a second, %.2f ms of the console for each (most %.1f), %.2f of drawing; %d of %d not drawn", 1000 / fmax(1, hz > 0 ? 1000 / hz : 16), run / ran, most, draw / shown, skipped, ran); run = most = draw = 0; shown = ran = skipped = 0; } }
  saves_write(); shiver(0, 0, 0); shiver(0, 1, 0); if (s_on) { s_on = false; pthread_join(th, NULL); } win_close(); _exit(0);      // (a core is not taken apart: some take long over it, and all of it is given back anyway)
}
