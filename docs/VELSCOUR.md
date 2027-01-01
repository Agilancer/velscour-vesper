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
| `games/velscour/entry.js` | what the console bundles in place of the game's own first file: the game, and what the pads need of it (`VV`) | done |
| `games/velscour/pad.js` | the controller: walking, skills that aim by themselves, windows gone through with the stick, a keyboard on the screen | done; `shelf/velscour/play.py` plays by it |
| the pack | the scripts in one file (esbuild), pictures made smaller, fonts, for the shelf (`own=1` in its `.game`: it stands on the left) | done: `games/velscour/pack.py`, `shelf/velscour/` |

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
- `press()`: a level being made asks for a hundred sheets between two pictures. More than 28 MB unpacked, and those used longest ago are packed at once. **What cannot be packed is not counted against the rest**: floors have no clear dots, a forest has 26 MB of them,
  and with them counted the 28 were always passed: what a fight draws was packed and unpacked again for every picture (970 MB in one keep; 54 now).
- `files()`: more than 24 MB of *files* in their packed form, and those used longest ago go altogether; they can be read again. Never one that was drawn within the last two hundred pictures: a castle that is being made needs more than 24 MB of them at once, and read each a dozen times.
- The chip's pages (`open_page` in `chip.c`): past five, the one with the least on it that is still drawn is cleared, and that little comes back onto a page with room. Before, twenty pages of 4 MB held 18 MB of what was drawn.
- **What was large and is not asked for any more goes** (`rest()` in `chip.c`, once a picture): a texture of its own after two seconds, the last page after ten. The title's forty flames held 76 MB for as long as one played: every measurement that
  began past the title had missed them. (A lower ceiling for the pages was tried, nine: small pieces went up again and again, 214 MB of packing in one fight. Do not.)
