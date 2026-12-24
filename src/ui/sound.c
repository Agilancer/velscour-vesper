// The console's sounds: share/sounds/*.wav (48 kHz, stereo, 16 bit), read as they are first wanted, given back when the screens
// go: a game has the sound device, and the memory, to itself. The start-up's own clock is here too: its picture follows its sound.
#define _GNU_SOURCE
#include "ui.h"
#include <alsa/asoundlib.h>
#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <string.h>
#define RATE 48000
#define FRAG 960
static const char *const FILES[S_N] = {"move", "select", "back", "error", "open", "launch", "power-off", "start-up"};
typedef struct { char *file; const int16_t *d; int n; bool tried; } Wave; static Wave wave[S_N]; static struct { int s, at; } play[8]; static pthread_t th; static bool on, up; static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER; static int vol = 70; static int heard_at; static int64_t heard_ms; static int64_t up_ms;

static void fetch(int s) {                               // the samples are played from the file's own bytes
  Wave *w = &wave[s]; if (w->tried) return; w->tried = true; char p[400]; size_t n; unsigned char *b = (unsigned char *)read_all(fmts(p, sizeof p, "%s/sounds/%s.wav", dir_share(), FILES[s]), &n); if (!b) return; if (n < 44 || memcmp(b, "RIFF", 4) || memcmp(b + 8, "WAVE", 4)) { free(b); return; } bool ok = false;
  for (size_t i = 12; i + 8 <= n;) { size_t l = (size_t)b[i + 4] | (size_t)b[i + 5] << 8 | (size_t)b[i + 6] << 16 | (size_t)b[i + 7] << 24, at = i + 8; if (l > n - at) l = n - at; if (!memcmp(b + i, "fmt ", 4) && l >= 16) ok = b[at] == 1 && b[at + 2] == 2 && b[at + 14] == 16 && (b[at + 4] | b[at + 5] << 8 | b[at + 6] << 16) == RATE; else if (!memcmp(b + i, "data", 4) && ok && !(at & 1)) { w->file = (char *)b; w->d = (const int16_t *)(const void *)(b + at); w->n = (int)(l / 4); return; } i = at + l + (l & 1); } vlog("%s is not 48 kHz stereo of 16 bits", p); free(b);
}
static void blend_(float *f, int n) {
  memset(f, 0, (size_t)n * 2 * sizeof *f); pthread_mutex_lock(&mu); for (int i = 0; i < 8; i++) if (play[i].s) { int s = play[i].s - 1; if (!wave[s].tried) { pthread_mutex_unlock(&mu); fetch(s); pthread_mutex_lock(&mu); } const Wave *w = &wave[s]; int k = w->n - play[i].at; if (k > n) k = n; for (int j = 0; j < k * 2; j++) f[j] += (float)w->d[play[i].at * 2 + j] / 32768; play[i].at += k; if (play[i].at >= w->n) play[i].s = 0; } pthread_mutex_unlock(&mu);
}
static int16_t loud(float v) { v = fabsf(v) < .9f ? v : copysignf(.9f + .1f * tanhf((fabsf(v) - .9f) * 10), v); return (int16_t)(v * 32767); }
static void mixer_volume(int p) {   // the card's own playback control: the headphone socket's, or the software one ALSA lays over HDMI
  snd_mixer_t *m; if (snd_mixer_open(&m, 0)) return; if (!snd_mixer_attach(m, "default") && !snd_mixer_selem_register(m, NULL, NULL) && !snd_mixer_load(m)) for (snd_mixer_elem_t *e = snd_mixer_first_elem(m); e; e = snd_mixer_elem_next(e)) if (snd_mixer_selem_has_playback_volume(e)) {
    long lo, hi; snd_mixer_selem_get_playback_volume_range(e, &lo, &hi); long a, z; double v = p <= 0 ? 0 : (double)p / 100; if (!snd_mixer_selem_get_playback_dB_range(e, &a, &z) && z > a) { if (v <= 0) snd_mixer_selem_set_playback_volume_all(e, lo); else snd_mixer_selem_set_playback_dB_all(e, (long)(z + 4000 * log10(v) * 1.25), 0); } else snd_mixer_selem_set_playback_volume_all(e, lo + (long)((double)(hi - lo) * v)); if (snd_mixer_selem_has_playback_switch(e)) snd_mixer_selem_set_playback_switch_all(e, p > 0); break; } snd_mixer_close(m);
}
static void *run(void *u) {
  (void)u; snd_pcm_t *p = NULL; int e = snd_pcm_open(&p, "default", SND_PCM_STREAM_PLAYBACK, 0); const char *at_ = "opening it"; if (e >= 0) { e = snd_pcm_set_params(p, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED, 2, RATE, 1, 70000); at_ = "setting it up"; } static int said = 1; if (e < 0) { if (p) snd_pcm_close(p); if (said != e) { said = e; vlog("no sound device: %s, %s", at_, snd_strerror(e)); } up = false; return NULL; }
  { snd_pcm_info_t *i; snd_pcm_info_alloca(&i); if (said != 0 && snd_pcm_info(p, i) >= 0) { said = 0; vlog("sound on card %d, %s", snd_pcm_info_get_card(i), snd_pcm_info_get_name(i)); } } mixer_volume(vol); static int16_t o[FRAG * 2]; static float f[FRAG * 2]; up_ms = now_ms();
  while (on) { blend_(f, FRAG); for (int j = 0; j < FRAG * 2; j++) o[j] = loud(f[j]); snd_pcm_sframes_t r = snd_pcm_writei(p, o, FRAG), late = 0; if (r < 0 && snd_pcm_recover(p, (int)r, 1) < 0) { vlog("the sound broke off: %s", snd_strerror((int)r)); break; } if (snd_pcm_delay(p, &late) < 0) late = 0; pthread_mutex_lock(&mu); heard_ms = 0; for (int i = 0; i < 8; i++) if (play[i].s == S_BOOT + 1) { heard_at = play[i].at - (int)late; heard_ms = now_ms(); } pthread_mutex_unlock(&mu); }
  for (int i = 0; up_ms && i < 6; i++) { blend_(f, FRAG); for (int j = 0; j < FRAG * 2; j++) o[j] = loud(f[j] * (1 - ((float)i + (float)j / (FRAG * 2)) / 6)); if (snd_pcm_writei(p, o, FRAG) < 0) break; } snd_pcm_drain(p); snd_pcm_close(p); up = false; up_ms = 0; return NULL;   // (what is sounding dies away, it is not cut)
}
static void quiet(const char *f, int l, const char *fn, int e, const char *fmt, ...) { (void)f; (void)l; (void)fn; (void)e; (void)fmt; }
void sound_open(void) { if (up || filming()) return; if (on) { on = false; pthread_join(th, NULL); } snd_lib_error_set_handler(quiet); vol = kv_int(&set, "volume", 70); on = up = true; if (pthread_create(&th, NULL, run, NULL)) on = up = false; }
void sound_follow(void) {                                // which card it is may be settled anew while we play (a screen was found, or plugged in)
  static time_t was; static ino_t node; struct stat s; if (filming() || stat("/etc/asound.conf", &s)) return; bool other = node && (s.st_mtime != was || s.st_ino != node); was = s.st_mtime; node = s.st_ino; if (other) { sound_close(); snd_config_update_free_global(); }
}
void sound_close(void) { if (!on) return; on = false; pthread_join(th, NULL); }
bool sound_awake(void) { return filming() || (up && up_ms && now_ms() - up_ms > 900); }              // (a television swallows the first moment after its sound comes on)
void sound_ready(int s) { pthread_mutex_lock(&mu); fetch(s); pthread_mutex_unlock(&mu); }
float sound_heard(void) { pthread_mutex_lock(&mu); float t = heard_ms ? (float)heard_at / RATE + (float)(now_ms() - heard_ms) / 1000 : -1; pthread_mutex_unlock(&mu); return filming() ? -1 : t; }      // how far the ear is into the start-up's track; below 0 when it is not playing
void sound(int s) { if ((!up && !filming()) || !strcmp(kv_get(&set, "ui_sounds", "on"), "off")) return; pthread_mutex_lock(&mu); int k = 0; for (int i = 0; i < 8; i++) { if (!play[i].s) { k = i; break; } if (play[i].at > play[k].at) k = i; } play[k].s = s + 1; play[k].at = 0; pthread_mutex_unlock(&mu); }
void volume_set(int p) { vol = p; mixer_volume(p); }
void sound_film(int16_t *o, int n) { static float f[RATE / 10]; blend_(f, n); for (int j = 0; j < n * 2; j++) o[j] = loud(f[j]); }
void sound_shape(int s, float low[], float high[], int n) {   // how loud its depths and its heights are, 60 times a second: the picture beats with them
  sound_ready(s); const Wave *w = &wave[s]; float a = 0, b = 0, c = 0, ml = 1e-6f, mh = 1e-6f; for (int i = 0; i < n; i++) { float l = 0, h = 0; for (int j = i * 800; j < (i + 1) * 800 && j < w->n; j++) { float v = (float)(w->d[j * 2] + w->d[j * 2 + 1]) / 65536; a += (v - a) * .02f; b += (a - b) * .02f; c += (v - c) * .18f; l += b * b; h += (v - c) * (v - c); } low[i] = sqrtf(l / 800); high[i] = sqrtf(h / 800); if (low[i] > ml) ml = low[i]; if (high[i] > mh) mh = high[i]; } for (int i = 0; i < n; i++) { low[i] /= ml; high[i] /= mh; }
}
