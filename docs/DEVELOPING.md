# Working on it

How to get a working copy, try the console with no Raspberry Pi, and run every test. What the parts are: [ARCHITECTURE.md](ARCHITECTURE.md).

## Set up

```sh
tools/setup.sh games
```

On an empty Debian 13 or Ubuntu 24.04 (a Claude session in the cloud is one) this installs what is needed, builds the seven
programs and packs the three native games. It took 25 seconds in a container that had most of the packages, and a few minutes on an empty one is
normal. Without `games` it leaves the native games out: the console still runs, but their tiles cannot start.

- It needs the network: Debian's or Ubuntu's packages and `codeload.github.com` for the three games, `registry.npmjs.org` for esbuild.
- On Ubuntu 24.04 it also builds its own `cage` into `/usr/local/bin`. Ubuntu's (0.1.5) falls over when the picture changes size, and
  the console does that at every start. The card has 0.3 and needs nothing of the kind.
- The browser for web games on the desk is Chromium at `/opt/pw-browsers/chromium`, or whatever `$BROWSER` names.
- `make clean` throws away `build/`, **the packed games too**. Run `tools/setup.sh games` again afterwards.

## The desk: the whole console on a virtual screen

The real supervisor, compositor and screens, drawn in memory. No Pi, no monitor, no root.

```sh
tools/desk.sh start 1280x720            # or 1920x1080. Builds first
tools/press.sh =14 right a =3 +/tmp/x.png     # =n waits, a name presses, +file takes a picture, "type words" types
tools/desk.sh do state                  # any words of the socket
tools/desk.sh shot /tmp/now.png
tail /tmp/vesper-desk/log               # what the programs say
tools/desk.sh stop
```

- The start-up film takes about 7 seconds, and the first button only skips it: wait `=14` before pressing.
- Everything it keeps is under `$DESK` (`/tmp/vesper-desk`): settings, library, saves. Delete that folder for a first start.
- `SANE=1 tools/desk.sh start` builds with the address and undefined-behaviour sanitizers; faults land in the log.
- Buttons: `a b x y lb rb lt rt back start guide l3 r3 up down left right`.
- Pretend to be a small machine with `VV_RAM=900`, or another model with `VV_MODEL=<a file holding its name>`.
- Wi-Fi and Bluetooth pages: start `tests/fake_radio.py` first (its header says how); its networks' password is `lantern99`.

**Look at what you changed**, every time, at 1280 x 720: that is what a Pi 3 shows. `tools/film.sh out.png 16 .1` puts sixteen
moments of the screen on one sheet; `tools/sheet.py` puts pictures side by side.

**Filming** in full speed, however slow the machine, with sound:

```sh
tools/desk.sh start 1920x1080
tools/movie.sh build/start.mp4 boot 10
tools/movie.sh build/home.mp4 home 8 "2:right 3:right 4:a"
```

## Tests

All of them end with `0 faults`. "GitHub" says whether they run there on every push.

