// Sound: one thread, sixteen voices and a tune. The sounds were played ahead of time (tools/aces_sounds.mjs) and lie in
// one file that is only mapped, so that what is never heard is never read; the music is decoded as it is played.
#define _GNU_SOURCE
#include "aces.h"
#include <alsa/asoundlib.h>
#include <fcntl.h>
#include <mpg123.h>
#include <pthread.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#define RATE 44100
#define FRAG 882
typedef struct { char name[16]; int take, at, n; } Take; static Take takes[200]; static int ntake; static const int16_t *raw; static size_t rawn;
static struct { const int16_t *d; int n; double at, rate; float vol; } voice[16]; static pthread_t th; static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER; static bool on, up, opened; static float mvol = 1, svol = 1; static char want[16]; static int turnof;
static const struct { const char *set; float level; const char *f[4]; } SETS[] = {{"title", .38f, {"title_frozen_hearts"}}, {"road", .38f, {"ambient_1", "ambient_3", "ambient_5", "light_2"}}, {"deep", .38f, {"dark_1", "dark_3", "ambient_8"}}, {"camp", .38f, {"light_1", "light_4"}}, {"fight", .30f, {"action_1", "action_2", "action_3"}}, {"boss", .30f, {"action_4", "action_5"}}};

static void *run(void *u) {
  (void)u; snd_pcm_t *p = NULL; static int16_t o[FRAG * 2], m[FRAG * 2]; static float f[FRAG * 2]; char have[16] = ""; mpg123_handle *mh = NULL; float level = 0, fadev = 0; bool playing = false; mpg123_init(); mh = mpg123_new(NULL, NULL); if (mh) { mpg123_param(mh, MPG123_ADD_FLAGS, MPG123_QUIET | MPG123_FORCE_STEREO, 0); mpg123_format_none(mh); mpg123_format(mh, RATE, MPG123_STEREO, MPG123_ENC_SIGNED_16); }
  while (on) {
    if (!p) { if (snd_pcm_open(&p, "default", SND_PCM_STREAM_PLAYBACK, 0) < 0 || snd_pcm_set_params(p, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED, 2, RATE, 1, 80000) < 0) { if (p) snd_pcm_close(p); p = NULL; up = false; for (int i = 0; i < 10 && on; i++) usleep(100000); continue; } up = true; }   // (a card may turn up later)
    memset(f, 0, sizeof f); pthread_mutex_lock(&mu); char w[16]; strcpy(w, want); float mv = mvol;
    for (int i = 0; i < 16; i++) if (voice[i].d) { double a = voice[i].at, r = voice[i].rate; const int16_t *d = voice[i].d; int n = voice[i].n - 1; float v = voice[i].vol * svol / 32768; int j = 0; for (; j < FRAG; j++) { int k = (int)a; if (k >= n) break; float t = (float)(a - k), s = ((float)d[k] * (1 - t) + (float)d[k + 1] * t) * v; f[j * 2] += s; f[j * 2 + 1] += s; a += r; } voice[i].at = a; if (j < FRAG) voice[i].d = NULL; }
    pthread_mutex_unlock(&mu);
    // the tune: the old one goes before the new one comes, and a set's next one follows when one ends
    if (strcmp(w, have) && fadev <= 0) { if (playing) mpg123_close(mh); playing = false; strcpy(have, w); } fadev = clampf(fadev + (strcmp(w, have) ? -1 : 1) * (float)FRAG / RATE / .7f, 0, 1);
    if (*have && mh && mv > 0) {
      if (!playing) for (size_t i = 0; i < sizeof SETS / sizeof *SETS; i++) if (!strcmp(SETS[i].set, have)) { int n = 0; while (n < 4 && SETS[i].f[n]) n++; char q[500]; level = SETS[i].level; fmts(q, sizeof q, "%s/music/%s.mp3", dir_aces, SETS[i].f[(unsigned)turnof++ % (unsigned)n]); playing = mpg123_open(mh, q) == MPG123_OK; long rt; int ch, en; if (playing && mpg123_getformat(mh, &rt, &ch, &en) != MPG123_OK) { mpg123_close(mh); playing = false; } if (!playing) *have = 0; break; }
      if (playing) { size_t got = 0; int r = mpg123_read(mh, (unsigned char *)m, sizeof m, &got); for (size_t j = 0; j < got / 2; j++) f[j] += (float)m[j] / 32768 * level * mv * fadev; if (r != MPG123_OK && r != MPG123_NEW_FORMAT && !got) { mpg123_close(mh); playing = false; } } }
    for (int j = 0; j < FRAG * 2; j++) { float v = f[j]; if (v > .7f || v < -.7f) { float s = v < 0 ? -1 : 1, e = fabsf(v) - .7f; v = s * (.7f + .3f * e / (e + .3f)); } o[j] = (int16_t)(v * 32767); }          // loud together, never torn
    snd_pcm_sframes_t r = snd_pcm_writei(p, o, FRAG); if (r < 0 && snd_pcm_recover(p, (int)r, 1) < 0) { snd_pcm_close(p); p = NULL; }
  }
  if (p) { snd_pcm_drop(p); snd_pcm_close(p); } if (mh) mpg123_delete(mh); return NULL;
}
static void quiet(const char *f, int l, const char *fn, int e, const char *fmt, ...) { (void)f; (void)l; (void)fn; (void)e; (void)fmt; }
bool snd_open(void) {
  char p[500]; char *b = read_all(fmts(p, sizeof p, "%s/sounds.txt", dir_aces), NULL), *q = NULL; if (b) for (char *l = strtok_r(b, "\n", &q); l && ntake < 200; l = strtok_r(NULL, "\n", &q)) if (sscanf(l, "%15s %d %d %d", takes[ntake].name, &takes[ntake].take, &takes[ntake].at, &takes[ntake].n) == 4) ntake++; free(b);
  int fd = open(fmts(p, sizeof p, "%s/sounds.raw", dir_aces), O_RDONLY | O_CLOEXEC); struct stat st; if (fd >= 0) { if (!fstat(fd, &st) && st.st_size > 0) { void *v = mmap(NULL, (size_t)st.st_size, PROT_READ, MAP_PRIVATE, fd, 0); if (v != MAP_FAILED) { raw = v; rawn = (size_t)st.st_size / 2; } } close(fd); }
  turnof = (int)(now_ms() & 1023); snd_lib_error_set_handler(quiet); on = true; opened = !pthread_create(&th, NULL, run, NULL); return opened;
}
void snd_close(void) { if (!opened) return; on = false; pthread_join(th, NULL); opened = false; }
void sfx(const char *name, float vol, float rate) {
  static const struct { const char *a, *n; float v, r; } AL[] = {{"place", "ui_close", 1.5f, 1.15f}, {"tick", "note", .38f, 1}, {"note2", "note", 1, 1.26f}, {"burn", "fire", .7f, 1.2f}}; for (int i = 0; i < 4; i++) if (!strcmp(name, AL[i].a)) { name = AL[i].n; vol *= AL[i].v; rate *= AL[i].r; }
  if (!raw || !up || svol <= 0) return; int c = 0, first = -1; for (int i = 0; i < ntake; i++) if (!strcmp(takes[i].name, name)) { if (first < 0) first = i; c++; } if (first < 0) return; const Take *t = &takes[first + (int)rf(0, (float)c - .01f)]; if ((size_t)(t->at + t->n) > rawn) return;
  pthread_mutex_lock(&mu); int k = 0; for (int i = 0; i < 16; i++) { if (!voice[i].d) { k = i; break; } if ((double)voice[i].n - voice[i].at < (double)voice[k].n - voice[k].at) k = i; } voice[k].d = raw + t->at; voice[k].n = t->n; voice[k].at = 0; voice[k].rate = (double)(rate * rf(.98f, 1.02f)); voice[k].vol = vol * .9f; pthread_mutex_unlock(&mu);
}
void music(const char *s) { pthread_mutex_lock(&mu); snprintf(want, sizeof want, "%s", s ? s : ""); pthread_mutex_unlock(&mu); }
void volumes(float m, float s) { pthread_mutex_lock(&mu); mvol = m; svol = s; pthread_mutex_unlock(&mu); }
