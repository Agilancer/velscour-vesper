# Velscour Vesper — notes for Claude

A games console for 64-bit Raspberry Pis (3 and later, one card for all; and a second card made for the Pi 5 alone, `FLAVOUR=pi5`, `docs/RELEASING.md`). **New here? Read `docs/HANDOFF.md` first**: what stands, what is unproven, what comes next, the
owner's wishes. Then as needed: `docs/ARCHITECTURE.md` (how it works), `docs/DEVELOPING.md` (set up with `tools/setup.sh games`, desk, tests, tools), `docs/RELEASING.md` (the card,
versions, updater), `docs/NATIVE_GAMES.md`, `docs/PORTS.md` (games made elsewhere), `docs/GAMES.md` (web games), `docs/LESSONS.md` (faults and their causes: before removing what looks odd). `README.md` is for its owner.
Keep them true: a change that makes a line of them wrong changes that line in the same commit, and what a real Pi has shown goes into HANDOFF and LESSONS.
**The rule everything answers to: a game gets the machine.** Nothing of ours may run, wake or stay in memory while a game is played unless it must.

## The parts
- `src/vesperd.c` (root, never stops): starts `cage`, the screens and the game; reads the controllers (`src/pads.c`) and gives games virtual Xbox 360
  pads; holds the game in its own cgroup under the menu. Its header lists the socket's words. Keep it about a megabyte.
