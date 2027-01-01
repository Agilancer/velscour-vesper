// pace.c: when a picture is for, and when it is begun (ms). Used by games/aces too.
#ifndef PACE_H
#define PACE_H
double pc_beat(double clock);      // once a picture, as the screen asks for it: the time it is told
double pc_late(double work, double gap);      // after each: how long it took, and how long since the one before -> how much later the next may begin
#endif
