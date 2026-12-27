// The Web Audio the game plays on: oscillators, noise, envelopes, filters, an echo, panners and the compressor over them all, worked out as Chromium does
// (same tables, same curves), 64 samples at a time on a thread of its own. What a game has as a recording comes from music.c.
#define _GNU_SOURCE
#include "page.h"
#include <alsa/asoundlib.h>
#include <math.h>
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#define Q 64
#define FRAG 512
#define DT (1. / SY_RATE)
#define PI 3.14159265358979323846
enum { GAIN, OSC, BIQUAD, DELAY, COMP, BUF, PAN, OUT, SONG };                                                        // (the order of the kinds in page.js)
enum { W_NEW = 1, W_JOIN, W_JOINP, W_PART, W_VALUE, W_EVENT, W_START, W_STOP, W_SHAPE, W_TYPE, W_BUFFER, W_LOOP, W_SLEEP, W_CANCEL, W_SONG, W_LOOSE };
enum { SET, LIN, EXP, TOWARD };
typedef struct { double t; float v, tc; int kind; } Ev;
typedef struct Node Node; typedef struct Comp Comp;
typedef struct { float *d; int n, rate; atomic_int refs; } Buf;                                                              // what the game has made itself, sample by sample; let go of when neither the table nor a source has it
typedef struct { float base, v, from; Ev *e; int n, cap, at; Node *in[3]; int nin; } Par;
struct Node { int id, kind, shape; bool started, stopped, ended, brief, once, stays, held; double t0, t1, off, ph; Par p[5]; Node **in; int nin, cin; Node *to[4]; int to_p[4], nto; float o[2][Q]; int ch; double stamp; float *line; int nline, at; float z[2][4]; double c[5]; float cf, cq; Buf *b; bool loop; int snd; Comp *cmp; float cg; int song; Node *next, *all; };
static Node *tab[1024], *all, *out_; static double now_; static bool asleep; static Buf *bufs[64]; static pthread_mutex_t bmu = PTHREAD_MUTEX_INITIALIZER;
static void loose(Buf *b) { if (b && atomic_fetch_sub(&b->refs, 1) == 1) { free(b->d); free(b); } }

// ---- waves: each as a set of tables with ever fewer overtones, three to the octave, made when first heard ----
typedef struct { float re[64], im[64]; int n; float scale; float *t[40]; int len[40]; } Wave; static Wave waves[16];       // 0 to 3 sine, square, sawtooth, triangle; from 4 the game's own
static void fft(float *re, float *im, int n) {
  for (int i = 1, j = 0; i < n; i++) { int b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { float t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; } }
  for (int l = 2; l <= n; l <<= 1) { double a = 2 * PI / l; for (int k = 0; k < l / 2; k++) { float c = (float)cos(a * k), s = (float)sin(a * k); for (int i = k; i < n; i += l) { int j = i + l / 2; float x = re[j] * c - im[j] * s, y = re[j] * s + im[j] * c; re[j] = re[i] - x; im[j] = im[i] - y; re[i] += x; im[i] += y; } } }
}
static float *table(int w, int r, int *len) {
  Wave *v = &waves[w]; if (v->t[r]) { *len = v->len[r]; return v->t[r]; } int most = (int)(2048 * exp2(-r / 3.)); if (most < 1) most = 1; if (w >= 4 && most > v->n - 1) most = v->n - 1; int n = 128; while (n < most * 8 && n < 4096) n *= 2; if (w == 0) n = 1024;
  float *re = calloc((size_t)n + 1, sizeof *re), *im = calloc((size_t)n + 1, sizeof *im); if (!re || !im) abort();
  for (int k = 1; k <= most && k < n / 2; k++) { float a = 0, b = 0; if (w >= 4) { a = v->re[k]; b = v->im[k]; } else if (w == 0) b = k == 1; else if (w == 1) b = k & 1 ? (float)(4 / (k * PI)) : 0; else if (w == 2) b = (float)(2 / (k * PI)) * (k & 1 ? 1 : -1); else b = k & 1 ? (float)(8 / (k * PI * k * PI)) * ((k >> 1) & 1 ? -1 : 1) : 0;
    re[k] = a / 2; im[k] = -b / 2; re[n - k] = a / 2; im[n - k] = b / 2; } fft(re, im, n); free(im);      // a cos + b sin
  if (!v->scale) { if (r) { int q; table(w, 0, &q); } else { float m = 0; for (int i = 0; i < n; i++) m = fmaxf(m, fabsf(re[i])); v->scale = m > 0 ? 1 / m : 1; } } for (int i = 0; i < n; i++) re[i] *= v->scale; re[n] = re[0]; v->len[r] = n; *len = n; return v->t[r] = re;
}

