// The living backgrounds. Vesperwrithe's own skies (tools/make_backgrounds.py), each a night with its layers far to near: they are
// drawn at the game's own size, 360 rows, pixel on pixel, and laid over the screen enlarged; what is near slides further than what
// is far as one goes from tile to tile. One is no picture but a black sun, forty-two more are reckoned as they stand (skies.c); one shows the game that is in hand.
#include "ui.h"
#include "skies.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
enum { EMBERS = 1, FLIES = 2, STORM = 4, SNOW = 8, LEAVES = 16, PETALS = 32 };
typedef struct { const char *f; char k; float y, p, drift, dx; } L;   // k: n the night, m a moon (dx: across the view, y: down it), t tiled from side to side, s standing in one place (dx), a the northern lights; y: its head above the foot of the view; p: how far it slides; drift: pixels a second
typedef struct { const char *id, *name; Col tone; unsigned air; L l[10]; } Scene;
static const Scene S[] = {
  {"castle", "Castle Velscour", 0xd0502aff, EMBERS | STORM, {{"woods_nightD", 'n', 0, 0, 0, 0}, {"woods_moonS", 'm', 60, .01f, 0, .70f}, {"ph_banks", 't', 300, .03f, -3, 0}, {"ph_velscour", 's', 352, .04f, 0, .30f}, {"ph_city", 't', 218, .07f, 0, 0}, {"ph_veil", 't', 128, .12f, -2.4f, 0}, {"ph_crag", 't', 196, .20f, 0, 0}}},
  {"road", "The Vesper Road", 0xb8505aff, STORM, {{"woods_nightD", 'n', 0, 0, 0, 0}, {"woods_moonS", 'm', 60, .01f, 0, .74f}, {"ph_banks", 't', 330, .03f, -3, 0}, {"ph_vesper", 's', 394, .06f, 0, .5f}, {"ph_vveil", 't', 166, .10f, -2.4f, 0}, {"ph_crag", 't', 170, .20f, 0, -262}, {"ph_vveil", 't', 74, .28f, -4, 330}}},
  {"phobos", "Phobos Burning", 0xe8702aff, EMBERS, {{"woods_nightD", 'n', 0, 0, 0, 0}, {"woods_moonS", 'm', 58, .01f, 0, .62f}, {"ph_banks", 't', 300, .03f, -3, 0}, {"ph_city", 't', 300, .07f, 0, 0}, {"woods_mist6", 't', 150, .12f, -3, 0}, {"ph_across", 't', 206, .20f, 0, 0}, {"woods_mist6", 't', 96, .28f, -4.8f, 400}}},
  {"willow", "The Hanging Willow", 0x3a90b8ff, FLIES, {{"woods_nightA", 'n', 0, 0, 0, 0}, {"woods_moonL", 'm', 48, .01f, 0, .62f}, {"woods_s3far", 't', 360, .06f, 0, 0}, {"woods_mist3", 't', 148, .12f, -3, 0}, {"woods_s3mid", 't', 360, .18f, 0, 0}, {"woods_mist3", 't', 124, .24f, -4.8f, 420}, {"woods_s3near", 't', 360, .34f, 0, 0}}},
  {"oak", "The Old Oak", 0x5aa07aff, FLIES | LEAVES, {{"woods_nightE", 'n', 0, 0, 0, 0}, {"woods_moonV", 'm', 64, .01f, 0, .6f}, {"woods_s5far", 't', 360, .06f, 0, 0}, {"woods_mist5", 't', 160, .12f, -3, 0}, {"woods_s5mid", 't', 360, .18f, 0, 0}, {"woods_mist5", 't', 138, .24f, -3.6f, 420}, {"woods_s5near", 't', 360, .34f, 0, 0}}},
  {"bellmourn", "Bellmourn", 0x5a78d8ff, 0, {{"woods_nightA", 'n', 0, 0, 0, 0}, {"woods_moon", 'm', 66, .01f, 0, .78f}, {"woods_drift", 't', 232, .03f, -1.8f, 0}, {"bm_minster", 's', 322, .10f, 0, .42f}, {"bm_hill", 't', 226, .14f, 0, -152}, {"woods_mist1", 't', 150, .20f, -3, 0}, {"bm_roofs", 't', 150, .32f, 0, 0}}},
  {"dawn", "Bellmourn at Dawn", 0xf09a6aff, 0, {{"dawn_night", 'n', 0, 0, 0, 0}, {"dawn_clouds", 't', 356, .03f, 2.4f, 0}, {"dawn_minster", 's', 322, .10f, 0, .42f}, {"dawn_hill", 't', 226, .14f, 0, -152}, {"dawn_mist", 't', 146, .20f, -3, 0}, {"dawn_roofs", 't', 150, .32f, 0, 0}}},
  {"cloister", "The Marble Cloister", 0xc8883aff, PETALS, {{"woods_nightA", 'n', 0, 0, 0, 0}, {"woods_moon", 'm', 66, .01f, 0, .66f}, {"cg_drift", 't', 330, .03f, -1.8f, 0}, {"cs_wards", 't', 330, .06f, 0, 300}, {"woods_mist1", 't', 168, .12f, -3, 0}, {"cg_range", 't', 270, .18f, 0, 0}, {"woods_mist1", 't', 112, .26f, -4.8f, 420}, {"cg_garth", 't', 140, .34f, 0, 0}}},
  {"lights", "Northern Lights", 0x3ab0b0ff, SNOW, {{"woods_nightA", 'n', 0, 0, 0, 0}, {"ob_aurora", 'a', 4, .012f, 1.2f, 0}, {"woods_moonL", 'm', 84, .01f, 0, .74f}, {"ob_sea", 't', 168, .03f, 1.8f, 0}, {"ob_peaks", 't', 192, .05f, 0, 0}, {"ob_bank", 't', 116, .09f, 4.8f, 0}, {"ob_domes", 't', 150, .24f, 0, 0}}},
  {"sun", "The Black Sun", 0xd0302aff, EMBERS, {{0}}},
  {"moon", "The Blood Moon", 0xd83420ff, 0, {{0}}},
  {"eye", "The Watcher", 0xe05a1cff, 0, {{0}}},
  {"rift", "The Rift", 0x9a50f0ff, 0, {{0}}},
  {"rose", "The Rose Window", 0xd05a70ff, 0, {{0}}},
  {"silk", "The Silk of Night", 0x9a58d8ff, 0, {{0}}},
  {"drive", "Black Sun Drive", 0xf04a48ff, 0, {{0}}},
  {"forge", "The Forge Below", 0xff6a20ff, 0, {{0}}},
  {"fall", "The Long Fall", 0xe08038ff, 0, {{0}}},
  {"clock", "The Great Clock", 0xe89a40ff, 0, {{0}}},
  {"nave", "The Drowned Nave", 0x30c0b0ff, 0, {{0}}},
  {"chart", "The Star Chart", 0xd8a050ff, 0, {{0}}},
  {"wyrm", "The Storm Wyrm", 0x8098e0ff, 0, {{0}}},
  {"maelstrom", "The Maelstrom", 0x40a0c0ff, 0, {{0}}},
  {"heart", "The Heart of the Mountain", 0xe03828ff, 0, {{0}}},
  {"vigil", "The Vigil", 0xf0a040ff, 0, {{0}}},
  {"ladder", "The Galvanic Ladder", 0xa070f8ff, 0, {{0}}},
  {"toll", "The Tolling", 0xe8803aff, 0, {{0}}},
  {"frost", "The Hoarfrost", 0x80b8f0ff, 0, {{0}}},
  {"ink", "The Drowning Ink", 0xc03058ff, 0, {{0}}},
  {"plate", "The Singing Plate", 0xe0b060ff, 0, {{0}}},
  {"kaleid", "The Saint's Kaleidoscope", 0xd060a0ff, 0, {{0}}},
  {"seals", "The Vault of Seals", 0xf07828ff, 0, {{0}}},
  {"witch", "The Witchfire", 0x40e080ff, 0, {{0}}},
  {"beacon", "The Wrecker's Light", 0xe8d090ff, 0, {{0}}},
  {"organ", "The Great Organ", 0xc890f0ff, 0, {{0}}},
  {"comet", "The Harbinger", 0x70a8f0ff, 0, {{0}}},
  {"colossus", "The Pale Colossus", 0xd0b890ff, 0, {{0}}},
  {"reliquary", "The Reliquary", 0xe8a840ff, 0, {{0}}},
  {"litany", "The Falling Litany", 0xe03830ff, 0, {{0}}},
  {"harmon", "The Harmonograph", 0xe0b050ff, 0, {{0}}},
  {"murmur", "The Murmuration", 0xf08040ff, 0, {{0}}},
  {"fleet", "The Ghost Fleet", 0x50d0b0ff, 0, {{0}}},
  {"geode", "The Geode", 0xa868f0ff, 0, {{0}}},
  {"tarn", "The Weeping Tarn", 0x70a8a8ff, 0, {{0}}},
  {"labyrinth", "The Labyrinth", 0x50d0b0ff, 0, {{0}}},
  {"city", "The Sleepless City", 0xd06098ff, 0, {{0}}},
  {"thorn", "The Thorn Infinite", 0xe04050ff, 0, {{0}}},
  {"flask", "The Quickening", 0xb8c0e0ff, 0, {{0}}},
  {"henge", "The Henge", 0xe89050ff, 0, {{0}}},
  {"field", "The Whispering Field", 0x80b0a8ff, 0, {{0}}},
  {"stair", "The Endless Stair", 0xe89848ff, 0, {{0}}},
  {"ascent", "The Ascension", 0x88a8f0ff, 0, {{0}}},
  {"game", "The game in hand", 0xe8bc55ff, 0, {{0}}}};
