// Even pictures, and as little as can be between a button and the picture it is in. (tests/page_beat.c)
#include "pace.h"
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
// The screen takes a picture every 16.7 ms, but the word that it wants the next comes now a little sooner, now a little later: by the clock one picture lasts 14 ms and the one after it 19. Jamie and Orphaxon step sixty times a second by that clock with a
// millisecond to spare, so that one picture had no step in it and the next had two; what Velscour moves went on by uneven strides. So a picture is given the time at which the screen asks for it, as a browser does: whole steps of the screen's own pace, which is
// found out by watching, brought back to the clock so gently that nobody sees it. What is far off it (a place was built) is taken as it comes.
#define LAG 2.      // (so far behind the clock: a word that comes early is not before its time then)
double pc_beat(double a) {
  static const short HZ[] = {24, 25, 30, 48, 50, 60, 72, 75, 90, 100, 120, 144, 165, 240}; static double was, at, pace; static float gaps[32]; static int n, hz, maybe; gaps[n++ & 31] = (float)(a - was); was = a;
  if (!(n & 15) && n > 32) {      // (the middle of the last half a second, a little below it: what came late is no pace. Twice the same, and it is the screen's)
    float g[32]; for (int i = 0; i < 32; i++) { int j = i; while (j && g[j - 1] > gaps[i]) { g[j] = g[j - 1]; j--; } g[j] = gaps[i]; } int k = 0; for (size_t i = 1; i < sizeof HZ / sizeof *HZ; i++) if (fabs(1000. / HZ[i] - g[12]) < fabs(1000. / HZ[k] - g[12])) k = (int)i;
    k = fabs(1000. / HZ[k] - g[12]) < 80. / HZ[k] ? HZ[k] : 0; if (k && k == maybe && k != hz) { hz = k; pace = 1000. / k; } maybe = k; }
  if (!pace) return at = a; double k = floor((a - LAG - at) / pace + .5), to = at + (k < 1 ? 1 : k) * pace, off = a - LAG - to; if (fabs(off) > pace * .35) return at = fmax(at, a - LAG); pace += fmax(-.02, fmin(.02, off * .003)); pace = fmax(950. / hz, fmin(1050. / hz, pace)); off *= .08; return at = to + fmax(-.25, fmin(.25, off));      // (no screen keeps exactly to its number)
}
// A picture need only be done when the screen comes for it. Begun at once it lies there finished for the rest of its time, and what the player does meanwhile is not in it. So it is begun later: by as much as the slowest of the last two seconds leaves, and some to spare (for the chip,
// and for who else wants the processor). Where a picture came late for it, not at all for four seconds, and for twice as long each time it happens again.
double pc_late(double work, double gap) {
  static float last[128]; static int n, calm = 240, next = 240; static double put; last[n++ & 127] = (float)work; if (gap > 25 && put > 0) { calm = next; if (next < 7200) next *= 2; } if (calm > 0) { calm--; return put = 0; }
  float most = 0; for (int i = 0; i < 128; i++) if (last[i] > most) most = last[i]; double w = 1000. / 60 - 6.5 - most; w = w < 0 ? 0 : w > 8 ? 8 : w; return put = w < put ? w : fmin(w, put + .05);
}
