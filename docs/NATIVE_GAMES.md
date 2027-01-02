# The native games

Three of the owner's browser games run on the console with no browser, each done the way that suited it:

| | Aces of the Hollow | Jump World Jamie | Vesperwrithe |
| --- | --- | --- | --- |
| Source | `Agilancer/aces` | `Agilancer/jwj` | `Agilancer/vesperwrithe` |
| How | Written again in C for 1920 x 1080 | The game's own scripts, run by JavaScriptCore; the page round them written in C | As Jamie, in the same player |
| Why | A turn-based card game: small rules, and the browser version is laid out for a phone | A big game of levels and bosses, 384 x 216: writing it again would have made another game | Bigger still, 480 x 270, and still being made: it has to take over new versions by itself |
| Code | `games/aces/` | `games/page/`, `games/jwj/` | `games/page/`, `games/vesperwrithe/` |
| Program | `/usr/lib/vesper/aces` | `/usr/lib/vesper/jwj` | `/usr/lib/vesper/vesperwrithe` |
| Pack | `/usr/share/aces` (76 MB) | `/usr/share/jwj` (4.5 MB) | `/usr/share/vesperwrithe` (461 MB) |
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
| `pace.c` | What time a picture is given, and when it is begun (below). Aces uses it too |
| `page.c` | JavaScriptCore, the window, the loop, controllers, saves (written by a thread, so no picture waits for the card), and the tests' way in |

