// Aces of the Hollow: cards, fights and the road. See rules.h: every sum here is done in the order the game does it, so that the two never part.
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#define ACES_DATA
#include "rules.h"
double js_round(double x) { double f = floor(x); return x - f >= .5 ? f + 1 : f; }
static inline int imin(int a, int b) { return a < b ? a : b; }
static inline int imax(int a, int b) { return a > b ? a : b; }
double rnd(Rng *r) { r->a += 0x6D2B79F5u; uint32_t t = r->a; t = (t ^ (t >> 15)) * (t | 1); t ^= t + (t ^ (t >> 7)) * (t | 61); return (double)(t ^ (t >> 14)) / 4294967296.; }
int rnd_n(Rng *r, int n) { return (int)floor(rnd(r) * n); }
#define SHUFFLE(R, a, n, T) do { for (int i_ = (n) - 1; i_ > 0; i_--) { int j_ = rnd_n(R, i_ + 1); T t_ = (a)[i_]; (a)[i_] = (a)[j_]; (a)[j_] = t_; } } while (0)

// ---- cards ----
int card_uid = 1;
static Card hollow(bool little, bool fleeting) { return (Card){.id = card_uid++, .r = 0, .s = -1, .w = 1, .little = little, .fleeting = fleeting}; }
static Card conjure(void) { return hollow(!(card_uid % 2), true); }
static Read as_read(int rank, const int *suits) { Read e = {.rank = rank, .mult = HANDS[rank].mult}; memcpy(e.suits, suits, sizeof e.suits); return e; }
/** Five cards read as a hand. A Hollow card takes the rank that serves best and the line's commonest suit. */
Read read_cards(const Card *c) {
  int suits[4] = {0}, cnt[15] = {0}, nw = 0, top = 0, a = 0, b = 0, distinct = 0, lo = 15, hi = 0;
  for (int i = 0; i < 5; i++) { if (c[i].w) nw++; else { suits[c[i].s]++; cnt[c[i].r]++; } }
  for (int s = 1; s < 4; s++) if (suits[s] > suits[top]) top = s;
  suits[top] += nw; bool flush = suits[top] == 5;
  for (int r = 2; r < 15; r++) if (cnt[r]) { distinct++; if (r < lo) lo = r; hi = r; if (cnt[r] > a) { b = a; a = cnt[r]; } else if (cnt[r] > b) b = cnt[r]; }
  bool apart = a <= 1, wheel = apart && cnt[14], run = apart && hi - lo <= 4, royal = apart && lo >= 10;                      // apart: no rank twice, so the Hollow cards may fill the gaps
  if (wheel) for (int r = 6; r < 14; r++) if (cnt[r]) wheel = false;
  if (flush && royal) return as_read(H_ROYAL, suits);
  if (a + nw == 5) return as_read(H_FIVE, suits);
  if (flush && (run || wheel)) return as_read(H_SFLUSH, suits);
  if (a + nw == 4) return as_read(H_FOUR, suits);
  if (distinct == 2) return as_read(H_FULL, suits);
  if (flush) return as_read(H_FLUSH, suits);
  if (run || wheel) return as_read(H_STRAIGHT, suits);
  if (a + nw == 3) return as_read(H_THREE, suits);
  if (a == 2 && b == 2) return as_read(H_TWOPAIR, suits);
  return as_read(a + nw == 2 ? H_PAIR : H_NONE, suits);
}

// ---- the Slab ----
const int8_t LINES[12][5] = {{0, 1, 2, 3, 4}, {5, 6, 7, 8, 9}, {10, 11, 12, 13, 14}, {15, 16, 17, 18, 19}, {20, 21, 22, 23, 24}, {0, 5, 10, 15, 20}, {1, 6, 11, 16, 21}, {2, 7, 12, 17, 22}, {3, 8, 13, 18, 23}, {4, 9, 14, 19, 24}, {0, 6, 12, 18, 24}, {4, 8, 12, 16, 20}};
int8_t ACROSS[25]; static uint16_t OF[25];                                        // which lines go through a stone, a bit each
static const int8_t CENTRE[9] = {6, 7, 8, 11, 12, 13, 16, 17, 18}, RIM[16] = {0, 1, 2, 3, 4, 5, 9, 10, 14, 15, 19, 20, 21, 22, 23, 24};
#define BURST 0.6                                                                 // no one turn of a foe's takes more than this share of the hero's life
void rules_init(void) { memset(ACROSS, -1, sizeof ACROSS); memset(OF, 0, sizeof OF); for (int k = 0; k < 12; k++) { for (int i = 0; i < 5; i++) OF[LINES[k][i]] |= (uint16_t)(1u << k); if (!is_rim_line(k)) { ACROSS[LINES[k][0]] = LINES[k][4]; ACROSS[LINES[k][4]] = LINES[k][0]; } } }
static Ev *say(Evs *ev, int t, int w) { static Ev spare; Ev *e = ev && ev->n < (int)(sizeof ev->e / sizeof *ev->e) ? &ev->e[ev->n++] : &spare; memset(e, 0, sizeof *e); e->t = t; e->w = w; return e; }
static void hand_add(Side *S, Card c) { if (c.id && S->nh < 24) S->hand[S->nh++] = c; }
static Card hand_out(Side *S, int i) { Card c = S->hand[i]; memmove(S->hand + i, S->hand + i + 1, sizeof(Card) * (size_t)(S->nh - i - 1)); S->nh--; return c; }
static void show(Side *S, Card c) { if (!c.id) return; hand_add(S, c); if (S->ns < 32) S->shown[S->ns++] = c.id; }                 // taken in the other's sight: it knows that one
static void unshow(Side *S, int id) { int n = 0; for (int i = 0; i < S->ns; i++) if (S->shown[i] != id) S->shown[n++] = S->shown[i]; S->ns = n; }
static bool seen(const Side *S, int id) { for (int i = 0; i < S->ns; i++) if (S->shown[i] == id) return true; return false; }
static void burn_card(Battle *B, Card c) { if (c.id && !c.fleeting && B->nb < 64) B->burned[B->nb++] = c; }                         // a conjured Hollow card is gone
static Card draw(Battle *B) { if (!B->nd) { memcpy(B->deck, B->burned, sizeof(Card) * (size_t)B->nb); B->nd = B->nb; B->nb = 0; SHUFFLE(&B->R, B->deck, B->nd, Card); } return B->nd ? B->deck[--B->nd] : (Card){0}; }
static void fill(Battle *B, Side *S) { while (S->nh < S->handSize) { Card c = draw(B); if (!c.id) break; hand_add(S, c); } }
static void deal(Battle *B, Evs *ev) {
  for (int i = 0; i < 25; i++) { burn_card(B, B->board[i]); B->board[i] = (Card){0}; }
  Ev *e = say(ev, E_DEAL, 0); for (int i = 0; i < 9; i++) { Card c = draw(B); if (!c.id) break; B->board[CENTRE[i]] = c; e->cells[e->nc] = CENTRE[i]; e->cards[e->nc++] = c; }
  e->n = ++B->deal; B->passes = 0; B->pend = -1;
}
static void hurt(Battle *B, int w, double x, Evs *ev, int why) {
  Side *S = &B->sides[w]; int n = imax(0, (int)js_round(x));
  if (S->st.guard > 0 && why != WHY_BURN) { int g = imin(S->st.guard, n); S->st.guard -= g; n -= g; Ev *e = say(ev, E_GUARD, w); e->n = g; e->left = S->st.guard; if (n <= 0) return; }
  S->hp = imax(0, S->hp - n); Ev *e = say(ev, E_HURT, w); e->n = n; e->why = why;
  if (S->hp <= 0 && B->over < 0) { B->over = 1 - w; say(ev, E_OVER, 1 - w); }
}
static void mend(Battle *B, int w, double x, Evs *ev, int why) { Side *S = &B->sides[w]; int n = imin(S->max - S->hp, imax(0, (int)js_round(x))); if (n > 0) { S->hp += n; Ev *e = say(ev, E_HEAL, w); e->n = n; e->why = why; } }

