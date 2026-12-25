// midi <sound font> <a.mid> <a.ogg>: Dink's music, played once here and written down, so that a console needs neither an orchestra nor the time for one (TinySoundFont, MIT; the font: FluidR3, MIT)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <vorbis/vorbisenc.h>
#include "stb_vorbis.c"
#undef R
#undef L
#undef C
#define TSF_IMPLEMENTATION
#include "tsf.h"
#define TML_IMPLEMENTATION
#include "tml.h"
enum { RATE = 44100, N = 64 };
int main(int argc, char **v) {
  if (argc != 4) return 2;
  tsf *f = tsf_load_filename(v[1]); tml_message *m = tml_load_filename(v[2]), *all = m; if (!f || !m) { fprintf(stderr, "midi: %s cannot be read\n", !f ? v[1] : v[2]); return 1; }
  tsf_set_output(f, TSF_STEREO_INTERLEAVED, RATE, 0); tsf_channel_set_bank_preset(f, 9, 128, 0);
  size_t n = 0, room = 0; float *b = NULL, top = 0; double at = 0; int quiet = 0;
  while (m || (tsf_active_voice_count(f) && quiet < RATE * 6)) {
    at += N * 1000. / RATE;
    for (; m && at >= m->time; m = m->next) switch (m->type) {
      case TML_PROGRAM_CHANGE: tsf_channel_set_presetnumber(f, m->channel, m->program, m->channel == 9); break;
      case TML_NOTE_ON: tsf_channel_note_on(f, m->channel, m->key, m->velocity / 127.f); break;
      case TML_NOTE_OFF: tsf_channel_note_off(f, m->channel, m->key); break;
      case TML_PITCH_BEND: tsf_channel_set_pitchwheel(f, m->channel, m->pitch_bend); break;
      case TML_CONTROL_CHANGE: tsf_channel_midi_control(f, m->channel, m->control, m->control_value); break; }
    if (n + N > room) { room = room ? room * 2 : 1 << 22; b = realloc(b, room * 2 * sizeof *b); if (!b) return 1; }
    tsf_render_float(f, b + n * 2, N, 0); for (int i = 0; i < N * 2; i++) { float a = fabsf(b[n * 2 + i]); if (a > top) top = a; } n += N; if (!m) quiet += N; }
  tml_free(all); tsf_close(f); if (top <= 0) { fprintf(stderr, "midi: %s: nothing is heard\n", v[2]); return 1; }
  FILE *o = fopen(v[3], "wb"); vorbis_info i; vorbis_comment c; vorbis_dsp_state d; vorbis_block k; ogg_stream_state s; ogg_page g; ogg_packet p, h[3]; if (!o) return 1;
  vorbis_info_init(&i); if (vorbis_encode_init_vbr(&i, 2, RATE, .3f)) return 1;
  vorbis_comment_init(&c); vorbis_analysis_init(&d, &i); vorbis_block_init(&d, &k); ogg_stream_init(&s, 1); vorbis_analysis_headerout(&d, &c, h, h + 1, h + 2); for (int j = 0; j < 3; j++) ogg_stream_packetin(&s, h + j);
  while (ogg_stream_flush(&s, &g)) { fwrite(g.header, 1, (size_t)g.header_len, o); fwrite(g.body, 1, (size_t)g.body_len, o); }
  float l = .8f / top;
  for (size_t q = 0; ; q += 1024) { int w = q >= n ? 0 : n - q < 1024 ? (int)(n - q) : 1024; if (w) { float **x = vorbis_analysis_buffer(&d, w); for (int j = 0; j < w; j++) x[0][j] = b[(q + (size_t)j) * 2] * l, x[1][j] = b[(q + (size_t)j) * 2 + 1] * l; } vorbis_analysis_wrote(&d, w);
    while (vorbis_analysis_blockout(&d, &k) == 1) { vorbis_analysis(&k, NULL); vorbis_bitrate_addblock(&k); while (vorbis_bitrate_flushpacket(&d, &p)) { ogg_stream_packetin(&s, &p); while (ogg_stream_pageout(&s, &g)) { fwrite(g.header, 1, (size_t)g.header_len, o); fwrite(g.body, 1, (size_t)g.body_len, o); } } }
    if (!w) break; }
  while (ogg_stream_flush(&s, &g)) { fwrite(g.header, 1, (size_t)g.header_len, o); fwrite(g.body, 1, (size_t)g.body_len, o); }
  printf("%s: %.0f s\n", v[3], (double)n / RATE); free(b); return fclose(o) != 0; }
