// spell.h: a name for the list of the best, written with a pad where the game asks for a keyboard. The letter at `at` is the one being chosen: up and down change it (held: they run), next goes on, back goes back. Says whether the name is to be drawn anew
#pragma once
#include <string.h>
static int spell(char *name, int *at, int most, int up, int down, int next, int back) {
  static const char all[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-!"; static Uint32 since, last; static int way; const int n = sizeof all - 1; const Uint32 now = SDL_GetTicks(); int go = up ? 1 : down ? -1 : 0;
  if (*at >= most) *at = most - 1;
  if (next) { if (*at < most - 1) { ++*at; if (!name[*at] || name[*at] == ' ') name[*at] = 'A'; return 1; } return 0; }
  if (back) { if (*at > 0) { name[*at] = 0; --*at; return 1; } return 0; }
  if (go != way) { way = go; since = last = now; if (!go) return 0; } else if (!go || now - since < 380 || now - last < 80) return 0;
  last = now; const char *p = name[*at] ? strchr(all, name[*at]) : all; name[*at] = all[((p ? p - all : 0) + go + n) % n]; return 1; }