/** What a struck line would do, touching nothing. */
Hit line_hit(const Battle *B, int w, const Read *e, int k, int combo, int mark, int chill, double room) {
  const Side *A = &B->sides[w], *D = &B->sides[1 - w]; const Perks *P = &A->perks; Hit h = {0};
  int mult = e->mult; if (mult <= 0) return h; mult += P->hand[e->rank];
  double f = 1;
  if (combo > 1) f += .5;
  if (is_diag(k)) f += P->diag;
  if (is_rim_line(k)) f += P->rim;
  if (P->rage) f += fmin(.6, floor((1 - (double)A->hp / A->max) * 10) * .1);
  if (P->furious && A->hp * 2 < A->max) f += .35;
  if (B->blow > 0 && !A->hero && B->turn == w) f -= .25;                          // an Onslaught's second blow lands a quarter lighter
  if (mark) f += 1;
  int least = P->runeAt ? P->runeAt : 3;
  for (int s = 0; s < 4; s++) if (e->suits[s] >= least) h.lv[s] = imax(1, imin(3, e->suits[s] - 2 + P->rune[s] + P->runeAll));
  f += .25 * h.lv[0];
  if (chill) f *= 1 - .25 * imin(2, chill);
  int dmg = imax(1, (int)js_round((double)(A->atk * mult) * f) - D->armor);
  h.ok = true; h.mult = mult; h.mark = mark != 0; h.chilled = chill != 0;
  if (room > -1e8 && dmg > room) { dmg = imax(1, (int)js_round(room)); h.capped = true; }
  h.dmg = dmg;
  if (h.lv[1]) h.burn = imax(1, (int)ceil(A->atk * .4 * h.lv[1]));
  if (h.lv[2]) { h.chill = imin(2, h.lv[2]); if (h.lv[2] >= 3 && e->suits[2] >= 5 && !(D->st.thawed && D->turns - D->st.thawed <= 1)) h.freeze = true; }   // only a true Tides flush freezes
  if (h.lv[3]) h.heal = (int)js_round(dmg * .25 * h.lv[3]);
  if (P->steal != 0) h.heal += (int)js_round(dmg * P->steal);
  return h;
}
static void foe_skill(Battle *B, int w, int id, Evs *ev);
static void begin(Battle *B, Evs *ev) {
  if (B->over >= 0) return;
  int w = B->turn; Side *S = &B->sides[w]; S->turns++; if (!w) B->round++; say(ev, E_TURN, w);
  if (S->st.burn) { hurt(B, w, S->st.burn, ev, WHY_BURN); if (--S->st.burn_t <= 0) S->st.burn = S->st.burn_t = 0; if (B->over >= 0) return; }
  if (S->perks.regen) mend(B, w, S->perks.regen, ev, 0);
  B->pend = -1; B->laid = 0; B->redrawn = B->struck = false; B->strikes = 1; B->dealt = B->blow = 0;
  if (S->st.frozen > 0) { S->st.frozen--; S->st.thawed = S->turns; say(ev, E_FROZEN, w); B->left = B->strikes = 0; B->struck = true; end_turn(B, ev); return; }
  B->left = 2; if (S->nskills && S->turns % S->every == 0) foe_skill(B, w, S->skills[(S->turns / S->every - 1) % S->nskills], ev);
}
bool next_foe_skill(const Battle *B, int *id, int *in) { const Side *S = &B->sides[1]; if (!S->nskills) return false; int n = (S->turns + S->every) / S->every * S->every; *id = S->skills[(n / S->every - 1) % S->nskills]; *in = n - S->turns; return true; }

