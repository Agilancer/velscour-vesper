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
bool mu_open(bool threads) {
  for (int s = 0; s <= STEPS; s++) { float sum = 0; for (int j = 0; j < TAPS; j++) { double x = j - (TAPS / 2 - 1) - (double)s / STEPS, w = .5 + .5 * cos(M_PI * x / (TAPS / 2.)); sinc[s][j] = (float)((fabs(x) < 1e-9 ? 1 : sin(M_PI * x) / (M_PI * x)) * (fabs(x) < TAPS / 2. ? w : 0)); sum += sinc[s][j]; } for (int j = 0; j < TAPS; j++) sinc[s][j] /= sum; }
  threads_ = threads; if (!threads) return true; atomic_store(&on, true); return !pthread_create(&th, NULL, work, NULL);
}
void mu_close(void) { if (atomic_exchange(&on, false)) { pthread_mutex_lock(&mu); pthread_cond_signal(&hungry); pthread_mutex_unlock(&mu); pthread_join(th, NULL); } }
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
