# The native games

Three of the owner's browser games run on the console with no browser, each done the way that suited it:

| | Aces of the Hollow | Jump World Jamie | Vesperwrithe |
| --- | --- | --- | --- |
| Source | `Agilancer/aces` | `Agilancer/jwj` | `Agilancer/vesperwrithe` |
| How | Written again in C for 1920 x 1080 | The game's own scripts, run by JavaScriptCore; the page round them written in C | As Jamie, in the same player |
| Why | A turn-based card game: small rules, and the browser version is laid out for a phone | A big game of levels and bosses, 384 x 216: writing it again would have made another game | Bigger still, 480 x 270, and still being made: it has to take over new versions by itself |
| Code | `games/aces/` | `games/page/`, `games/jwj/` | `games/page/`, `games/vesperwrithe/` |
| Program | `/usr/lib/vesper/aces` | `/usr/lib/vesper/jwj` | `/usr/lib/vesper/vesperwrithe` |
| Pack | `/usr/share/aces` (76 MB) | `/usr/share/jwj` (4.5 MB) | `/usr/share/vesperwrithe` (385 MB) |
| Saves | `home/.local/share/aces/` | `home/.local/share/jwj/save.json` | `home/.local/share/vesperwrithe/save.json` (all under `/data/vesper`) |

**No art or script of either game is in this repository.** `games/<it>/SOURCE` names a repository and a commit; `tools/game_fetch.sh` gets
exactly that when a card is built and refuses anything else. Never change those repositories from here.

## Aces of the Hollow

| File | |
| --- | --- |
| `rules.c`, `rules.h` | Cards, fights, the road: the browser game's sums, in the same order, down to its random numbers |
| `data.inc` | Its tables, written by `tools/aces_data.mjs`. Never by hand |
| `main.c` | The loop, menus, saves |
| `road.c` | The map of a land, fire, pedlar, shrine, rewards |
| `fight.c` | The Slab: plays back what the rules say has happened, then asks for the next move |
| `fx.c`, `look.c`, `snd.c`, `pad.c` | Blows; cards, frames and letters; sound; controllers |

- It draws with the screens' own `gfx.c` and `window.c`: a change there is a change here. Run both.
- **The story is a coroutine** (`ucontext`): a screen's code reads from top to bottom and calls `frame()` whenever it hands a picture over. What an effect keeps (a `Ramp`, say) must outlive the call: no compound literals.
- The pack (`tools/aces_pack.py`) holds every card at the size it is shown, the small things on a few sheets, sounds played ahead of time (`tools/aces_sounds.mjs`) and the music.
- `ACES=<folder>` its pack, `ACES_PACE=.05` hurry, `ACES_KEYS=<pipe>` buttons from a pipe, `ACES_QUICKHELP=1`, `ACES_RATE=1` pictures a second in the log.
- Look at one place: `tools/aces_desk.sh 1920x1080 "run 3 7 0 0 200" 1 a 3 shot:/tmp/x.png`; the tool's header lists its words.

**Taking over a newer version:**

1. Put the new commit in `games/aces/SOURCE`; `rm -rf build/aces-src; tools/game_fetch.sh aces build/aces-src`.
2. `node tools/aces_data.mjs build/aces-src >games/aces/data.inc`.
3. `make && node tests/aces_parity.mjs build/aces-src 24`. It plays whole journeys through both and names the first event that differs: carry that change of `src/cards.js`, `battle.js` or `run.js` over into `rules.c`.
4. `python3 tools/aces_pack.py "$PWD/build/aces-src" build/aces`, look at it on the desk, `tests/aces_play.sh 25`.
5. If its title, cards or wall changed, `tools/aces_cover.py`. Raise `share/os` if the pack changed, and `VV_VERSION`.

## The player of browser games (`games/page/`)

One small program round JavaScriptCore, shared by Jamie and Vesperwrithe. Each game adds a few lines of C (`jwj.c`, `vw.c`) and what only it asks of a page (`own.js`).