// ---- the moves there are ----
static uint16_t full_lines(const Battle *B, uint16_t ks) { uint16_t o = 0; for (int k = 0; k < 12; k++) if (ks >> k & 1) { bool f = true; for (int i = 0; i < 5 && f; i++) f = is_card(B->board[LINES[k][i]]); if (f) o |= (uint16_t)(1u << k); } return o; }
/** The lines `ks` as they lie, in the order they strike: the one across first, then those along the rim; every blow is reckoned before any lands. */
typedef struct { int n, k[12]; Read e[12]; Hit h[12]; bool combo; } Reads;
static void read_lines(const Battle *B, int w, uint16_t ks, Reads *o) {
  static const int8_t order[12] = {1, 2, 3, 6, 7, 8, 10, 11, 0, 4, 5, 9}; const Side *A = &B->sides[w]; o->n = 0; int n = 0;
  for (int q = 0; q < 12; q++) { int k = order[q]; if (!(ks >> k & 1)) continue; Card c[5]; for (int i = 0; i < 5; i++) c[i] = B->board[LINES[k][i]]; o->k[o->n] = k; o->e[o->n] = read_cards(c); if (o->e[o->n].mult > 0) n++; o->n++; }
  int mark = A->st.mark, chill = A->st.chill; double room = A->hero ? -1e9 : B->sides[1 - w].max * BURST - (B->turn == w ? B->dealt : 0);
  for (int i = 0; i < o->n; i++) { o->h[i] = line_hit(B, w, &o->e[i], o->k[i], n, mark, chill, room); if (o->h[i].ok) { if (o->h[i].mark) mark = 0; if (o->h[i].chilled) chill = 0; if (!A->hero) room -= o->h[i].dmg; } }
  o->combo = n > 1;
}
static void add_move(Battle *B, int w, Card a, int ca, Card b, int cb, Move *out, int *n, double *best) {
  const Side *D = &B->sides[1 - w]; double rw = B->sides[w].ai.rune, v = 0; int dmg = 0, top = 0; Card wa = B->board[ca], wb = B->board[cb]; Reads r;
  B->board[ca] = a; B->board[cb] = b; read_lines(B, w, full_lines(B, OF[ca] | OF[cb]), &r); B->board[cb] = wb; B->board[ca] = wa;
  for (int i = 0; i < r.n; i++) { const Hit *h = &r.h[i]; if (h->ok) { dmg += h->dmg; v += h->dmg + h->heal * .6 + ((h->burn ? h->burn * 2 : 0) + (h->chill ? D->atk * .8 * h->chill : 0)) * (1 + rw); } if (r.e[i].rank > top) top = r.e[i].rank; }
  int g = imin(dmg, D->st.guard); v -= g; if (best && v > *best) *best = v;
  if (out && *n < 1024) out[*n] = (Move){a, b, ca, cb, dmg - g, top, v, 0};
  ++*n;
}
/** Every strike side `w` could make with the hand it holds, as if it were to move. `pend`: the stone where its first card waits, or -1. */
int moves(Battle *B, int w, int pend, Move *out, double *best) {
  const Side *S = &B->sides[w]; int n = 0, nu = 0; Card uq[24]; uint64_t had = 0;
  for (int i = 0; i < S->nh; i++) { int key = S->hand[i].w ? 0 : S->hand[i].r * 4 + S->hand[i].s; if (!(had >> key & 1)) { had |= 1ull << key; uq[nu++] = S->hand[i]; } }
  if (pend >= 0) { int to = ACROSS[pend]; if (is_free(B->board[to])) for (int i = 0; i < nu; i++) add_move(B, w, B->board[pend], pend, uq[i], to, out, &n, best); }
  else if (S->nh >= 2) for (int k = 0; k < 12; k++) {
    if (is_rim_line(k)) continue; int a = LINES[k][0], b = LINES[k][4]; if (!is_free(B->board[a]) || !is_free(B->board[b])) continue;
    for (int i = 0; i < nu; i++) for (int j = 0; j < S->nh; j++) if (S->hand[j].id != uq[i].id) add_move(B, w, uq[i], a, S->hand[j], b, out, &n, best);
  }
  return out ? imin(n, 1024) : n;
}
typedef struct { Card c[24]; int n; } Held;
static double best_with(Battle *B, int s, const Held *h) { Side *S = &B->sides[s]; Held was; memcpy(was.c, S->hand, sizeof was.c); was.n = S->nh; memcpy(S->hand, h->c, sizeof h->c); S->nh = h->n; double v = 0; moves(B, s, -1, NULL, &v); memcpy(S->hand, was.c, sizeof was.c); S->nh = was.n; return v; }
/** The other side's hand as `w` can know it: what it was seen to take, and for the rest as many cards drawn from those `w` has not seen. */
static Held known(Battle *B, int w) {
  const Side *D = &B->sides[1 - w]; Held h = {.n = 0}; Card pool[96]; int n = 0; memcpy(pool, B->deck, sizeof(Card) * (size_t)B->nd); n = B->nd;
  for (int i = 0; i < D->nh; i++) if (seen(D, D->hand[i].id)) h.c[h.n++] = D->hand[i]; else pool[n++] = D->hand[i];
  for (int i = 1; i < n; i++) { Card c = pool[i]; int j = i; while (j > 0 && pool[j - 1].id > c.id) { pool[j] = pool[j - 1]; j--; } pool[j] = c; }
  SHUFFLE(&B->R, pool, n, Card); for (int i = 0; i < n && h.n < D->nh; i++) h.c[h.n++] = pool[i];
  return h;
}

