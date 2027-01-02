# Handoff: start here

This is for whoever works on the Velscour Vesper next, person or Claude, with nothing but this repository. It says what
the console is, where everything stands, what is proven and what is not, and what to do next. The other notes go deep:

| Read | When |
| --- | --- |
| [CLAUDE.md](../CLAUDE.md) | Always. The short rules; a Claude session loads it by itself |
| [ARCHITECTURE.md](ARCHITECTURE.md) | Before changing how anything starts, runs or talks: processes, files, the socket's words, the start step by step |
| [DEVELOPING.md](DEVELOPING.md) | To get a working copy in one command, try the console with no Pi, and run every test |
| [RELEASING.md](RELEASING.md) | To make a card, put out a version, or understand the build on GitHub and the console's updater |
| [NATIVE_GAMES.md](NATIVE_GAMES.md) | For Aces of the Hollow, Jump World Jamie and Vesperwrithe, taking over their newer versions, or porting another game |
| [OLD_CONSOLES.md](OLD_CONSOLES.md) | For the emulated machines, their games, their cores and what their licences allow |
| [PORTS.md](PORTS.md) | For C-Dogs and every other game made elsewhere: how they are built, what was mended |
| [SHELF.md](SHELF.md) | For the games that can be fetched from the console: how they are built, put out and added |
| [MORE_GAMES.md](MORE_GAMES.md) | Which other games could ship, and which may not |
| [GAMES.md](GAMES.md) | For making a web game feel at home on the console |
| [LESSONS.md](LESSONS.md) | When something is wrong, or before "simplifying" something that looks odd: every fault so far, its cause, and the measurements |

## In one minute

- A games console made of a Raspberry Pi 3 or later (64-bit). One card image fits all of them.
- It starts into its own screens (C and OpenGL ES 2, no desktop, no toolkit), is driven by a controller, and plays:
  - **web games** out of GitHub repositories, full screen in Chromium (the *Web Player*);
  - **Aces of the Hollow**, remade in C at 1920 x 1080;
  - **Jump World Jamie** and **Vesperwrithe**, the browser games' own scripts in a small player with no browser. Vesperwrithe fetches newer versions of itself when asked;
  - **seventeen consoles of old**, Game Boy to PlayStation 2, with games the owner puts in.
- The rule everything answers to: **a game gets the machine.** The screens leave memory while a game is played.
- Everything is made on GitHub: each push builds the card, tests it, and starts it in an emulated Raspberry Pi 3. A merge to
  `main` that carries a new version number puts it out under Releases.

## Continue in ten minutes

```sh
git clone https://github.com/Agilancer/velscour-vesper && cd velscour-vesper
tools/setup.sh games                              # packages, the programs, the native games. Debian 13 or Ubuntu 24.04
tools/desk.sh start 1280x720                      # the whole console on a virtual screen
tools/press.sh =14 +build/home.png right a =5 +build/game.png     # wait, look, press, look
tools/desk.sh stop
python3 tests/web_test.py; sudo tests/system_test.sh; tests/home_test.sh
```

Then change something, look at it on the desk, run the tests, push a branch, and read the result with `tools/ci.sh` (about
twenty minutes; run it in the background). [DEVELOPING.md](DEVELOPING.md) has the rest.

## Where it stands (version 0.10.1, 1 January 2027)

Everything the owner has asked for is built and on the card:

