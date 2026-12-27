# Velscour on the console

The owner's word (25 December 2026): *"Yes, work on adding Velscour, downgrade the graphics where you need to, and give the
game full controller support!"* This page says what the game is, how it is being brought over, and how far that is.
Whoever goes on with it: keep this page true in the same commit.

## What it is

`Agilancer/velscour`, read at commit `238754993810c435b8930b9db9a702e4f27a218f` (5 December 2026). A source here: never change it from this project.

- An isometric action RPG in the manner of Diablo II, plain JavaScript modules and Canvas 2D with no build step; some places
  (the Sea of Sand, the Serpentine Tower, the Pirate Seas, the Mountainside ...) are drawn with three.js.
- 9.4 MB of scripts, about 2 GB of pictures and sounds in the repository, of which a good part is sources and reviews no player loads.
- Its windows (inventory, skill tree, vendors, quests, settings) are HTML and CSS, not drawn on the canvas.
- Mouse and keyboard, or touch with a joystick, auto-aim and a button cluster. No controller support of its own.
- Its own notes: `CLAUDE.md`, `docs/HANDOFF.md`, `docs/MOBILE_PERFORMANCE.md` there.

## What was measured first

In Chromium, drawing with the processor, at 960 x 540 (the way the console would play it):

| | script | drawing | what is drawn in a picture |
|---|---|---|---|
| the town | 0.10 ms | 5.0 ms | 178 pictures, 5.4 screens' worth of dots |
| the catacombs, 255 monsters, playing itself | 1.7 ms | 14.4 ms | 783 pictures, 268 boxes, 142 paths, 120 changes of blending, 5.8 screens' worth |

47 MB of script memory, 457 files and 24 MB to the title. A Pi 3's cores are 8 to 10 times slower than that machine's: its processor cannot paint this,
its graphics chip can (about 3 full screens of layers at 1080p and 60 a second; far more at 960 x 540), if the pictures lie in few textures and are handed over in few orders.

## The way

**The console's own player (`games/page/`), not a browser.** Chromium takes 300 MB and paints this with the processor on a Pi 3. The player runs the game's own scripts
as they are and gives them a page. Vesperwrithe and Jamie need little of a page; this game needs a whole one, so its page is *fuller*:

| Piece | What it is | State |
|---|---|---|
| `games/velscour/ctx.js` | the whole 2D context: curves, widths, dashes, gradients, tiles, words, filters, shadows, `Path2D`, `DOMMatrix`. It keeps its state on the script's side and tells it only when something is drawn with it | done; `tests/velscour_ctx.mjs` holds it against Chromium, 19 drawings |
| `games/page/canvas.c`, `shape.c`, `text.c` | those orders carried out (numbers 29 to 40, `canvas.h`); letters by `vendor/stb_truetype.h`, kept once drawn | done |
| `games/velscour/css.js`, `dom.js` | the game's own style sheet read whole; elements, selectors, events, styles made anew only where something changed | done |
| `games/velscour/layout.js`, `motion.js` | where everything stands: block, inline, flex, grid, tables, floats of a tooltip; keyframes stepped 24 times a second, fades | done; `tests/velscour_page.mjs` holds every box of ten kept pages against Chromium's |
| `games/velscour/paint.js` | the page painted on a canvas over the game's, only where it changed; what is faded or filtered as one and does not change is kept | done; `tests/velscour_look.mjs` |
| `games/page/chip.c` | the game's canvases and the page are not painted by the processor but written down as lists and drawn by the graphics chip (`G.__chip(canvas)` marks one). See below | done; `tests/velscour_chip.mjs` |
| `games/velscour/entry.js` | what the console bundles in place of the game's own first file: the game, and what the pads need of it (`VV`) | done but for the pads |
| `games/velscour/pad.js` | the controller: walking, skills that aim by themselves, windows gone through with the stick, a keyboard on the screen | |
| the pack | the scripts in one file (esbuild), pictures made smaller, fonts, for the shelf (`own=1` in its `.game`: it stands on the left) | |

`page.js` has a line that begins `//@full`; the Makefile puts the fuller page's files there (`VSJS`). They stand *inside* its one closure, so they may use its block writer (`F`, `U`, `p`, `to`, `out`), its loader and its events.