#define NS (int)(sizeof S / sizeof *S)
Col tint_col(const float t[3], float a) { Col c = 255; for (int i = 0; i < 3; i++) c |= (Col)(fminf(1, sqrtf(t[i])) * 255) << (24 - 8 * i); return glow(c, a); }
int scenes(void) { return NS; } const char *scene_id(int i) { return S[i].id; } const char *scene_name(int i) { return S[i].name; }
int scene_find(const char *id) { for (int i = 0; i < NS; i++) if (!strcmp(S[i].id, id)) return i; return 0; }
static int now_ = -1; static Tex tx[10], hero; static char hero_of[400]; static float mixed = 1, camx, camy, tocam[2], tone_[3] = {.4f, .1f, .08f}; static float flash_at = 9, flash; static bool pending; static int want = -1; static Game *want_g; static char want_hero[400];
static char *pathof(const char *f, char *o, size_t n) { return fmts(o, n, "%s/backgrounds/%s.png", dir_share(), f); }
static const char *hero_path(Game *g) { return g ? *g->hero ? g->hero : g->cover : ""; }
void scene_set(int i, Game *g) {                         // what the background is to be; its pictures are fetched first, then it comes up over the old one
  const char *h = i == NS - 1 ? hero_path(g) : ""; if (i == want && !strcmp(h, want_hero)) return; want = i; want_g = g; snprintf(want_hero, sizeof want_hero, "%s", h); pending = true; char p[400]; if (S[i].l[0].f) { if (i != now_) for (int k = 0; k < 10 && S[i].l[k].f; k++) tex_ahead(pathof(S[i].l[k].f, p, sizeof p), 2048); } else if (*h) tex_ahead(h, 2048); moving = true;
}
bool scene_ready(void) { if (!pending) return true; char p[400]; if (S[want].l[0].f) { for (int k = 0; k < 10 && S[want].l[k].f; k++) if (tex_waiting(pathof(S[want].l[k].f, p, sizeof p))) return false; } else if (*want_hero && tex_waiting(want_hero)) return false; return true; }
static void turn_to(void) {
  char p[400]; bool first = now_ < 0; if (!first) back_keep(); if (want != now_) for (int k = 0; k < 10; k++) tex_free(&tx[k]); if (hero.id && strcmp(hero_of, want_hero)) { tex_free(&hero); *hero_of = 0; }
  if (S[want].l[0].f) { if (want != now_) for (int k = 0; k < 10 && S[want].l[k].f; k++) tx[k] = tex_dots(pathof(S[want].l[k].f, p, sizeof p)); } else if (*want_hero && !hero.id) { hero = strstr(want_hero, "-dots.") ? tex_dots(want_hero) : tex_load_full(want_hero); snprintf(hero_of, sizeof hero_of, "%s", want_hero); }
  now_ = want; pending = false; mixed = first ? 1 : 0;
}
bool scene_warm(void) { if (pending && scene_ready()) turn_to(); return !pending; }
void scene_cam(float x, float y) { tocam[0] = x; tocam[1] = y; }
Col scene_tone(float a) { Col c = 1; for (int i = 0; i < 3; i++) c |= (Col)(fminf(1, tone_[i] * a) * 255) << (24 - 8 * i); return c; }      // the light that lies on things here
static float hash(int i) { float f = sinf((float)i * 127.1f) * 43758.547f; return f - floorf(f); }
static void dot(float x, float y, float w, float h, Col c) { box(floorf(x), floorf(y), w, h, 0, c); }
static void air(unsigned k, float W, float H) {          // what is in the air: a few pixels each, never more than sixty
  if (k & EMBERS) for (int i = 0; i < 26; i++) { float s = .5f + hash(i) * .9f, life = fmodf(T * .055f * s + hash(i + 40), 1), x = fmodf(hash(i + 80) * W * 1.1f + T * 5 * s + sinf(T * s + (float)i) * 7 - camx * .3f + W * 9, W), y = H - life * H * .82f, a = sinf(life * 3.14159f); float z = hash(i + 9) > .72f ? 2 : 1; dot(x, y, z, z, glow(mix(0xc03a18ff, 0xffb050ff, hash(i + 3) * (1 - life)), a * (.55f + .45f * sinf(T * 5 + (float)i * 2)))); }
  if (k & FLIES) for (int i = 0; i < 16; i++) { float x = fmodf(hash(i) * W + sinf(T * .31f + (float)i * 1.7f) * 26 + sinf(T * .83f + (float)i) * 9 - camx * .28f + W * 9, W), y = H * (.60f + .30f * hash(i + 20)) + sinf(T * .47f + (float)i * 2.3f) * 13, b = fmaxf(0, sinf(T * (.5f + hash(i + 5) * .5f) + (float)i * 2.1f)); b *= b; dot(x, y, 1, 1, glow(0xe8f0a0ff, b)); soft(floorf(x), floorf(y), 1, 1, .5f, 6, glow(0x90a838ff, b * .6f)); }
  if (k & SNOW) for (int i = 0; i < 44; i++) { float s = .5f + hash(i), x = fmodf(hash(i + 60) * W + T * 7 * s + sinf(T * .7f + (float)i) * 8 - camx * .2f * s + W * 9, W), y = fmodf(hash(i + 90) * H + T * 13 * s, H); dot(x, y, s > 1.2f ? 2 : 1, s > 1.2f ? 2 : 1, alpha(0xdcecffff, .25f + .45f * hash(i + 2))); }
  if (k & (LEAVES | PETALS)) for (int i = 0; i < 9; i++) { float s = .6f + hash(i) * .7f, x = fmodf(hash(i + 30) * W - T * 12 * s + sinf(T * 1.3f * s + (float)i) * 14 - camx * .3f + W * 90, W), y = fmodf(hash(i + 70) * H + T * 9 * s, H), f = sinf(T * 3 * s + (float)i); dot(x, y, f > .3f ? 2 : 1, f > .3f ? 1 : 2, k & PETALS ? 0xd8c8d0b0 : 0x6a8a5ac0); }
}
static void paint(float W, float H) {
  const Scene *s = &S[now_]; float t = T;
  if (!s->l[0].f && !strcmp(s->id, "sun")) { sun(W * .5f - camx * .12f, H * .37f, H * .185f, t, .92f + .08f * sinf(t * .7f), 1); for (int i = 0; i < 60; i++) { float x = hash(i) * W - camx * .05f, y = hash(i + 200) * H, b = .25f + .45f * hash(i + 7) * (.6f + .4f * sinf(t * (1 + hash(i)) + (float)i)); if (hypotf(x - W * .5f + camx * .12f, y - H * .37f) > H * .24f) box(x, y, 1, 1, .5f, glow(0xffe8d0ff, b)); } air(s->air, W, H); return; }
  if (!s->l[0].f && sky_draw(s->id, W, H, camx)) return;
  if (!s->l[0].f) { box(0, 0, W, H, 0, 0x07050cff); if (hero.id) { float z = 1.045f + .025f * sinf(t * .11f), w = W * z, h = H * z; bool wide = hero.w >= 900; pic_fill(&hero, (W - w) / 2 - camx * .10f, (H - h) / 2 + sinf(t * .07f) * 3, w, h, 0, 0xffffffff); if (!wide) box(0, 0, W, H, 0, 0x07050c80); } else sun(W * .5f, H * .37f, H * .185f, t, .9f, 1); return; }
  for (int k = 0; k < 10 && s->l[k].f; k++) { const L *l = &s->l[k]; Tex *x = &tx[k]; float w = (float)x->w, h = (float)x->h, y = l->k == 'm' ? l->y - h / 2 : l->k == 'n' ? 0 : l->k == 'a' ? l->y : H - l->y; y = roundf(y + camy * l->p); if (!x->id) continue;
    if (l->k == 'm') { pic(x, roundf(l->dx * W - w / 2 - camx * l->p), y, w, h, 0, 0xffffffff); continue; } if (l->k == 's') { pic(x, roundf(l->dx * W - w / 2 - camx * l->p), y, w, h, 0, 0xffffffff); continue; }
    float at = fmodf(l->dx - camx * l->p + t * l->drift, w); if (at > 0) at -= w;
    if (l->k == 'a') { for (float q = 0; q < W; q += 8) { float u = fmodf(q - at + w, w), b = .62f + .38f * sinf(t * .6f + q * .021f) * sinf(t * .23f - q * .013f); pic_part(x, q, y + roundf(sinf(t * .5f + q * .03f) * 5), 8, h, u / w, 0, (u + 8) / w, 1, alpha(0xffffffff, b)); } continue; }
    for (float q = roundf(at); q < W; q += w) { pic(x, q, y, w, h, 0, 0xffffffff); if (l->k == 't' && y + h < H) pic_part(x, q, y + h, w, H - y - h, 0, (h - .6f) / h, 1, (h - .4f) / h, 0xffffffff); } if (l->k == 'n' && h < H) box(0, h, W, H - h, 0, 0x283264ff);
    if (l->k == 'n') for (int i = 0; i < 14; i++) { float b = sinf(t * (1.1f + hash(i) * 2) + (float)i * 1.9f); if (b > .55f) dot(hash(i + 11) * W, hash(i + 31) * H * .42f, 1, 1, glow(0xfff4e0ff, (b - .55f) * 1.6f)); }
    if (k == 2 && s->air & STORM && flash > .01f) box(0, 0, W, H * .72f, 0, glow(0x8a7aa8ff, flash * .55f)); }
  air(s->air, W, H);
}
void scene_draw(float blur, float head, float foot, float from) {   // called first in every frame that is not over a game
  if (want < 0) scene_set(scene_find(kv_get(&set, "background", "castle")), NULL); if (pending && scene_ready()) turn_to(); if (now_ < 0) return; static float at = -1; bool still = !strcmp(kv_get(&set, "motion", "on"), "off");
  ease(&camx, tocam[0], 5.5f); ease(&camy, tocam[1], 5.5f); Col c = (now_ == NS - 1 || !strcmp(S[now_].id, "silk")) && want_g ? tint_col(want_g->tint, 1) : S[now_].tone; for (int i = 0; i < 3; i++) ease(&tone_[i], (float)(c >> (24 - 8 * i) & 255) / 255, 3); if (mixed < 1) { mixed += DT * 1.9f; moving = true; if (mixed > 1) mixed = 1; }
  if (S[now_].air & STORM) { if (T > flash_at) { flash_at = T + 7 + hash((int)T) * 14; flash = 1; } flash *= expf(-DT * (flash > .55f ? 5 : 9)); if (T > flash_at - .16f && T < flash_at - .1f) flash = .5f; }
  int rows = sky_rows(S[now_].id), full = 480; bool sun_ = !strcmp(S[now_].id, "sun"); if (rich()) { int w; win_size(&w, &full); full = full > 1080 ? 1080 : full < 480 ? 480 : full; if (rows && rows < full) rows = full; }      // a Pi 5 draws them in the screen's own rows, up to 1080
  static float fine = 1, late; if (!filming() && !getenv("VV_DEV") && T > 4 && (rows || sun_)) { late += ((moving && DT > .024f ? 1 : 0) - late) * .03f; if (late > .5f && fine > .6f) { fine *= .84f; late = 0; vlog("the sky is drawn in fewer rows: %d in a hundred", (int)(fine * 100)); } } rows = (int)((float)rows * fine);      // (a chip that cannot keep up is given less to do)
  if ((moving && ((!rows && !sun_) || T - at > .028f)) || (!still && T - at > .030f) || at < 0) { at = T; bool dots = S[now_].l[0].f != NULL; float H = 360, W = back_begin(dots ? 360 : rows ? rows : now_ == NS - 1 ? 720 : (int)((float)full * fine), H, dots); paint(W, H); if (mixed < 1) { float e = mixed * mixed * (3 - 2 * mixed); back_old(1 - e); } back_end(); }
  back_lay(blur, head, foot, from, 0x06040cff);
}
