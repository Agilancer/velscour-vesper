// Jump World Jamie on the console: the browser game's own code, run by JavaScriptCore, in a browser's stead.
//   main.c     the script engine, the window, the loop, controllers, saves     browser.js  what a page would find: canvases, sound, pads, storage
//   canvas.c   the pictures, drawn by the processor on a core of their own     synth.c     its sounds and songs: the Web Audio the game plays on
#ifndef JWJ_H
#define JWJ_H
#include "../../src/common.h"
// ---- canvas.c: orders come from the script in blocks of words, and are carried out in turn on another core ----
enum { CV_BLOCKS = 12, CV_WORDS = 32768 };
bool cv_open(void); void cv_close(void); uint32_t *cv_block(int i);
int cv_go(int words);                                                 // the block being written is handed over; which one to write next
void cv_wait(void);                                                   // until all of them are carried out
const uint32_t *cv_look(int id, int *w, int *h);                      // (after cv_wait) a canvas's dots, red first, multiplied by their alpha
void cv_read(int id, int x, int y, int w, int h, uint8_t *rgba);      // getImageData
bool cv_make(int id, int w, int h, const uint8_t *rgba);              // a picture that came as a file
void cv_forget(int id);                                               // from any thread: the script has let go of it
size_t cv_bytes(void);
// ---- synth.c ----
enum { SY_WORDS = 16384, SY_RATE = 48000 };
bool sy_open(bool device); void sy_close(void);
double sy_now(void);                                                  // the time a sound that is asked for now can still be on
void sy_do(const double *w, int n); void sy_wave(int id, const float *d, int n);
void sy_render(int16_t *lr, int frames);                              // (without a device, for the tests)
#endif