| Test | What it proves | Takes | GitHub |
| --- | --- | --- | --- |
| `python3 tests/web_test.py` | The Web Player against a made-up GitHub: add, play, update, keep, offline, hash checks | seconds | yes |
| `sudo tests/system_test.sh` | The scripts: updating and going back, choosing the sound card, starting, reporting | seconds | yes |
| `tests/home_test.sh` | The whole console by its buttons: start, hold, resume, end, last played first, the screensaver called and sent away | 1 min | yes |
| `python3 tests/show_test.py [build/show/cast.txt]` | The screensaver's script: every name, move and speck is there, and nobody is cut off on their way or on the stage before they came to it | seconds | yes |
| `python3 tests/resident_test.py` | What the residents of Home do: every movement, thing, speck and condition is there, and each has more than two hundred | seconds | yes |
| `tests/resident_play.sh` | The same played through, all of it, by all five, very fast and under the sanitizers | 2 min | no |
| `tests/show_play.sh [act ... \| 3/8]` | The acts themselves, a minute of each, under the sanitizers (3/8: the third of eight parts of all 318) | 5 min a part | no |
| `python3 tests/sounds_test.py` | Chosen sounds are listened to: own files of every kind, a game's, none, one that is gone; and the page where they are chosen. Needs the desk | 15 s | yes |
| `node tests/aces_parity.mjs build/aces-src 24` | Aces' rules in C against the browser's, event by event | 1 min | yes |
| `tests/aces_play.sh 25` | Aces plays itself forty times as fast. `SANE=1` too | 1 min | yes |
| `build/page-strips` (from `tests/page_strips.c`) | The page player's canvas: orders by luck, drawn at once and in strips by several threads, come out the same | seconds | yes |
| `build/page-beat` (from `tests/page_beat.c`) | The time a picture is given, on screens that are made up: even, in step with the clock, never back | a second | yes |
| `build/page-early` (from `tests/page_early.c`) | Pictures unpacked ahead of need, in far too little room; under the sanitizers | seconds | yes |
| `build/jwj-rows` (from `tests/jwj_rows.c`) | The canvas's fast row loops against the plain ones | seconds | yes |
| `python3 tests/jwj_play.py 12` | Jamie: 65 places under a mashed pad: no script fault, no still picture, no leak | 2 min | yes |
| `node tests/jwj_parity.mjs build/jwj-src 1/16` to `16/16` | Jamie's pictures against Chromium's, dot for dot | 16 parts; run several at once | no |
| `node tests/jwj_sound.mjs build/jwj-src` | Jamie's sound against Chromium's | 1 min | no |
| `python3 tests/vw_play.py [n] [lords or rooms]` | Vesperwrithe: every n-th room and every lord under a mashed pad: no fault, no still picture, no leak | 40 s for 12 | yes |
| `node tests/vw_parity.mjs <the browser game>` | Vesperwrithe's pictures against Chromium's (`only=road,hall`) | 1 min a dozen rooms | no |
| `python3 tests/velscour_heroes.py [hero ...]` | Velscour: every skill of every hero, cast at a foe: no fault, nothing the painter cannot do | 75 s a hero, three at once | no |
| `python3 tests/orphaxon_test.py [k/n]` | Orphaxon: every room (or each n-th) under a mashed pad, its rock against its script's own dot for dot, what a picture takes, and its echo | 2 min | no |
| `python3 tests/shz_soak.py` | Secret Handshake Z: four heroes, four times through its four places, by the chip and by the processor: what it holds comes out level | 4 min | no |
| `node tests/shz_parity.mjs <the browser game>` | Secret Handshake Z's pictures against Chromium's, eight places (`only=town,full`, `rows=1080` as on a Pi 5, `out=<folder>`) | 4 min | no |
| `python3 tests/shz_bench.py [scene ...]` | Secret Handshake Z: what a picture costs in town, while blocks are laid, and in late waves (`at=<build>,<another>` by turns) | 1 min a scene | no |
| `python3 tests/defense_soak.py` | Velscour Defense: every page, the whole album, ten cards at once and a battle, five times over: what it holds comes out level | 4 min | no |
| `python3 tests/velscour_soak.py` | Velscour: nine places one after another: what it holds comes out level | 5 min | no |
| `python3 tests/velscour_places.py` | Velscour: all 52 places: what a Pi's chip is sent and its processor paints for each picture | 5 min | no |
| `node tests/velscour_sound.mjs build/shelf/velscour` | Velscour's sound against Chromium's | 1 min | no |
| `python3 tests/lists_test.py` | What `games/page/lists.c` makes of a script: the same results, nothing touched that is no pattern | seconds | yes |
| `python3 tests/update_test.py`, and with `ui` | The console's own update against a made-up GitHub: found, cut off and gone on with, stopped, spoilt; with `ui`, said on home, asked for and shown on its way, on a desk (`SEEN=<folder>` keeps the pictures) | 45 s; 1 min | yes; no |
| `python3 tests/renew_test.py`, and with `game` | The updater of a game against a made-up GitHub; with `game`, Vesperwrithe itself, broken versions too | seconds; 20 s | yes |
| `python3 tests/old_card.py <system.tar.xz> <the browser game>` | **A card of 0.1.0 takes this version by itself**: its own updater, its own libraries, its games, and Vesperwrithe fetched whole. Root, 64-bit ARM | some minutes | yes |
| `python3 tests/retro_play.py` | Each console of old plays a game made for it: picture, pad, sound, save, kept moment, a packed one, a broken one. Needs `build/cores` | 40 s | yes |
| `python3 tests/cdogs_play.py` | C-Dogs: every mission of every campaign and every arena, one to four players; its speed, pads that come and go, its saves. Needs `tools/cdogs.sh build/cdogs-src build/cdogs` | 40 s | yes |
| `python3 tests/mrboom_play.py` | Mr. Boom: rounds with four pads, his songs, a kept moment, five minutes of play. Needs `build/cores` and `build/cdogs` (the songs) | 20 s | yes |
| `python3 tests/shelf_test.py` | The shelf as the console sees it: the list, a game fetched, a broken line, a damaged pack, a newer one, taken away. `ui`: its page, driven by buttons on a desk | 10 s, `ui` 60 s | the first |
| `python3 tests/shelf_games.py [game ...]` | Each game of the shelf: a pad gets it into its play, it has the whole screen, it ends when told, what it needs, its memory. `SEEN=<folder>` keeps the pictures. Needs `tools/shelf.sh build <game>` | 15 s each | with `shelf_through.py` |
| `python3 tests/shelf_through.py <packs>` | The same games by the way they take: packed, listed, fetched, unpacked, played | 20 s each | yes (`shelf.yml`) |
| `python3 tests/shelf_put.py` | How the shelf is put out, against a GitHub of the test's own | 2 s | yes (`shelf.yml`) |
| `python3 tests/homebrew_play.py` | The free games of the consoles of old: each opens, is heard, answers the pad for four minutes of its time, comes back to a kept moment, says whose it is. Needs `tools/homebrew.sh build/homebrew-src build/homebrew` | 20 s | yes |
| `python3 tests/files_test.py` | The helper behind *Files*: copies, moves, clashes, names, no room, stopped half way, links and paths that lead out. `mount` (as root): on drives that are really mounted. `desk`: the page by its buttons, sticks coming and going | 20 s, 20 s, 60 s | `desk` |
| `python3 tests/systems_test.py` | The same by the console's own buttons: tiles, pages, sticks, games sent from a browser and what is turned away, discs, the pause menu | 90 s | yes |
| `python3 tests/no_cursor.py` | A made-up mouse is moved about: no arrow is ever seen | 30 s | yes |
| `gcc -O2 -w tests/pads_test.c src/common.c -o build/pads-test && VV_SHARE=share build/pads-test` | Every make of controller, from its driver's names to what a game sees: 34 written down by hand, 288 of `share/pads.txt` | seconds | yes |
| `python3 tests/comments.py` | No code behind a `//` in the middle of a line | seconds | yes |
| `shellcheck` on `system/bin/*` | As in `.github/workflows/console.yml` | seconds | yes |
| `tests/card_test.py` | The finished card read the way a Pi 3's firmware reads it | seconds | yes |
| `tests/pi_boot.py` | The finished card started in an emulated Pi 3 (below) | 10 to 15 min | yes |

