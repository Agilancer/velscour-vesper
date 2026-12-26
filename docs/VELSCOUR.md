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
| `games/velscour/dom.js`, `css.js`, ... | a document: elements, selectors, the game's own style sheet, layout (block, inline, flex, grid, tables), painted on a canvas over the game's | next |
| `games/velscour/pad.js` | the controller: walking, skills that aim by themselves, windows gone through with the stick, a keyboard on the screen | |
| `games/velscour/chip.c` | the game's main canvas is not painted by the processor but written down as a list and drawn by the graphics chip, at 960 x 540, then enlarged | |
| the pack | the scripts in one file (esbuild), pictures made smaller, fonts, for the shelf (`own=1` in its `.game`: it stands on the left) | |

`page.js` has a line that begins `//@full`; the Makefile puts the fuller page's files there (`VSJS`). They stand *inside* its one closure, so they may use its block writer (`F`, `U`, `p`, `to`, `out`), its loader and its events.

**What will not be there at first:** what the game draws with three.js (WebGL 2, which a Pi 3's chip has not): the Sea of Sand, the Serpentine Tower, the Pirate Seas, the Mountainside, the Glacial Spires, the caves, the ghost train, some great beasts. The game reaches them by `import('three')` when they are entered.

## How to work on it

```
make build/velscour-game
node tests/velscour_ctx.mjs <folder with fonts/> out.png      # ours beside the browser's
VS=<folder with game.js and fonts/> VS_DRIVE=1 build/velscour-game      # by lines of text: frames, eval, shot, pad ... (games/page/page.c, `drive`)
```

The fonts are the game's own (Cinzel, Alegreya Sans; OFL) and Alegreya for what it calls Georgia: cut out of Google's variable ones at the weights the page asks for, with DejaVu Sans for signs.

## Learnt on the way

- `clip('evenodd')` was not heeded by `canvas.c` before: Vesperwrithe's lamps lit the inside of their pots. It is now, and that game's Clock Tower went from 0.164 % off the browser's to 0.000 %. A line after `closePath()` begins at that shape's first point, as in a browser.
- A browser's `middle` and `top` are measured in the em box (typographic ascent), `alphabetic` and the lines of a page in the rounded ascent and descent.
- `source-in`, `destination-in` and `copy` clear what lies *outside* the shape as well, for paths as for boxes.

## State

The 2D context is done and checked. No page yet, so the game does not start. Nothing of it is on the console yet.