- **Large pictures are drawn in strips, by three cores** (`later`, `late_go` in `canvas.c`). What goes onto a canvas of 100 000 dots or more (Vesperwrithe's 640 x 360 and 480 x 270) is not drawn at once but written down, and then carried out
  32 rows at a time by the drawing's thread and two helpers. Inside a strip the order is kept, and no strip has to do with another, so the picture is the same dot for dot. A strip fits into the 512 KB the Pi 3's cores share, a whole picture does not.
  Whatever cannot be written down (letters, paths, patterns), reads the canvas, or changes a picture that is still to be drawn from has the strips carried out first: `writes[]` in `run` says which orders those are. **A new order that touches a canvas's dots must be entered there.**
  `VS_HANDS=0` to `3`: how many helpers; `-1`: nothing is put off. After a change: `build/page-strips` (`tests/page_strips.c`), also under the thread and address sanitizers; its head tells how. Not used where the graphics chip draws (Velscour).
- **Even pictures** (`pc_beat`). The word that the screen wants a picture comes now a little sooner, now a little later. Jamie and Orphaxon step sixty times a second with a millisecond to spare: by the clock one picture had no step in it and the next had two.
  A picture is now given the time at which the screen asks for it, in whole steps of the screen's own pace. `tests/page_beat.c` tries it on screens that are made up; `VW_BEAT=0` leaves it out.
- **Begun late** (`pc_late`). A picture need only be done when the screen comes for it. Where there is time to spare it is begun up to 8 ms later, so that what the player did meanwhile is in it; where one came late for that, not for a good while. Not where the chip draws the game, but on a Pi 5. `VW_LATE=0`. The `smooth:` line says how much.
- **Ahead of need** (`Game.ahead` in `page.h`, `load.c`; Velscour and its Defense). What a game draws straight from its files was unpacked at the first drawing, by the drawing's thread, while the script waited. Now three threads do it as soon as it is asked for, and it lies there packed. After a change: `tests/page_early.c` under the sanitizers.
- **`strong()`** (`page.c`; `H.strong` in the scripts) is the one place that says whether this is a Pi 5. What only that one can carry hangs on it and nothing else may: a Pi 3 keeps what it has.
- `cv_share(n, f, u)` does n pieces of work with all hands, for a game's own job on the drawing's thread (`cv_game`).
- **How smoothly it ran stands in the log**, and so in the owner's report: a line `smooth: ...` every five minutes and at the end (`smooth` in `page.c`): pictures that came late, the script's and the drawing's middle, one in twenty and most, the processor's speed
  and heat, whether the power supply was too weak, and in which place it was roughest (`Game.where`).
- `page.js` writes drawing orders into blocks of words; `canvas.c` carries them out in order. Sound works the same way.
- **Script and drawing overlap.** Drawing goes on beside the script on another core. If it is not done within 13 ms the next picture's script begins while it is being finished, and pictures are shown one later: a frame
  then takes as long as the longer of the two, not as long as both (`live` in `page.c`, `cv_show` in `canvas.c`).
- Settings start with the game's own letters, `JWJ` or `VW`: `VW=<folder>` its pack, `VW_QUERY="play=new&room=road"` what would stand behind the `?` in its address, `VW_STATS=1` how long pictures take, `VW_SEED=<n>` fixed luck.
- `VW_DRIVE=1`: no window; it is played by lines of text: `frames 60`, `race 300 0` (as fast as they come, overlapped), `pad 0 0 1` (pad, button, value), `key ArrowRight 1`, `eval <script>`, `shot <file.ppm>`, `hash`, `wav <file>`,
  `time`, `quit`.

## Jump World Jamie

- **A level is painted while its card stands** (`remember` and `QUICK` in `games/jwj/own.js`). The game painted it in one go after the card, with the screen black: four fifths of the time it took to get in. Its `prerender` is taken apart as the script is loaded and done a few tiles a picture; the rooms behind its doors follow while he
  plays. The same dots (all forty levels were laid beside the old way). It lives in the program, so an update brings it. `JWJ_QUICK=0`: as packed. Where a newer version of the game no longer fits, the log says `quick: src/tiles.js does not fit any more` and it is painted in one go again.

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
- Nothing in the game's repository is changed for the console. **Its owner goes on making it; the console takes what is on `main`.**
- **A few dear lines are done otherwise as the scripts are loaded** (`QUICK` in `own.js`: what is looked for, what stands in its place; `VW_QUICK=0` leaves them all out). They are in the player and not in the pack, so a console's own update brings them, and they work on
  versions of the game it fetches later. What does not fit a newer version any more is left as the game has it, slower and right; the log then says `quick: <name> does not fit any more` and `tests/vw_play.py` fails. Mend the pattern then.

- **Its recorded sounds** (since 29 December 2026 in the game): 571 MP3s in 98 files (`src/sfxData.js`, `sampler.js`). The script takes a piece out of a file, `music.c` knows that piece by where it lies (`mu_cut`) and unpacks it beside the script; what reads an MP3 is the card's own libmpg123, which every card has because of Aces
  (`mp3` in `vw.c`; the other games' players do not ask for it). Before, the game could not have them and **said nothing of it**: `python3 tests/vw_sound.py` looks for every one, lays the waves beside ffmpeg's and lets a room's sound go round for a minute and a half.
- **On a Pi 5** it keeps the sheets of up to 96 foes, a twelfth of the memory (256 MB at most), where the game has 12 and 64 MB for a phone's sake: who is met again is there at once (`sheets` in `own.js`, `h_room` in `vw.c`). Its play test as a Pi 5: `VV_MODEL=<a file saying Raspberry Pi 5 Model B> MOST=520 python3 tests/vw_play.py 3`.

What was measured (1 January 2027, the game at `c770c03`): 168 rooms against Chromium, 1008 pictures, at worst 0.11 % of the dots apart, and one foe (the jester of `carnival_7`) whose sheet comes at another moment in the browser each time; 834 rooms and 33 lords under a mashed pad, no fault. A picture costs 0.8 to 2 ms on the machine this was written on; memory 270 to 400 MB.
**On a real Pi 3** it runs, "pretty close" to smooth says the owner (0.6.0, 26 December 2026); how close in figures the log's `smooth:` lines will tell from 0.7.0 on. Entering a room took the longest.
**What it costs, room by room:** `python3 tests/vw_bench.py 20` (every twentieth room, 17 s; `only=<room>,...`, `bin=<another build>` to compare). A Pi 3 takes eight to twelve times what it says and has 16.7 ms for the longer of the two columns.
**A door that swings** was the dearest thing in a picture: the script waited for the drawing to be done and then drew 2600 triangles itself. Now it says what is to be drawn and goes on (`h_slab`), and the drawing's thread does it in its turn (`slab`, order 41): 3.0 ms of script became 0.8, the same dots.
**What was found on 27 December 2026** (`prof` in the drive, `tools/prof.mjs`). `vw_bench.py 40 jobs=1`, 0.6.0 against 0.7.0, 19 rooms, in ms, **on the machine this was written on and not on a Pi 3**: going into a room 16 to 5, its first pictures 19 to 12,
the drawing's middle 0.74 to 0.53 and one in twenty 1.4 to 1.6 (the threads wake each other; on a Pi 3 the work itself weighs ten times as much and the waking does not), the script's middle 0.66 to 0.59 and one in twenty 1.7 to 1.3.
The heaviest room that was found, 1400 pictures as fast as they come: 3.5 to 2.2 ms a picture.

| It cost | Why | Now |
| --- | --- | --- |
| 16 % of the script (by the sampler) | every picture drawn was stamped with `performance.now()`, four hundred times a frame | the frame's own time (`stamps`) |
| 13 % of it | the map in the corner was made of all thousand rooms, sixty times a second | made every eighth tick, or when he goes on (`mini`) |
| 15 ms at a new area, 20 at some rooms (ten times that on a Pi 3) | pictures in other colours, dot by dot in the script, out of what it read back: an area's undead, the night about the moon, the flash of who is hit | the drawing's threads do it where the picture lies (`tones`, `frame`, `table`, `night`; `dye` in `vw.c`) |
| most of the drawing | six to nine times the screen's dots a picture, layer after layer, on one core | strips, on three |

All of it was laid beside the scripts as they are, some 4000 pictures of about twenty rooms and fights: not one dot differs. What still takes time: building a room, its songs, the first picture of each foe.

**The updater** (`renew` and `back` in `src/web.c`):

1. *Look for an update* on the game's sheet runs `vesper-web renew vesperwrithe`. It asks GitHub for the head of `main`. The repository has no releases, so what is on `main` is what is out.
2. It fetches only files that differ from the card's own, each checked against its git hash, and lays them in `/data/vesper/games/vesperwrithe/coming`.
3. The entry's `build` line puts the scripts together **on the console** and plays four places of the game with no window. A fault there, a promise refused with nobody to hear it, or a picture of one colour means the version needs a newer console: it is thrown away and nothing has changed.
4. Then it is renamed to its commit, `current` points to it and `before` to the last one. *Go back to the version before* swaps the two.

A version holds only what differs, so it is good over that very card only (`over=` in its `version`): with a newly written card it is passed over and the card's own is played. A card made before the game came with it has nothing at all;
then everything is fetched (`over=none`), and home says "Has yet to be fetched".

**Taking over a newer version for the card:** put the commit in `games/vesperwrithe/SOURCE`; `tools/game_fetch.sh vesperwrithe <dir>`; `tools/vw_pack.sh <dir> build/vesperwrithe`; `python3 tests/vw_play.py 1` (`GAME=<folder>`: a pack that lies elsewhere) and
`node tests/vw_parity.mjs <dir>`. A script fault names what the page is missing: add it to `page.js`. No need to raise `share/os`: older cards fetch it themselves.

## Orphaxon

`Agilancer/Orphaxon`, twelve places and 143 rooms, 640 x 360. It is not on the card but on [the shelf](SHELF.md) (`shelf/orphaxon/`, a pack of a few MB), and runs in the player above. Nothing in `games/page/` was changed for it, so that no other game has to be fetched again.

| File | |
| --- | --- |
| `shelf/orphaxon/build.sh` | Fetches the game at one commit, changes ten small places (`swap`: each must be there exactly once), makes one file of its scripts. **A newer version of the game:** raise the commit there, run the two tests, merge; consoles are then offered it |
| `games/orphaxon/orphaxon.c` | What was too slow for a Pi 3 as a script: `rock` (a square of a room, 128 x 128; the same dots as the script's), `dark` (the dark over every picture with a hole for each light: half of all the drawing before), `glow` |
| `games/orphaxon/own.js` | The canvas on the page, `transform`, sound without a key pressed first, and the echo |
| `shelf/orphaxon/play.py`, `tests/orphaxon_test.py` | A round through all twelve places; every room |

- **The echo.** The game asks for a convolver with 2.6 seconds of noise. There is none in `synth.c`, and one would cost a Pi 3 too much: eight delays that feed each other stand in for it, as loud (0.406) and as wide, dying away a little sooner (8 dB after half a second; the noise 5).
- **What a picture takes** on the machine this was written on (a processor without the Pi's quick ways): script 0.5 ms, drawing 1.5 ms; 1.4 to 1.6 million dots laid down, about as many as Vesperwrithe's. At most 220 MB.
- **What is left:** the first door into a new place reads that place's sheet dot by dot (`prepare` in its `src/big.js`): 30 to 80 ms here, so perhaps half a second on a Pi 3, while the screen is black. If a real one shows it, that belongs into `orphaxon.c` next.
- Its menus and hints name a pad's buttons from the first word on. Settings begin with `OX`.

**Controllers.** `own.js` hands the game one pad: whichever of the four is in use. Its words name the buttons as they are printed on that one (`__btn`; whose it is stands in `<run>/pads`, which `vesperd` writes from 0.8.1 on; on an older console they are Xbox names).

## Secret Handshake Z

`Agilancer/shz`: heroes on one couch hold a stockpile against the dead, with blocks, towers and guns. On [the shelf](SHELF.md) (`shelf/shz/`, a pack of 34 MB, 30 of it sound), in the player above. 960 x 540 dots, twice over a television; on a Pi 5 (`strong()`) 1920 x 1080, as a browser has them, which shows where the camera draws back.

| File | |
| --- | --- |
| `shelf/shz/build.sh` | Fetches the game at one commit, changes it in some ninety small places (`swap`: each must be there exactly once), makes one file of its scripts. **A newer version of the game:** raise the commit there, read its whole difference (a swap may still fit and mean nothing any more), run the tests below, look at the pictures, merge |
| `shelf/shz/sounds.py` | Its recordings come as a few long MP3s: 758 short takes and 19 loops are cut out of them, as Ogg. The witch, the chef and the headliner have none of their own yet: the game puts theirs together out of others |
| `games/shz/alone.js`, `bank.js` | Stand in for `src/net/lan.js` (there is no network here: the owner wants it played on one couch. So nobody is asked whether to host or to join, and nothing says where others get in) and `src/audio/bank.js` |
| `games/shz/own.js` | The page, one number for each pad, words as pictures, and the script's side of what follows |
| `games/shz/shz.c` | `below`: the city under the rooftops in perspective, and `wall`: its walls. The **wardrobe** (`kind`, `dress`, `compose`): the sheets of numbered dots, and every figure, hero and tower coloured and laid together out of them by the drawing's threads. `marks`: lines, rings, bands, pools, ropes, lamps, words and outlines, laid out dot by dot. `h_seats`: how many may play |
| `games/shz/chip.patch` | Laid over a copy of `games/page/chip.c` when it is built (as Velscour Defense does it): pages of 2048 dots. If that file changes, the patch may not fit: the build then stops |
| `shelf/shz/play.py` | Seven games at once: an evening of four; two seats; what C draws against what the script draws, dot for dot; the three new classes, each of their towers, one raised to level 60 by the button, the handshake, the book; the first three waves by two pads and two by four, by buttons alone; a save of the version before (`tests/shz_old_save.json`) |
| `tests/shz_soak.py`, `tests/shz_parity.mjs`, `tests/shz_bench.py` | Four rounds through every place; eight places beside the same in Chromium; what a picture costs, build against build |

- **Two may play on a Pi 3** (and a Zero 2, which is one), **four on every later one**: the owner's word. `h_seats` reads the machine's name; `SHZ_SEATS=2` says it for a test. Who presses A first is in; the title says how many may, and nobody is invited to a seat there is not.
- **A controller each.** Two of one make are told apart by their place, not their name. One that is lost stops the game for all, says whose it is, and is taken back by its hero when it returns; any other may take the hero over. A menu obeys only who opened it. To the game a controller whose stick has never moved has none: its cross walks then.
- **Beside Chromium** (`tests/shz_parity.mjs`, up to 420 steps of a fight, the same luck in both): 0.00 to 0.07 % of the dots differ. Over the rooftops 4 to 8 %: there a browser has its graphics card paint the city, and smooths what is far down; here the game's own other painter is followed.
- **What a picture takes**, the same version of the game (6f533d2) before and after January 2027, on the machine this was written on (**not a Pi**; `tests/shz_bench.py`): the script, in ms, the middle, one in twenty, one in a hundred, the most; and how often the chip is asked:

  | | before | after | asked | held |
  | --- | --- | --- | --- | --- |
  | two heroes, 34 towers, 44 of the dead | 1.3, 2.5, 3.5, 7.1 | 1.1, 1.7, 2.0, 2.2 | 422 to 149 | 509 to 326 MB |
  | four, 56 towers, 69 | 2.0, 3.4, 4.4, 9.8 | 1.8, 2.7, 3.3, 3.9 | 558 to 347 | 468 to 405 MB |
  | four, 77 towers, 119 (the second run on a busier machine) | 2.9, 4.4, 7.7, 9.9 | 2.9, 4.4, 6.1, 6.9 | 728 to 379 | 485 to 444 MB |

  **On a real Pi it has not been seen.** Its `smooth:` line is the first thing to read.

| It cost | Why | Now |
| --- | --- | --- |
| most late pictures of a late wave | the game keeps 420 dressed figures (here 280) and lets the 80 go that were used longest ago. With 120 of the dead in clothes of their own all are in use: a hundred were coloured anew in one picture, every few seconds | what nobody has looked at for two seconds goes (`tidy`) |
| 5 to 10 ms now and then | figures coloured dot by dot by the script when first seen, and towers laid together when they grow | the wardrobe: the script only says what is wanted |
| half of the drawing, 400 to 700 KB sent up a picture | the game fills a path of hundreds of little boxes for a ring or a line, which a browser likes; the chip cannot, so the processor painted each aside | `marks`: few boxes that cover the same dots |
| half of the chip's orders | each figure on another page than the one behind it | larger pages; a tower's outlines first for its body, then for its head |
| a pause of 5 to 10 ms every second or so | 90 MB of sheets in the script engine's keeping, and too little room for it | the sheets are C's; twice and a half the room (`exec` in `about`) |
| a run over the rooftops: 2.7 s until it began | 272 walls painted window by window | `wall`, by all hands: 0.3 s. The other places take a half to two thirds of what they did |

- **What it holds:** 250 to 365 MB, 430 for a moment (the tests see some 160 more, Mesa's software in the chip's place: hence `MOST`). What a place was built from goes 0.3 s after it stands.
- `globalCompositeOperation = 'screen'`, which the game uses for its lamps, is no word of `page.js`: `own.js` adds it.
- Settings begin with `SHZ`.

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