static void foe_skill(Battle *B, int w, int id, Evs *ev) {
  Side *S = &B->sides[w], *D = &B->sides[1 - w]; Ev *e = say(ev, E_FSKILL, w); e->id = id;
  if (id == FS_HOWL) S->st.mark = 1;
  else if (id == FS_BULWARK) { S->st.guard = imax(S->st.guard, (int)js_round(S->atk * 2.5)); e->n = S->st.guard; }
  else if (id == FS_VENOM) { int d = imax(1, (int)ceil(S->atk * .4)); D->st.burn = imax(d, D->st.burn); D->st.burn_t = 3; say(ev, E_STATUS, 1 - w)->id = S_BURN; }
  else if (id == FS_FROST) { D->st.chill = imax(D->st.chill, S->perks.deepFrost ? 2 : 1); say(ev, E_STATUS, 1 - w)->id = S_CHILL; }
  else if (id == FS_STACK) show(S, conjure());
  else if (id == FS_FILCH) {                                                      // it takes the best of the cards it saw the other take, else one at random; and never leaves it short of a pair
    if (D->nh && S->nh < S->handSize + 2) {
      int at = -1; for (int i = 0; i < D->nh; i++) if (seen(D, D->hand[i].id) && (at < 0 || (D->hand[i].w ? 99 : D->hand[i].r) > (D->hand[at].w ? 99 : D->hand[at].r))) at = i;
      if (at < 0) at = rnd_n(&B->R, D->nh);
      Card c = hand_out(D, at); unshow(D, c.id); show(S, c); e->card = c; while (D->nh < 2) { Card d = draw(B); if (!d.id) break; hand_add(D, d); e->drew++; }
    }
  } else if (id == FS_SEAL) {                                                     // one stone of each pair the other would strike hardest with; one pair is always left open
    int open[16], no = 0, want[24], nw = 0; static Move mv[1024];
    for (int i = 0; i < 16; i++) { int c = RIM[i]; if (c < ACROSS[c] && is_free(B->board[c]) && is_free(B->board[ACROSS[c]])) open[no++] = c; }
    SHUFFLE(&B->R, open, no, int); Held h = known(B, w), was; Side *Q = D; memcpy(was.c, Q->hand, sizeof was.c); was.n = Q->nh; memcpy(Q->hand, h.c, sizeof h.c); Q->nh = h.n; int n = moves(B, 1 - w, -1, mv, NULL); memcpy(Q->hand, was.c, sizeof was.c); Q->nh = was.n;
    for (;;) { int b = -1; for (int i = 0; i < n; i++) { int key = imin(mv[i].ca, ACROSS[mv[i].ca]); bool had = false; for (int j = 0; j < nw; j++) had |= want[j] == key; if (!had && (b < 0 || mv[i].v > mv[b].v)) b = i; } if (b < 0) break; want[nw++] = imin(mv[b].ca, ACROSS[mv[b].ca]); }
    for (int i = 0; i < no; i++) { bool had = false; for (int j = 0; j < nw; j++) had |= want[j] == open[i]; if (!had) want[nw++] = open[i]; }
    int take = imin(nw, imax(0, imin(S->perks.seals ? S->perks.seals : 1, no - 1))); for (int i = 0; i < take; i++) e->cells[e->nc++] = (int8_t)(rnd(&B->R) < .5 ? want[i] : ACROSS[want[i]]); for (int i = 0; i < take; i++) B->board[e->cells[i]] = (Card){.seal = 3};
  } else if (id == FS_MEND) mend(B, w, S->max * .1, ev, 0);
  else if (id == FS_DRAIN) { int h = D->hp; hurt(B, 1 - w, S->atk, ev, WHY_SKILL); mend(B, w, h - D->hp, ev, 0); }
  else if (id == FS_JUMBLE) {
    int c[9], n = 0; for (int i = 0; i < 9; i++) if (is_card(B->board[CENTRE[i]])) c[n++] = CENTRE[i];
    SHUFFLE(&B->R, c, n, int); for (int i = 0; i < n && i < 3; i++) { burn_card(B, B->board[c[i]]); B->board[c[i]] = draw(B); e->cells[e->nc] = (int8_t)c[i]; e->cards[e->nc++] = B->board[c[i]]; }
  } else if (id == FS_ONSLAUGHT) B->strikes = 2;
}

void battle_new(Battle *B, const Side *hero, const Side *foe, uint32_t seed, Evs *ev) {
  memset(B, 0, sizeof *B); B->R.a = seed; B->pend = B->over = -1;
  for (int s = 0; s < 4; s++) for (int r = 2; r <= 14; r++) B->deck[B->nd++] = (Card){.id = card_uid++, .r = (int8_t)r, .s = (int8_t)s};
  B->deck[B->nd++] = hollow(false, false); B->deck[B->nd++] = hollow(true, false); SHUFFLE(&B->R, B->deck, B->nd, Card);
  B->sides[0] = *hero; B->sides[1] = *foe; deal(B, ev);
  for (int i = 0; i < 2; i++) { Side *S = &B->sides[i]; for (int k = 0; k < S->perks.startWild; k++) hand_add(S, conjure()); fill(B, S); if (S->perks.firstBlood) S->st.mark = 1; }
  if (B->sides[1].perks.quick) B->turn = 1;
  begin(B, ev);
}
bool can_place(const Battle *B, int cell) {
  if (B->over >= 0 || B->left <= 0 || B->strikes <= 0 || cell < 0 || !is_rim(cell) || !is_free(B->board[cell])) return false;
  if (B->pend >= 0) return cell == ACROSS[B->pend];
  return is_free(B->board[ACROSS[cell]]) && B->sides[B->turn].nh >= 2;
}
bool has_move(const Battle *B) { if (B->sides[B->turn].nh) for (int i = 0; i < 16; i++) if (can_place(B, RIM[i])) return true; return false; }
int open_pairs(const Battle *B) { int n = 0; for (int i = 0; i < 16; i++) n += RIM[i] < ACROSS[RIM[i]] && is_free(B->board[RIM[i]]) && is_free(B->board[ACROSS[RIM[i]]]); return n; }

