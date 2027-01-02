// A browser game on the console, without a browser: its own code, run by JavaScriptCore, in a page that is written in C. What the games share:
//   page.c     the script engine, the window, the loop, controllers, saves     page.js    what a page would find: canvases, sound, pads, storage
//   canvas.c   the pictures, drawn by the processor on cores of their own      synth.c    its sounds and songs: the Web Audio they play on
//   load.c     the pictures that come as files, unpacked beside the game       music.c    recorded music, unpacked as it is heard
// What only one of them needs is in its own folder: a `Game` (below) and a script that is run after page.js.
#ifndef PAGE_H
#define PAGE_H
#include "../../src/common.h"
#include <JavaScriptCore/JavaScript.h>
void JSReportExtraMemoryCost(JSContextRef c, size_t n);              // (in the library, not in its headers)
// ---- canvas.c: orders come from the script in blocks of words, and are carried out in turn on another core ----
enum { CV_BLOCKS = 12, CV_WORDS = 32768, CV_LAYERS = 2 };
extern uint8_t *(*ld_other)(const uint8_t *f, size_t n, int *w, int *h);      // a game that has pictures of another kind than PNG says how they are read (RGBA), and how large one is by its first 64 bytes
extern bool (*ld_size)(const uint8_t *f, size_t n, int *w, int *h);
enum { CV_SPOTS = 16 }; typedef struct { int id; unsigned n; int r[CV_SPOTS][4]; } Patch;      // a canvas that says where it has been painted on: n counts those places, r keeps the last of them (left, top, right, bottom)
typedef struct { Patch patch; float at[CV_LAYERS][8]; int w[CV_LAYERS], h[CV_LAYERS]; const uint32_t *px[CV_LAYERS]; uint32_t *buf[CV_LAYERS]; int chip[CV_LAYERS]; } Shown;      // a picture that has been drawn: what the page has on it, and the dots of each (NULL: not seen)
void cv_show(const float *layers); bool cv_shown(double ms);           // as it is after all that has been ordered so far, it is to be shown; is it ready? (wait so long, below nought: for ever)
const Shown *cv_newest(void);                                         // the last one that is; it stays as it is until this is asked again
bool cv_open(void); void cv_close(void); uint32_t *cv_block(int i);
int cv_waits(void); double cv_worked(void); void cv_list(int most); int cv_go(int words);                                                 // the block being written is handed over; which one to write next
void cv_wait(void);                                                   // until all of them are carried out
uint32_t *cv_dots(int id, int *w, int *h); void cv_share(int n, void (*f)(int i, void *u), void *u);      // for cv_game, on the drawing's thread: a canvas's dots, to be written on; and n pieces of work, done by all the hands there are
const uint32_t *cv_look(int id, int *w, int *h);                      // (after cv_wait) a canvas's dots, red first, multiplied by their alpha
extern void (*cv_game)(int id, int job);      // a game's own drawing: the order 41 (page.js: `job`) calls it on the drawing thread, in its turn, with the canvas and the number that came along
void cv_read(int id, int x, int y, int w, int h, uint8_t *rgba);      // getImageData
bool cv_make(int id, int w, int h, const uint8_t *rgba);              // a picture that came as a file
void cv_gift(int id, int w, int h, uint32_t *px, const char *path, bool low);   // from any thread: dots, ready made, that become canvas `id` when the script's order says so; they are canvas.c's from now on. Without any: a file, unpacked when it is first drawn, and let go when it has not been for a while
void cv_forget(int id);                                               // from any thread: the script has let go of it
uint32_t *cv_pack(const uint32_t *px, size_t w, size_t h, size_t *words);      // dots as they lie here when they lie idle; NULL: it is not worth it
unsigned cv_age(void);                                                // how many pictures have been shown
size_t cv_bytes(void); void cv_toll(int pictures); void cv_tick(void);                             // (after cv_wait) one picture more has been shown
// ---- chip.c: canvases drawn by the graphics chip (all of it on the thread that has the window) ----
void chip_spare(void);                                                      // a place was left: what the chip has not drawn for half a second goes at once
extern bool chip_on; bool chip_open(void); void chip_play(void); unsigned chip_name(int tex, bool soft); bool chip_look(int tex, int w, int h, uint8_t *rgba);      // open: there is a chip; play: all that waits is drawn; name: its texture for a Shown's `chip` (-1: that layer has dots)
// ---- load.c ----
bool ld_open(void); void ld_close(void);
void ld_ask(int id, const char *path, bool look);                     // a picture: it comes when it comes (cv_gift, then ld_come); look: only how large it is
extern uint32_t *(*ld_low)(const uint8_t *f, size_t n, int *w, int *h);      // the same read at half its size, multiplied by its alpha: without the memory for all of it
void ld_rough(const char *list); bool ld_coarse(const char *path);   // a list of pictures (a name a line, sorted, as they stand in the game's folder) that are read at half their size: for a machine with little memory
void ld_half(uint32_t *o, const uint32_t *s, int w, int h);
uint32_t *ld_file(const char *path, int *w, int *h, bool low);                  // one, here and now
uint32_t *ld_take(int id, const char *path, int *w, int *h, bool low, uint32_t **zip, size_t *nzip); void ld_drop(int id);      // the same for canvas `id`, which may have been done ahead of need; nobody will come for it
int ld_come(int32_t *out, int most);                                  // what has come since: [id, width (0: it cannot be read), height] each
void ld_wait(void);                                                   // until nothing is on its way (the tests)
uint8_t *ld_png(const uint8_t *file, size_t n, int *w, int *h, int channels);
// ---- synth.c ----
enum { SY_WORDS = 16384, SY_RATE = 48000 };
bool sy_open(bool device); void sy_close(void);
double sy_now(void);                                                  // the time a sound that is asked for now can still be on
void sy_do(const double *w, int n); void sy_wave(int id, const float *d, int n, int rate);
void sy_render(int16_t *lr, int frames);                              // (without a device, for the tests)
// ---- music.c: an Ogg Vorbis file as a stream of samples at SY_RATE, left and right ----
bool mu_open(bool threads); void mu_close(void);
int mu_load(const char *path, bool loop, double from, double *seconds);      // 0: it cannot be played
int mu_take(int song, float *l, float *r, int n);                     // the next n (the sound's thread): how many there were; -1: it is over
void mu_drop(int song);
int mu_sound(const char *path, double *seconds);                      // a short recording, to be heard as often and as many at once as one likes; 0: it is none
int mu_cut(const char *path, long from, int len, double *seconds);    // the same: an MP3 that lies in a larger file
extern bool (*mu_mp3)(const uint8_t *b, size_t n, int16_t *to, int frames, int ch, int rate);      // what unpacks one (a game that has such brings it along; NULL: there are none)
void mu_want(int sound, double now);                                  // it is about to be heard: what is not unpacked is unpacked now
const int16_t *mu_dots(int sound, int *have, int *n, int *ch, int *rate);      // (the sound's thread) as far as it is unpacked; NULL: not begun
#include "pace.h"
// ---- page.c, for a game of its own ----
bool strong(void);                                                    // a Pi 5: the only place that says what is drawn in its costlier form
extern JSGlobalContextRef js; extern char dir_[300], over_[300]; extern bool drive_; extern int faults;      // where its files are; an update to them, looked in first ("": none); played by the tests
char *file_(const char *rel, char *p, size_t n);                      // one of them, by its name there
char *lists_plain(const char *script, int *how_many);      // lists.c: the script with its `[a, b] =` patterns taken by place; free() it. NULL: use the one you have
JSValueRef num(double v), none(void), get(JSObjectRef o, const char *k), eval(const char *code, const char *name), evals(JSStringRef code, const char *name), call(JSObjectRef f, int n, const JSValueRef *a);
void set(JSObjectRef o, const char *k, JSValueRef v), set_text(JSObjectRef o, const char *k, const char *t); char *chars(JSValueRef v); JSObjectRef buffer(void *b, size_t n), hook(JSObjectRef on, const char *k);
void *bytes(JSContextRef c, JSValueRef v, size_t need);               // a typed array's, if there are so many
#define FN(name) JSValueRef name(JSContextRef c, JSObjectRef f, JSObjectRef me, size_t n, const JSValueRef a[], JSValueRef *ex)
#define UN (void)c, (void)f, (void)me, (void)n, (void)a, (void)ex
#define ARG(i) JSValueToNumber(c, a[i], NULL)
typedef struct { const char *n; JSObjectCallAsFunctionCallback f; } Hook;
typedef struct { const char *id, *env, *title, *probe, *query, *script, *end, *where; const Hook *hooks; void (*start)(JSObjectRef host); bool (*load)(JSObjectRef host); void (*shown)(void); bool chip; int lines, ahead; } Game;      // ahead: how many megabytes of its pictures may lie unpacked, and packed again, before they are drawn, on a machine of 1 GB (0: none, anywhere); lines: on a machine of 1 GB its pictures have no more of them, and the graphics chip makes them as large as the television
extern const Game game;                                               // id: its folder; env: how its switches begin (JWJ_DRIVE=1); probe: a file by which its folder is known; query: what always stands behind the ? in its address; script: run after page.js; end: what it is told when it is stopped; where: how it is asked which place it is in (for the log); chip: it has canvases for the graphics chip
#endif