| File | |
| --- | --- |
| `page.js` | The page a game believes it is in: canvases, pictures, Web Audio, gamepads, keyboard, storage, timers, `fetch`. Only what is asked for |
| `canvas.c` | The 2D canvas on a thread of its own, on the processor: at these sizes that is quicker than telling the graphics chip |
| `synth.c` | Web Audio's oscillators, filters, envelopes, echo and compressor, as Chromium works them out |
| `music.c`, `load.c` | Music read as it plays (`stb_vorbis`); pictures unpacked by threads (`libdeflate`, linked in: an older card has not got it) |
| `lists.c` | `[a, b]` taken apart by place before a game's scripts are run, around a fault in the script engine (its head tells which). Vesperwrithe only: `VW_LISTS=0` leaves it out |
| `page.c` | JavaScriptCore, the window, the loop, controllers, saves (written by a thread, so no picture waits for the card), and the tests' way in |

- `page.js` writes drawing orders into blocks of words; `canvas.c` carries them out in order. Sound works the same way.
- **Script and drawing overlap.** Drawing goes on beside the script on another core. If it is not done within 13 ms the next picture's script begins while it is being finished, and pictures are shown one later: a frame
  then takes as long as the longer of the two, not as long as both (`live` in `page.c`, `cv_show` in `canvas.c`).
- Settings start with the game's own letters, `JWJ` or `VW`: `VW=<folder>` its pack, `VW_QUERY="play=new&room=road"` what would stand behind the `?` in its address, `VW_STATS=1` how long pictures take, `VW_SEED=<n>` fixed luck.
- `VW_DRIVE=1`: no window; it is played by lines of text: `frames 60`, `race 300 0` (as fast as they come, overlapped), `pad 0 0 1` (pad, button, value), `key ArrowRight 1`, `eval <script>`, `shot <file.ppm>`, `hash`, `wav <file>`,
  `time`, `quit`.

## Jump World Jamie

- `tools/jwj_pack.py` puts the game's scripts together and hands its slowest inner loops to C (`FASTER`). Each replacement must match the source **exactly once**, or packing stops.
- `tools/jwj_bake.py` paints the world map once (`JWJ_DUMP=<file>`). In the browser that is done at every start.

What was measured: 61 places against Chromium, at worst 0.06 % of the dots apart. On GitHub's ARM machine a picture takes about 1 ms where 16.7 are allowed; the slowest single
pictures (20 to 345 ms) are when a place is first built. **How this is on a real Pi 3 is not known yet**: its processor is several times slower. To find out, build a card
whose `share/library/jwj.game` says `exec=exec env JWJ_STATS=1 "$VV_LIB/jwj"`, have the owner play and write a report, and read its log.

**Taking over a newer version:**

1. Put the new commit in `games/jwj/SOURCE`; `rm -rf build/jwj-src; tools/game_fetch.sh jwj build/jwj-src`.
2. `python3 tools/jwj_pack.py build/jwj-src build/jwj`. If it stops, it names the replacement that no longer fits: read the game's new loop and change both the pattern and its C twin.
3. `python3 tools/jwj_bake.py build/jwj`; `python3 tests/jwj_play.py 12`. A script fault names what the page is missing: add it to `page.js`.
4. `node tests/jwj_parity.mjs build/jwj-src 1/16` to `16/16`, and `tests/jwj_sound.mjs`.
5. `tools/jwj_cover.py` if its cover should change. Raise `share/os` if the pack changed, and `VV_VERSION`.

## Vesperwrithe

- `tools/vw_pack.sh <the browser game> build/vesperwrithe` copies what the game's entry does not `skip`, writes `listing` (every file's git hash) and `version`, and puts the scripts together into `game.js` with esbuild
  (`system/bin/vesperwrithe-build`, `tools/esbuild.sh`: pinned, checked by its sum). `slab.js` stands in for three.js, which the game uses for one thing: doors that turn.