`gcc -O2 -w tests/jwj_rows.c games/page/shape.c games/page/text.c build/common.o $(pkg-config --cflags javascriptcoregtk-4.1) -o build/jwj-rows -lm -lpthread` builds that one,
`gcc -O2 -w tests/page_strips.c games/page/shape.c $(pkg-config --cflags javascriptcoregtk-4.1) -o build/page-strips -lm -lpthread` the other.

Which to run: anything in `src/web.c`, the first. Scripts in `system/bin`, the second and shellcheck. Anything else in `src/`, `home_test` and your own
eyes. `games/aces`: parity and play. `games/jwj`: rows, play, parity, sound. `image/`: push and wait. Always build with `make CFLAGS="-O2 -Werror"`: GitHub does.

### Something new for a resident to do

A line in `share/resident/doings.txt`; its head explains the language. `python3 tests/resident_test.py`, then look at it: with the desk running, `VV_DOING=<its name>` in the screens' environment plays it over and over (`VV_HOUR=23` makes it night).
A new thing to hold is a line in `PROPS` of `tools/make_residents.py`, a new movement one in `CLIPS` there; run that, and commit what it writes to `share/resident/`.

### The emulated Pi

QEMU's `raspi3b` runs the card's own kernel, device tree and system. It checks that the services come up, `/data` is made, the root cannot be
written to, a made-up controller is taken up and given to a game, the native games start and take a button, a USB stick is put in and a game is played from it, a report is written, the console
turns off, and a second start still has everything. It loads every driver a real board needs.

