/* Tux Football for the Velscour Vesper: the original's footballers, pitch, sounds and the feel of its ball, by Jason Wood and Christoph Brill; the engine is our own (match.h plays the match, this file shows it and holds the pages).
   GPL 2 or later, as the original. */
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_mixer.h>
#include <SDL_ttf.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <algorithm>
#include <string>
#include <vector>
using std::max; using std::min; using std::string; using std::swap; using std::vector;
#include "../stage/stage.h"
#include "art.h"
#include "match.h"
static Sheet sheet, grass, crowd; static const double WIDE = 940;       // so much of the land is as wide as the screen
struct Team { const char *name, *tag; int shirt, shorts, socks, shirt2, shorts2, stars, form; };
static const Team TEAM[] = {
  {"Argentina", "ARG", 0x8cc4f0, 0x20242c, 0xf0f0f0, 0x2a2a66, 0x2a2a66, 5, 1}, {"Australia", "AUS", 0xf4c020, 0x14603c, 0xf4c020, 0x204058, 0x204058, 2, 0}, {"Belgium", "BEL", 0xc81c28, 0x181818, 0xc81c28, 0xf0e8d0, 0xf0e8d0, 4, 4}, {"Brazil", "BRA", 0xf8d820, 0x2050b0, 0xf4f4f4, 0x2458c0, 0xf4f4f4, 5, 1},
  {"Cameroon", "CMR", 0x14803c, 0xc82028, 0xf0c820, 0xf4f4f4, 0xf4f4f4, 2, 0}, {"Canada", "CAN", 0xd42028, 0xd42028, 0xd42028, 0xf4f4f4, 0xf4f4f4, 2, 0}, {"Croatia", "CRO", 0xf0f0f0, 0xf0f0f0, 0x2c50a8, 0x203058, 0x203058, 4, 1}, {"Denmark", "DEN", 0xcc2430, 0xf4f4f4, 0xcc2430, 0xf4f4f4, 0xcc2430, 3, 2},
  {"Egypt", "EGY", 0xc41c24, 0xf4f4f4, 0x202020, 0xf4f4f4, 0x202020, 2, 0}, {"England", "ENG", 0xf6f6f6, 0x202c58, 0xf6f6f6, 0xcc2028, 0xf6f6f6, 4, 0}, {"France", "FRA", 0x2444a0, 0xf4f4f4, 0xc8242c, 0xf4f4f4, 0x2444a0, 5, 1}, {"Germany", "GER", 0xf6f6f6, 0x1c1c1c, 0xf6f6f6, 0x1c6848, 0xf4f4f4, 4, 2},
  {"Ghana", "GHA", 0xf4f4f4, 0xf4f4f4, 0xf4f4f4, 0xe8b820, 0x14703c, 2, 1}, {"Italy", "ITA", 0x2868c8, 0xf4f4f4, 0x2868c8, 0xf4f4f4, 0x2868c8, 4, 3}, {"Japan", "JPN", 0x243c98, 0x243c98, 0x243c98, 0xf4f4f4, 0xf4f4f4, 3, 0}, {"Mexico", "MEX", 0x186c44, 0xf4f4f4, 0xb82028, 0xf0ecdc, 0xb82028, 3, 3},
  {"Morocco", "MAR", 0xb82028, 0x186c40, 0xb82028, 0xf4f4f4, 0xf4f4f4, 4, 1}, {"Netherlands", "NED", 0xf47820, 0xf4f4f4, 0xf47820, 0x28407c, 0x28407c, 4, 1}, {"Nigeria", "NGA", 0x20a050, 0xf4f4f4, 0x20a050, 0xf4f4f4, 0x20a050, 3, 5}, {"Norway", "NOR", 0xcc2028, 0xf4f4f4, 0x24305c, 0xf4f4f4, 0x24305c, 3, 1},
  {"Poland", "POL", 0xf4f4f4, 0xd02030, 0xf4f4f4, 0xd02030, 0xf4f4f4, 2, 0}, {"Portugal", "POR", 0xb01c28, 0x186040, 0xb01c28, 0xf4f4f4, 0xf4f4f4, 5, 1}, {"Senegal", "SEN", 0xf4f4f4, 0xf4f4f4, 0xf4f4f4, 0x188048, 0x188048, 3, 1}, {"South Korea", "KOR", 0xd82c38, 0x202020, 0xd82c38, 0xf4f4f4, 0xf4f4f4, 2, 0},
  {"Spain", "ESP", 0xc42028, 0x283c80, 0x283c80, 0xf0e8b8, 0xf0e8b8, 5, 1}, {"Sweden", "SWE", 0xf4d020, 0x2458a8, 0xf4d020, 0x24407c, 0x24407c, 2, 0}, {"Switzerland", "SUI", 0xd42028, 0xf4f4f4, 0xd42028, 0xf4f4f4, 0xd42028, 3, 4}, {"Uruguay", "URU", 0x70b8e8, 0x202020, 0x202020, 0xf4f4f4, 0xf4f4f4, 4, 0}, {"USA", "USA", 0xf4f4f4, 0x24386c, 0xf4f4f4, 0x24386c, 0x24386c, 3, 1}, {"Wales", "WAL", 0xc42430, 0xc42430, 0xc42430, 0xf0ecd8, 0x1c5c40, 2, 3}};
