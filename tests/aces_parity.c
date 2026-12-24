// The console's Aces, playing by itself and telling all that happens: tests/aces_parity.mjs holds it up against the game's own rules.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../games/aces/rules.h"
static Evs ev; static Battle B;
static void cd(Card c) { if (c.seal) printf("x%d", c.seal); else if (!c.id) printf("-"); else printf("%d%c%d.%d", c.id, c.w ? (c.fleeting ? 'f' : 'w') : 'c', c.r, c.w ? c.little : c.s); }
static void tell(void) {
  for (int i = 0; i < ev.n; i++) {
    const Ev *e = &ev.e[i]; printf("%d %d %d %d %d %d %d", e->t, e->w, e->n, e->why, e->cell, e->id, e->k); if (e->t == E_PLACE || (e->t == E_FSKILL && e->card.id)) { printf(" "); cd(e->card); } if (e->drew) printf(" drew %d", e->drew);
    if (e->t == E_LINE) { printf(" %d/%d/%d,%d,%d,%d", e->hand.rank, e->hand.mult, e->hand.suits[0], e->hand.suits[1], e->hand.suits[2], e->hand.suits[3]); const Hit *h = &e->hit; if (h->ok) printf(" %d x%d %d%d%d%d m%d c%d b%d h%d s%d f%d r%d +%d", h->dmg, h->mult, h->lv[0], h->lv[1], h->lv[2], h->lv[3], h->mark, h->chilled, h->burn, h->heal, h->chill, h->freeze, h->capped, e->combo); }
    for (int j = 0; j < e->nc; j++) { printf(" %d:", e->cells[j]); if (e->t != E_FSKILL || e->id == FS_JUMBLE) cd(e->cards[j]); } puts("");
  }
  ev.n = 0;
}
static void state(void) { printf("= %u %d %d %d", B.R.a, B.turn, B.nd, B.over); for (int s = 0; s < 2; s++) { const Side *S = &B.sides[s]; printf(" | %d/%d %d %d,%d,%d,%d,%d,%d", S->hp, S->max, S->res, S->st.burn, S->st.burn_t, S->st.chill, S->st.frozen, S->st.mark, S->st.guard); for (int i = 0; i < S->nh; i++) { printf(" "); cd(S->hand[i]); } } puts(""); }
static void whole(const Run *r) { printf("run %d %d %d hp%d g%d p%d l%d x%d w%d a%d c", r->chapter, r->row, r->n, r->hp, r->gold, r->potions, r->lvl, r->xp, r->weapon, r->armour); for (int i = 0; i < r->ncharms; i++) printf("%d,", r->charms[i]); puts(""); }
static void foe(const Foe *f) { printf("foe %d %d %d/%d a%d r%d h%d %.6f s%d t", f->beast, f->kind, f->hp, f->max, f->atk, f->armor, f->handSize, f->cunning, f->style); for (int i = 0; i < f->ntraits; i++) printf("%d,", f->traits[i]); puts(""); }
int main(int argc, char **argv) {
  rules_init(); if (argc < 2) return 2;
  if (!strcmp(argv[1], "lines")) { Rng R = {7}; for (int i = 0; i < 60000; i++) { Card c[5]; for (int j = 0; j < 5; j++) { bool w = rnd(&R) < .2, near = rnd(&R) < .5; c[j] = (Card){.id = j + 1, .w = w, .r = (int8_t)(near ? 10 + rnd_n(&R, 5) : 2 + rnd_n(&R, 13)), .s = (int8_t)(rnd(&R) < .5 ? 1 : rnd_n(&R, 4))}; } Read e = read_cards(c); printf("%d %d %d,%d,%d,%d\n", e.rank, e.mult, e.suits[0], e.suits[1], e.suits[2], e.suits[3]); } return 0; }
  for (int a = 1; a < argc; a++) {
    int seed = atoi(argv[a]); static Run r; run_new(&r, seed % 6, "", seed * 7919 + 13, seed / 6 % 3); card_uid = 1; whole(&r);
    while (!r.done) {
      Node *n = &r.map[r.row + 1];
      if (n->type <= ND_BOSS) for (;;) {
        foe(&n->foe); Side h = hero_side(&r), f = foe_side(&n->foe); battle_new(&B, &h, &f, (uint32_t)r.seed ^ (uint32_t)(r.n * 2654435761u), &ev); r.n++; tell(); state(); int turns = 0;
        while (B.over < 0 && turns++ < 300) { auto_turn(&B, &ev, true); tell(); state(); }
        if (B.over == 0 || n->falls >= 5) {
          Spoils s = win_fight(&r, n, B.sides[0].hp, B.sides[0].potions); printf("won g%d s%d u%d %d%d%d%d", s.gold, s.stars, s.ups, s.capped, s.fine, s.potion, s.full_belt); for (int i = 0; i < s.npicks; i++) printf(" %d", s.picks[i]); puts(""); if (s.npicks > 0) take(&r, s.picks[r.gold % s.npicks], r.gold % 3); break;
        }
        fall_fight(&r, n, B.sides[0].potions);
      } else if (n->type == ND_SHOP) {
        Stock s = shop_stock(&r); printf("shop f%d p%d g%d", s.featured, s.potion, s.forge); for (int i = 0; i < s.n; i++) printf(" %d", s.items[i]); puts("");
        for (int i = 0; i < s.n; i++) if (r.gold >= ITEMS[s.items[i]].price) { r.gold -= ITEMS[s.items[i]].price; take(&r, s.items[i], i % 3); }
        if (r.gold >= s.forge) { r.gold -= s.forge; forge(&r, r.chapter & 1); }
      } else if (n->type == ND_CAMP) { if (r.chapter % 3 == 0) temper(&r); else if (r.chapter % 3 == 1) hone(&r); else toughen(&r); }
      else { Rng R = {(uint32_t)r.seed + (uint32_t)(r.n++ * 31)}; int o[3], k = offers(&r, &R, 3, 0, 0, false, o); printf("shrine"); for (int i = 0; i < k; i++) printf(" %d", o[i]); puts(""); if (k) take(&r, o[0], 1); }
      advance(&r); whole(&r);
    }
  }
}