// ---- a value that changes by a plan ----
static void pull(Node *n);
static float par(Par *p, float *o) {      // Q values into o; returns the first
  if (!p->n) { for (int i = 0; i < Q; i++) o[i] = p->base; p->v = p->base; }
  else for (int i = 0; i < Q;) {
    double t = now_ + i * DT; while (p->at + 1 < p->n && p->e[p->at + 1].t <= t) { Ev *e = &p->e[++p->at]; p->from = e->kind == TOWARD ? p->v : e->v; if (e->kind != TOWARD) p->v = e->v; }
    const Ev *e = p->at >= 0 ? &p->e[p->at] : NULL, *x = p->at + 1 < p->n ? &p->e[p->at + 1] : NULL; int end = Q; if (x) { double d = ceil((x->t - now_) * SY_RATE - 1e-6); if (d < Q) end = d <= i ? i + 1 : (int)d; }
    if (x && e && (x->kind == LIN || x->kind == EXP) && x->t > e->t) { float a = e->kind == TOWARD ? p->from : e->v, b = x->v; double k = (t - e->t) / (x->t - e->t); if (x->kind == LIN) { double v = a + (b - a) * k, s = (b - a) * DT / (x->t - e->t); for (; i < end; i++, v += s) o[i] = (float)v; } else if (a * b > 0) { double v = a * pow(b / a, k), s = pow(b / a, DT / (x->t - e->t)); for (; i < end; i++, v *= s) o[i] = (float)v; } else for (; i < end; i++) o[i] = a; p->v = o[end - 1]; }
    else if (e && e->kind == TOWARD) { double v = (p->from - e->v) * exp(-(t - e->t) / e->tc), s = exp(-DT / e->tc); for (; i < end; i++, v *= s) o[i] = (float)(e->v + v); p->v = o[end - 1]; } else { float v = e ? e->v : p->base; for (; i < end; i++) o[i] = v; p->v = v; } }
  if (p->at > 32) { int k = p->at; memmove(p->e, p->e + k, (size_t)(p->n - k) * sizeof *p->e); p->n -= k; p->at = 0; }
  for (int j = 0; j < p->nin; j++) { pull(p->in[j]); for (int i = 0; i < Q; i++) o[i] += p->in[j]->o[0][i]; } return o[0];
}
static bool still(const Par *p) { return !p->nin && (!p->n || (p->at == p->n - 1 && p->e[p->at].kind != TOWARD)); }