enum { TEAMS = sizeof TEAM / sizeof *TEAM, CUP = 16 };
static struct { int music = 7, sound = 8, length = 1, strength = 1, fouls = 1, replay = 1; } set_to; static const int MINUTES[] = {3, 5, 8, 12};
static const Ink HUE[4] = {{.35f, .95f, .4f}, {1, .4f, .35f}, {.4f, .65f, 1}, {1, .85f, .25f}}; static const Ink PANEL = {.05f, .1f, .08f, .86f}, PANEL2 = {.08f, .17f, .12f, .86f}, ROW = {.1f, .42f, .2f, 1}, ROW2 = {.08f, .3f, .15f, 1};
static Ink ink(int c, float k = 1, float a = 1) { return {(c >> 16) / 255.f * k, (c >> 8 & 255) / 255.f * k, (c & 255) / 255.f * k, a}; }
enum Page { TITLE, OPTIONS, HELP, WHO, TEAMS_, TIES, PLAY }; static Page page = TITLE; static bool halted, cup_match, demo; static int row, pick, choice[2] = {9, 3}; static Uint32 since; static double left_over, alpha_;
static Seat seats_[4]; static int side_of[4] = {0, -1, -1, -1};      // who plays for whom: 0, 1, or -1 not at all
static void noise(int n, double, double loud_) { if (demo && n != N_KICK && n != N_BOUNCE) return; snd(n, -1, 0, (demo ? .25 : 1) * loud_); }

// ---- the match as it was: each step is kept for six seconds, to be seen again ----
struct Look { short x, y, z; unsigned char dir, clip, frame, act; }; struct Moment { Look m[22]; short bx, by, bz; float turn; }; static vector<Moment> film(620); static int reel; static bool again; static double again_at, again_to; static string sign; static int sign_t;
static Look of(const Man &m, double k) {
  Look l = {(short)lrint((m.px + (m.x - m.px) * k) * 8), (short)lrint((m.py + (m.y - m.py) * k) * 8), (short)lrint((m.pz + (m.z - m.pz) * k) * 8), (unsigned char)m.dir, 2, 0, (unsigned char)m.act};
  switch (m.act) { case RUNS: l.clip = 0; l.frame = (unsigned char)((int)m.t % 20); break; case WALKS: l.clip = 1; l.frame = (unsigned char)((int)m.t % 10); break; case SLIDES: l.clip = 3; l.frame = (unsigned char)(m.busy < 24 ? max(0, m.busy / 2) : min(12, (int)m.t / 3)); break; case LIES: l.clip = 3; l.frame = (unsigned char)(m.busy < 24 ? max(0, m.busy / 2) : min(12, 5 + (int)m.t / 3)); break; case JUMPS: l.clip = 4; l.frame = (unsigned char)(m.busy < 18 ? max(0, m.busy / 2) : min(7, (int)m.t / 5)); break; case DIVES: l.clip = 4; l.frame = (unsigned char)(m.busy < 20 ? max(0, m.busy / 2) : min(9, 2 + (int)m.t / 3)); break; } return l;
}
static Moment now_(double k) { Moment f; for (int i = 0; i < 22; i++) f.m[i] = of(man[i], k); f.bx = (short)lrint((ball.px + (ball.x - ball.px) * k) * 8); f.by = (short)lrint((ball.py + (ball.y - ball.py) * k) * 8); f.bz = (short)lrint((ball.pz + (ball.z - ball.pz) * k) * 8); f.turn = (float)ball.turn; return f; }