It has **no graphics chip, sound, Wi-Fi or Bluetooth**, and its clock says nothing about a real Pi's speed. Its pictures and the whole
serial log are kept as `seen-on-the-pi`. One rule for its test: type nothing at the serial port before a shell listens there. The port goes deaf for good, and the Pi looks frozen though it runs.

## The tools

| Tool | |
| --- | --- |
| `setup.sh`, `desk.sh`, `press.sh`, `film.sh`, `movie.sh`, `sheet.py` | Above |
| `ci.sh [commit]` | Waits for GitHub's run of a commit and says how it went; logs in `build/ci/`. `JOBS_ONLY=1` does not wait |
| `beats.py <wav>` | A sound as numbers, to cut a film to it |
| `game_fetch.sh`, `aces_*`, `jwj_*`, `vw_pack.sh`, `esbuild.sh` | The native games: [NATIVE_GAMES.md](NATIVE_GAMES.md) |
| `show_guests.py <kept> build/show` | The screensaver's guests out of Secret Handshake Z and Velscour: fetches only the sheets it needs, at the commits `shelf/shz/build.sh` and `shelf/velscour/build.sh` name. `WEIGH=1` says what each of them takes; a picture may have 2048 rows, and Velscour's has 2004 |
| `show_bake.py`, `sound_bake.py` | The screensaver's cast and the sounds to choose from, out of the three packed games (`setup.sh games` and `image/build.sh` run them) |
| `show_film.sh <act> <seconds> <out.png or .mp4>` | One act as a sheet of pictures or a film |
| `cores.sh <work> <out> [name ...]` | Builds the emulators from their sources ([OLD_CONSOLES.md](OLD_CONSOLES.md)) |
| `sdl.sh`, `cdogs.sh`, `cdogs_cover.py` | Games made elsewhere: SDL to be linked into them, C-Dogs, its pictures ([PORTS.md](PORTS.md)) |
| `shelf.sh`, `shelf_pics.py` | The games that can be fetched: built, packed, put out; their pictures ([SHELF.md](SHELF.md)) |
| `homebrew.sh <work> <out>`, `mrboom_cover.py` | Builds the free games of the consoles of old from their sources; Mr. Boom's pictures ([PORTS.md](PORTS.md)) |
| `make_systems.py [id ...]` | Draws the consoles of old for their tiles and pages |
| `make_art.py`, `make_backgrounds.py`, `bake_thumbs.sh` | Paint what is in `share/art` and `share/backgrounds` |
| `warm.py`, `no_llvm.sh` | Used by `image/build.sh`: what is read ahead; the stand-in for LLVM |

`make_backgrounds.py` and some of `make_art.py` need a checkout of `Agilancer/vesperwrithe`, which they only read.

## Recipes

- **A setting**: a line in `share/settings.default`, a row in the settings page of `pages.c`, and `apply` if a script has to act on it (`vesper-apply`).
- **A background made of pictures**: a line in `S` of `src/ui/scene.c`; `python3 tools/make_backgrounds.py <vesperwrithe>`; with the desk running, `tools/bake_thumbs.sh <id>`. Look at it on home and behind a page.
- **A background that is reckoned** (the Blood Moon, the Watcher ...): all in `src/ui/skies.c`. A program for the graphics chip in `F` (its head says what it is handed), a function that
  sets it off with `light()` and draws over it, a line in `K` with the rows it is drawn in, and a line with no layers in `S` of `scene.c`. Then `tools/bake_thumbs.sh <id>` (its small picture: 12 KB at most, for an update has little room), its name in `README.md`, and the list in `tools/bake_thumbs.sh`. Four things to keep to:
  only what OpenGL ES 2 has (no `texelFetch`, no arrays of constants); no motion that needs more than 30 pictures a second; and the cost: `tools/sky_cost.sh <mesa>` counts what a Pi 3
  makes of it. Steps times rows times rows should stay below about 65 million (so 280 steps at 480 rows, 370 at 420); an `if` that parts the picture in two is worth it.
  And the fourth: **it runs on a Pi 3, and does more on a Pi 5** (`rich()`). There the canvas has the screen's own rows (up to 1080, `scene_draw`), the program is compiled with `RICH` defined (put what only a Pi 5 should
  work out between `RI` and `RX`: another octave, another layer, finer grain), and `nn(few, many)` says how many of something to draw over it. Look at both: `VV_MODEL=<a file that says "Raspberry Pi 5 Model B">` makes any machine
  one, for `vesper-ui`, the desk and `tools/sky_cost.sh` alike. In a program, `H(uv)` reads the noise unblurred (for a value that belongs to a whole cell: the blurred kind leaves a seam round every cell), `NS(uv)` reads it
  round a middle without the seam where the angle jumps (declare `sb` as the others do), and `C`, `L`, `Q`, `U`, `T`, `A`, `B`, `D` are taken. There is room for 64 programs (`effect` in `gfx.c`) and 64 backgrounds (`th` in `pages.c`).
  A console that cannot keep up draws the skies in fewer rows by itself (`fine` in `scene_draw`; it says so in the log).