- **A box filled with tiles** (`tiles()` in `chip.c`) is so many pictures of the tile, cut to the box. The abyss under the sheer drops (ten places) is four layers of tiles over the whole screen, and they drift: before, the processor painted each of them anew for every picture (15 MB sent up a picture, 100 KB now), and because
  each had held still a moment before, the chip kept them all: 64 pages, 256 MB. It looked right and passed every test but the one for memory, by luck, in one run of three. **So look at what is sent up in every place**, not in a few: `python3 tests/velscour_places.py` does (52 places, `toll`'s "sent up"), and calls more than 1 MB a picture a fault.
- **A blurred shadow or a filter on something that is drawn anew for every picture** takes two or three canvases of the whole screen (`_aside` in `ctx.js`): made, painted by the processor and sent up each time. The speech bubbles had one: 7 MB a picture whenever anybody talked, 0.1 now. `pack.py` draws them three soft rims instead,
  and nobody can tell them apart. The game's other six shadows are on things painted once and kept. A newer Velscour: look for `shadowBlur` and `ctx.filter` in what is new.
- `held` says all of this, and how much has been read, packed and unpacked since it was last asked; `mallopt` in `page.c` sees to it that what is let go goes back to the system.
- **`__sweep()`** (`H.sweep`, `page.c`): the game says that now is a good moment to clear up. `pack.py` has it say so behind the loading screen, before a level is built and when it is ready: the engine collects what nobody refers to (it takes no notice by itself of the pictures that hang on its small objects: 24 MB lay there), and the chip lets go of every texture that rested for half a second.
- In the game's own scripts (`pack.py`): what was cut out of a castle's sheets (`cutCache`, `flipCache`, `scaledCache`, `tentCache`) goes with the sheets when the castle is left: it held on to one recoloured set, 11 MB packed, for each colour a castle comes in; the baked floor of a place that was left goes when the next is drawn (19 MB for each, and as much on the chip); no unpacked copies of sheets (`decoded`), the recolouring done in C (`__recolor`), one other place's tiles kept and not two, the town's let go of in a dungeon, a sheet of helmets a class, the armour's sheets asked for one drawing at a time.

| at 720 lines, the most it ever took, here | before | now |
|---|---|---|
| the town | 657 to 691 MB | 427 to 435 |
| the catacombs | 606 to 624 | 410 to 430 |
| the dark forest | 596 | 419 to 451 |
| the castle's keep | 668 | 427 to 440 |

Those begin in the place itself, and count the libraries. **A whole session holds more**: the title, a hero chosen, the town, the portal, a cellar, a fight, the menu came to 575 MB, then 475 to 500, now 431 to 445 (`shelf/velscour/play.py`; and with a castle after it, see below).

**One place after another**, for as long as one likes, must come out level: `python3 tests/velscour_soak.py` lets a hero go by himself three times through a castle, the dark forest and a castle's keep. What the program holds of its own after each, in MB (libraries not counted; 100 more of those here, most of them the picture driver of a machine without a chip):

| | castle | forest | keep | castle | forest | keep | castle | forest | keep |
|---|---|---|---|---|---|---|---|---|---|
| before | 468 | 462 | 440 | 560 | 530 | | and on, 60 to 70 more a round | | |
| now | 481 | 507 | 478 | 551 | 549 | 506 | 567 | 540 | 532 |

**What its scripts' compilers take** (27 December 2026). The play test held 446 MB one time and 590 the next, and the pack was not put out. It looked like luck, or like pictures; it was neither:

- The script engine compiles what runs often twice more, ever better, on threads of its own. `generateCastle` is one function of seven hundred lines, called once for a castle: its loops made the engine compile all of it, and for that moment it took 100 to 160 MB. The script's own heap
  stayed at 45 MB, the painter, the chip and the picture loader did not stir. Now what is longer than 8000 steps is left to the first compiler, and the later two have one thread each (`JSC_...` in `main`, `page.c`; only on a machine with 1 GB). A castle: 538 MB before, 430 to 448 now, and there in 2.5 s and
  not 3.3; the script's time for a picture is the same.
- Large pictures that lie idle on the chip hold 40 MB at most, not 72 (`LARGE` in `chip.c`): some 35 MB more when windows and skills follow one another. No place sends its chip more for it.
- **The test went wherever the portal led**, a cellar one time and a castle the next. It is on fixed ground now: town, catacombs (431 to 445 MB, limit 540), and then the largest castle of the ten, Goldspire, which it never saw on purpose before (557 to 579, limit 600). The three figures stand in its last line.

*How it was found*: a thread in the player that writes down, each time the program is larger than ever, what the painter, the chip, the loader and `malloc` hold; then the engine's own count (`held` in the drive) between the lines of `generateCastle`. What grew was in none of them. Packing idle pictures once more, by deflate, was
tried and thrown out: they are paintings, 6 MB became 2.5.

The first round fills what the game keeps on purpose (the hero's looks, its windows, the sheets of one castle). For a moment, while a castle is built, it is some 150 more. The open country round a castle is the largest place there is.
What the console does about the rest: three quarters of its memory again as compressed memory (`zram`), into which goes whatever was not touched for long.

**A hundred of those are not the game's**: with `VS_CHIP=1` this machine draws with Mesa's software in the chip's place. A page that does next to nothing takes 79 MB without it and 194 with it. On a Pi 3 that is 310 to 340 MB. (Seen here only: not yet on a real one.)

## The sound (`games/page/music.c`, `synth.c`)

The game plays 400 short recordings as a browser's `AudioBufferSourceNode`s: at any pitch (`playbackRate`), twenty at a time, through filters and two compressors. The player had one place for a song and a synthesiser.

- `mu_sound`, `mu_want`: a recording is unpacked by a thread of its own when it is first wanted; 10 MB of them are kept, the one that was used longest ago goes first, never one that is still being heard. Their lengths are read from the Ogg pages, without unpacking, as the script asks at once.
- `synth.c`: `BUF` nodes play such a recording, or one the script made itself, with a curve through four samples at any rate; peaking filters; a state for every compressor; detuning by events. At a rate of 1 and 48 kHz the old way is untouched, so Jamie sounds as before.
- `page.js`: 64 of the script's own buffers lie at the painter's; more, and the one used longest ago makes room. Recordings over 16 seconds stay songs, read as they are played.

`node tests/velscour_sound.mjs build/shelf/velscour` plays six scenes in Chromium and here and holds the waves against one another (1.000 for recordings, one or twenty; notes by bands, half a decibel apart at most).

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

**What was found on 1 January 2027** (on the machine this was written on, shared with others; not on a Pi). The same fight, the same luck, each picture the least of three runs:

| It cost | Why | Now |
|---|---|---|
| 50 to 150 ms in the middle of a fight, again and again | sheets that others are cut from were let go of after two to five seconds and read from their file again | one that had to be read again is kept, packed, twice as long each time (`keeps` in `canvas.c`); with more than 1.5 GB all are kept for minutes |
| most of the way into a place | sixty sheets unpacked by one thread while three cores waited | ahead of need, by three threads (`load.c`): a castle 2.3 to 3.1 s before, 1.1 to 2.1 now |
| a third of the painting | pictures turned or made larger, a colour at a time | four at once (`four`), the same number to the last |
| a clip as large as the screen, blank from the system seventeen times a picture | | three are kept and only what was written on is wiped |
| a third of the script in town | the news that runs over it has variables of its own, and got a new set with every step: it was laid out anew with all in it | the set is kept where nothing in it changed (`alike` in `css.js`) |

| | script, before and now | painting, before and now | slowest of a hundred, painting |
|---|---|---|---|
| town | 1.75, 1.11 ms | 0.66, 0.55 | 15, 6 |
| catacombs | 5.6, 3.6 | 4.5, 2.7 | 41, 15 |
| castle | 3.8, 3.4 | 1.9, 1.3 | 50, 30 |
| dark forest | 5.9, 6.2 | 5.6, 4.8 | 97, 69 |

**What the places in three dimensions would take**: three.js asks for WebGL 2. The Pi 5's chip has OpenGL ES 3.1, and scripts and chip are on one thread here, so some 150 of its calls could be handed through; it would want a canvas of its own beside `chip.c`'s lists, models and pictures in the pack that are left out now, and a proof against a browser for every place. Not begun.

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

## State: on the shelf from version 0.7.0 on

The owner paused it on 26 December 2026 and said on the 27th: *"Keep working on Velscour port"*, then *"And then work on Vesperwrithe performance."* It is built, packed and put out like every game of the shelf ([SHELF.md](SHELF.md)); a console
older than 0.7.0 is told that it needs that version. **All that is below was seen on the machine this was written on; nothing on a real Pi 3.**

**What works** (all by a controller, in the packed game, with the pictures looked at): the title with its fire and song, the warning page, choosing a class, writing a name with the on-screen keys, the town, walking, talking,
shops (buying, selling), the storage chest, bag, character, skill tree, talents, skill book and its choice of buttons, every page of the settings, the pause menu, Save & Quit, the way into the dungeon, fighting, potions, catching
the gilded critters, dying and coming back; every skill of all nineteen heroes.

| File | What it is |
|---|---|
| `shelf/velscour/` | the shelf's entry: `about`, `build.sh` (the game at its commit, a sparse checkout; `pack.py`; the player), `play.py`, three pictures out of the game |
| `games/velscour/pack.py <checkout> <out> [scripts\|assets]` | makes the game's folder: scripts in one file, words about mice and keys changed to a pad's, sounds to Ogg, fonts, style. Every change is written down by the words it takes the place of, and it stops when one is not there any more |
| `games/velscour/pad.js`, `pad.css` | the controller: play, a gold frame that goes from thing to thing in every window, the wheel (View), the keys for a name, the hints |
| `games/velscour/entry.js` | what the pack starts from |
| `games/page/page.c` | the player. `VS_LINES=720`: 720 lines whatever the screen, made larger by the chip; by itself on a machine with under 1.5 GB. `VS_LINES=0`: never. `OWN_DRIVE` speaks the words of `tests/shelf_games.py` |
| `games/velscour/fonts/` | its fonts and their terms |

**Its tests**

```
tools/shelf.sh build velscour                      # once: build/shelf/velscour, 440 MB. After a change to the scripts only: ESBUILD=$PWD/build/esbuild python3 games/velscour/pack.py <checkout> build/shelf/velscour scripts
python3 tests/shelf_games.py velscour              # 40 s: from the warning to Save & Quit by a pad; no fault, its memory, its ending, what it keeps
python3 tests/velscour_heroes.py [hero ...]        # every skill of every hero at a foe; 75 s a hero, three at once. SEEN=<folder> keeps a picture of each
python3 tests/velscour_soak.py                     # 5 minutes: nine places one after another; what is held must come out level
python3 tests/velscour_places.py [id,id,...]       # 5 minutes: all 52 places, a talk and a fight in each: what the chip is sent and the processor paints for a picture; nothing falls over, no picture is missing
node tests/velscour_sound.mjs build/shelf/velscour # the sound beside the browser's
```

**What is lower than in a browser**: 720 lines, the largest sheets at half their size, no shockwaves that bend the picture (each would have a Pi 3's chip put the whole picture down and take it up again: `flushDistort`). **On a Pi 5** the shockwaves, the black holes and the shimmer over a fire are back (`__bend` in `ctx.js`, `ring_` in `chip.c`), and with 2 GB or more it draws 1080 lines and whole sheets, as a Pi 4 does.

**What is left out**, to be told to the owner: the places that are drawn in three dimensions from end to end (the Serpentine Tower, the Pirate Seas, the Depths' Edge, the Snowy Summit, the Mountainside, the Ghost Train), all other
three-dimensional figures (the game itself has flat ones for them), saving in the cloud, the view through the hero's eyes. The pack is about 440 MB, more than any other game on the shelf.

**What is still to be done**: how it runs on a real Pi 3 (ask the owner; `VS_LOG=1` in its `exec` line tells more in the log); the Reliquary and the Jewel Box by a pad; `mask-image` in the ticker, the little arrow of `<details>`, typing into a field
on a USB keyboard. A newer Velscour: put the commit in `shelf/velscour/build.sh`, and `pack.py` says which of its changes no longer fit.
