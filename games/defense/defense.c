// Velscour Defense: the same page and fonts as Velscour's (../velscour/), another game in it. docs/DEFENSE.md
#define ANOTHER
#include "velscour.c"      // (as build/defense has it: Velscour's own, and page.patch)
const Game game = {.id = "velscourdefense", .env = "VD", .title = "Velscour Defense", .probe = "game.js", .hooks = hooks, .start = start, .load = load, .chip = true, .lines = 720};
