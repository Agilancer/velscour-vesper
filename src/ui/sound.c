// The console's own few sounds, made of sines the moment they are first needed: no files, a few hundred KB while the
// screens are up, nothing at all while a game plays (the game then has the sound device to itself).
#define _GNU_SOURCE
#include "ui.h"
#include <alsa/asoundlib.h>
#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#define RATE 48000
#define FRAG 960
typedef struct { float *d; int n; } Wave; static Wave wave[S_N]; static struct { int s, at; } play[8]; static pthread_t th; static bool on, up; static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER; static int vol = 70;

typedef struct { float hz, amp, decay, wait, pan; } Tone;    // one sine, struck and dying away
static Wave make(float secs, const Tone *t, int n, float attack) {
  Wave w = {calloc((size_t)(secs * RATE) * 2, sizeof(float)), (int)(secs * RATE)}; if (!w.d) { w.n = 0; return w; }
  for (int i = 0; i < n; i++) { float ph = 0, st = 2 * (float)M_PI * t[i].hz / RATE, k = expf(-1 / (t[i].decay * RATE)), e = 1, c = cosf(st), s = sinf(st), x = 1, y = 0; (void)ph; int a = (int)(t[i].wait * RATE), at = (int)(attack * RATE) + 1; float l = t[i].amp * (1 - t[i].pan) , r = t[i].amp * (1 + t[i].pan);
    for (int j = a; j < w.n; j++) { float q = y * e * (j - a < at ? (float)(j - a) / (float)at : 1); w.d[j * 2] += q * l; w.d[j * 2 + 1] += q * r; float nx = x * c - y * s; y = x * s + y * c; x = nx; e *= k; } }
  int f = RATE / 100; for (int j = 0; j < f && j < w.n; j++) for (int c = 0; c < 2; c++) w.d[(w.n - 1 - j) * 2 + c] *= (float)j / (float)f; return w;
}
static void build(int s) {
  static const Tone mv[] = {{1318, .050f, .018f, 0, 0}, {2637, .018f, .010f, 0, 0}}, ok[] = {{659, .085f, .09f, 0, -.2f}, {988, .075f, .16f, .045f, .2f}, {1976, .015f, .10f, .045f, .2f}}, bk[] = {{740, .070f, .06f, 0, .1f}, {494, .075f, .11f, .05f, -.1f}}, no[] = {{196, .12f, .07f, 0, 0}, {185, .12f, .10f, .07f, 0}}, op[] = {{440, .05f, .12f, 0, -.3f}, {659, .05f, .16f, .04f, 0}, {880, .045f, .22f, .08f, .3f}},
    la[] = {{220, .10f, .5f, 0, -.2f}, {330, .08f, .6f, .06f, .2f}, {440, .07f, .7f, .12f, -.2f}, {660, .05f, .8f, .18f, .3f}, {110, .12f, .5f, 0, 0}},
    // vespers: a bell's own partials (hum, prime, tierce, quint, nominal...), each beating slowly against itself
    be[] = {{110.0f, .150f, 1.9f, 0, 0}, {110.4f, .090f, 1.9f, 0, .5f}, {220.0f, .130f, 1.3f, 0, -.2f}, {220.7f, .070f, 1.3f, 0, .3f}, {261.6f, .110f, 1.0f, 0, .2f}, {262.4f, .060f, 1.0f, 0, -.4f}, {329.6f, .055f, .8f, 0, 0}, {440.0f, .090f, .7f, 0, .1f}, {441.3f, .045f, .7f, 0, -.3f}, {587.3f, .030f, .45f, 0, .3f}, {880.0f, .032f, .34f, 0, -.2f}, {1174.f, .020f, .22f, 0, .2f}, {1760.f, .012f, .12f, 0, 0}, {659.3f, .026f, 1.1f, .62f, -.5f}, {987.8f, .020f, 1.0f, .78f, .5f}};
#define W(i, sec, a, at) if (s == i) wave[s] = make(sec, a, (int)(sizeof a / sizeof *a), at)
  W(S_MOVE, .09f, mv, .001f); W(S_OK, .6f, ok, .002f); W(S_BACK, .45f, bk, .002f); W(S_NO, .4f, no, .003f); W(S_OPEN, .8f, op, .004f); W(S_LAUNCH, 2.2f, la, .02f); W(S_BELL, 4.2f, be, .003f);
}
static void mixer_volume(int p) {   // the card's own playback control: the headphone socket's, or the software one ALSA lays over HDMI
  snd_mixer_t *m; if (snd_mixer_open(&m, 0)) return; if (!snd_mixer_attach(m, "default") && !snd_mixer_selem_register(m, NULL, NULL) && !snd_mixer_load(m)) for (snd_mixer_elem_t *e = snd_mixer_first_elem(m); e; e = snd_mixer_elem_next(e)) if (snd_mixer_selem_has_playback_volume(e)) {
    long lo, hi; snd_mixer_selem_get_playback_volume_range(e, &lo, &hi); long a, z; double v = p <= 0 ? 0 : (double)p / 100; if (!snd_mixer_selem_get_playback_dB_range(e, &a, &z) && z > a) { if (v <= 0) snd_mixer_selem_set_playback_volume_all(e, lo); else snd_mixer_selem_set_playback_dB_all(e, (long)(z + 4000 * log10(v) * 1.25), 0); } else snd_mixer_selem_set_playback_volume_all(e, lo + (long)((double)(hi - lo) * v)); if (snd_mixer_selem_has_playback_switch(e)) snd_mixer_selem_set_playback_switch_all(e, p > 0); break; } snd_mixer_close(m);
}
static void *run(void *u) {
  (void)u; snd_pcm_t *p = NULL; if (snd_pcm_open(&p, "default", SND_PCM_STREAM_PLAYBACK, 0) < 0 || snd_pcm_set_params(p, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED, 2, RATE, 1, 70000) < 0) { if (p) snd_pcm_close(p); { static bool said; if (!said) { said = true; vlog("no sound device"); } } up = false; return NULL; } mixer_volume(vol); static int16_t o[FRAG * 2]; static float f[FRAG * 2];
  while (on) { memset(f, 0, sizeof f); pthread_mutex_lock(&mu); for (int i = 0; i < 8; i++) if (play[i].s) { int s = play[i].s - 1; pthread_mutex_unlock(&mu); if (!wave[s].d) build(s); pthread_mutex_lock(&mu); const Wave *w = &wave[s]; int k = w->n - play[i].at; if (k > FRAG) k = FRAG; for (int j = 0; j < k * 2; j++) f[j] += w->d[play[i].at * 2 + j]; play[i].at += k; if (play[i].at >= w->n) play[i].s = 0; } pthread_mutex_unlock(&mu);
    for (int j = 0; j < FRAG * 2; j++) { float v = f[j] / (1 + fabsf(f[j]) * .35f); o[j] = (int16_t)(v > 1 ? 32767 : v < -1 ? -32767 : v * 32767); } snd_pcm_sframes_t r = snd_pcm_writei(p, o, FRAG); if (r < 0 && snd_pcm_recover(p, (int)r, 1) < 0) break; }
  snd_pcm_drop(p); snd_pcm_close(p); up = false; return NULL;
}
static void quiet(const char *f, int l, const char *fn, int e, const char *fmt, ...) { (void)f; (void)l; (void)fn; (void)e; (void)fmt; }
void sound_open(void) { if (up) return; if (on) { on = false; pthread_join(th, NULL); } snd_lib_error_set_handler(quiet); vol = kv_int(&set, "volume", 70); on = up = true; if (pthread_create(&th, NULL, run, NULL)) on = up = false; }
void sound_close(void) { if (!on) return; on = false; pthread_join(th, NULL); }
void sound(int s) { if (!up || !strcmp(kv_get(&set, "ui_sounds", "on"), "off")) return; pthread_mutex_lock(&mu); int k = 0; for (int i = 0; i < 8; i++) { if (!play[i].s) { k = i; break; } if (play[i].at > play[k].at) k = i; } play[k].s = s + 1; play[k].at = 0; pthread_mutex_unlock(&mu); }
void volume_set(int p) { vol = p; mixer_volume(p); }