static void strike(Battle *B, int w, uint16_t ks, Evs *ev) {
  Side *A = &B->sides[w], *D = &B->sides[1 - w]; Reads r; read_lines(B, w, ks, &r); int scored = 0;
  for (int i = 0; i < r.n; i++) {
    const Hit *h = &r.h[i]; Ev *e = say(ev, E_LINE, w); e->k = r.k[i]; e->hand = r.e[i]; e->hit = *h; e->combo = r.combo; if (!h->ok) continue; scored++;
    if (h->mark) A->st.mark = 0;
    if (h->chilled) A->st.chill = 0;
    A->res = imin(RES_MAX, A->res + 1 + A->perks.resLine); if (B->turn == w) B->dealt += h->dmg;
    hurt(B, 1 - w, h->dmg, ev, WHY_LINE); if (h->heal) mend(B, w, h->heal, ev, 0);
    if (h->burn) { D->st.burn = imax(h->burn, D->st.burn); D->st.burn_t = 3; say(ev, E_STATUS, 1 - w)->id = S_BURN; }
    if (h->freeze) { D->st.frozen = 1; say(ev, E_STATUS, 1 - w)->id = S_FROZEN; } else if (h->chill) { D->st.chill = imax(D->st.chill, h->chill); say(ev, E_STATUS, 1 - w)->id = S_CHILL; }
    if (D->perks.thorns && B->over < 0) hurt(B, w, D->perks.thorns, ev, WHY_THORNS);
  }
  if (scored) for (int s = 0; s < 2; s++) if (B->sides[s].perks.tithe && B->over < 0) mend(B, s, B->sides[s].perks.tithe * scored, ev, WHY_TITHE);
  B->blow++;
}
bool place(Battle *B, int card, int cell, Evs *ev) {
  int w = B->turn, hi = -1; Side *S = &B->sides[w]; for (int i = 0; i < S->nh; i++) if (S->hand[i].id == card) hi = i;
  if (hi < 0 || !can_place(B, cell)) return false;
  Card c = hand_out(S, hi); unshow(S, c.id); B->board[cell] = c; B->left--; B->laid++; S->res = imin(RES_MAX, S->res + 1);
  Ev *e = say(ev, E_PLACE, w); e->cell = cell; e->card = c; e->n = hi;
  if (B->pend < 0) { B->pend = cell; return true; }
  uint16_t done = full_lines(B, OF[B->pend] | OF[cell]); B->pend = -1; B->struck = true; B->strikes--; B->left = B->strikes > 0 ? 2 : 0; strike(B, w, done, ev); return true;
}
bool take_back(Battle *B) { if (B->pend < 0 || B->over >= 0) return false; Side *S = &B->sides[B->turn]; Card c = B->board[B->pend]; B->board[B->pend] = (Card){0}; show(S, c); B->left++; B->laid--; S->res = imax(0, S->res - 1); B->pend = -1; return true; }
void end_turn(Battle *B, Evs *ev) {
  if (B->over >= 0) return;
  Side *S = &B->sides[B->turn]; if (B->pend >= 0) { int c = B->pend; take_back(B); say(ev, E_BACK, B->turn)->cell = c; }
  if (B->struck) B->passes = 0; else { B->passes++; say(ev, E_PASS, B->turn); }
  fill(B, S); if (B->turn == 1) for (int i = 0; i < 25; i++) if (B->board[i].seal && --B->board[i].seal == 0) say(ev, E_UNSEAL, 0)->cell = i;
  if (B->passes >= 2 || !open_pairs(B)) deal(B, ev);
  B->turn = 1 - B->turn; begin(B, ev);
}
bool can_redraw(const Battle *B) { return B->over < 0 && B->laid == 0 && !B->redrawn; }
void redraw(Battle *B, Evs *ev) {
  if (!can_redraw(B)) return;
  Side *S = &B->sides[B->turn]; int n = 0; for (int i = 0; i < S->nh; i++) if (S->hand[i].w) S->hand[n++] = S->hand[i]; else burn_card(B, S->hand[i]);
  S->nh = n; int k = 0; for (int i = 0; i < S->ns; i++) for (int j = 0; j < n; j++) if (S->hand[j].id == S->shown[i]) { S->shown[k++] = S->shown[i]; break; }
  S->ns = k; say(ev, E_REDRAW, B->turn); if (S->perks.sleight) { fill(B, S); B->redrawn = true; return; } end_turn(B, ev);
}
bool can_skill(const Battle *B) {
  const Side *S = &B->sides[0]; if (S->skill < 0 || B->over >= 0 || B->turn != 0 || S->res < SKILLS[S->skill].cost || B->pend >= 0) return false;
  if (S->skill == SK_BLOODLUST) return B->strikes == 1 && !B->struck && open_pairs(B) >= 2;
  if (S->skill == SK_HEAL) return S->hp < S->max || S->st.burn || S->st.chill > 0;
  if (S->skill == SK_MARK) return !S->st.mark;
  return true;
}
bool use_skill(Battle *B, int cell, Evs *ev) {
  Side *S = &B->sides[0], *D = &B->sides[1]; if (!can_skill(B)) return false; const Skill *k = &SKILLS[S->skill]; if (k->target && (cell < 0 || !is_card(B->board[cell]))) return false;
  S->res -= k->cost; Ev *e = say(ev, E_SKILL, 0); e->id = S->skill; e->cell = k->target ? cell : -1; Card c = {0};
  if (k->target) { c = B->board[cell]; B->board[cell] = is_rim(cell) ? (Card){0} : draw(B); e = say(ev, E_SWAP, 0); e->nc = 1; e->cells[0] = (int8_t)cell; e->cards[0] = B->board[cell]; }
  if (S->skill == SK_HEAL) { mend(B, 0, S->max * HEAL_MEND, ev, 0); if (S->st.burn || S->st.chill) { S->st.burn = S->st.burn_t = S->st.chill = 0; say(ev, E_STATUS, 0)->id = S_CLEANSED; } }
  else if (S->skill == SK_PALM) show(S, c);
  else if (S->skill == SK_IMMOLATE) { burn_card(B, c); hurt(B, 1, S->atk, ev, WHY_SKILL); D->st.burn = imax((int)fmax(1, ceil(S->atk * .4)), D->st.burn); D->st.burn_t = 3; say(ev, E_STATUS, 1)->id = S_BURN; }
  else if (S->skill == SK_BLOODLUST) { B->strikes++; B->left = 2; while (S->nh < 4) { Card d = draw(B); if (!d.id) break; hand_add(S, d); } }
  else if (S->skill == SK_EXHUME) show(S, conjure());
  else if (S->skill == SK_MARK) S->st.mark = 1;
  return true;
}
bool use_potion(Battle *B, Evs *ev) { Side *S = &B->sides[0]; if (B->over >= 0 || B->turn != 0 || S->potions <= 0 || S->hp >= S->max) return false; S->potions--; say(ev, E_POTION, 0); mend(B, 0, S->max * .35, ev, 0); return true; }