// ---- the compressor: Chromium's, which looks six milliseconds ahead and lets go the slower the harder it has held ----
struct Comp { float *d[2]; int at; float k, thr, knee_x, knee_y, slope, post, avg, gain, most; double a, b, c, d_, e, attack; float pthr, pratio; }; static Comp *cmp_;
#define C (*cmp_)      // (the one that is being worked out: every compressor has its own)
static float lin(float db) { return powf(10, .05f * db); } static float db(float v) { return v <= 0 ? -1000 : 20 * log10f(v); }
static float knee(float x, float k) { return x < C.thr ? x : C.thr + (1 - expf(-k * (x - C.thr))) / k; }
static float sat(float x, float k) { return x < C.knee_x ? knee(x, k) : lin(C.knee_y + C.slope * (db(x) - db(C.knee_x))); }
static void comp_set(float thr, float kn, float ratio, float att, float rel) {
  C.thr = lin(thr); C.slope = 1 / ratio; C.knee_x = lin(thr + kn); float lo = .1f, hi = 10000, k = 5; for (int i = 0; i < 15; i++) { float x = C.knee_x, x2 = x * 1.001f, s = x < C.thr ? 1 : (db(knee(x2, k)) - db(knee(x, k))) / (db(x2) - db(x)); if (s < C.slope) hi = k; else lo = k; k = sqrtf(lo * hi); } C.k = k; C.knee_y = db(knee(C.knee_x, k));
  C.post = powf(1 / sat(1, k), .6f); C.attack = fmax(.001, att) * SY_RATE; double r = rel * SY_RATE, y1 = r * .09, y2 = r * .16, y3 = r * .42, y4 = r * .98;
  C.a = .9999999999999998 * y1 + 1.8432219684323923e-16 * y2 - 1.9373394351676423e-16 * y3 + 8.824516011816245e-18 * y4; C.b = -1.5788320352845888 * y1 + 2.3305837032074286 * y2 - .9141194204840429 * y3 + .1623677525612032 * y4;
  C.c = .5334142869106424 * y1 - 1.272736789213631 * y2 + .9258856042207512 * y3 - .18656310191776226 * y4; C.d_ = .08783463138207234 * y1 - .1694162967925622 * y2 + .08588057951595272 * y3 - .00429891410546283 * y4; C.e = -.042416883008123074 * y1 + .1115693827987602 * y2 - .09764676325265872 * y3 + .028494263462021576 * y4;
}
static void squeeze(Node *n) {
  if (!n->cmp && !(n->cmp = calloc(1, sizeof *n->cmp))) abort(); cmp_ = n->cmp;
  if (!C.d[0]) { C.d[0] = calloc(1024, 4); C.d[1] = calloc(1024, 4); if (!C.d[0] || !C.d[1]) abort(); C.gain = 1; C.most = -1; } if (C.pthr != n->p[0].base || C.pratio != n->p[2].base) { C.pthr = n->p[0].base; C.pratio = n->p[2].base; comp_set(n->p[0].base, n->p[1].base, n->p[2].base, n->p[3].base, n->p[4].base); }
  static const int ahead = (int)(.006 * SY_RATE); if (n->ch < 2) memcpy(n->o[1], n->o[0], sizeof n->o[0]); n->ch = 2;
  for (int j = 0; j < Q; j += 32) {
    float want = asinf(C.avg) / (float)(PI / 2), rate; bool letting = want > C.gain; float diff = want == 0 ? (letting ? -1 : 1) : db(C.gain / want);
    if (letting) { C.most = -1; float x = .25f * (fmaxf(-12, fminf(0, diff)) + 12); double fr = C.a + C.b * x + C.c * x * x + C.d_ * x * x * x + C.e * x * x * x * x; rate = lin((float)(5 / fr)); } else { if (C.most == -1 || C.most < diff) C.most = diff; float x = .25f / fmaxf(.5f, C.most); rate = 1 - powf(x, (float)(1 / C.attack)); }
    for (int i = j; i < j + 32; i++) { float l = n->o[0][i], r = n->o[1][i], in = fmaxf(fabsf(l), fabsf(r)); C.d[0][C.at] = l; C.d[1][C.at] = r; int rd = (C.at - ahead) & 1023; C.at = (C.at + 1) & 1023;
      float at = in <= C.thr ? 1 : sat(in, C.k) / in; if (at > C.avg) { static float slow; if (!slow) slow = lin(2 / (.0025f * SY_RATE)) - 1; float a = at == 1 ? 2 : fmaxf(2, -db(at)); C.avg += (at - C.avg) * (a == 2 ? slow : lin(a / (.0025f * SY_RATE)) - 1); } else C.avg = at; if (C.avg > 1) C.avg = 1;
      if (rate < 1) C.gain += (want - C.gain) * rate; else C.gain = fminf(1, C.gain * rate); float g = C.post * sinf((float)(PI / 2) * C.gain); n->o[0][i] = C.d[0][rd] * g; n->o[1][i] = C.d[1][rd] * g; } }
}

