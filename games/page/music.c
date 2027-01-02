// Recorded music: Ogg Vorbis files, unpacked a moment ahead of where they are heard, by a thread of its own, and brought to the console's own rate.
// Whole, one of them would be 70 MB; as it is, each holds two seconds.
#define _GNU_SOURCE
#include "page.h"
#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#pragma GCC diagnostic ignored "-Wunused-function"
#include "../../vendor/stb_vorbis.h"
#pragma GCC diagnostic pop
enum { MOST = 8, RING = 1 << 16, TAPS = 16, STEPS = 256, IN = 4096 };
typedef struct { atomic_int state; stb_vorbis *v; bool loop, dry; int rate; float *ring; atomic_uint wr, rd; atomic_bool over; float in[2][IN + TAPS]; int nin; double at; } Song;      // state: 0 free, 1 playing, 2 to be let go
static Song songs[MOST]; static float sinc[STEPS + 1][TAPS]; static bool threads_; static atomic_bool on; static pthread_t th; static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t hungry = PTHREAD_COND_INITIALIZER;
static bool feed(Song *s) {      // one piece more; false: there is no room for it, or nothing left
  if (atomic_load(&s->over)) return false; unsigned wr = atomic_load_explicit(&s->wr, memory_order_relaxed), room = RING - (wr - atomic_load_explicit(&s->rd, memory_order_acquire)); if (room < 2048) return false;
  for (int turns = 0; s->nin < IN && !s->dry;) { float *b[2] = {s->in[0] + s->nin, s->in[1] + s->nin}; int n = stb_vorbis_get_samples_float(s->v, 2, b, IN - s->nin); if (n > 0) { s->nin += n; turns = 0; continue; } if (s->loop && !turns++) { if (!stb_vorbis_seek_start(s->v)) s->dry = true; } else s->dry = true; }
  if (s->dry) { for (int c = 0; c < 2; c++) memset(s->in[c] + s->nin, 0, (size_t)(IN + TAPS - s->nin) * sizeof(float)); }
  double step = (double)s->rate / SY_RATE; int end = s->dry ? s->nin : s->nin - TAPS; unsigned n = 0; for (; n < 2048 && (int)s->at < end; n++, s->at += step) {
    int i = (int)s->at; const float *k = sinc[(int)((s->at - i) * STEPS + .5)], *l = s->in[0] + i, *r = s->in[1] + i; float a = 0, b = 0; for (int j = 0; j < TAPS; j++) { a += l[j] * k[j]; b += r[j] * k[j]; } float *o = s->ring + ((wr + n) & (RING - 1)) * 2; o[0] = a; o[1] = b; }
  int used = (int)s->at; if (used > s->nin) used = s->nin; if (used) { for (int c = 0; c < 2; c++) memmove(s->in[c], s->in[c] + used, (size_t)(s->nin - used) * sizeof(float)); s->nin -= used; s->at -= used; } atomic_store_explicit(&s->wr, wr + n, memory_order_release); if (s->dry && !n) atomic_store(&s->over, true); return n > 0;
}
static void let_go(Song *s) { if (s->v) stb_vorbis_close(s->v); free(s->ring); s->v = NULL; s->ring = NULL; atomic_store(&s->state, 0); }
static void *work(void *u) {
  (void)u; pthread_mutex_lock(&mu); while (atomic_load(&on)) { bool busy = false; for (int i = 0; i < MOST; i++) { Song *s = &songs[i]; int st = atomic_load(&s->state); if (st == 2) let_go(s); else if (st == 1 && feed(s)) busy = true; if (busy) { pthread_mutex_unlock(&mu); pthread_mutex_lock(&mu); } }
    if (!busy) { struct timespec t; clock_gettime(CLOCK_REALTIME, &t); t.tv_nsec += 200000000; if (t.tv_nsec >= 1000000000) { t.tv_nsec -= 1000000000; t.tv_sec++; } pthread_cond_timedwait(&hungry, &mu, &t); } } pthread_mutex_unlock(&mu); return NULL;
}
// ---- short recordings: unpacked whole when they are first heard, by a thread of its own, and let go of again where others want the room (ROOM bytes) ----
enum { ROOM = 10 << 20 };
typedef struct { char *path; long from; int len, rate, ch, n; int16_t *d; atomic_int have; int state; double last; _Atomic double heard; } Sound;      // state (under smu): 0 not here, 1 wanted, 2 here or on its way; len: an MP3 cut out of a larger file, `from` there on
static Sound *sounds[1024]; static int nsounds; static size_t sheld; static pthread_mutex_t smu = PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t swant = PTHREAD_COND_INITIALIZER; static pthread_t sth;
bool (*mu_mp3)(const uint8_t *b, size_t n, int16_t *to, int frames, int ch, int rate);
static double mono(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec + (double)t.tv_nsec * 1e-9; }
static size_t weight(const Sound *s) { return (size_t)s->n * (size_t)s->ch * sizeof *s->d; }
static void unpack(Sound *s) {
  pthread_mutex_lock(&smu); for (;;) { Sound *o = NULL; for (int i = 0; i < nsounds; i++) { Sound *k = sounds[i]; if (k != s && k->d && k->state == 2 && atomic_load(&k->have) == k->n && k->last + 4. * k->n / k->rate + 3 < s->last && mono() - atomic_load(&k->heard) > 3 && (!o || k->last < o->last)) o = k; } if (!o || sheld + weight(s) <= ROOM) break; sheld -= weight(o); free(o->d); o->d = NULL; atomic_store(&o->have, 0); o->state = 0; }      // (never one that may still be sounding: it has had four times its length since it began, and one that goes round and round was not heard for three seconds)
  int16_t *d = calloc((size_t)s->n + 1, (size_t)s->ch * sizeof *d); if (d) sheld += weight(s); s->d = d; pthread_mutex_unlock(&smu); if (!d) return;
  if (s->len) {
    FILE *f = fopen(s->path, "rb"); uint8_t *b = f ? malloc((size_t)s->len) : NULL; if (!b || fseek(f, s->from, SEEK_SET) || fread(b, 1, (size_t)s->len, f) != (size_t)s->len || !mu_mp3(b, (size_t)s->len, d, s->n, s->ch, s->rate)) vlog("a sound that cannot be played: %s, %ld", s->path, s->from); free(b); if (f) fclose(f);
    atomic_store_explicit(&s->have, s->n, memory_order_release); return;
  }
  int e = 0, at = 0; stb_vorbis *v = stb_vorbis_open_filename(s->path, &e, NULL); if (!v) vlog("a sound that cannot be played (%d): %s", e, s->path); else { while (at < s->n) { int k = stb_vorbis_get_samples_short_interleaved(v, s->ch, d + at * s->ch, (s->n - at < 2048 ? s->n - at : 2048) * s->ch); if (k <= 0) break; at += k; atomic_store_explicit(&s->have, at, memory_order_release); } stb_vorbis_close(v); }
  atomic_store_explicit(&s->have, s->n, memory_order_release);
}
static void *unpacker(void *u) {
  (void)u; pthread_mutex_lock(&smu); while (atomic_load(&on)) { Sound *s = NULL; for (int i = 0; i < nsounds; i++) if (sounds[i]->state == 1 && (!s || sounds[i]->last < s->last)) s = sounds[i]; if (!s) { pthread_cond_wait(&swant, &smu); continue; } s->state = 2; pthread_mutex_unlock(&smu); unpack(s); pthread_mutex_lock(&smu); } pthread_mutex_unlock(&smu); return NULL;
}
int mu_sound(const char *path, double *secs) {      // (what it is stands in its first page, and how long in its last)
  for (int i = 0; i < nsounds; i++) if (!sounds[i]->len && !strcmp(sounds[i]->path, path)) { *secs = (double)sounds[i]->n / sounds[i]->rate; return i + 1; } if (nsounds == 1024) return 0;
  FILE *f = fopen(path, "rb"); if (!f) return 0; uint8_t h[64] = {0}, *t = malloc(70000); size_t k = t ? fread(h, 1, sizeof h, f) : 0; Sound s = {0}; if (k == sizeof h && !memcmp(h, "OggS", 4) && !memcmp(h + 28, "\1vorbis", 7)) { s.ch = h[39]; s.rate = (int)(h[40] | h[41] << 8 | h[42] << 16); if (!fseek(f, 0, SEEK_END)) { long z = ftell(f), from = z > 70000 ? z - 70000 : 0; fseek(f, from, SEEK_SET); k = fread(t, 1, 70000, f); for (size_t i = k < 14 ? 0 : k - 13; i--;) if (!memcmp(t + i, "OggS", 4)) { s.n = (int)(t[i + 6] | t[i + 7] << 8 | t[i + 8] << 16 | (unsigned)t[i + 9] << 24); break; } } }
  free(t); fclose(f); if (s.ch < 1 || s.ch > 2 || s.rate < 4000 || s.n < 1) return 0; Sound *p = malloc(sizeof *p); if (!p || !(s.path = strdup(path))) { free(p); return 0; } *p = s; pthread_mutex_lock(&smu); sounds[nsounds++] = p; pthread_mutex_unlock(&smu); *secs = (double)s.n / s.rate; return nsounds;
}
// The same out of a pack: `len` bytes from `from` on are an MP3. How long it is to the sample, and what of its beginning and end is only the packer's, stands in its first frame (`Info`); one without that is none of ours
int mu_cut(const char *path, long from, int len, double *secs) {
  if (!mu_mp3 || from < 0 || len < 200 || len > 4 << 20) return 0; for (int i = 0; i < nsounds; i++) if (sounds[i]->len && sounds[i]->from == from && !strcmp(sounds[i]->path, path)) { *secs = (double)sounds[i]->n / sounds[i]->rate; return i + 1; } if (nsounds == 1024) return 0;
  FILE *f = fopen(path, "rb"); if (!f) return 0; uint8_t h[10], t[200]; long z = 0; bool ok = !fseek(f, from, SEEK_SET) && fread(h, 1, 10, f) == 10; if (ok && !memcmp(h, "ID3", 3)) z = 10 + ((h[6] & 127) << 21 | (h[7] & 127) << 14 | (h[8] & 127) << 7 | (h[9] & 127)); ok = ok && z + 200 <= len && !fseek(f, from + z, SEEK_SET) && fread(t, 1, 200, f) == 200; fclose(f);
  if (!ok || t[0] != 255 || (t[1] & 0xfe) != 0xfa || (t[2] >> 2 & 3) == 3) return 0; static const int hz[3] = {44100, 48000, 32000}; Sound s = {.from = from, .len = len, .rate = hz[t[2] >> 2 & 3], .ch = t[3] >> 6 == 3 ? 1 : 2}; const uint8_t *g = t + (s.ch == 1 ? 21 : 36); if ((memcmp(g, "Info", 4) && memcmp(g, "Xing", 4)) || (g[7] & 15) != 15) return 0;
  long n = (g[8] << 24 | g[9] << 16 | g[10] << 8 | g[11]) * 1152L - (g[141] << 4 | g[142] >> 4) - ((g[142] & 15) << 8 | g[143]); if (n < 1 || n > 60L * s.rate) return 0; s.n = (int)n;
  Sound *p = malloc(sizeof *p); if (!p || !(s.path = strdup(path))) { free(p); return 0; } *p = s; pthread_mutex_lock(&smu); sounds[nsounds++] = p; pthread_mutex_unlock(&smu); *secs = (double)s.n / s.rate; return nsounds;
}
void mu_want(int id, double now) {
  if (id < 1 || id > nsounds) return; Sound *s = sounds[id - 1]; pthread_mutex_lock(&smu); s->last = now; bool go = !s->state; if (go) s->state = threads_ ? 1 : 2; if (go && threads_) pthread_cond_signal(&swant); pthread_mutex_unlock(&smu); if (go && !threads_) unpack(s);
}
const int16_t *mu_dots(int id, int *have, int *n, int *ch, int *rate) { if (id < 1 || id > nsounds) return NULL; Sound *s = sounds[id - 1]; atomic_store_explicit(&s->heard, mono(), memory_order_relaxed); *have = atomic_load_explicit(&s->have, memory_order_acquire); *n = s->n;
  if (!*have && threads_ && !pthread_mutex_trylock(&smu)) { if (!s->state && s->last > 0) { s->state = 1; pthread_cond_signal(&swant); } pthread_mutex_unlock(&smu); }      // (one that was let go of while all stood still, and goes on)
  *ch = s->ch; *rate = s->rate; return *have ? s->d : NULL; }

