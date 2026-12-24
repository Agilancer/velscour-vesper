// Aces of the Hollow for the console: what its parts say to each other. All is laid out in a frame of 1920 by 1080.
#ifndef ACES_H
#define ACES_H
#include "../../src/common.h"
#include "../../src/ui/gfx.h"
#include "rules.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#define PI 3.14159265f
#define BONE  0xece3ccff
#define PARCH 0xcdbf9aff
#define DIMC  0x9c917aff
#define MUTE  0x6f6757ff
#define AMBER 0xf0a53aff
#define GOLDC 0xf6cf6aff
#define BLOOD 0xc5362dff
#define GOOD  0x7fd66bff
#define BAD   0xef6b5eff
#define ICE   0x7cc7eeff
#define BLACK 0x000000ff
#define WHITE 0xffffffff
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
static inline float outq(float k) { k = clampf(k, 0, 1); return 1 - (1 - k) * (1 - k); }
static inline float outc(float k) { k = clampf(k, 0, 1); return 1 - (1 - k) * (1 - k) * (1 - k); }
static inline float back(float k) { k = clampf(k, 0, 1) - 1; return 1 + k * k * (2.7f * k + 1.7f); }          // a little past, and home
static inline float smooth(float a, float b, float x) { x = clampf((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }
float rf(float a, float b);                                        // chance for the eye alone (the rules have their own)

// ---- main.c: time, the screen in hand ----
extern float T, DT;                                                // seconds since the start; since the last picture
extern bool moving;                                                // something is on its way: draw again at once
extern const char *dir_aces;                                       // its pictures and sounds
float ease(float *v, float to, float rate);
void frame(void);                                                  // the story waits for the next picture
void wait_ms(float ms);                                            // ... for so long, at the player's pace
float pace(void);
void toast(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

// the journey, and all that is kept between two evenings
typedef struct { int wins, best, music, sound, maxasc, asc; bool brisk, help; unsigned tips; char bestname[64]; } Meta;
typedef struct { bool stocked, forged, picked; int picks[3], npicks, rolls; unsigned sold; Stock stock; } Stop;                 // what the stop in hand has shown and sold
typedef struct { bool on, fighting, won, taken; int at, hand; Run r; Stop stop; Spoils sp; Battle B; } Journey;                       // at: the stop entered, -1 on the road; won: the spoils stand open; hand: the finest line struck
extern Meta M; extern Journey J; void save(void);
enum { GO_TITLE, GO_PICK, GO_ROAD, GO_ENTER, GO_RESUME, GO_SPOILS, GO_LEAVE, GO_END };                                          // where the story goes from here
void scene(void (*draw)(void), void (*over)(void), void (*ground)(void));      // ground: what never moves, painted once; over: what stands before the blows
typedef struct { int it; const char *t, *sub, *right; bool off, red; } Opt;    // a row for an item (its number) or one with a second line; else (-1) a button
typedef struct { const char *title, *body; Opt o[12]; int n, cur, cancel; float w; void (*head)(float cx, float y); float headh; void (*page)(void); float born; } Dlg;   // cancel: what B answers (-1: nothing)
int ask(Dlg *d); void page(void (*draw)(void)); void menu(void); void kit(void); void item_row(int it, float x, float y, float w, float h, bool on, bool off, const char *t, const char *sub, const char *right);
void button_at(float x, float y, float w, float h, const char *s, bool on, bool off, bool red); void shade_edges(float a); void heading(const char *s, float cx, float y, float size, float w);
extern void (*help_once)(void); extern bool want_auto, pilot; extern char trick_[80];
int road(bool intro), camp(void), shop(void), shrine(void), spoils(void), battle(bool saved); void aside(void); int stop_no(int i); void hero_strip(float x, float y); void top_line(const char *where); void figure(int cls, float cx, float foot, float h, Col c);

// ---- look.c ----
typedef struct { short x, y, w, h; const Tex *t; } Spr;
typedef struct { short w, h, fx; bool dragon; } Beastpic;
extern Beastpic beastpic[];
bool look_init(void);
const Spr *spr(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void put(const Spr *s, float x, float y, float w, float h, Col c); void put_in(const Spr *s, float cx, float cy, float size, Col c);
void nine(const char *name, float cut, float x, float y, float w, float h, float edge, Col c);       // a frame's corners kept, its sides repeated
void panel(float x, float y, float w, float h, int grand);         // 0 plain, 1 studded, 2 grand
void plate(float x, float y, float w, float h, int kind);          // 0 dark, 1 lit, 2 red
void wall(int chapter, Col over); const Tex *hero_pic(int cls); const Tex *foe_pic(int beast); const Tex *one_pic(const char *name);
float say(int font, float size, float x, float y, int al, Col c, const char *s);                     // letters with their shadow
float rich(float size, float x, float y, float w, float lead, Col c, const char *s, bool draw);      // *gold and bold*, ~faint~; its height
void bar(float x, float y, float w, float h, float v, float lag, int kind, const char *s);           // kind: 0 the hero's, 1 the foe's, 2 experience
float chip(float x, float y, const char *s, int kind);             // 0 plain, 1 hot, 2 soon; its width
void star(float x, float y, float s, bool lit); void stars(float cx, float cy, float s, int n);
enum { B_A, B_B, B_X, B_Y, B_LB, B_RB, B_BACK, B_START, B_UP, B_DOWN, B_LEFT, B_RIGHT, B_LT, B_RT, B_N };
float prompt(float x, float y, int b, const char *s, bool on);     // a button and what it does; how far it reached
void item_icon(int it, float cx, float cy, float s, float a); void item_line(int it, char *o, size_t n);
void card_hand(const Card *c, float cx, float cy, float k, float rot, Col tint); void card_back(float cx, float cy, float k, float rot, Col tint); void card_board(const Card *c, float cx, float cy, float k, float ky, Col tint);
void card_shade(float cx, float cy, float w, float h, float a);
Col tier(int t);

// ---- pad.c: the console's pads, and a keyboard ----
bool hit(int b);                                                   // pressed since the last picture (a held direction, again and again)
void pad_open(void); void pad_poll(void); int pad_fds(void *pollfds, int max); void pad_clear(void); void pad_push(int b); void rumble(float strong, float weak, int ms); void pad_key(int code, bool down);
extern bool pad_seen;                                              // a controller has been touched, and not only keys

// ---- snd.c ----
bool snd_open(void); void snd_close(void); void sfx(const char *name, float vol, float rate); void music(const char *set); void volumes(float music, float sound);

// ---- fx.c: what a blow looks like ----
enum { C_GLOW, C_HOT, C_RING, C_BALL, C_PUFF0, C_PUFF1, C_PUFF2, C_PUFF3, C_STREAK, C_BAND, C_ARC, C_WHITE, C_SHARD, C_FLAME, C_STAR, C_POP };
void fx_cell(int c, float x, float y, float rx, float ry, float rot, Col k); void fx_line(float x0, float y0, float x1, float y1, float w, bool softly, Col a, Col b); void fx_ribbon(const float (*p)[2], int n, float w, Col c); void fx_fire(float x, float y, float w);
void fx_init(void); void fx_tick(float dt); void fx_draw(void); void fx_clear(void); bool fx_live(void); void fx_shaken(float *x, float *y);
void fsleep(float s);                                              // the story waits, on the blows' own clock (they may hold the world a beat)
typedef struct { float cards[5][2]; int rank, suits[4], cls, boss, beast; Hit hit; float dmg; float from[4], to[4], panel[2]; } Blow;      // from, to: where, how wide, how high
void hero_strike(const Blow *o); void foe_strike(const Blow *o);   // both come back at the moment it lands
void fskill_fx(int id, const float fo[4], const float he[4], const float hand[2], const float cells[][2], int n);
void skill_fx(int id, const float fo[4], const float he[4], const float hand[2], const float *cell);
void hurt_fx(int why, const float at[4]); void heal_fx(const float at[4], int n); void status_fx(int s, const float at[4]); void guard_fx(const float at[4], bool foe); void fell_fx(const float at[4], bool big); void died_fx(const float at[4]);
void air(int kind, float x, float y, float w, float h);            // a slow mote now and then: 0 embers, 1 dust, 2 a fire's sparks
#endif