// ---- the graph ----
static void mix(Node *n) {
  bool two = false; for (int i = 0; i < n->nin; i++) { pull(n->in[i]); if (n->in[i]->ch == 2) two = true; } n->ch = two ? 2 : 1; memset(n->o, 0, sizeof n->o);
  for (int i = 0; i < n->nin; i++) { const Node *m = n->in[i]; if (!m->ch) continue; for (int c = 0; c < n->ch; c++) { const float *s = m->o[m->ch == 2 ? c : 0]; float *d = n->o[c]; for (int j = 0; j < Q; j++) d[j] += s[j]; } }
}
static bool span(Node *n, int *a, int *b) {      // which of these samples a source sounds in
  if (!n->started) return false; double s = ceil((n->t0 - now_) * SY_RATE - 1e-6), e = n->stopped ? ceil((n->t1 - now_) * SY_RATE - 1e-6) : Q; *a = s < 0 ? 0 : s > Q ? Q : (int)s; *b = e < 0 ? 0 : e > Q ? Q : (int)e; if (n->stopped && e <= Q) n->ended = true; return *a < *b;
}
static void pull(Node *n) {
  if (n->stamp == now_) return; n->stamp = now_; float v[Q]; int a, b;
  switch (n->kind) {
    case OSC: { n->ch = 0; memset(n->o[0], 0, sizeof n->o[0]); if (!span(n, &a, &b)) break; n->ch = 1; float ct = n->p[1].n ? par(&n->p[1], v) : n->p[1].base, f0 = par(&n->p[0], v), de = ct ? exp2f(ct / 1200) : 1, top = fmaxf(fabsf(f0), fabsf(v[Q - 1])) * de; double cents = 1200 * log2(fmax(top, 1) / (SY_RATE / 2. / 2048)); int r = (int)(cents / 400 + 1), len; r = r < 0 ? 0 : r > 33 ? 33 : r;
      const float *t = table(n->shape, r, &len); double ph = n->ph, k = de * DT; if (!n->once) { n->once = true; ph = 0; } float *o = n->o[0]; for (int i = a; i < b; i++) { float x = (float)(ph * len); int j = (int)x; float g = x - (float)j; o[i] = t[j] + (t[j + 1] - t[j]) * g; ph += v[i] * k; ph -= floor(ph); if (ph >= 1) ph = 0; } n->ph = ph; break; }
    case BUF: { n->ch = 0; memset(n->o, 0, sizeof n->o); if (!span(n, &a, &b)) break; float r = par(&n->p[0], v);
      if (n->b && r == 1 && n->b->rate == SY_RATE) { n->ch = 1; if (!n->once) { n->once = true; n->at = (int)(n->off * SY_RATE); } for (int i = a; i < b; i++) { if (n->at >= n->b->n) { if (n->loop) n->at = 0; else { n->ended = true; break; } } n->o[0][i] = n->b->d[n->at++]; } break; }
      int have = 0, len = 0, ch = 1, rate = SY_RATE; const int16_t *s = NULL; if (n->b) { have = len = n->b->n; rate = n->b->rate; } else if (!n->snd) break; else if (!(s = mu_dots(n->snd, &have, &len, &ch, &rate))) break;      // (one that is not unpacked yet is waited for)
      double step = fmax(0, r) * rate / SY_RATE, at = n->ph; if (!n->once) { n->once = true; at = n->off * rate; } n->ch = ch; for (int i = a; i < b; i++, at += step) {
        if (at >= len) { if (n->loop) at = fmod(at, len); else { n->ended = true; break; } } int k = (int)at; float x = (float)(at - k); if (have < len && k + 2 >= have) break; if (!s) { float p = n->b->d[k], q = k + 1 < len ? n->b->d[k + 1] : n->loop ? n->b->d[0] : 0; n->o[0][i] = p + (q - p) * x; continue; }
        for (int c = 0; c < ch; c++) { float p[4]; for (int m = 0; m < 4; m++) { int g = k - 1 + m; p[m] = g < 0 || g >= len ? 0 : s[g * ch + c] / 32768.f; } n->o[c][i] = p[1] + .5f * x * (p[2] - p[0] + x * (2 * p[0] - 5 * p[1] + 4 * p[2] - p[3] + x * (3 * (p[1] - p[2]) + p[3] - p[0]))); } }
      n->ph = at; break; }
    case SONG: { n->ch = 0; memset(n->o, 0, sizeof n->o); if (!n->song || n->held || !span(n, &a, &b)) break; int k = mu_take(n->song, n->o[0] + a, n->o[1] + a, b - a); if (k < 0) n->ended = true; else if (k) n->ch = 2; break; }      // (one that is not there yet is waited for)
    case GAIN: mix(n); if (still(&n->p[0]) && n->p[0].n == 0) { float g = n->p[0].base; for (int c = 0; c < n->ch; c++) for (int i = 0; i < Q; i++) n->o[c][i] *= g; } else { par(&n->p[0], v); for (int c = 0; c < n->ch; c++) for (int i = 0; i < Q; i++) n->o[c][i] *= v[i]; } break;
    case BIQUAD: { mix(n); float f = par(&n->p[0], v), q = n->p[1].base; bool slides = !still(&n->p[0]); for (int s = 0; s < Q; s += 16) { f = v[s]; if (f != n->cf || q != n->cq || n->p[2].base != n->cg) { n->cf = f; n->cq = q; n->cg = n->p[2].base; double w = 2 * PI * fmin(fmax(f, 1), SY_RATE / 2. - 1) / SY_RATE, c = cos(w), al = n->shape >= 2 ? sin(w) / (2 * fmax(q, 1e-4)) : sin(w) / (2 * pow(10, q / 20)), a0 = 1 + al; if (n->shape == 0) { n->c[0] = (1 - c) / 2 / a0; n->c[1] = (1 - c) / a0; n->c[2] = n->c[0]; } else if (n->shape == 1) { n->c[0] = (1 + c) / 2 / a0; n->c[1] = -(1 + c) / a0; n->c[2] = n->c[0]; } else if (n->shape == 2) { n->c[0] = al / a0; n->c[1] = 0; n->c[2] = -al / a0; } else { double A = pow(10, n->cg / 40); a0 = 1 + al / A; n->c[0] = (1 + al * A) / a0; n->c[1] = -2 * c / a0; n->c[2] = (1 - al * A) / a0; al /= A; } n->c[3] = -2 * c / a0; n->c[4] = (1 - al) / a0; }
        float b0 = (float)n->c[0], b1 = (float)n->c[1], b2 = (float)n->c[2]; double a1 = n->c[3], a2 = n->c[4]; int e = slides ? s + 16 : Q; for (int ch = 0; ch < n->ch; ch++) { float *z = n->z[ch], *o = n->o[ch]; for (int i = s; i < e; i++) { float x = o[i]; double y = b0 * x + b1 * z[0] + b2 * z[1] - a1 * z[2] - a2 * z[3]; if (fabs(y) < 1e-15) y = 0; z[1] = z[0]; z[0] = x; z[3] = z[2]; z[2] = (float)y; o[i] = (float)y; } } if (!slides) break; } break; }
    case DELAY: { if (!n->line) { n->nline = SY_RATE + Q * 4; n->line = calloc((size_t)n->nline, 4); if (!n->line) abort(); } par(&n->p[0], v); n->ch = 1; for (int i = 0; i < Q; i++) { float d = fmaxf(v[i] * SY_RATE, Q), x = (float)(n->at + i) - d; while (x < 0) x += (float)n->nline; int j = (int)x; float g = x - (float)j; if (j >= n->nline) j -= n->nline; n->o[0][i] = n->line[j] * (1 - g) + n->line[j + 1 < n->nline ? j + 1 : 0] * g; } break; }      // (what goes in is written once all else is done: it may be what comes out)
    case COMP: mix(n); squeeze(n); break; case OUT: mix(n); break;
    case PAN: { mix(n); float p = par(&n->p[0], v), x; if (n->ch == 1) { x = (p + 1) / 2 * (float)(PI / 2); float l = cosf(x), r = sinf(x); for (int i = 0; i < Q; i++) { n->o[1][i] = n->o[0][i] * r; n->o[0][i] *= l; } n->ch = 2; } else { x = (p <= 0 ? p + 1 : p) * (float)(PI / 2); float l = cosf(x), r = sinf(x); for (int i = 0; i < Q; i++) { float A = n->o[0][i], B = n->o[1][i]; if (p <= 0) { n->o[0][i] = A + B * l; n->o[1][i] = B * r; } else { n->o[0][i] = A * l; n->o[1][i] = B + A * r; } } } break; } }
}
static Node *node(int id) { for (Node *n = tab[id & 1023]; n; n = n->next) if (n->id == id) return n; return NULL; }
static void cut(Node *n, Node *from, int p) { if (p < 0) { for (int i = 0; i < n->nin; i++) if (n->in[i] == from) { n->in[i] = n->in[--n->nin]; return; } } else for (int i = 0; i < n->p[p].nin; i++) if (n->p[p].in[i] == from) { n->p[p].in[i] = n->p[p].in[--n->p[p].nin]; return; } }
static void away(Node *n) {      // it, and what stood only for it
  for (Node **p = &tab[n->id & 1023]; *p; p = &(*p)->next) if (*p == n) { *p = n->next; break; } for (Node **p = &all; *p; p = &(*p)->all) if (*p == n) { *p = n->all; break; }
  for (int i = 0; i < n->nin; i++) for (int j = 0; j < n->in[i]->nto; j++) if (n->in[i]->to[j] == n) { n->in[i]->nto--; n->in[i]->to[j] = n->in[i]->to[n->in[i]->nto]; n->in[i]->to_p[j] = n->in[i]->to_p[n->in[i]->nto]; j--; } for (int k = 0; k < 5; k++) for (int i = 0; i < n->p[k].nin; i++) { Node *m = n->p[k].in[i]; for (int j = 0; j < m->nto; j++) if (m->to[j] == n) { m->nto--; m->to[j] = m->to[m->nto]; m->to_p[j] = m->to_p[m->nto]; j--; } }
  if (n->song) mu_drop(n->song); int c = n->nto; Node *to[4]; memcpy(to, n->to, sizeof to); for (int i = 0; i < c; i++) cut(to[i], n, n->to_p[i]); n->nto = 0; for (int i = 0; i < c; i++) if (node(to[i]->id) == to[i] && to[i]->brief && !to[i]->nin) away(to[i]); for (int i = 0; i < 5; i++) free(n->p[i].e); free(n->in); free(n->line); loose(n->b); if (n->cmp) { free(n->cmp->d[0]); free(n->cmp->d[1]); free(n->cmp); } free(n);
}
static void quantum(float *o) {      // Q frames, left and right
  if (!out_) { memset(o, 0, Q * 2 * sizeof *o); now_ += Q * DT; return; } pull(out_); for (Node *n = all; n; n = n->all) if (n->kind == DELAY && n->line) { float s[Q]; for (int i = 0; i < Q; i++) s[i] = 0; for (int i = 0; i < n->nin; i++) { Node *m = n->in[i]; pull(m); if (!m->ch) continue; for (int j = 0; j < Q; j++) s[j] += m->ch == 2 ? (m->o[0][j] + m->o[1][j]) / 2 : m->o[0][j]; } for (int i = 0; i < Q; i++) { n->line[n->at] = s[i]; if (++n->at >= n->nline) n->at = 0; } }
  for (int i = 0; i < Q; i++) { o[i * 2] = out_->ch ? out_->o[0][i] : 0; o[i * 2 + 1] = out_->ch == 2 ? out_->o[1][i] : o[i * 2]; } now_ += Q * DT;
  for (Node *n = all, *x; n; n = x) { x = n->all; if ((n->kind == OSC || n->kind == BUF || n->kind == SONG) && !n->stays && (n->ended || (n->stopped && n->t1 < now_))) { away(n); x = all; } }
}
static void plan(Par *p, Ev e) { if (!p->n && e.kind != SET) { Ev f = {now_, p->base, 0, SET}; plan(p, f); } if (p->n == p->cap) { p->cap = p->cap ? p->cap * 2 : 4; p->e = realloc(p->e, (size_t)p->cap * sizeof *p->e); if (!p->e) abort(); } int i = p->n++; while (i > p->at + 1 && i > 0 && p->e[i - 1].t > e.t) { p->e[i] = p->e[i - 1]; i--; } p->e[i] = e; if (p->n == 1) { p->at = -1; p->v = p->base; } }
static void order(const double *w, int n) {
  for (const double *p = w, *end = w + n; p < end;) { int op = (int)*p++; static const uint8_t len[] = {0, 2, 2, 3, 1, 4, 6, 3, 2, 2, 2, 2, 2, 1, 3, 4, 1}; if (op < 1 || op > W_LOOSE) return; Node *a = op == W_SLEEP ? NULL : node((int)p[0]);
    if (op == W_NEW) { a = calloc(1, sizeof *a); if (!a) abort(); a->id = (int)p[0]; a->kind = (int)p[1]; a->stamp = -1; a->next = tab[a->id & 1023]; tab[a->id & 1023] = a; a->all = all; all = a; for (int i = 0; i < 5; i++) a->p[i].at = -1; static const float D[9][5] = {{1}, {440, 0}, {350, 1}, {0}, {-24, 30, 12, .003f, .25f}, {1}, {0}, {0}, {0}}; for (int i = 0; i < 5; i++) a->p[i].base = D[a->kind % 9][i]; if (a->kind == OUT) out_ = a; }
    else if (op == W_SLEEP) asleep = p[0] != 0; else if (a) switch (op) {
      case W_JOIN: case W_JOINP: { Node *b = node((int)p[1]); int k = op == W_JOINP ? (int)p[2] : -1; if (!b || a->nto == 4) break; if (k < 0) { if (b->nin == b->cin) { b->cin = b->cin ? b->cin * 2 : 2; b->in = realloc(b->in, (size_t)b->cin * sizeof *b->in); if (!b->in) abort(); } if (!b->nin && !b->nto && b->kind != OUT) b->brief = true; b->in[b->nin++] = a; } else { if (b->p[k].nin == 3) break; b->p[k].in[b->p[k].nin++] = a; } a->to[a->nto] = b; a->to_p[a->nto++] = k; break; }      // (one that is wired up behind a source, before it leads anywhere, is that one note's: it goes with it)
      case W_PART: away(a); break; case W_VALUE: { Par *q = &a->p[(int)p[1]]; if (q->n) plan(q, (Ev){fmax(p[3], now_), (float)p[2], 0, SET}); else q->base = q->v = (float)p[2]; break; } case W_EVENT: plan(&a->p[(int)p[1]], (Ev){p[4], (float)p[3], (float)p[5], (int)p[2]}); break;
      case W_START: a->started = true; a->t0 = p[1]; a->off = p[2]; break; case W_STOP: a->stopped = true; a->t1 = p[1]; break; case W_SHAPE: case W_TYPE: a->shape = (int)p[1]; break; case W_BUFFER: if (p[1] < 0) { a->snd = (int)-p[1]; break; } pthread_mutex_lock(&bmu); loose(a->b); a->b = bufs[(int)p[1] & 63]; if (a->b) atomic_fetch_add(&a->b->refs, 1); pthread_mutex_unlock(&bmu); break; case W_LOOP: a->loop = p[1] != 0; break;      // (below 0: a recording, music.c)
      case W_SONG: if (a->song && a->song != (int)p[1]) mu_drop(a->song); a->song = (int)p[1]; a->held = p[2] == 0; a->stays = p[3] != 0; if (a->stays) a->started = true; a->ended = false; break;      // which, whether it plays, and whether it is an <audio>, which another song may be put into
      case W_LOOSE: { int k = a->nto; Node *to[4]; memcpy(to, a->to, sizeof to); for (int i = 0; i < k; i++) cut(to[i], a, a->to_p[i]); a->nto = 0; for (int i = 0; i < k; i++) if (to[i]->brief && !to[i]->nin) away(to[i]); break; }
      case W_CANCEL: { Par *q = &a->p[(int)p[1]]; while (q->n && q->e[q->n - 1].t >= p[2]) q->n--; if (q->at >= q->n) q->at = q->n - 1; if (!q->n) q->base = q->v; break; } }
    p += len[op]; }
}