// ---- wits ----
static double spend_wild(const Battle *B, int w, int held, int n) { static const double K[5] = {0, 1, .6, .35, .2}; const Side *S = &B->sides[w], *D = &B->sides[1 - w]; double J = S->atk * (S->ai.wild < 0 ? 4 : S->ai.wild) * fmin(1, (double)D->hp / (S->atk * 14)), c = 0; for (int k = held; k > held - n && k > 0; k--) c += J * K[imin(4, k)]; return c; }
int think(Battle *B, Move *m) {
  int w = B->turn; Side *S = &B->sides[w], *D = &B->sides[1 - w]; const Plan *ai = &S->ai; double cunning = S->cunning; static Move all[1024];
  if (B->left <= 0 || B->strikes <= 0 || !S->nh) return 0;
  int n = moves(B, w, B->pend, all, NULL), cards = B->pend >= 0 ? 1 : 2, held = 0; if (!n) return 0;
  if (rnd(&B->R) > .35 + cunning * .65) { *m = all[rnd_n(&B->R, n)]; return cards; }
  for (int i = 0; i < S->nh; i++) held += S->hand[i].w;
  for (int i = 0; i < n; i++) {
    Move *q = &all[i]; q->s = q->v; if (ai->hold != 0 && q->top < 3) q->s *= 1 - .5 * ai->hold;
    int nw = (B->pend < 0 && q->a.w) + q->b.w; if (nw) q->s -= spend_wild(B, w, held, nw);
    if (q->dmg >= D->hp) q->s += 1e4;
    q->s += rnd(&B->R) * .2;
  }
  int pick[6] = {0}, np = 0, want = cunning >= .8 ? 6 : 3; while (np < want && np < n) { int b = -1; for (int i = 0; i < n; i++) { bool had = false; for (int j = 0; j < np; j++) had |= pick[j] == i; if (!had && (b < 0 || all[i].s > all[b].s)) b = i; } pick[np++] = b; }
  double deny = (ai->deny < 0 ? .5 : ai->deny) * cunning, bs = -1e9; const Move *best = &all[pick[0]];
  if (deny > 0 && all[pick[0]].s < 1e4) {
    Held theirs = known(B, w), hold; memcpy(hold.c, S->hand, sizeof hold.c); hold.n = S->nh; best = NULL;
    for (int i = 0; i < np; i++) {
      const Move *q = &all[pick[i]]; Card wa = B->board[q->ca], wb = B->board[q->cb]; B->board[q->ca] = q->a; B->board[q->cb] = q->b; double r = best_with(B, 1 - w, &theirs); B->board[q->cb] = wb; B->board[q->ca] = wa;      // (its own hand has no part in the other's answer)
      double s = q->s - deny * r - (r >= S->hp ? 500 : 0); if (s > bs) { bs = s; best = q; }
    }
    if (B->pend < 0 && bs < 0 && !B->struck) { double r = best_with(B, 1 - w, &theirs); if (-deny * r - (r >= S->hp ? 500 : 0) > bs) return 0; }
  }
  if (ai->hold != 0 && best->s < 1e4 && best->top < 2 && B->pend < 0 && !B->struck && rnd(&B->R) < ai->hold * .5) return 0;
  *m = *best; return cards;
}
void auto_turn(Battle *B, Evs *ev, bool skills) {
  int w = B->turn; Side *S = &B->sides[w];
  if (S->hero && skills) {
    int k = S->skill; if (S->potions > 0 && S->hp < S->max * .4) use_potion(B, ev);
    if (!SKILLS[k].target && k != SK_BLOODLUST && can_skill(B) && (k != SK_HEAL || S->hp < S->max * .6)) use_skill(B, -1, ev);
    if (k == SK_PALM && can_skill(B)) {
      double base = 0; moves(B, w, -1, NULL, &base); double bv = base * 1.25 + 2; int bc = -1;
      for (int i = 0; i < 25; i++) { Card c = B->board[i]; if (!is_card(c)) continue; B->board[i] = is_rim(i) ? (Card){0} : (Card){.seal = 1}; hand_add(S, c); double v = 0; moves(B, w, -1, NULL, &v); if (v > bv) { bv = v; bc = i; } S->nh--; B->board[i] = c; }
      if (bc >= 0) use_skill(B, bc, ev);
    }
    if (k == SK_IMMOLATE && can_skill(B)) {
      Held theirs = known(B, w); double deny = S->ai.deny < 0 ? .5 : S->ai.deny, bv = -1e9; int bc = -1;
      for (int i = 0; i < 25; i++) { Card c = B->board[i]; if (!is_card(c)) continue; B->board[i] = is_rim(i) ? (Card){0} : (Card){.seal = 1}; double mine = 0; moves(B, w, -1, NULL, &mine); double v = mine - deny * best_with(B, 1 - w, &theirs) + rnd(&B->R) * .01; if (v > bv) { bv = v; bc = i; } B->board[i] = c; }
      if (bc >= 0) use_skill(B, bc, ev);
    }
  }
  int guard = 6; static Move mv[1024];
  while (B->over < 0 && B->turn == w && B->left > 0 && B->strikes > 0 && guard-- > 0) {
    Move m; int n = think(B, &m); if (!n) break;
    if (S->hero && skills && S->skill == SK_BLOODLUST && can_skill(B)) { int c = moves(B, w, -1, mv, NULL); bool wins = false; for (int i = 0; i < c; i++) wins |= mv[i].dmg >= B->sides[1].hp; if (!wins) use_skill(B, -1, ev); }
    if (n == 2 && !place(B, m.a.id, m.ca, ev)) break;
    if (!place(B, m.b.id, m.cb, ev)) break;
  }
  if (B->over < 0 && B->turn == w) {
    bool wild = false, apart = true; for (int i = 0; i < S->nh; i++) { wild |= S->hand[i].w; for (int j = 0; j < i; j++) apart &= S->hand[i].r != S->hand[j].r; }
    if (!B->struck && B->pend < 0 && can_redraw(B) && !wild && (S->perks.sleight || apart)) { redraw(B, ev); if (B->turn == w && B->over < 0) auto_turn(B, ev, false); } else end_turn(B, ev);
  }
}