**What will not be there at first:** what the game draws with three.js (WebGL 2, which a Pi 3's chip has not): the Sea of Sand, the Serpentine Tower, the Pirate Seas, the Mountainside, the Glacial Spires, the caves, the ghost train, some great beasts. The game reaches them by `import('three')` when they are entered.

## The graphics chip (`games/page/chip.c`)

The script writes orders into blocks (`page.js`); the drawing thread (`canvas.c`) reads them. For a canvas that is *the chip's* it does not paint: `chip_do` writes triangles into a `List`,
and the main thread plays the list with OpenGL (`chip_play`) when it shows the next picture. Four lists go round.

- **Textures.** Pictures lie together on pages of 1024 x 1024 (`place`), each in the size it is drawn at or half of it; large ones have a texture of their own (`SOLOS`). What was not used for a while makes room.
  Nothing over 2048 a side: a Pi 3's chip has no more. What is only used once goes on a page of the list's own, so that nothing the chip still reads is written over (that would stall it).
- **Runs.** What follows on another with the same texture and blending is one call. An order may move back past others (up to 24) whose places on a coarse grid it does not touch: about 100 calls a picture in town, 300 in a fight.
- **Shapes** are cut into triangles with a rim that fades over one dot (`soft`), so edges are smooth without multisampling. Box shadows are nine parts, discs one, lines of letters are kept whole and tinted.
  What it cannot (a path that cuts itself, some gradients) is painted aside by the processor and kept by what it was made of (`path_aside`).
- **Clips**: one convex shape is cut to in the triangles themselves; any other makes a mask (`masked`).
- **A canvas of the chip's is never read back.** `getImageData` on one gives nothing and says so once.
- `VS_CHIP=1` in the tests opens a chip without a screen (`chip_alone`); `shot` then reads what it drew.

**Memory.** What a chip draws it needs the dots of only once, so most of a picture's life it need not lie there whole (`canvas.c`, and only where the chip draws):

- `tidy()`, every fourth picture: what has not been needed for sixty pictures is **packed** (row by row: how many clear dots, how many others, and those). `cv_cut` takes a part out of it without unpacking the rest; `scrap` does so when a canvas is drawn on with a small part of
  one, `cv_read` when the script asks for a few dots. Files that were not needed for longer are let go of and read again when they are.
- What the chip has only ever asked for at half its size (`least`) is **kept at half its size** (`low`: how many times the sides have been halved; `dn(side, low)` is what lies there). `any_()` gives the dots as they lie, `real()` as they were: read again from the file, or drawn larger.
  Whoever adds an order that reads `px` uses `real()`, unless it knows about `low`.
- **Large sheets are read at half their size from the start**: `pack.py` writes their names into `coarse` (more than two million dots, three where they are creatures; the town's houses are not among them), and `ld_coarse` minds it where the console draws 720 lines. libwebp makes them smaller while it unpacks,
  so the whole never lies there. Seen beside the whole ones at 720 lines nobody can tell them apart; at 1080 (a Pi 4 with 2 GB or more) they are read whole.
- `press()`: a level being made asks for a hundred sheets between two pictures. More than 28 MB unpacked, and those used longest ago are packed at once.
- The chip's pages (`open_page` in `chip.c`): past five, the one with the least on it that is still drawn is cleared, and that little comes back onto a page with room. Before, twenty pages of 4 MB held 18 MB of what was drawn.
- `held` says all of this, and how much has been read, packed and unpacked since it was last asked; `mallopt` in `page.c` sees to it that what is let go goes back to the system.
- In the game's own scripts (`pack.py`): no unpacked copies of sheets (`decoded`), the recolouring done in C (`__recolor`), one other place's tiles kept and not two, the town's let go of in a dungeon, a sheet of helmets a class, the armour's sheets asked for one drawing at a time.

| at 720 lines, the most it ever took, here | before | now |
|---|---|---|
| the town | 657 to 691 MB | 427 to 435 |
| the catacombs | 606 to 624 | 410 to 430 |
| the dark forest | 596 | 419 to 451 |
| the castle's keep | 668 | 427 to 440 |

**A hundred of those are not the game's**: with `VS_CHIP=1` this machine draws with Mesa's software in the chip's place. A page that does next to nothing takes 79 MB without it and 194 with it. On a Pi 3 that is 310 to 340 MB. (Seen here only: not yet on a real one.)

## How to work on it

```
make build/velscour-game
node tests/velscour_ctx.mjs <folder with fonts/> out.png      # the 2D context beside the browser's
KEEP=<folder> node tests/velscour_page.mjs http://127.0.0.1:8123/ <folder with fonts/> [scene ...]      # every box beside the browser's; the game's repository served there. KEEP keeps the pages
node tests/velscour_look.mjs <KEEP folder> <the game's folder> <out> [scene ...]      # the painted page beside the browser's
node tests/velscour_chip.mjs <KEEP folder> <the game's folder> <out> [scene ...]      # the chip's picture beside the processor's
VS=<folder with game.js, assets/ and fonts/> VS_DRIVE=1 VS_CHIP=1 build/velscour-game      # by lines of text (games/page/page.c, `drive`):
```

`frames 60`, `eval <script>`, `shot <file.ppm> [layer]`, `pad <which> <button> <how far>`, `time` (what a picture cost since last asked), `toll` (what the chip was given), `held [n]` (memory: the script's, malloc's, the chip's, and the n largest pictures),
`prof` and `prof <file>` (where the script's time goes; `node tools/prof.mjs <file>`), `eval __why()` (what of the page was painted again since last asked, element by element). `VS_LOG=1` tells more.

The fonts are the game's own (Cinzel, Alegreya Sans; OFL) and Alegreya for what it calls Georgia: cut out of Google's variable ones at the weights the page asks for, with DejaVu Sans for signs.

**What it costs** (this machine; a Pi 3 is 8 to 10 times slower, and has four cores: script, drawing thread and chip go on at the same time), game at 960 x 540, page at 1920 x 1080:

| | script | drawing thread | runs |
|---|---|---|---|
| town | 3.1 ms | 2.7 ms | 100 |
| the dark forest, playing itself | 3.5 ms | 4.6 ms | 250 |
| the catacombs, depth 24, 250 monsters, playing itself | 6.3 ms | 4.3 ms | 300 |

## Learnt on the way

- `clip('evenodd')` was not heeded by `canvas.c` before: Vesperwrithe's lamps lit the inside of their pots. It is now, and that game's Clock Tower went from 0.164 % off the browser's to 0.000 %. A line after `closePath()` begins at that shape's first point, as in a browser.
- A browser's `middle` and `top` are measured in the em box (typographic ascent), `alphabetic` and the lines of a page in the rounded ascent and descent.
- `source-in`, `destination-in` and `copy` clear what lies *outside* the shape as well, for paths as for boxes.

- The game's `frozen()` copies every field a canvas has onto its picture: the player's own fields (`_i` and the like) must not be enumerable, or the hero and every monster vanish.
- `ctx.save()` is only told to `canvas.c` when a clip follows (`State.nat`). Whoever copies a state over another (`from`) after a clip must set `nat` again, or that clip is never undone.
- glibc keeps large blocks that were freed for later once it has seen a few (its mmap threshold grows to 32 MB): 200 MB of nothing, with a game that lets go of pictures by the hundred.
- A canvas that is drawn anew for every picture and is larger than a page (1024) got a texture of its own each time: 160 of 8 MB. Now one of its own size that has rested for three pictures is taken again (`alone` in `chip.c`).
- The title's fire was drawn at 1920 x 1080 by the processor though its flames are squares of 4.5 dots: two dots now, made larger by the chip.
- The game times its title by its song, and starts the next song when `ended` says so: the player's `Audio` had neither a place in the song nor an end.
- A box laid freely takes a share of its host's width (`max-width: 96%`), not of the room that is left beside it.
- What a page asks of the script's engine: `JSC_forceRAMSize` tells it how large the machine is; it lets rubbish lie by that.

## State: in work

**The owner paused it on 26 December 2026 and said on the 27th: "Keep working on Velscour port", "And then work on Vesperwrithe performance."** Nothing of it is on the console or on
the shelf yet. All that is below was seen on the machine this was written on; nothing on a real Pi 3.

**What works** (all by a controller, in the packed game, with the pictures looked at): the title with its fire and song, the warning page, choosing a class, writing a name with the on-screen keys, the town, walking, talking,
shops (buying, selling), the storage chest, bag, character, skill tree, talents, skill book and its choice of buttons, every page of the settings, the pause menu, Save & Quit, the way into the dungeon, fighting, potions, catching
the gilded critters, dying and coming back.

| File | What it is |
|---|---|
| `games/velscour/pack.py <checkout> <out> [scripts\|assets]` | makes the game's folder: scripts in one file, words about mice and keys changed to a pad's, sounds to Ogg, fonts, style. Every change is written down by the words it takes the place of, and it stops when one is not there any more |
| `games/velscour/pad.js`, `pad.css` | the controller: play, a gold frame that goes from thing to thing in every window, the wheel (View), the keys for a name, the hints |
| `games/velscour/entry.js` | what the pack starts from |
| `games/page/page.c` | the player. `VS_LINES=720`: 720 lines whatever the screen, made larger by the chip; by itself on a machine with under 1.5 GB. `VS_LINES=0`: never. `OWN_DRIVE` speaks the words of `tests/shelf_games.py` |
| `games/velscour/fonts/` | its fonts and their terms |

**What is left out**, to be told to the owner when it comes out: the places that are drawn in three dimensions from end to end (the Serpentine Tower, the Pirate Seas, the Depths' Edge, the Snowy Summit, the Mountainside, the Ghost Train), all other
three-dimensional figures (the game itself has flat ones for them), saving in the cloud, the view through the hero's eyes. The pack is about 440 MB, more than any other game on the shelf.

**What is to be done, in this order**

1. ~~Memory~~: done on 27 December 2026 (above).
2. **The shelf's entry**, `shelf/velscour/`: `about` (`own=1`; `with=../games/velscour` and `with=../games/page`), `build.sh` (the game at its commit with `git fetch --depth 1 --filter=blob:none` and a sparse checkout of `src css index.html tools assets/{audio,fx,props,sprites,tiles,ui}`;
   `make build/velscour-game`, `tools/esbuild.sh`, `pack.py`), `play.py`, its three pictures. `tools/shelf.sh needs` and `tools/setup.sh` have to gain `libwebp-dev`, `libjavascriptcoregtk-4.1-dev`, `mpg123`, `vorbis-tools`; `play.py` has to name the libraries that the console has beyond `HAS`.
3. **Tests**: `velscour_page`, `velscour_look` and `velscour_chip` again (they were last run before the controller), and one that plays it by a pad.
4. Every class's skills tried for faults; the Reliquary, the Jewel Box and the portals by a pad; `mask-image` in the ticker, the little arrow of `<details>`, typing into a field on a USB keyboard.