// ---- the thread, and what the script hands it ----
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER; static double *todo, *mine; static int ntodo, ctodo, cmine; static pthread_t th; static bool on, opened; static double clock_;
double sy_now(void) { pthread_mutex_lock(&mu); double t = clock_; pthread_mutex_unlock(&mu); return t; }
void sy_do(const double *w, int n) { if (n <= 0) return; pthread_mutex_lock(&mu); if (ntodo + n > ctodo) { int c = (ntodo + n) * 2; double *t = realloc(todo, (size_t)c * sizeof *t); if (!t) { pthread_mutex_unlock(&mu); return; } todo = t; ctodo = c; } memcpy(todo + ntodo, w, (size_t)n * sizeof *w); ntodo += n; pthread_mutex_unlock(&mu); }
void sy_wave(int id, const float *d, int n, int rate) {      // below 0: a wave, by its overtones
  float *c = malloc((size_t)n * 4); if (!c) return; memcpy(c, d, (size_t)n * 4); if (id >= 0) { Buf *b = malloc(sizeof *b); if (!b) { free(c); return; } b->d = c; b->n = n; b->rate = rate; atomic_init(&b->refs, 1); pthread_mutex_lock(&bmu); loose(bufs[id & 63]); bufs[id & 63] = b; pthread_mutex_unlock(&bmu); return; }
  pthread_mutex_lock(&mu); Wave *w = &waves[4 + (-id - 1) % 12]; w->n = n / 2 > 64 ? 64 : n / 2; memcpy(w->re, c, (size_t)w->n * 4); memcpy(w->im, c + n / 2, (size_t)w->n * 4); free(c); pthread_mutex_unlock(&mu);
}
void sy_render(int16_t *lr, int frames) {
  int n; pthread_mutex_lock(&mu); n = ntodo; double *t = todo; todo = mine; mine = t; int c = ctodo; ctodo = cmine; cmine = c; ntodo = 0; pthread_mutex_unlock(&mu); if (n) order(mine, n);
  float o[Q * 2]; for (int i = 0; i < frames; i += Q) { if (asleep) memset(o, 0, sizeof o); else quantum(o); for (int j = 0; j < Q * 2; j++) { float v = o[j]; v = v > 1 ? 1 : v < -1 ? -1 : v; lr[i * 2 + j] = (int16_t)lrintf(v * 32767); } }
  pthread_mutex_lock(&mu); clock_ = now_ + 2. * FRAG * DT; pthread_mutex_unlock(&mu);      // (what is asked for in the meantime is still in time)
}
static void quiet(const char *f, int l, const char *fn, int e, const char *fmt, ...) { (void)f; (void)l; (void)fn; (void)e; (void)fmt; }
static void *play(void *u) {
  (void)u; snd_pcm_t *p = NULL; static int16_t o[FRAG * 2]; struct sched_param sp = {.sched_priority = 5}; pthread_setschedparam(pthread_self(), SCHED_RR, &sp); int said = 1;      // (a song that stutters is worse than a frame that comes late)
  while (on) { if (!p) { int e = snd_pcm_open(&p, "default", SND_PCM_STREAM_PLAYBACK, 0); if (e >= 0) e = snd_pcm_set_params(p, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED, 2, SY_RATE, 1, 50000); if (e < 0) { if (said != e) vlog("no sound device: %s", snd_strerror(e)); said = e; if (p) snd_pcm_close(p); p = NULL; for (int i = 0; i < 8 && on; i++) { sy_render(o, FRAG); usleep(FRAG * 1000000ll / SY_RATE); } continue; } if (said) vlog("sound is on"); said = 0; }      // (its clock goes on without one: the songs are where they would be)
    sy_render(o, FRAG); snd_pcm_sframes_t r = snd_pcm_writei(p, o, FRAG); if (r < 0 && snd_pcm_recover(p, (int)r, 1) < 0) { snd_pcm_close(p); p = NULL; } }
  if (p) { snd_pcm_drop(p); snd_pcm_close(p); } return NULL;
}
bool sy_open(bool device) { clock_ = 2. * FRAG * DT; if (!device) return true; snd_lib_error_set_handler(quiet); on = true; opened = !pthread_create(&th, NULL, play, NULL); return opened; }
void sy_close(void) { if (opened) { on = false; pthread_join(th, NULL); opened = false; } }