// ---- the road ----
static const struct { double hp0, hp1, hp2, hpStep, atk0, atk1, atk2, atkStep, elite[5], boss[5], wit0, wit1, trait0, trait1, traitLate, trait2; } FOE = {82, 6.15, .008, 8, 4.3, .145, .00015, .9, {1.0, 1.05, 1.12, 1.1, 1.1}, {1.55, 1.3, 1.5, 1.65, 1.0}, .7, .06, .15, .2, .35, .35};
uint32_t run_rng(Run *r) { return (uint32_t)((int64_t)r->seed + 7919ll * ++r->n); }
double bruise_cap(const Run *r) { return r->asc >= 2 ? .25 : .5; }
int need(const Run *r) { return 4 + r->lvl; }
static void add_perks(Perks *P, const Perks *q) { int *a = P->hand; const int *b = q->hand; for (size_t i = 0; i < offsetof(Perks, diag) / sizeof(int); i++) a[i] += b[i]; P->diag += q->diag; P->rim += q->rim; P->steal += q->steal; P->goldPct += q->goldPct; }
Totals totals(const Run *r) {
  const Class *c = &CLASSES[r->cls]; Perks P = c->perks; if (r->weapon >= 0) add_perks(&P, &ITEMS[r->weapon].perks); if (r->armour >= 0) add_perks(&P, &ITEMS[r->armour].perks); for (int i = 0; i < r->ncharms; i++) add_perks(&P, &ITEMS[r->charms[i]].perks);
  int lvl = r->lvl - 1, aegis = P.aegis && r->lvl >= 10;
  return (Totals){c->hp + lvl * 6 + P.hp + r->grit * GRIT, c->atk + lvl / 2 + P.atk + r->whet, P.armor + aegis + r->temper, 4 + P.handSize, P};
}
Side hero_side(const Run *r) { Totals t = totals(r); Side S = {.hero = true, .hp = t.max, .max = t.max, .atk = t.atk, .armor = t.armor, .handSize = t.handSize, .res = t.perks.res, .perks = t.perks, .skill = CLASSES[r->cls].skill, .potions = r->potions, .cunning = 1, .ai = {-1, 0, 0, -1}, .every = 4}; snprintf(S.name, sizeof S.name, "%s", r->name); return S; }
Side foe_side(const Foe *f) { const Style *t = &STYLES[f->style]; Side S = {.hp = f->hp < f->max ? f->hp : f->max, .max = f->max, .atk = f->atk, .armor = f->armor, .handSize = f->handSize, .perks = f->perks, .skill = -1, .cunning = f->cunning, .ai = t->ai, .nskills = t->nskills, .every = t->every}; memcpy(S.skills, t->skills, sizeof S.skills); snprintf(S.name, sizeof S.name, "%s", BEASTS[f->beast].name); return S; }
static int pick_beast(const int *pools, int np, Rng *R, const int *avoid, int na) {
  static int list[600], ok[600]; int n = 0, k = 0; for (int p = 0; p < np; p++) for (int i = 0; i < BEAST_N; i++) if (BEASTS[i].kind == pools[p]) list[n++] = i;
  if (!n) for (int i = 0; i < BEAST_N; i++) if (BEASTS[i].kind == WARRIORS) list[n++] = i;
  for (int i = 0; i < n; i++) { bool had = false; for (int j = 0; j < na; j++) had |= avoid[j] == list[i]; if (!had) ok[k++] = list[i]; }
  return k ? ok[rnd_n(R, k)] : list[rnd_n(R, n)];
}
static Foe mk_foe(const Run *r, int kind, Rng *R, int row, const int *avoid, int na, int last) {
  const Chapter *ch = &CHAPTERS[r->chapter]; int L = r->chapter * 12 + row, past = r->chapter ? 1 : 0; double hard = 1 + r->asc * .2; bool boss = kind == ND_BOSS, elite = kind == ND_ELITE; Foe f = {.kind = kind, .L = L, .handSize = 4};
  f.beast = boss ? pick_beast(ch->pboss, ch->npboss, R, avoid, na) : elite ? pick_beast(ch->pelite, ch->npelite, R, avoid, na) : pick_beast(ch->pmob, ch->npmob, R, avoid, na);
  double hp = FOE.hp0 + FOE.hp1 * L + FOE.hp2 * L * L + FOE.hpStep * past, atk = FOE.atk0 + FOE.atk1 * L + FOE.atk2 * L * L + FOE.atkStep * past; f.cunning = fmin(.9, FOE.wit0 + r->chapter * FOE.wit1);
  const int *list = boss ? &ch->boss : elite ? ch->elite : ch->mobs; int nl = boss ? 1 : elite ? ch->nelite : row < 2 ? imin(2, ch->nmobs) : ch->nmobs, ok[8], nk = 0; for (int i = 0; i < nl; i++) if (list[i] != last) ok[nk++] = list[i];
  f.style = nk ? ok[rnd_n(R, nk)] : list[rnd_n(R, nl)]; const Style *st = &STYLES[f.style]; f.perks = st->perks;
  int pool[16] = {TR_ARMOURED, TR_CUNNING, TR_REGEN, TR_FURIOUS, TR_THORNED, TR_QUICK}, np = 6, rune = BEASTS[f.beast].rune; if (rune >= 0) { pool[np++] = TR_ATT0 + rune; pool[np++] = TR_ATT0 + rune; }
  SHUFFLE(R, pool, np, int);
  double odds = r->chapter == 0 && row < 2 ? 0 : FOE.trait0 + r->chapter * FOE.trait1 + (row > 6 ? FOE.traitLate : 0); int n = boss ? 1 : elite ? (r->chapter ? 1 : 0) : rnd(R) < odds;
  if (kind == ND_FIGHT && n && r->chapter >= 3 && row > 6 && rnd(R) < FOE.trait2) n++;
  if (boss && st->ntraits && r->chapter >= 2) { memmove(pool + st->ntraits, pool, sizeof(int) * (size_t)np); memcpy(pool, st->traits, sizeof(int) * (size_t)st->ntraits); np += st->ntraits; n = st->ntraits; }
  if (boss) { hp *= FOE.boss[r->chapter]; atk *= .85; f.cunning = 1; }
  if (elite) { hp *= FOE.elite[r->chapter]; atk *= .9 + .02 * r->chapter; f.cunning = fmax(f.cunning, .7 + r->chapter * .05); }
  for (int i = 0; i < np && n > 0; i++) {
    int t = pool[i]; bool had = false; for (int j = 0; j < f.ntraits; j++) had |= f.traits[j] == t; if (had) continue; f.traits[f.ntraits++] = t; n--;
    if (t == TR_ARMOURED) f.armor = 1 + L / 14; else if (t == TR_CUNNING) { f.handSize = 5; f.cunning = 1; } else if (t == TR_REGEN) f.perks.regen = 1 + L / 10; else if (t == TR_FURIOUS) f.perks.furious = 1; else if (t == TR_THORNED) f.perks.thorns = 1 + L / 12; else if (t == TR_QUICK) f.perks.quick = 1; else f.perks.rune[t - TR_ATT0] = 1;
  }
  f.hp = f.max = (int)js_round(hp * hard); f.atk = imax(2, (int)js_round(atk * hard)); return f;
}
static void gen_chapter(Run *r) { Rng R = {run_rng(r)}; int used[12], nu = 0, last = -1; for (int i = 0; i < 12; i++) { Node *n = &r->map[i]; memset(n, 0, sizeof *n); n->type = ROAD[i]; if (n->type <= ND_BOSS) { n->foe = mk_foe(r, n->type, &R, i, used, nu, last); used[nu++] = n->foe.beast; last = n->foe.style; } } r->row = -1; }
void run_new(Run *r, int cls, const char *name, int seed, int asc) { memset(r, 0, sizeof *r); r->cls = cls; snprintf(r->name, sizeof r->name, "%s", name && *name ? name : CLASSES[cls].name); r->seed = seed; r->asc = asc; r->lvl = 1; r->gold = 30; r->potions = 1; r->weapon = r->armour = r->charms[0] = r->charms[1] = r->charms[2] = -1; r->row = -1; r->hp = totals(r).max; gen_chapter(r); }
int offers(const Run *r, Rng *R, int n, int up, int slots, bool fine, int *out) {
  int lo = imax(1, r->chapter), hi = imin(5, r->chapter + 1 + up), pool[IT_N], np = 0;
  for (int i = 0; i < IT_N; i++) {
    const Item *t = &ITEMS[i]; bool have = r->weapon == i || r->armour == i; for (int k = 0; k < r->ncharms; k++) have |= r->charms[k] == i;
    int worn = t->slot == WEAPON ? r->weapon : r->armour, cur = worn >= 0 ? ITEMS[worn].tier : 0; if (!have && t->tier <= hi && (t->slot == CHARM || (t->tier >= lo && t->tier >= cur)) && (!slots || slots >> t->slot & 1)) pool[np++] = i;
  }
  SHUFFLE(R, pool, np, int);
  if (fine) for (int want = hi; want >= hi - 1; want--) { int at = -1; for (int i = 0; i < np && at < 0; i++) if (ITEMS[pool[i]].tier == want) at = i; if (at >= 0) { int t = pool[at]; memmove(pool + 1, pool, sizeof(int) * (size_t)at); pool[0] = t; break; } }
  int k = imin(n, np); memcpy(out, pool, sizeof(int) * (size_t)k); return k;
}
Spoils win_fight(Run *r, Node *n, int hp, int potions) {
  const Foe *f = &n->foe; Rng R = {run_rng(r)}; Totals t = totals(r); r->hp = t.max; r->potions = potions; r->stats.kills++;
  int best = hp >= t.max * .6 ? 3 : hp >= t.max * .3 ? 2 : 1, stars = imin(best, n->falls ? 2 : 3), k = f->kind == ND_BOSS ? 3 : f->kind == ND_ELITE ? 2 : 1; n->stars = stars; r->stats.stars += stars;
  Spoils o = {.stars = stars, .capped = best > stars, .fine = k > 1 && stars == 3, .npicks = -1}; o.gold = (int)js_round((4.5 + .27 * f->L + rnd_n(&R, 4) + (stars - 1) * 3) * k * (1 + t.perks.goldPct)); r->gold += o.gold; r->xp += k * 2;
  while (r->xp >= need(r)) { r->xp -= need(r); r->lvl++; o.ups++; } r->hp = totals(r).max;
  if (k > 1) o.npicks = offers(r, &R, 3, k == 3, 0, o.fine, o.picks);
  if (k > 1 && r->potions < MAX_POTIONS) { o.potion = true; r->potions++; } else if (k > 1) { o.gold += 15; r->gold += 15; o.full_belt = true; }
  return o;
}
void fall_fight(Run *r, Node *n, int potions) { Foe *f = &n->foe; r->potions = potions; r->stats.falls++; n->falls++; if (!f->max0) f->max0 = f->max; f->max = f->hp = (int)js_round(f->max0 * fmax(1 - bruise_cap(r), 1 - (r->chapter >= 3 ? .12 : .1) * n->falls)); }
Stock shop_stock(Run *r) {
  Rng R = {run_rng(r)}; Stock s = {.featured = -1, .potion = 25 + r->chapter * 5, .forge = 55 + r->chapter * 25}; int o[3], n;
  if (r->chapter >= 2 && offers(r, &R, 1, 1, 0, true, o) && (ITEMS[o[0]].tier > r->chapter + 1 || ITEMS[o[0]].tier == 5)) s.featured = s.items[s.n++] = o[0];
  n = offers(r, &R, 2, 0, 1 << WEAPON | 1 << ARMOUR, false, o); for (int i = 0; i < n; i++) if (o[i] != s.featured) s.items[s.n++] = o[i];
  n = offers(r, &R, 3, 0, 1 << CHARM, false, o); for (int i = 0; i < n; i++) if (o[i] != s.featured) s.items[s.n++] = o[i];
  return s;
}
void toughen(Run *r) { r->grit++; r->hp = totals(r).max; } void hone(Run *r) { r->whet++; }
void forge(Run *r, bool atk) { if (atk) r->whet++; else r->grit++; r->hp = totals(r).max; } void temper(Run *r) { r->temper = 1; r->hp = totals(r).max; }
bool take(Run *r, int it, int replace) { if (ITEMS[it].slot == CHARM) { if (r->ncharms < 3) r->charms[r->ncharms++] = it; else if (replace >= 0 && replace < 3) r->charms[replace] = it; else return false; } else if (ITEMS[it].slot == WEAPON) r->weapon = it; else r->armour = it; r->hp = totals(r).max; return true; }
int advance(Run *r) { if (++r->row >= 11) { if (r->chapter >= 4) { r->done = true; return ON_WON; } r->chapter++; gen_chapter(r); return ON_CHAPTER; } return ON_NEXT; }
