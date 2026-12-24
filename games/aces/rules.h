// Aces of the Hollow: its rules, exactly as the game in the browser has them (Agilancer/aces, src/cards.js, battle.js, run.js), to the last draw of
// a card: tests/aces_parity.mjs plays the same seeds through both and holds every event up against the other's. Nothing here draws or waits.
#ifndef ACES_RULES_H
#define ACES_RULES_H
#include <stdbool.h>
#include <stdint.h>
typedef struct { uint32_t a; } Rng;
double rnd(Rng *r); int rnd_n(Rng *r, int n);
// A card: rank 2..14 and suit 0..3, or a Hollow one (`w`: it stands for any card). On the Slab an empty stone has no id, and a sealed one a count of turns.
typedef struct { int id; int8_t r, s; uint8_t w, little, fleeting, seal; } Card;
#define is_card(c) ((c).id != 0)
#define is_free(c) (!(c).id && !(c).seal)
typedef struct { const char *name, *rune; uint32_t col; } Suit;
typedef struct { const char *id, *name; int mult; } Hand;
typedef struct { const char *id, *name, *text; int cost, target; } Skill;
typedef struct { int hand[11], rune[4], atk, hp, armor, aegis, rage, handSize, sleight, runeAt, runeAll, tithe, thorns, regen, startWild, firstBlood, res, resLine, furious, quick, seals, deepFrost; double diag, rim, steal, goldPct; } Perks;
typedef struct { const char *id, *name; int hp, atk, skill; Perks perks; const char *passive, *ptext, *play; } Class;
enum { WEAPON, ARMOUR, CHARM };
typedef struct { const char *id, *name; int slot, tier; Perks perks; const char *text; int price; } Item;
typedef struct { const char *id, *name, *text; } Trait;
typedef struct { double deny, rune, hold, wild; } Plan;                           // below 0: as the rules have it
typedef struct { const char *id, *name, *plan; Plan ai; int skills[4], nskills, every; Perks perks; int traits[3], ntraits; } Style;
typedef struct { const char *id, *name, *sub, *tex; uint32_t hue, land[4]; int mobs[8], nmobs, elite[4], nelite, boss; int pmob[5], npmob, pelite[3], npelite, pboss[3], npboss; } Chapter;
typedef struct { const char *name; int kind, el, rune; const char *build; double ht; } Beast;
#include "data.inc"
extern const Suit SUITS[4]; extern const Hand HANDS[11]; extern const Skill SKILLS[], FOE_SKILLS[]; extern const Class CLASSES[]; extern const Item ITEMS[]; extern const Trait TRAITS[], ASCENSIONS[3]; extern const Style STYLES[];
extern const Chapter CHAPTERS[5]; extern const int ROAD[12], BEAST_N; extern const Beast BEASTS[]; extern const char *const ELEMENTS[];
enum { H_NONE, H_PAIR, H_TWOPAIR, H_THREE, H_STRAIGHT, H_FLUSH, H_FULL, H_FOUR, H_SFLUSH, H_FIVE, H_ROYAL };

typedef struct { int rank, mult, suits[4]; } Read;
Read read_cards(const Card *c);                                                    // five of them
typedef struct { bool ok, mark, chilled, capped, freeze; int dmg, mult, lv[4], burn, chill, heal; } Hit;       // `ok` false: the line reads as nothing

typedef struct {
  bool hero; char name[48]; int hp, max, atk, armor, handSize; Card hand[24]; int nh, shown[32], ns, res;
  struct { int burn, burn_t, chill, frozen, mark, guard, thawed; } st;
  Perks perks; int skill, potions; double cunning; int turns; Plan ai; int skills[4], nskills, every;
} Side;
typedef struct { Rng R; Card board[25], deck[64], burned[64]; int nd, nb; Side sides[2]; int turn, left, strikes, laid, pend; bool struck, redrawn; int passes, over, round, deal, dealt, blow; } Battle;