- **Shine** (the light that runs round what is in hand, sparks, names that arrive letter by letter, the band between two pages): `src/ui/shine.c`. All of it must ask `calm()` first, which is *Effects: calm* in Settings or *Moving backgrounds: off*.
  It has two levels, and `rich()` beside `calm()` is the one place that chooses: false on a Pi 3 or 4, true on a Pi 5. Write the plain form first, so that it costs a Pi 3 a few small glows and no picture of its own while nothing is pressed; then, under `rich()`, more of the same (more sparks, longer tails, dust near the eye) or what only a chip with room to spare may be asked for (`frost()` in `gfx.c` reads the screen back and blurs it at a quarter of its size, for the page behind a sheet). The light of the game in hand (`light_of`, `wash`) is sixty-four dots by thirty-six, blurred once when the game in hand changes, and laid down as two or three glows: both levels have it. Look at both: `VV_MODEL=<a file holding "Raspberry Pi 5 Model B Rev 1.0">` in the desk's environment, and the same with a Pi 3's name. Neither form has been timed on a real chip.
- **A sound**: replace the file in `share/sounds` (48 kHz, stereo, 16 bit). The owner makes these; what each is for is in [sounds.json](sounds.json), as they described it. If the start-up track changes, change `start-up.cues` with it and film the start.
- **An act for the theatre**: write it in `share/show/skits.txt` (its head explains the language; `build/show/cast*.txt` list everybody and what they can do), then `tests/show_test.py`, and look at it with `tools/show_film.sh`. Somebody new, or a new move: `tools/show_bake.py`, `tools/show_guests.py`. All 318 with the sanitizers: `tests/show_play.sh 1/8` to `8/8`. Whoever was painted standing and has no steps hops along by themselves, and lies down when thrown (`hops`, `lain`).
- **A page**: a `Page` in `pages.c`: `open`, `draw`, `key`, `tick`. Draw in 1080 units, set `moving` while something is on its way, put its buttons in `hints`.
- **A web game that ships**: `share/library/<id>.game` with its pictures beside it ([GAMES.md](GAMES.md)).
- **A native game**: [NATIVE_GAMES.md](NATIVE_GAMES.md#another-native-game).
- **A Debian package on the card**: the list `P` in `image/build.sh`. Raise `share/os`, since an update cannot bring it.
- **A service**: a unit in `image/rootfs/etc/systemd/system`, wanted by `vesper-later.target`, never by the start.
- **Something new said while waiting**: `note "..."` in a script, `note()` in `vesperd`, `step()` in `web.c`, `stage` in `boot.c`.

**One desk at a time as root.** Two of them share a process group for their games (`cg_setup` in `vesperd.c`), and the one that ends its game ends the other's as well: games that go back to home by themselves, `ended (137)` in the log. A console has only the one.

## How the code is written

- C11, no libraries beyond those in the `Makefile`. Long, dense lines are the house style; keep to it rather than reformat.
- **A `//` comment goes at the end of its line.** One in the middle takes the code after it along, silently: that is how the console forgot which game was played last, from its first commit on ([LESSONS.md](LESSONS.md)).
- `-Wall -Wextra -Werror`. Files are written whole beside the old one and renamed (`write_atomic`, `kv_save`).
- A pointer from `kv_get` dies at the next `kv_set` or `kv_free`.
- Nothing in the screens' loop may wait: network, Bluetooth and disk go through threads or non-blocking calls.
- Scripts are plain `sh` for what is on the card (there is no bash to rely on there), `bash` in `tools/` and `tests/`.
