# Velscour Defense on the console

The owner's word (27 December 2026): *"Make a special version of this game for the VV with full controller support. Make sure that all the screens fit the TV properly, and it can be played with a controller without issue. Make it nice and shiny!"*
Whoever goes on with it: keep this page true in the same commit.

`Agilancer/velscourdefense`, read at the commit in `shelf/velscourdefense/build.sh`. A source here: never change it from this project. A tower defense whose towers are heroes on cards; its screens are HTML and CSS, its battles a canvas, its packs three.js. It
is on [the shelf](SHELF.md), for every console from 0.7.0 on, and its save is its own (`.local/share/velscourdefense/save.json`).

## What makes it

| Where | What |
|---|---|
| `shelf/velscourdefense/build.sh` | Fetches the game at one commit, packs it, builds its player. **A newer version of the game:** raise the commit, run the two tests, look at the pictures, merge |
| `games/defense/pack.py` | What is changed in its scripts (`CHANGES`: each text must be there exactly as often as it says), small print made larger for a sofa, one file of scripts, its MP3s as Ogg |
| `games/defense/defense.c`, `page.patch` | Its player is Velscour's (`games/velscour/`, [VELSCOUR.md](VELSCOUR.md)), and `page.patch` adds what this page asks for besides: pictures for borders (`border-image`), animations that name only their beginning or their end, a word when the page has changed, a slash in a picture's address. The Makefile lays it over a copy, so that Velscour's own pack (440 MB for whoever has it) stays as it is. When `games/velscour/*.js` changes and the patch no longer fits, the build stops: apply it with `git apply --unidiff-zero`, mend, `git diff -U0 games/velscour` |
| `games/defense/pad.js`, `pad.css` | The controller, on every screen and in battle, and what makes the screens fit a television |
| `games/defense/packs.js` | Packs torn open, cards dealt and a card in the hand, flat pictures turned in space: there is no three.js here |
| `games/defense/eyes.js` | A card is painted when it comes near the screen, one after the other. The album painted all 117 at once before: 825 MB |

## The controller

- **Everywhere:** a frame lies on one thing; stick or cross moves it, A chooses, B goes back, LB and RB turn the pages, LT and RT the tabs of a page, Menu opens the settings, the right stick rolls. What a button does stands on the page beside the thing itself.
- **Squad:** X shows a hero's sheet. **Packs:** A tears and turns, X turns all, A brings a card near. **A card in the hand:** the right stick turns it.
- **Battle:** stick or cross goes from post to post; LB and RB choose the hero; A sets one down, chooses one who stands there, and empowers; X sends one home; Y calls the next wave; LT with X, Y or B is a work; RT is the speed; View lets it play by itself; Menu stops everything; the right stick moves the view and R3 its size.
- No arrow, nothing that has to be typed. What only a browser can (another tab, a full screen, the way to the other game) is not offered.

## What to know

- The page is 1280 x 720 and the graphics chip draws it, as Velscour's. Settings begin with `VD` (`VD_CHIP`, `VD_LINES`).
- **Memory:** a hero is put together from painted sheets, and a Pi 3 has 1 GB for everything. The numbers in `pack.py` say how many finished heroes, armours and faces are kept. `tests/defense_soak.py` must come out level.
- **Its pages were slow where something glows** (found 1 January 2027): the call to battle breathes light, and every step of it, 24 a second, painted each lit button anew with three blurred shadows, on one core: 7.5 ms a picture here in the hub, every third one 22. Now 2.8: the shadow and the picture over it are one order (`sh_glow`), the parts of a
  button's frame are kept as they were made smaller (`lesser` in `canvas.c`). Where a step still takes the painter long, steps come further apart, eight a second at the least (`motion.js`).
- **Which foes march where**, in all 360 stages, was worked out when the first battle was begun: 0.3 s here with the screen still. It is done on the title and the pages now, a few ms a picture (`rosterAhead`, `pack.py`, `entry.js`); the lists are the same.
- In a test `VDEF` is the game's own handle and `__pad.state()` says where the frame lies.
- **Not tried on a real Pi.** Its `smooth:` line in a report's log is the first thing to read.
