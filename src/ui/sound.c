// The console's sounds: share/sounds/*.wav, or what somebody chose in its place (Settings, Sound): an effect out of a game (share/sounds/more, tools/sound_bake.py), a .wav of their own from the
// folder `sounds` on the part of the card any computer can read, or none. Read as they are first wanted, given back when the screens go: a game has the sound device, and the memory, to itself. The start-up's own clock is here too: its picture follows its sound.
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
typedef struct { char *file; const int16_t *d; int n; bool tried; char want[100]; } Wave; static Wave wave[S_N + 1]; static struct { int s, at; } play[8]; static pthread_t th; static bool on, up; static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER; static int vol = 70; static int heard_at; static int64_t heard_ms; static int64_t up_ms;

const char *sounds_own(void) { static char p[300]; return getenv("VV_DEV") ? fmts(p, sizeof p, "%s/sounds", dir_data()) : "/boot/firmware/sounds"; }
const char *sound_key(int s) { static char k[40]; return fmts(k, sizeof k, "sound_%s", FILES[s]); }
static float sample(const unsigned char *b, int tag, int bits) { if (tag == 3) { float f; memcpy(&f, b, 4); return f; } if (bits == 8) return ((float)b[0] - 128) / 128; if (bits == 16) return (float)(int16_t)(b[0] | b[1] << 8) / 32768; if (bits == 24) return (float)((int32_t)((unsigned)b[0] << 8 | (unsigned)b[1] << 16 | (unsigned)b[2] << 24) >> 8) / 8388608; return (float)(int32_t)((unsigned)b[0] | (unsigned)b[1] << 8 | (unsigned)b[2] << 16 | (unsigned)b[3] << 24) / 2147483648.f; }
static void fetch(int s) {                               // 48 kHz, stereo, 16 bit: played from the file's own bytes; any other kind is made into that first
  Wave *w = &wave[s]; if (w->tried) return; w->tried = true; char p[500]; size_t n; bool own = !strncmp(w->want, "mine/", 5); bool none = !strcmp(w->want, "none"); if (none && s != S_BOOT) return; if (own) fmts(p, sizeof p, "%s/%s", sounds_own(), w->want + 5); else if (*w->want && !none) fmts(p, sizeof p, "%s/sounds/more/%s.wav", dir_share(), w->want); else fmts(p, sizeof p, "%s/sounds/%s.wav", dir_share(), FILES[s < S_N ? s : 0]);
  struct stat st; unsigned char *b = !own || (!stat(p, &st) && st.st_size < 24000000) ? (unsigned char *)read_all(p, &n) : NULL; if (!b) { if (*w->want && !none && s < S_N) { *w->want = 0; w->tried = false; fetch(s); } return; }      // (what was chosen is gone: the console's own again)
  if (n < 44 || memcmp(b, "RIFF", 4) || memcmp(b + 8, "WAVE", 4)) { vlog("%s is not a .wav", p); free(b); return; } int tag = 0, ch = 0, bits = 0, rate = 0;
  for (size_t i = 12; i + 8 <= n;) { size_t l = (size_t)b[i + 4] | (size_t)b[i + 5] << 8 | (size_t)b[i + 6] << 16 | (size_t)b[i + 7] << 24, at = i + 8; if (l > n - at) l = n - at;
    if (!memcmp(b + i, "fmt ", 4) && l >= 16) { tag = b[at] | b[at + 1] << 8; ch = b[at + 2]; rate = b[at + 4] | b[at + 5] << 8 | b[at + 6] << 16; bits = b[at + 14]; if (tag == 0xfffe && l >= 26) tag = b[at + 24]; }
    else if (!memcmp(b + i, "data", 4) && ch) { if (tag == 1 && ch == 2 && bits == 16 && rate == RATE && !(at & 1)) { w->file = (char *)b; w->d = (const int16_t *)(const void *)(b + at); w->n = (int)(l / 4); return; } if ((tag != 1 && !(tag == 3 && bits == 32)) || (bits != 8 && bits != 16 && bits != 24 && bits != 32) || rate < 4000 || rate > 200000 || ch > 8) break;
      size_t f = (size_t)(ch * bits / 8), in = l / f; double step = (double)rate / RATE; size_t out = (size_t)((double)in / step); if (out > RATE * 8) out = RATE * 8; int16_t *o = malloc(out * 4 + 4); if (!o || !in) { free(o); break; } for (size_t k = 0; k < out; k++) { double t = (double)k * step; size_t a = (size_t)t, z = a + 1 < in ? a + 1 : a; if (a >= in) a = in - 1; float m = (float)(t - (double)a); for (int c = 0; c < 2; c++) { size_t q = (size_t)(c < ch ? c : 0) * (size_t)(bits / 8); float v = sample(b + at + a * f + q, tag, bits) * (1 - m) + sample(b + at + z * f + q, tag, bits) * m; if (k + 2400 > out && out == RATE * 8) v *= (float)(out - k) / 2400; o[k * 2 + (size_t)c] = (int16_t)(fmaxf(-1, fminf(1, v)) * 32767); } }
      free(b); w->file = (char *)o; w->d = o; w->n = (int)out; return; } i = at + l + (l & 1); } vlog("%s is a kind of .wav that is not known here", p); free(b);
}
static void want(int s, const char *id) { Wave *w = &wave[s]; if (!strcmp(w->want, id) && w->tried) return; for (int i = 0; i < 8; i++) if (play[i].s == s + 1) play[i].s = 0; free(w->file); *w = (Wave){0}; snprintf(w->want, sizeof w->want, "%s", id); }      // (mu held)
void sounds_chosen(void) { pthread_mutex_lock(&mu); for (int s = 0; s < S_N; s++) want(s, kv_get(&set, sound_key(s), "")); pthread_mutex_unlock(&mu); }
void sound_try(int s, const char *id) { static char own[60]; pthread_mutex_lock(&mu); want(S_N, *id ? id : fmts(own, sizeof own, "../%s", FILES[s])); pthread_mutex_unlock(&mu); sound(S_N); }      // heard at once, chosen or not
static void blend_(float *f, int n) {
  memset(f, 0, (size_t)n * 2 * sizeof *f); pthread_mutex_lock(&mu); for (int i = 0; i < 8; i++) if (play[i].s) { int s = play[i].s - 1; if (!wave[s].tried) { pthread_mutex_unlock(&mu); fetch(s); pthread_mutex_lock(&mu); } const Wave *w = &wave[s]; int k = w->n - play[i].at; if (k > n) k = n; for (int j = 0; j < k * 2; j++) f[j] += (float)w->d[play[i].at * 2 + j] / 32768; play[i].at += k; if (play[i].at >= w->n) play[i].s = 0; } pthread_mutex_unlock(&mu);
}
// (wave[S_N]: what is only being tried out)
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
void sound_open(void) { static bool read_; if (!read_) { read_ = true; sounds_chosen(); } if (up || filming()) return; if (on) { on = false; pthread_join(th, NULL); } snd_lib_error_set_handler(quiet); vol = kv_int(&set, "volume", 70); on = up = true; if (pthread_create(&th, NULL, run, NULL)) on = up = false; }
void sound_follow(void) {                                // which card it is may be settled anew while we play (a screen was found, or plugged in)
  static time_t was; static ino_t node; struct stat s; if (filming() || stat("/etc/asound.conf", &s)) return; bool other = node && (s.st_mtime != was || s.st_ino != node); was = s.st_mtime; node = s.st_ino; if (other) { sound_close(); snd_config_update_free_global(); }
}
void sound_close(void) { if (!on) return; on = false; pthread_join(th, NULL); }
bool sound_awake(void) { return filming() || (up && up_ms && now_ms() - up_ms > 900); }              // (a television swallows the first moment after its sound comes on)
void sound_ready(int s) { pthread_mutex_lock(&mu); fetch(s); pthread_mutex_unlock(&mu); }
float sound_heard(void) { pthread_mutex_lock(&mu); float t = heard_ms ? (float)heard_at / RATE + (float)(now_ms() - heard_ms) / 1000 : -1; pthread_mutex_unlock(&mu); return filming() ? -1 : t; }      // how far the ear is into the start-up's track; below 0 when it is not playing
void sound(int s) { if (s < S_N && !strcmp(wave[s].want, "none")) return; if ((!up && !filming()) || (s < S_N && !strcmp(kv_get(&set, "ui_sounds", "on"), "off"))) return; pthread_mutex_lock(&mu); int k = 0; for (int i = 0; i < 8; i++) { if (!play[i].s) { k = i; break; } if (play[i].at > play[k].at) k = i; } play[k].s = s + 1; play[k].at = 0; pthread_mutex_unlock(&mu); }
void volume_set(int p) { vol = p; mixer_volume(p); }
void sound_film(int16_t *o, int n) { static float f[RATE * 2]; if (n > RATE) n = RATE; blend_(f, n); for (int j = 0; j < n * 2; j++) o[j] = loud(f[j]); }
void sound_shape(int s, float low[], float high[], int n) {   // (only ever the console's own) how loud its depths and its heights are, 60 times a second: the picture beats with them
  sound_ready(s); const Wave *w = &wave[s]; float a = 0, b = 0, c = 0, ml = 1e-6f, mh = 1e-6f; for (int i = 0; i < n; i++) { float l = 0, h = 0; for (int j = i * 800; j < (i + 1) * 800 && j < w->n; j++) { float v = (float)(w->d[j * 2] + w->d[j * 2 + 1]) / 65536; a += (v - a) * .02f; b += (a - b) * .02f; c += (v - c) * .18f; l += b * b; h += (v - c) * (v - c); } low[i] = sqrtf(l / 800); high[i] = sqrtf(h / 800); if (low[i] > ml) ml = low[i]; if (high[i] > mh) mh = high[i]; } for (int i = 0; i < n; i++) { low[i] /= ml; high[i] /= mh; }
}