- `src/ui/` (`vesper-ui`, C and OpenGL ES 2, no toolkit): the screens. The program leaves when a game is up and is started again for the menu, so a start
  must stay under half a second on a Pi 3: read little, make sounds and glyphs when first needed. 1080 units high, whatever the screen (`gfx.h`).
  `pages.c` the pages, `ports.c` what stands on home and the folder of the ports, `widgets.c` rows, keyboard, sheets, `net.c` Wi-Fi (iwd) and Bluetooth (BlueZ), `sound.c` its sounds (the owner's files, or what somebody chose instead), `show.c` the screensaver.
- `src/web.c` (`vesper-web`): the Web Player: `play|serve|keep|drop|renew|back <id>`, `add <where>`, `scan <name>`, `shelf list`, `get <id>`.
- `games/aces/` (`aces-game`, installed as `<lib>/aces`): Aces of the Hollow, native, 1920x1080, on the screens' own `gfx.c` and `window.c`. `rules.c` is the
  browser game's rules to the letter (`data.inc` from `tools/aces_data.mjs`); `main.c` the loop, menus and saves, `road.c` the map and its stops, `fight.c` the
  Slab, `fx.c` the blows, `look.c` its pictures, `snd.c`, `pad.c`. The story runs as a coroutine: `frame()` hands the turn to the loop. Its art is never in
  this repository: `tools/game_fetch.sh aces` gets the browser game at the commit in `games/aces/SOURCE`, `tools/aces_pack.py` packs it into `/usr/share/aces`.
  Raising that commit: `node tools/aces_data.mjs <aces> >games/aces/data.inc`, then parity, and raise `share/os` if the pack has changed.
- `games/page/`: the player of browser games, JavaScriptCore with no browser round it, shared by Jamie (`games/jwj/`, installed as `<lib>/jwj`) and Vesperwrithe (`games/vesperwrithe/`, `<lib>/vesperwrithe`). `page.js` is the page they think
  they are in, `canvas.c` the 2D canvas (a thread of its own, no graphics chip), `synth.c` Web Audio, `music.c`, `load.c` (after a change `tests/page_early.c` under the sanitizers), `pace.c` (even pictures; `tests/page_beat.c`), `lists.c` (a way round a fault of the script engine), `page.c` window, pads, saves. A change there is a change to both: run both games' tests. Their scripts are never in this
  repository: `tools/game_fetch.sh` gets them at the commit in `SOURCE`; `tools/jwj_pack.py` (hands Jamie's slowest loops to C: each replacement must match exactly once), `tools/jwj_bake.py`; `tools/vw_pack.sh`.
- `games/orphaxon/`: Orphaxon in the same player, but fetched from the shelf (`shelf/orphaxon/`), not on the card. A change to `games/page/` makes a new pack of it and of Velscour (440 MB for every console that has it): not lightly. `docs/NATIVE_GAMES.md`.
- `games/shz/`: Secret Handshake Z, the same way (`shelf/shz/`): two seats on a Pi 3, four on later ones. `python3 tests/shz_soak.py` besides its play test.
- `games/defense/`: Velscour Defense (`shelf/velscourdefense/`, `docs/DEFENSE.md`), in Velscour's player with `page.patch` laid over a copy of it, so that Velscour's own pack stays as it is. `python3 tests/defense_soak.py` besides its play test.
- **The consoles of old** (`docs/OLD_CONSOLES.md`): seventeen tiles (`type=system`), one table (`src/systems.c`), one player (`games/retro/player.c`, `<lib>/retro <system>`) for libretro cores that `tools/cores.sh` builds from their own sources at fixed commits.
  The nine of 0.10.0 (Nintendo 64, GameCube, Dreamcast, PlayStation 2, WonderSwan, PSP, Neo Geo Pocket and its Color, Nintendo DS) are made for a Pi 5: five of their cores draw with the graphics chip itself, on a canvas and in an OpenGL context of their own that the player hands them (`hw_ask`, `hw_make`, `hw_room`, `theirs`, `ours`), and the N64, the GameCube and the PlayStation 2 need OpenGL ES 3. **A Pi 3 is given none of the nine** (the owner's word; `late`, `sys_there`). The PlayStation 2 alone needs its maker's start-up file (`sys_lacks`), which is never shipped: its test brings a home-made one. What is changed in a core: `games/retro/<core>.patch`. Their cores and tiles are not in the update's first file but in *the rest* (below).
  **No game of a console's maker or its publishers, and no start-up file, is ever committed, shipped or linked to**; the eight free ones that come with the first eight are in `games/homebrew/LIST` (`tools/homebrew.sh`, `tests/homebrew_play.py`; code, pictures and music must each say their terms). The tests play games made for them in `tests/roms.py`. Their pictures are our own drawings with no maker's name or mark (`tools/make_systems.py`). `src/drop.c` listens on the
  network only while *Add games* is on the screen; keep it so. Snes9x and Genesis Plus GX may not be sold: say so where it matters.
- **Files** (the owner's wish of 31 December 2026: "very user friendly", by a controller): the page is `src/ui/files.c`, the work is done by `src/files.c` (`vesper-files`, root, started by vesperd at the word `files`), and what may only be looked at and what a drive can hold is `src/files.h`, which both ask. Root believes nobody there: every path is walked folder by folder, no link followed; keep it so. A stick is writable only while something is written to it. After a change `python3 tests/files_test.py`, the same with `mount` (as root) and with `desk`.
- **Games made elsewhere** (`docs/PORTS.md`; the owner chose every game in `docs/MORE_GAMES.md` that may be shipped): built from their makers' source at the commit in `games/<id>/SOURCE` with `console.patch` and `own.c`, by `tools/<id>.sh`, every library inside
  (`tools/sdl.sh`). C-Dogs SDL: `tools/cdogs.sh build/cdogs-src build/cdogs`, then `python3 tests/cdogs_play.py` must report 0 faults. Mr. Boom is a core (`tools/cores.sh`, `games/mrboom/console.patch`; `tests/mrboom_play.py`). Never send patches, issues or comments to a project that wants no machine-made ones (C-Dogs is such).
- **The games' shelf** (`docs/SHELF.md`): games that do not come with the console, each a pack of its own in the release `shelf`, fetched from *More games* (`src/ui/shelf.c`, `vesper-web shelf|get`). `shelf/<game>/` says how each is built; `shelf/own.c` goes into all of them;
  `tools/shelf.sh build|pack|list|due|put`, `.github/workflows/shelf.yml`. A new one needs no version of the console. `python3 tests/shelf_games.py <game>` must report 0 faults, and its pictures must be looked at.
- **Vesperwrithe renews itself when asked** (`vesper-web renew|back <id>`, `src/web.c`): what is on the game's `main`, only what differs, put together and tried on the console before it is taken. Never by itself: the owner asks. `docs/NATIVE_GAMES.md`.
- **Every version must reach a console that is out there through its own updater** (the owner's): an update brings `/usr/lib/vesper` and `/usr/share/vesper` and nothing else, so link new libraries in and leave `share/os` alone. `tests/old_card.py`.
  **Its first file must stay under 48 MB** (updaters up to 0.5.0 give a download five minutes), and it stands at 47. What is large and can wait goes into the second, `vesper-rest-<flavour>.tar.xz` (the list in `image/build.sh`), which updaters from 0.10.0 on fetch with it and a console brought here by an older one fetches after its first start (`vesper-update rest`, `docs/RELEASING.md`). New pictures, cores and the like: think of that megabyte first.
- **No mouse arrow, ever** (the owner's): `share/cursors` is a cursor set of nothing. `tests/no_cursor.py`.
- **The start** (the first real Pi 3 took 17 s to its screens): `vesper-data` and `vesper.service` wait for no target; `vesper-later.target` (radios, network, clock) is started by
  vesperd after the first picture; `tools/warm.py` lists what vesper-ember reads ahead meanwhile (`warm`) and what vesperd does once home is idle (`warm-2`). A new service goes to
  `vesper-later.target`, not to the start. `/data` is mounted `noinit_itable`: without it ext4 writes 430 MB of noughts in the first minutes. `kpti=0`: no Pi has Meltdown. The four names in
  `initcall_blacklist` are the kernel's tracing: two seconds of every start, and nobody here traces. Mesa's LLVM is a stand-in for everything but the browser (`tools/no_llvm.sh`), until something falls (`V.fell`).
- `share/boot.html` is the loading screen again, in the browser's hands: change it together with `load_draw` in `pages.c`, to the pixel.
- `system/bin/`: small `sh` scripts for what happens seldom (first start, sound card, picture size, browser flags, update, report).
- `image/`: `build.sh` makes the card, `rootfs/` is laid over it, `boot/` goes on the small part. The root is read-only; everything kept is in `/data`.
- **The look** (the owner's: "a modern console interface, like the Xbox Series X", with Vesperwrithe's own air; sleek, never a picture of the case's parts, nothing bevelled):
  big tiles on a living background, glass over it (`glass`, `panel`, `lit`), Marcellus for names, Barlow for the rest, gold hairlines, one slanted lit edge. Everything
  moves on springs (`spr`) and pages slide past each other (`draw` in `main.c`; a `Page` says how the background lies under it).
- **The ports lie in a folder off Home** (the owner's wish of 26 December 2026; *Settings, Screen* turns it off, `ports_folder`): every `native` game that is not the owner's own (`Game.port`), in one tile and on a page of their own, `src/ui/ports.c`. What stands
  on home is `home[]`, not `games[]`; coming back from a game goes by `page_of()`.
- **The owner's own games stand on the left of Home, always** (their wish of 25 December 2026; a switch in *Settings, Screen* turns it off): `own=1` in the `.game`, `by_played` in `main.c`. A game of theirs that is added gets that line.
- **Skies that are reckoned** (`src/ui/skies.c`: forty-two; the first twelve asked for as "like the black sun, but different and unique", thirty more as "active backgrounds" that use a Pi 5): no two may move alike. Every one must run on a Pi 3; on a Pi 5 (`rich()`) each is drawn in the screen's own rows and in the `RICH` form of its program. How to add one, and what it may cost a Pi 3: `docs/DEVELOPING.md`. **The shine** on the interface is `src/ui/shine.c`; everything in it asks `calm()` first.
- **Two levels of it** (the owner's wish of 31 December 2026: fancier, and the Pi 5 put to use): `rich()` in `shine.c` reads the machine once (a Pi 5 or later) and is the only place that decides. Everything runs on a Pi 3; where `rich()` holds the same things are drawn in their costlier form: three sparks for one, longer tails, dust out of focus before the tiles, the eye never quite still, and the page behind a sheet out of focus (`frost` in `gfx.c`: the screen read back and blurred, never asked of a Pi 3). On home the game in hand lights the place with its own colours (`wash`, `light_of`), its tile stands higher over a deeper shadow, the floor shows the tiles' feet (`pic_under`), and dust (`motes`) is swept along as one goes: it must not set `moving` while it only drifts. Try with `VV_MODEL=<a file saying Raspberry Pi 5 Model B>`.
- **The backgrounds** are `src/ui/scene.c`: Vesperwrithe's own skies, drawn 360 rows high and laid over the screen, layer by layer. A new one is a line in `S`; then
  `python3 tools/make_backgrounds.py <vesperwrithe checkout>` gathers its pictures and, with the desk running, `tools/bake_thumbs.sh <id>` takes its small one.
- **The start-up film** (`src/ui/boot.c`) is cut to the owner's own track (`share/sounds/start-up.wav`; its beats are `start-up.cues`) and runs on the sound card's clock.
  The other sounds are the owner's too: replace a file, never synthesise one. 48 kHz, stereo, 16 bit. What may be chosen in their place comes out of the owner's games (`tools/sound_bake.py`) or off the card (`sounds/*.wav` on its small part).
- **The Vesper Theatre** (the screensaver; the owner's: impressive, full of particles, the games' own people fooling about and fighting): the acts are written in `share/show/skits.txt` (its head explains the language), played by `src/ui/show.c`,
  with a cast baked out of the three games by `tools/show_bake.py` and guests from Secret Handshake Z and Velscour by `tools/show_guests.py` (never committed). New acts go before critics of their theme (the owner's wish). After a change: `python3 tests/show_test.py build/show/cast.txt`, `tests/show_play.sh <act>`, and **look at it**: `tools/show_film.sh <act> 60 out.png`.
  Vesperwrithe's own rules hold on this stage too: nobody says that Velscour is small, and nothing of Tessariel's stands beside him.
- **The Resident** (the owner's wish of 27 December 2026): five of our own figures, one of them on Home, `src/ui/resident.c`. What they do is `share/resident/doings.txt`, a line each; they and their things are drawn by `tools/make_residents.py`, never by hand. It must not set `moving`. After a change
  `python3 tests/resident_test.py`, `tests/resident_play.sh`, and look at it.
- **While it starts** (`src/ember.c`, on the kernel's own picture) and while anything loads, the screen says in words what is being done: `note "..."` in a script,
  `note()` in vesperd, `stage` in `boot.c`, `step()` in `web.c`. A start that shows no picture is counted however long it took; four, or 75 seconds of nothing, leave a report.
- **What a Pi 3 can draw**: a batch gets a new buffer (`flush`; writing over one makes the chip finish all it has first), a program is made when first used, what is drawn beside the screen (`wash_of`) is drawn before the frame is begun, and a full-screen effect
  has about 100 instructions at 1280x720 before it eats half a frame: count them with Mesa's vc4 driver on its `drm-shim` (`VC4_DEBUG=qpu`).
- **Film the screens**: with the desk running, `tools/movie.sh out.mp4 home 8 "2:right 3:a"` (or `boot`) draws sixty pictures to the second however long they take, with the sound.
- Other pictures: `tools/make_art.py [<a vesperwrithe checkout>]`. Never by hand.
- `share/boot.html` must stay the same picture as `load_draw` in `src/ui/pages.c`: the browser takes over from the one with the other, unseen.
- GLES 2.0 only (Pi 3): no VAOs, no instancing, no `texelFetch`. A frame is drawn only when something moves (`moving`), else the screen rests.
- `vesper-ui` and games run as `vesper`, not in the `input` group. Only `vesperd` opens real controllers.
- Settings are `key=value` files (`Kv` in `common.h`), written whole and renamed. A pointer from `kv_get` dies at the next `kv_set`.
- Nothing personal in the repository or in a report. No keys or passwords anywhere.
- The version is `VV_VERSION` in `src/common.h`: a merge into `main` with a new one puts it out under Releases (`docs/RELEASING.md`), so write `docs/RELEASE_NOTES.md` with it. Raise `share/os` when the programs need something a card written before does not have.

## Trying it
- The consoles of old: `tools/cores.sh build/cores-src build/cores` once, then `python3 tests/retro_play.py` and `python3 tests/systems_test.py` must report 0 faults.
- `make CFLAGS="-O2 -Werror" && python3 tests/comments.py && python3 tests/web_test.py && python3 tests/renew_test.py && python3 tests/show_test.py && python3 tests/resident_test.py && sudo tests/system_test.sh && tests/home_test.sh` must report 0 faults.
- **A `//` comment goes at the END of its line**: in the middle it takes the code after it along (home forgot what was last played that way, from the first commit on).
- Aces: `tools/game_fetch.sh aces build/aces-src && python3 tools/aces_pack.py build/aces-src build/aces` once, then `node tests/aces_parity.mjs build/aces-src 6`
  (its rules against the browser's) and `tests/aces_play.sh 25` (it plays itself, forty times as fast; `SANE=1` with the sanitizers) must report 0 faults. Look with
  `tools/aces_desk.sh 1920x1080 "run 3 7 0 0 200" 1 a 3 shot:/tmp/x.png`. A `Ramp` or other thing an effect keeps must outlive the call (no compound literals).
- Jamie: `tools/game_fetch.sh jwj build/jwj-src && make && python3 tools/jwj_pack.py build/jwj-src build/jwj && python3 tools/jwj_bake.py build/jwj`, then
  `node tests/jwj_parity.mjs build/jwj-src 1/16` (to 16/16: its pictures against Chromium's), `node tests/jwj_sound.mjs build/jwj-src`, `tests/jwj_rows.c` and
  `tests/jwj_play.py 12` (every level, lord and side game under a mashed pad) must report 0 faults. `make clean` throws the packed games away.
- Vesperwrithe: `tools/esbuild.sh build/esbuild && tools/game_fetch.sh vesperwrithe build/vesperwrithe-src && tools/vw_pack.sh build/vesperwrithe-src build/vesperwrithe`, then `tests/vw_play.py 12`, `tests/renew_test.py game`,
  `node tests/vw_parity.mjs build/vesperwrithe-src only=road,hall` must report 0 faults.
- Nothing may be typed at the emulated Pi's serial port before its shell listens: the port goes deaf for good, and the Pi looks frozen though it runs.
- `tools/desk.sh start 1280x720`, `tools/press.sh right a =1 +/tmp/x.png`, `tools/film.sh out.png 16 .5`, `tools/desk.sh stop`: the whole console on a virtual
  screen (needs cage 0.2 or later, grim, wlr-randr, a Chromium in `$BROWSER`). `SANE=1` builds it with the sanitizers. Look at what you changed.
- Every push builds the card and starts it in an emulated Raspberry Pi 3 (`tests/pi_boot.py`); its pictures and serial log are the artifact `seen-on-the-pi`.
  It has no graphics chip, Wi-Fi, Bluetooth or sound: those are only proven on a real one. Say so.