bool mu_open(bool threads) {
  for (int s = 0; s <= STEPS; s++) { float sum = 0; for (int j = 0; j < TAPS; j++) { double x = j - (TAPS / 2 - 1) - (double)s / STEPS, w = .5 + .5 * cos(M_PI * x / (TAPS / 2.)); sinc[s][j] = (float)((fabs(x) < 1e-9 ? 1 : sin(M_PI * x) / (M_PI * x)) * (fabs(x) < TAPS / 2. ? w : 0)); sum += sinc[s][j]; } for (int j = 0; j < TAPS; j++) sinc[s][j] /= sum; }
  threads_ = threads; if (!threads) return true; atomic_store(&on, true); return !pthread_create(&sth, NULL, unpacker, NULL) && !pthread_create(&th, NULL, work, NULL);
}
void mu_close(void) { if (atomic_exchange(&on, false)) { pthread_mutex_lock(&mu); pthread_cond_signal(&hungry); pthread_mutex_unlock(&mu); pthread_join(th, NULL); pthread_mutex_lock(&smu); pthread_cond_signal(&swant); pthread_mutex_unlock(&smu); pthread_join(sth, NULL); } }
int mu_load(const char *path, bool loop, double from, double *secs) {
  int e = 0; stb_vorbis *v = stb_vorbis_open_filename(path, &e, NULL); if (!v) { vlog("music that cannot be played (%d): %s", e, path); return 0; } stb_vorbis_info f = stb_vorbis_get_info(v); if (secs) *secs = stb_vorbis_stream_length_in_seconds(v); if (from > 0) stb_vorbis_seek(v, (unsigned)(from * f.sample_rate));
  pthread_mutex_lock(&mu); for (int i = 0; i < MOST; i++) { Song *s = &songs[i]; if (!threads_ && atomic_load(&s->state) == 2) let_go(s); if (atomic_load(&s->state)) continue; s->v = v; s->loop = loop; s->dry = false; s->rate = (int)f.sample_rate; s->nin = TAPS / 2 - 1; memset(s->in, 0, sizeof s->in); s->at = 0; atomic_store(&s->wr, 0); atomic_store(&s->rd, 0); atomic_store(&s->over, false); s->ring = malloc(RING * 2 * sizeof(float)); if (!s->ring) break; feed(s); feed(s); atomic_store(&s->state, 1); pthread_cond_signal(&hungry); pthread_mutex_unlock(&mu); return i + 1; }
  pthread_mutex_unlock(&mu); stb_vorbis_close(v); vlog("too many songs at once"); return 0;
}
int mu_take(int id, float *l, float *r, int n) {
  if (id < 1 || id > MOST) return -1; Song *s = &songs[id - 1]; if (atomic_load(&s->state) != 1) return -1; unsigned rd = atomic_load_explicit(&s->rd, memory_order_relaxed), have = atomic_load_explicit(&s->wr, memory_order_acquire) - rd;
  if (!threads_) while (have < (unsigned)n && feed(s)) have = atomic_load(&s->wr) - rd; if (!have) return atomic_load(&s->over) ? -1 : 0; if (have < (unsigned)n) n = (int)have; for (int i = 0; i < n; i++) { const float *p = s->ring + ((rd + (unsigned)i) & (RING - 1)) * 2; l[i] = p[0]; r[i] = p[1]; } atomic_store_explicit(&s->rd, rd + (unsigned)n, memory_order_release);
  if (threads_ && have < RING / 2) pthread_cond_signal(&hungry); return n;
}
void mu_drop(int id) { if (id < 1 || id > MOST) return; int one = 1; atomic_compare_exchange_strong(&songs[id - 1].state, &one, 2); if (threads_) pthread_cond_signal(&hungry); }