// ---- the pitch ----
static double cam_x = CX, cam_y = CY, cam_k = 1;
static void tiles(Sheet &s, double size, double x0, double y0, double x1, double y1, Ink c) {      // laid over a stretch of land; the edges on whole dots, so that no seam shows
  use(s); double w = size, h = size * s.h / s.w; auto R_ = [](double v, float o) { return (roundf(o + (float)v * eye.k) - o) / eye.k; }; double vx0 = -eye.x / eye.k, vy0 = -eye.y / eye.k, vx1 = vx0 + W * Z / eye.k, vy1 = vy0 + H * Z / eye.k;
  for (int j = (int)floor(max(y0, vy0) / h); j * h < min(y1, vy1); j++) for (int i = (int)floor(max(x0, vx0) / w); i * w < min(x1, vx1); i++) {
    double a = max(x0, i * w), b = max(y0, j * h), e = min(x1, (i + 1) * w), f = min(y1, (j + 1) * h); if (a >= e || b >= f) continue; float u0 = (float)(a / w - i), v0 = (float)(b / h - j), u1 = (float)(e / w - i), v1 = (float)(f / h - j), X0 = (float)R_(a, eye.x), Y0 = (float)R_(b, eye.y), X1 = (float)R_(e, eye.x), Y1 = (float)R_(f, eye.y);
    vert.push_back(at(X0, Y0, u0, v0, c)); vert.push_back(at(X1, Y0, u1, v0, c)); vert.push_back(at(X0, Y1, u0, v1, c)); vert.push_back(at(X1, Y1, u1, v1, c)); corners();
  }
}
static const Ink CHALK = {.95f, 1, .95f, .82f};
static void chalk(double x, double y, double u, double v) { box(min(x, u) - 3.5, min(y, v) - 3.5, fabs(u - x) + 7, fabs(v - y) + 7, CHALK, CHALK); }
static void arc(double x, double y, double r, double a0, double a1) { int n = max((int)ceil(fabs(a1 - a0) * 3), (int)(fabs(a1 - a0) * r / 26)); for (int i = 0; i < n; i++) { double a = a0 + (a1 - a0) * i / n, b = a0 + (a1 - a0) * (i + 1) / n, q = r + 3.5, p = r - 3.5; four(x + cos(a) * q, y + sin(a) * q, x + cos(b) * q, y + sin(b) * q, x + cos(a) * p, y + sin(a) * p, x + cos(b) * p, y + sin(b) * p, CHALK, CHALK); } }
static void pitch() {
  static const double M = 128, D = 330; const Ink stand = {.62f, .62f, .66f, 1}; double bob = sin(now * .006) * (state == NET && !outs ? 4 : 0);
  tiles(crowd, 512, LE - M - D, TO - M - D, RI + M + D, TO - M - 40 + bob, stand); tiles(crowd, 512, LE - M - D, BO + M + 40 + bob, RI + M + D, BO + M + D, stand); tiles(crowd, 512, LE - M - D, TO - M - 40, LE - M - 12, BO + M + 40, stand); tiles(crowd, 512, RI + M + 12, TO - M - 40, RI + M + D, BO + M + 40, stand);
  tiles(grass, 400, LE - M, TO - M, RI + M, BO + M, {.86f, .92f, .86f, 1}); tiles(grass, 400, LE, TO, RI, BO, {1.f, 1.f, 1.f, 1});
  for (int i = 0; i < 16; i += 2) { double h = (BO - TO) / 16; box(LE, TO + i * h, RI - LE, h, {0, .12f, 0, .1f}, {0, .12f, 0, .1f}); }
  chalk(LE, TO, RI, TO); chalk(LE, BO, RI, BO); chalk(LE, TO, LE, BO); chalk(RI, TO, RI, BO); chalk(LE, CY, RI, CY); arc(CX, CY, CIRCLE, 0, 2 * PI); arc(CX, CY, 5, 0, 2 * PI);
  for (int s : {0, 1}) { double g = s ? BO : TO, d = s ? -1 : 1, q = acos((AREA_D - SPOT) / CIRCLE), a = s ? -PI / 2 : PI / 2; chalk(CX - AREA_W, g, CX - AREA_W, g + d * AREA_D); chalk(CX + AREA_W, g, CX + AREA_W, g + d * AREA_D); chalk(CX - AREA_W, g + d * AREA_D, CX + AREA_W, g + d * AREA_D); chalk(CX - SIX_W, g, CX - SIX_W, g + d * SIX_D); chalk(CX + SIX_W, g, CX + SIX_W, g + d * SIX_D); chalk(CX - SIX_W, g + d * SIX_D, CX + SIX_W, g + d * SIX_D); arc(CX, g + d * SPOT, 5, 0, 2 * PI); arc(CX, g + d * SPOT, CIRCLE, a - q, a + q); arc(LE, g, 40, s ? -PI / 2 : 0, s ? 0 : PI / 2); arc(RI, g, 40, s ? PI : PI / 2, s ? PI * 1.5 : PI); }
  for (int s : {0, 1}) { double y = s ? BO + M : TO - M - 40; for (int i = 0; i < 9; i++) { double w = (RI - LE + 2 * M + 24) / 9, x = LE - M - 12 + i * w; static const int B_[] = {0x1c4c9c, 0xc83028, 0x20242c, 0x187848, 0xe0a020}; Ink c = ink(B_[(i + s) % 5], s ? .45f : 1); box(x, y, w - 4, 40, c, c); if (!s) box(x + 10, y + 5, w - 24, 2, {1, 1, 1, .25f}, {1, 1, 1, .25f}); } }      // boards: those at the far end are seen from the front
  for (int s : {0, 1}) { double x = s ? RI + M : LE - M - 12; box(x, TO - M - 40, 12, BO - TO + 2 * M + 80, {.12f, .14f, .2f, 1}, {.3f, .34f, .42f, 1}); }
}
static const char *const BOARD[] = {"VELSCOUR VESPER", "TUX FOOTBALL", "FREE SOFTWARE", "PLAY FAIR", "TUX FOOTBALL", "VELSCOUR VESPER", "PLAY FAIR", "FREE SOFTWARE", "TUX FOOTBALL"};
static int kit(int t, int part) { const Team &a = TEAM[side[t].nation]; return part == 0 ? (side[t].kit ? a.shirt2 : a.shirt) : part == 1 ? (side[t].kit ? a.shorts2 : a.shorts) : side[t].kit ? a.shirt2 : a.socks; }
static const int SKINS[] = {0xffd8b8, 0xe6b48c, 0xa87450, 0x704a34}, HAIRS[] = {0x2a221e, 0x5c4028, 0xc8a050, 0x8a4a24, 0x9a8a78}, GOALIE[] = {0xe8e030, 0x30c878, 0xf08030, 0x9050c0};
static void body(double x, double y, int dir, int clip, int frame, int shirt, int shorts, int socks, int skin, int hair, double scale = 1) {
  const short *p = MAN[CLIP[clip].at + dir * CLIP[clip].n + frame]; Ink c[] = {ink(socks), ink(shorts), ink(0xf0d020), ink(shirt), ink(skin), ink(hair)}; for (int i = 0; i < 6; i++) put(sheet, ART[p[i]], x, y, 0, scale, c[i]);
}
static int goalie(int t) { int a = kit(t, 0), b = kit(1 - t, 0), best = 0; double d = -1; for (int c : GOALIE) { auto far = [&](int q) { return abs((c >> 16) - (q >> 16)) + abs((c >> 8 & 255) - (q >> 8 & 255)) + abs((c & 255) - (q & 255)); }; double e = min(far(a), far(b)); if (e > d) d = e, best = c; } return t && best == GOALIE[0] ? best : best; }
static void looks_at(const Moment &f, bool live) {
  pitch(); auto p = [](short v) { return v / 8.; }; double bx = p(f.bx), by = p(f.by), bz = p(f.bz);
  for (auto &m : f.m) put(sheet, ART[MAN[CLIP[m.clip].at + m.dir * CLIP[m.clip].n + m.frame][6]], p(m.x) + p(m.z) * .5, p(m.y) - p(m.z) * .35, 0, 2, {1, 1, 1, .9f});
  put(sheet, ART[BALLSHADOW], bx + 3 + bz * .3, by - bz * .12, 0, 1, {1, 1, 1, .9f});
  if (live) for (auto &s : seat) { const Look &m = f.m[s.man]; Ink c = HUE[s.pad]; c.a = .8f; arc(p(m.x), p(m.y) + 1, 15, 0, 2 * PI); Ink d = c; d.a = .35f; ring(p(m.x), p(m.y) + 1, 15, 5, c); if (owner == s.man && !hands) { int j = mate(s.man, hypot(s.x, s.y) > .3 ? s.x : DX[man[s.man].dir], hypot(s.x, s.y) > .3 ? s.y : DY[man[s.man].dir], PASS); if (j >= 0) ring(p(f.m[j].x), p(f.m[j].y) + 1, 13, 2.5, d); } }
  int order[24]; for (int i = 0; i < 22; i++) order[i] = i; auto key = [&](int i) { return i < 22 ? p(f.m[i].y) : by + .5; }; order[22] = 22; std::sort(order, order + 23, [&](int a, int b) { return key(a) < key(b); }); bool net = false; int far_gk[2] = {goalie(0), goalie(1)};
  auto post = [&](double y) { if (!net && y > TO) { put(sheet, ART[GOAL_TOP], CX, TO); net = true; } }; bool low = false;
  for (int q = 0; q < 23; q++) {
    int i = order[q]; double y = key(i); post(y); if (!low && y > BO + 40) { put(sheet, ART[GOAL_BOTTOM], CX, BO); low = true; }
    if (i == 22) { double s = 1 + bz * .0022; put(sheet, ART[BALL], bx, by - 4 - bz, f.turn, s); continue; }
    const Look &m = f.m[i]; const Man &w = man[i]; int t = i / 11; bool gk = keeper(i); body(p(m.x), p(m.y) - p(m.z), m.dir, m.clip, m.frame, gk ? far_gk[t] : kit(t, 0), gk ? 0x202428 : kit(t, 1), gk ? far_gk[t] : kit(t, 2), SKINS[w.skin], HAIRS[w.hair]);
  }
  post(1e9); if (!low) put(sheet, ART[GOAL_BOTTOM], CX, BO);
  if (live) {
    for (auto &s : seat) { const Look &m = f.m[s.man]; double x = p(m.x), y = p(m.y) - p(m.z) - 62 + sin(now * .008) * 2; Ink c = HUE[s.pad]; four(x - 9, y - 8, x + 9, y - 8, x, y + 6, x, y + 6, c, c); if (s.charge) { double k = s.charge / 60.; Ink r = {1, (float)(1 - k), .1f, 1}; box(x - 21, y - 21, 42, 7, {0, 0, 0, .6f}, {0, 0, 0, .6f}); box(x - 20, y - 20, 40 * k, 5, {1, .9f, .2f, 1}, r); } if (state == DEAD && set_ && taker == s.man) { double l = hypot(s.x, s.y), u = l > .3 ? s.x / l : DX[man[taker].dir], v = l > .3 ? s.y / l : DY[man[taker].dir]; for (int k = 0; k < 4; k++) { double r = 34 + k * 20 + fmod(now * .03, 20); Ink a = c; a.a = (float)(1 - r / 130); ring(bx + u * r, by + v * r, 3, 4, a); } } }
    if (bz > 70 && owner < 0) for (auto &w : path_) if (w.t < 1000) { Ink c = {1, 1, 1, .5f}; ring(w.x, w.y, 11 + 3 * sin(now * .012), 2.5, c); break; }
  }
}
static void where(double k, double cx, double cy) { double z = W * Z / WIDE * k, hw = W * Z / z / 2, hh = H * Z / z / 2; cx = hold(cx, LE - 250 + hw, RI + 250 - hw); cy = hold(cy, TO - 250 + hh, BO + 250 - hh); eye.k = (float)z; eye.x = roundf((float)(W * Z / 2 - cx * z)); eye.y = roundf((float)(H * Z / 2 - cy * z)); }
static void words_on_boards() { Eye e = eye; for (int i = 0; i < 9; i++) { double w = (RI - LE + 280) / 9, x = LE - 140 + (i + .5) * w - 2, y = TO - 168; float sx = (e.x + (float)x * e.k) / Z, sy = (e.y + (float)y * e.k) / Z; if (sy > -30 && sy < H && sx > -120 && sx < W + 120) words(BOARD[i], sx, sy + 7, 1, 1); } }
static void follow(double ms) {      // the eye: it runs ahead of the ball, and never jumps
  double u = ball.x, v = ball.y; if (state == DEAD) u = dx_ + (CX - dx_) * .12, v = dy_ + (kind == GOALKICK || kind == KICKOFF || kind == PENALTY ? 0 : (dy_ < CY ? 60 : -60)); else if (state == NET && scorer >= 0) u = man[scorer].x, v = man[scorer].y; else { u += hold(ball.vx * 26, -190, 190); v += hold(ball.vy * 26, -150, 150); if (owner >= 0) v += att(man[owner].team) * 70; } if (outs) u = CX, v = TO + 200;
  double k = 1 - exp(-ms / (state == LIVE ? 260 : 420)); cam_x += (u - cam_x) * k; cam_y += (v - cam_y) * k; double z = outs ? 1.18 : 1; cam_k += (z - cam_k) * (1 - exp(-ms / 600)); where(cam_k, cam_x, cam_y);
}
#include "pages.h"

int main(int, char **) {
  static const char *const WAV[] = {"kick.wav", "bounce.wav", "refwhistleshort.wav", "refwhistletwice.wav", "refwhistleend.wav", "crowdcheer.wav", "crowdboo.wav", "crowdooh.wav", "select_beep.wav", "increment_beep.wav"}; static const int SIZE[] = {12, 15, 21, 32};
  if (!curtain_up("Tux Football", ".tuxfootball")) return 1; faces("art/letters.ttf", SIZE);
  if (!picture("art/sheet.png", sheet, true) || !picture("art/grass.png", grass, false) || !picture("art/crowd.png", crowd, false)) return 1; plain_is(sheet, ART[WHITE_]); cur = &sheet;
  sounds(WAV, NOISES); load(); vol_music = set_to.music; vol_sound = set_to.sound; loud(); title(0);
  play(tick, draw); save(); curtain_down(); return 0;
}