- Nothing in the game is changed for the console. **Its owner goes on making it; the console takes what is on `main`.**

What was measured: 56 rooms against Chromium, 330 pictures, at worst 0.11 % of the dots apart; 63 rooms and 32 lords under a mashed pad, no fault. A picture costs 0.8 to 2 ms on the machine this was written on; memory 270 to 400 MB.
**On a real Pi 3** it runs, "pretty close" to smooth says the owner (0.6.0, 26 December 2026); how close in figures nobody has measured there yet. Entering a room takes the longest.
**What it costs, room by room:** `python3 tests/vw_bench.py 20` (every twentieth room, 17 s; `only=<room>,...`, `bin=<another build>` to compare). A Pi 3 takes eight to twelve times what it says and has 16.7 ms for the longer of the two columns.
**A door that swings** was the dearest thing in a picture: the script waited for the drawing to be done and then drew 2600 triangles itself. Now it says what is to be drawn and goes on (`h_slab`), and the drawing's thread does it in its turn (`slab`, order 41): 3.0 ms of script became 0.8, the same dots.

**The updater** (`renew` and `back` in `src/web.c`):

1. *Look for an update* on the game's sheet runs `vesper-web renew vesperwrithe`. It asks GitHub for the head of `main`. The repository has no releases, so what is on `main` is what is out.
2. It fetches only files that differ from the card's own, each checked against its git hash, and lays them in `/data/vesper/games/vesperwrithe/coming`.
3. The entry's `build` line puts the scripts together **on the console** and plays four places of the game with no window. A fault there, a promise refused with nobody to hear it, or a picture of one colour means the version needs a newer console: it is thrown away and nothing has changed.
4. Then it is renamed to its commit, `current` points to it and `before` to the last one. *Go back to the version before* swaps the two.

A version holds only what differs, so it is good over that very card only (`over=` in its `version`): with a newly written card it is passed over and the card's own is played. A card made before the game came with it has nothing at all;
then everything is fetched (`over=none`), and home says "Has yet to be fetched".

**Taking over a newer version for the card:** put the commit in `games/vesperwrithe/SOURCE`; `tools/game_fetch.sh vesperwrithe <dir>`; `tools/vw_pack.sh <dir> build/vesperwrithe`; `python3 tests/vw_play.py 1` (`GAME=<folder>`: a pack that lies elsewhere) and
`node tests/vw_parity.mjs <dir>`. A script fault names what the page is missing: add it to `page.js`. No need to raise `share/os`: older cards fetch it themselves.

## Another native game

Only when the owner names one. (Of the open source games in [MORE_GAMES.md](MORE_GAMES.md) they have chosen all that may be shipped: [PORTS.md](PORTS.md) says how those are done.) What it must do:

1. Be a program that opens one full-screen Wayland window (`win_open` in `src/ui/window.c`, or any toolkit) and stops within four seconds of `SIGTERM`, having saved.
2. Say `shown` when its first picture is up: `tell_console("shown")`.
3. Read controllers named `Velscour Vesper Pad 1` to `4` through evdev, and follow them when they come and go. All have the buttons of an Xbox 360 pad. The guide button never arrives.
4. Play sound to ALSA's `default`, and give it back when it ends.
5. Keep its saves under `$XDG_DATA_HOME` or `~/.local/share/<id>`, written beside and renamed.
6. Expect to be frozen at any moment, for hours, and to go on: take time steps from the clock, but cap them.

What it needs here: a rule in the `Makefile` and a line in `install`; `share/library/<id>.game` with a cover (640 x 360), a face (512 x 512) and a wide picture; its pack in `image/build.sh` and in
`tools/desk.sh`; its place in `tools/warm.py`; a test that plays it; a few steps in `tests/pi_boot.py`.

Which way to go: a game drawn small on a 2D canvas with sound made in Web Audio can take Jamie's way, in `games/page/`, as Vesperwrithe did. One that uses WebGL, video or a layout of
HTML elements cannot; it stays in the Web Player, or is written again like Aces.