| Asked for | State |
| --- | --- |
| A light console system that starts into its own screens | Done |
| Web Player: games from GitHub, full screen, controllers, offline after the first time | Done |
| Pi 3 Model B V1.2 (the owner's own) and all later 64-bit models | Done; only the Pi 3 has been tried for real |
| Aces of the Hollow, native, 1080p landscape, on the card | Done |
| Jump World Jamie on the card | Done |
| Vesperwrithe on the card with no browser, renewed from its GitHub repository when asked | Done |
| Consoles that are out there take each version through their own updater | Done, tried on a card of 0.1.0 in a container |
| No mouse arrow; no "Find games" on home; "Restart" | Done |
| A modern interface in the manner of the Xbox Series X with Vesperwrithe's air; living backgrounds to choose from; smooth transitions | Done |
| A screensaver with particles and the games' own people in little plays | Done: the Vesper Theatre, 318 acts |
| 300 more acts with the people and monsters of Secret Handshake Z and Velscour, judged by critics on theme (28 December 2026) | Done in 0.9.0: 153 guests (`tools/show_guests.py`), six fifties in `share/show/skits.txt` (`ht` the town, `hd` the dead, `hh` heroes and the company, `vp` Velscour's people, `vm` its monsters and slimes, `xo` both games together). Played with the sanitizers and looked at on film; not yet seen on a real Pi |
| C-Dogs SDL and Mr. Boom on the card, and eight free games for the consoles of old | Done; not tried on a real Pi 3 |
| All the other games that may be shipped, and "even more" | **62 on the shelf** ([SHELF.md](SHELF.md)); they need no new version of the console. On 25 December 2026 the owner said to stop adding others' games until they say so. What was weighed is in [MORE_GAMES.md](MORE_GAMES.md) |
| The owner's own games always on the left of Home, with a switch to turn that off | Done in 0.6.0 (`own=1`, `by_played`) |
| "A special directory off the Home Screen for 'Ports'", with an option to turn it off | Done in 0.7.0 (`ports.c`, `ports_folder`) |
| A fancier interface, and twelve new living backgrounds "like the black sun, but different and unique" | Done in 0.6.0 (`shine.c`, `skies.c`); what they cost was counted with the chip's own compiler, never seen on a real Pi 3 |
| "Update the main game image to support Raspberry Pi 5 models, and make an optimized version of the OS for Raspberry Pi 5" | Done in 0.10.0: the card for all gives a Pi 5 a kernel its emulators can live with, and there is a second card made for it alone (`FLAVOUR=pi5`, [RELEASING.md](RELEASING.md)). **Never started on a real Pi 5** |
| N64, GameCube, Dreamcast, WonderSwan and Color, PSP, Neo Geo Pocket and Color, Nintendo DS "on the main screen like the current consoles are"; then PlayStation 2 | Done in 0.10.0 ([OLD_CONSOLES.md](OLD_CONSOLES.md)), each tried with a game made for the test. No real game has been played on any |
| "Improved gameplay on the ports of MY games, as in performance and what not, especially on SHZ which needs an update" | Done for 0.10.0: even pictures and a later start of each for the pad's sake (`games/page/pace.c`), Jamie's levels painted while their card stands, Velscour's sheets unpacked ahead of need and its bent pictures given back to a Pi 5, Defense's pages, and Secret Handshake Z at the game's `main` of 30 December 2026 (6f533d2), its figures and lines laid out in C. Measured on a desk computer, **not on a Pi**: a report's `smooth:` lines are the first thing to read. Secret Handshake Z's second soak has little memory to spare (556 of 560 MB). Vesperwrithe on the card is 81 commits behind its `main`; a console renews it when asked |
| "Update Vesperwrithe so it matches the current version on the repo", with full Pi 5 support (1 January 2027) | Done in 0.10.1: the game at `c770c03`; its new recorded sounds, which the player could not have before ([NATIVE_GAMES.md](NATIVE_GAMES.md#vesperwrithe)); the kitchen's hams, which were not to be seen (a canvas had no name); more kept in memory on a Pi 5. Not tried on a real one |
| Nothing of the nine new consoles on a Pi 3 (1 January 2027) | Done (`late`, `sys_there`) |
| "A very user friendly file manager you can use with a controller", for the card and USB drives | Done in 0.10.0: *Settings, System, Files* (`src/ui/files.c`, `src/files.c`) |
| "Make the home screen and all the effects look even fancier", with the Pi 5 put to use | Done in 0.10.0, in two levels (`rich()`) |
| "30 new active backgrounds, all of which utilize the Pi 5 hardware as well" | Done (`skies.c`: forty-two in all now). Each runs on a Pi 3 within the same count of steps as the first twelve; on a Pi 5 each has a richer program (`RICH`), more drawn over it, and the screen's own rows, and so have the first twelve and the Black Sun their rows. Seen only through Mesa's software driver: neither form has been on a real chip |
| **Velscour** ported, graphics lowered where a Pi 3 needs it, full controller support | On the shelf from 0.7.0 on: the 63rd there, and the largest. [VELSCOUR.md](VELSCOUR.md) says how it is made, what is left out and what is still to be done; not tried on a real Pi 3 |
| **Orphaxon** ported, "keep in mind I'm using a Raspberry Pi 3", and to be had online | On the shelf since 27 December 2026, the 64th there, for every console from 0.5.0 on ([NATIVE_GAMES.md](NATIVE_GAMES.md), "Orphaxon"). Not tried on a real Pi 3: its `smooth:` line is the first thing to read |
| "Make sure all types of game controllers, like Xbox, PS5 and all that, work with Orphaxon" | Done in 0.8.1, and for every other game with it ([ARCHITECTURE.md](ARCHITECTURE.md#controllers)): makes without a driver of their own are looked up in a list, a single Joy-Con plays, and Orphaxon calls the buttons what is printed on the one in hand and lets any controller play. Tested with made-up ones; of real ones only an Xbox Series pad by cable has been seen |
| **Secret Handshake Z** ported, couch co-op only, four controllers told apart, "2 players on the Pi 3, and 4 players on the Pi 5" | On the shelf since 28 December 2026, the 65th there, for every console from 0.5.0 on ([NATIVE_GAMES.md](NATIVE_GAMES.md), "Secret Handshake Z"). A Pi 4 has four seats as well. Not tried on a real Pi |
| **Velscour Defense**, "a special version of this game for the VV with full controller support", every screen fitted to the television, "nice and shiny" | On the shelf since 28 December 2026, the 66th there, for every console from 0.7.0 on ([DEFENSE.md](DEFENSE.md)). Not tried on a real Pi |
| Velscour faster on a Pi 3 ("a slow slow slide show") | Set aside by the owner on 27 December 2026 ("don't worry about the other stuff"). Their Pi 3 has warned of a weak supply: that alone halves its speed |
| "Add the resident. Make 5 different ones you can choose from in the settings. Make them do all kinds of things, hundreds of things" | Done in 0.8.0 (`resident.c`, `share/resident/`): 471 things, 243 to 246 for each. Not seen on a real Pi 3 |
| A sound of one's choice for each thing in the interface | Done: the console's own, about seventy out of the games, own files, or none |
| A start-up film cut to the owner's own soundtrack, and the owner's own interface sounds | Done |
| Words on the screen that say what is happening while it starts or loads | Done |
| Emulators for Game Boy, Game Boy Advance, NES, SNES, Master System, Genesis, PlayStation, Saturn: each its own app with an icon in the manner of its console, no maker's games shipped, an easy way to put them in | Done; none tried on a real Pi |
| Every performance improvement that could be found | Done for now; what is left is listed below |

### What is proven, and how

| | On a real Pi 3 | In the emulated Pi 3 | On the desk or in tests |
| --- | --- | --- | --- |
| Starts, makes `/data` out of the rest of the card | yes | yes, every push | |
| Turns off, starts again, has kept everything | | yes, every push | |
| Screens drawn by the graphics chip | **yes** ("It worked!") | no such chip there | by Mesa's software driver |
| Xbox Series controller by cable | seen and taken up (from its report) | a made-up controller, down to the game | |
| Start-up time | 21 s before the changes; **not measured since** | not comparable (an emulated processor) | |
| Sound | **not confirmed**: there was none; a fix has been on the card since | no sound there | logic only (`tests/system_test.sh`) |
| The twelve skies and the shine of 0.6.0 | **not tried** | no | drawn by Mesa's software driver; steps counted with the Pi's own compiler (`tools/sky_cost.sh`) |
| The thirty skies after them, on a Pi 3 | **not tried** | no | the same: every one counted, none over 66 million steps a picture; whether `texture2D` with a bias (which they use to read the noise unblurred) is as cheap on the real chip as the compiler says is not known |
| All the skies on a Pi 5: full rows and their `RICH` forms | **not tried**; nobody has measured what its chip does in a sixtieth of a second. If it cannot keep up, `fine` in `scene_draw` takes rows away and the log says `the sky is drawn in fewer rows` | no | drawn by Mesa's software driver with `VV_MODEL` naming a Pi 5; nothing counted (Mesa's compiler for that chip was not run) |
| Start-up film's smoothness | **not confirmed** | no | cost worked out with Mesa's vc4 compiler |
| Jump World Jamie's speed | **not confirmed** | runs | on GitHub's ARM machines, 61 places played |
| Vesperwrithe's speed | "pretty close" to smooth (0.6.0); **0.7.0's gains not confirmed**: the log's `smooth:` line tells | runs | 63 rooms and 32 lords played |
| The nine consoles of 0.10.0 | **not tried**, and how fast they are is unknown | no | each with a game made for the tests (`tests/roms.py`), by itself and in its window |
| The card for the Pi 5 alone | **not tried** | no: QEMU has no Pi 5 | built, read back; its programs run on GitHub's ARM machines |
| Files | **not tried** | no | by its buttons on the desk, and on drives that are really mounted |
| The consoles of old | the Saturn will be slow | a stick is put in and two games are played from it | all eight, with games made for the tests, on x86 and on GitHub's ARM machines |
| The console's own updater | **not confirmed yet** | no | a card of 0.1.0 in a container; its screens on a desk |
| Wi-Fi, Bluetooth controllers | **not confirmed** (the chips and their firmware load) | no | against made-up services (`tests/fake_radio.py`) |
| Pi 4, 5, 400, 500, Zero 2 W | **never tried** | no | |

Say so plainly when something has only been worked out or emulated. The one time that was forgotten (the graphics
driver, see LESSONS) the owner flashed a card that could not show a picture.

### Waiting for the owner's word

1. Is there sound now, over HDMI and from the headphone socket?
2. Is the start-up film smooth or choppy? Does Jump World Jamie run smoothly in its busy levels?
3. How long does it take from power to the home screen?
4. Do Wi-Fi and a Bluetooth controller work from Settings?

5. Which of the consoles of old run at full speed, and does a real game of each start? (`RT_STATS=1` in the `exec` line of `library/<system>.game` writes numbers into the log.)
6. **May the player and what it is built from be put under a free licence?** This repository has none yet. Some of the cores the player opens are GPL-2.0, so what is handed out together with them should be under one that goes with it (MIT would do).

If anything is off, ask for `vesper-report.txt`: *Settings, System, Write a report to the card*, then the small drive
named `VESPER` on any computer. If the screens never come up, the console writes it by itself after 75 seconds. How to
read one is in [LESSONS.md](LESSONS.md#reading-a-report).

## What to do next, in this order

1. **Act on the answers above.** Sound first.
2. **Measure the start on the real Pi** from a new report: `systemd-analyze` and the monotonic times in its log. The two
   seconds of kernel tracing and the 6.4 second stall while `/data` was mounted should both be gone. The first was seen to
   go in the emulator; the second is an explanation that fits, not a proof (LESSONS, "The start").
3. **Try it on a Pi 4 or 5** if the owner gets one: picture size, two HDMI sockets' sound, `vesper-screen`, and that it takes `kernel8.img` (pages of 4 KB, for the emulators' sake).
4. **Read the `smooth:` lines in a report's log** (Vesperwrithe, Jamie, Velscour, Orphaxon, Secret Handshake Z, Velscour Defense): late pictures, what the script and the drawing take, the processor's speed, and whether the supply was too weak. A Pi 3 whose supply is too weak slows its processor down (from 1200 to 600 MHz): then a proper 5 V, 2.5 A one is worth more than any code.
5. **Ask how the Vesper Theatre runs on the Pi 3.** `the theatre is slow here` in a report's log says that it thinned itself out. If it is still slow after that, the background behind the stage is the next thing to save on. Since 0.9.0 it also reads the guests' pictures (up to 2048 x 1268 each) behind the closed curtain: does the mark stand still for a moment there?
6. **Vesperwrithe's speed on the Pi 3**: "It's pretty close!" (0.6.0). For 0.7.0 the drawing went to three cores and the dearest scripts to C ([NATIVE_GAMES.md](NATIVE_GAMES.md#vesperwrithe)). Go on from what the `smooth:` lines say, not from guesses: which of the two is late, and where.
7. **Other open source games** only when the owner says so again: [MORE_GAMES.md](MORE_GAMES.md) has what was found, with licences read at their source.

Weighed and left out: the Xbox wireless USB adapter. It needs firmware that may not be handed out; Bluetooth or a cable does the same.

## The owner's taste and standing wishes

Kept from what they have said while this was made; they outrank anybody's own idea of nice.

- **Look**: modern and sleek, *like the Xbox Series X more than the PlayStation 5*, with Vesperwrithe's and Velscour's gothic,
  slightly retro air. Never beveled, never "nineties", never a picture of the 3D-printed case: a first interface made out of the
  case's own parts was thrown out. The case is inspiration at most.
- **The start-up** is to be spectacular and unlike any other console's, cut to their own track.
- **Sounds** are theirs (`share/sounds/`). Replace a file when they hand over a new one; never make one up. They asked that each can be changed for another: those come out of their own games, or from the card.
- **Loading** always says what is going on, in plain words.
- **Performance** matters everywhere: the machine is small, and games come first.
- They test on real hardware, are quick to try things, and like to be told plainly what to do: short steps, the download
  link, what to delete first, what to look out for.
- Of their own games port those they name. So far: Aces of the Hollow, Jump World Jamie, Vesperwrithe, Velscour, Orphaxon, Secret Handshake Z, Velscour Defense. They stand on the left of Home, always.
- **Document as you go**: they want any other Claude account to be able to pick this up from the repository alone. Commit and push often, and keep this page true.

## The rules of the house

- Work on a branch, open a pull request into `main` when the owner asks for it, merge when GitHub's tests are green.
- `Agilancer/aces`, `Agilancer/jwj`, `Agilancer/vesperwrithe`, `Agilancer/velscour`, `Agilancer/Orphaxon`, `Agilancer/shz` and `Agilancer/velscourdefense` are sources here, read at a fixed commit. Never change them from this project.
- Nothing personal in the repository, in a report, or in a request to the outside: no names, addresses, network names or passwords.
- No game's art or scripts are committed here. They are fetched at a pinned commit when the card is built (`games/*/SOURCE`).
- Say what has not been tested. Never skip or weaken a test to get a green run.

## The repository, folder by folder

| Folder | What it holds |
| --- | --- |
| `src/` | The console's own programs in C: `vesperd` (`vesperd.c`, `pads.c`), `vesper-ember` (`ember.c`), `vesper-web` (`web.c`, `json.h`), and what they share (`common.c`) |
| `src/ui/` | `vesper-ui`: the screens (see the table in ARCHITECTURE) |
| `system/bin/` | Shell scripts for what happens seldom: the first start, sound, picture size, browser flags, update, report |
| `games/` | The native games, the player two of them share (`games/page/`), and the player of the consoles of old (`games/retro/`) |
| `share/` | What is shown and heard: pictures, fonts, sounds, backgrounds, the shipped library, default settings |
| `image/` | The card: `build.sh`, the files laid over the system (`rootfs/`), the small part any computer can read (`boot/`) |
| `tools/` | Everything used while working on it (listed in DEVELOPING) |
| `tests/` | Everything that must report 0 faults (listed in DEVELOPING) |
| `vendor/`, `protocol/` | `stb_image`, `stb_truetype`, `stb_vorbis`; the Wayland protocol for windows |
| `docs/` | These notes and the README's pictures |
| `build/`, `out/` | Made here, never committed |