enum { E_DEAL, E_GUARD, E_HURT, E_OVER, E_HEAL, E_TURN, E_FROZEN, E_FSKILL, E_STATUS, E_PLACE, E_LINE, E_PASS, E_BACK, E_UNSEAL, E_REDRAW, E_SKILL, E_SWAP, E_POTION };
enum { WHY_NONE, WHY_BURN, WHY_LINE, WHY_THORNS, WHY_SKILL, WHY_TITHE };
enum { S_BURN, S_CHILL, S_FROZEN, S_CLEANSED };
typedef struct { int t, w, n, why, cell, k, id, left, drew; bool combo; Card card; Read hand; Hit hit; int nc; int8_t cells[9]; Card cards[9]; } Ev;
typedef struct { int n; Ev e[400]; } Evs;                                         // what happened, for the screen to play

extern const int8_t LINES[12][5]; extern int8_t ACROSS[25];
static inline bool is_diag(int k) { return k >= 10; }
static inline bool is_rim_line(int k) { return k == 0 || k == 4 || k == 5 || k == 9; }
static inline bool is_rim(int i) { return i < 5 || i > 19 || i % 5 == 0 || i % 5 == 4; }
#define RES_MAX 10
void rules_init(void);
extern int card_uid;                                                              // cards are numbered as they are made; a fight read back must not meet its numbers again
void battle_new(Battle *B, const Side *hero, const Side *foe, uint32_t seed, Evs *ev);
Hit line_hit(const Battle *B, int w, const Read *e, int k, int combo, int mark, int chill, double room);     // room below 0: no bound
bool can_place(const Battle *B, int cell); bool has_move(const Battle *B); int open_pairs(const Battle *B);
bool place(Battle *B, int card, int cell, Evs *ev);
bool take_back(Battle *B); void end_turn(Battle *B, Evs *ev);
bool can_redraw(const Battle *B); void redraw(Battle *B, Evs *ev);
bool can_skill(const Battle *B); bool use_skill(Battle *B, int cell, Evs *ev); bool use_potion(Battle *B, Evs *ev);
bool next_foe_skill(const Battle *B, int *id, int *in);
typedef struct { Card a, b; int ca, cb, dmg, top; double v, s; } Move;            // a pair laid across the Slab
int moves(Battle *B, int w, int pend, Move *out, double *best);
int think(Battle *B, Move *m);                                                    // how many cards it would lay now, in `m`
void auto_turn(Battle *B, Evs *ev, bool skills);

typedef struct { int beast, kind, hp, max, max0, atk, armor, handSize; double cunning; int traits[4], ntraits; Perks perks; int L, style; } Foe;
typedef struct { int type; Foe foe; int falls, stars; } Node;
typedef struct {
  int cls; char name[48]; int seed, n, asc, lvl, xp, hp, gold, potions, weapon, armour, charms[3], ncharms, whet, grit, temper, chapter, row; Node map[12];     // weapon, armour, charms: -1 for none
  struct { int kills, lines, best, dmg, falls, stars; } stats; bool done, dead;
} Run;
typedef struct { int max, atk, armor, handSize; Perks perks; } Totals;
#define MAX_POTIONS 3
#define GRIT 8
void run_new(Run *r, int cls, const char *name, int seed, int asc);
Totals totals(const Run *r); Side hero_side(const Run *r); Side foe_side(const Foe *f);
typedef struct { int gold, ups, stars; bool capped, fine, potion, full_belt; int picks[3], npicks; } Spoils;   // npicks -1: none are offered
Spoils win_fight(Run *r, Node *n, int hp, int potions); void fall_fight(Run *r, Node *n, int potions);
int need(const Run *r); uint32_t run_rng(Run *r); double bruise_cap(const Run *r);
int offers(const Run *r, Rng *R, int n, int up, int slots, bool fine, int *out); // slots: bits of the slots wanted, 0 for all
typedef struct { int items[6], n, featured, potion, forge; } Stock;
Stock shop_stock(Run *r); void forge(Run *r, bool atk); void temper(Run *r); bool take(Run *r, int it, int replace); void toughen(Run *r); void hone(Run *r);
enum { ON_NEXT, ON_CHAPTER, ON_WON }; int advance(Run *r);
double js_round(double x);
#endif
