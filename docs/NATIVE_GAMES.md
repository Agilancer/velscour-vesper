# The native games

Two of the owner's browser games run on the console with no browser, each done the way that suited it:

| | Aces of the Hollow | Jump World Jamie |
| --- | --- | --- |
| Source | `Agilancer/aces` | `Agilancer/jwj` |
| How | Written again in C for 1920 x 1080 | The game's own scripts, run by JavaScriptCore; the page round them written in C |
| Why | A turn-based card game: small rules, and the browser version is laid out for a phone | A big game of levels and bosses, 384 x 216: writing it again would have made another game |
| Code | `games/aces/` | `games/jwj/` |
| Program | `/usr/lib/vesper/aces` | `/usr/lib/vesper/jwj` |
| Pack | `/usr/share/aces` (76 MB) | `/usr/share/jwj` (4.5 MB) |
| Saves | `home/.local/share/aces/` | `home/.local/share/jwj/save.json` (both under `/data/vesper`) |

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

## Jump World Jamie

| File | |
| --- | --- |
| `browser.js` | The page the game believes it is in: canvases, Web Audio, gamepads, keyboard, storage, timers. Only what it asks for |
| `canvas.c` | The 2D canvas on a thread of its own, on the processor: at 384 x 216 that is quicker than telling the graphics chip |
| `synth.c` | Web Audio's oscillators, filters, envelopes, echo and compressor, as Chromium works them out |
| `main.c` | JavaScriptCore, the window, the loop, controllers, saves (written by a thread, so no picture waits for the card), and the tests' way in |

- `browser.js` writes drawing orders into blocks of words; `canvas.c` carries them out in order. Sound works the same way.
- `tools/jwj_pack.py` puts the game's scripts together and hands its slowest inner loops to C (`FASTER`). Each replacement must match the source **exactly once**, or packing stops.
- `tools/jwj_bake.py` paints the world map once. In the browser that is done at every start.
- `JWJ=<folder>` its pack, `JWJ_QUERY="level=7"` or `"arena=velscour"` what would stand behind the `?` in its address, `JWJ_STATS=1` how long pictures take, `JWJ_SEED=<n>` fixed luck, `JWJ_DUMP=<file>` for the bake.
- `JWJ_DRIVE=1`: no window; it is played by lines of text: `frames 60`, `pad 0 0 1` (pad, button, value), `key ArrowRight 1`, `eval <script>`, `shot <file.ppm>`, `hash`, `wav <file>`, `time`, `quit`.

What was measured: 61 places against Chromium, at worst 0.06 % of the dots apart. On GitHub's ARM machine a picture takes about 1 ms where 16.7 are allowed; the slowest single
pictures (20 to 345 ms) are when a place is first built. **How this is on a real Pi 3 is not known yet**: its processor is several times slower. To find out, build a card
whose `share/library/jwj.game` says `exec=exec env JWJ_STATS=1 "$VV_LIB/jwj"`, have the owner play and write a report, and read its log.

**Taking over a newer version:**

1. Put the new commit in `games/jwj/SOURCE`; `rm -rf build/jwj-src; tools/game_fetch.sh jwj build/jwj-src`.
2. `python3 tools/jwj_pack.py build/jwj-src build/jwj`. If it stops, it names the replacement that no longer fits: read the game's new loop and change both the pattern and its C twin.
3. `python3 tools/jwj_bake.py build/jwj`; `python3 tests/jwj_play.py 12`. A script fault names what the page is missing: add it to `browser.js`.
4. `node tests/jwj_parity.mjs build/jwj-src 1/16` to `16/16`, and `tests/jwj_sound.mjs`.
5. `tools/jwj_cover.py` if its cover should change. Raise `share/os` if the pack changed, and `VV_VERSION`.

## Another native game

Only when the owner names one. What it must do:

1. Be a program that opens one full-screen Wayland window (`win_open` in `src/ui/window.c`, or any toolkit) and stops within four seconds of `SIGTERM`, having saved.
2. Say `shown` when its first picture is up: `tell_console("shown")`.
3. Read controllers named `Velscour Vesper Pad 1` to `4` through evdev, and follow them when they come and go. All have the buttons of an Xbox 360 pad. The guide button never arrives.
4. Play sound to ALSA's `default`, and give it back when it ends.
5. Keep its saves under `$XDG_DATA_HOME` or `~/.local/share/<id>`, written beside and renamed.
6. Expect to be frozen at any moment, for hours, and to go on: take time steps from the clock, but cap them.

What it needs here: a rule in the `Makefile` and a line in `install`; `share/library/<id>.game` with a cover (640 x 360), a face (512 x 512) and a wide picture; its pack in `image/build.sh` and in
`tools/desk.sh`; its place in `tools/warm.py`; a test that plays it; a few steps in `tests/pi_boot.py`.

Which way to go: a game drawn small on a 2D canvas with sound made in Web Audio can take Jamie's way, and `browser.js`, `canvas.c` and `synth.c` are meant to be shared then. One that uses WebGL, video or a layout of
HTML elements cannot; it stays in the Web Player, or is written again like Aces.
