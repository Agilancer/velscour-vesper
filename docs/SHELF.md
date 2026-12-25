# The games' shelf

Games that do not come with the console and can be had from it: *More games*, the first card under the tiles of Home. Each is a download of its own, so a game of 200 MB costs nothing to those who do not want it, and **a new game reaches every console
from 0.5.0 on without an update of the console.** All are made elsewhere, by people who let them be handed out; the owner chose them ("add all of the games too": [MORE_GAMES.md](MORE_GAMES.md)).

## What is on it

Each game's `shelf/<game>/about` says whose it is, on what terms, and where its source is; the console shows the same, and the pack carries the licences themselves.

| Game | Players | What was done for the console (all of it in `shelf/<game>/`) |
| --- | --- | --- |
| Jump 'n Bump | 1 to 4 | pads press its keys |
| Blobby Volley 2 | 1 or 2 | pads press its keys; one pad: the other blob is the machine's; no arrow; its games over a network are not offered |
| OpenLiero | 1 or 2 | pads press its keys; one pad: the other worm is the machine's; one button digs both ways; it ends when told to |
| Freedoom, Phase 1 and Phase 2 | 1 | on Chocolate Doom, with its settings made for a pad, which may come and go |
| L'Abbaye des Morts | 1 | its title names a pad's buttons (`title.py`, in the picture's own letters) |
| The Legend of Edgar | 1 | pads press its keys, and it calls them by a pad's names; drawn as large as the screen |
| Flare: Empyrean Campaign | 1 | the game as it stood before its art was doubled (3.4 GB unpacked; this is 333 MB and 540 lines, twice over a television); pictures over 2048 in pieces (`pieces.inc`); languages whose letters it does not bring are out. Its makers take nothing made by machines: send them nothing |
| Azimuth | 1 | the first that draws with old OpenGL (`shelf/oldgl.c`); its pages were for a mouse: the stick goes from button to button (`hop.inc`); LB and RB choose the two guns, where it had eight keys |
| FreeGish | 1 to 4 | seen as wide as the television is; its songs could not be sold, so C-Dogs' are in it; seven levels of a story so far, and versus for four |
| Neverball & Neverputt | 1 to 4 | two games in one program, each on the other's title page; its 431 maps are made into levels by the build; reflections off, English only, no shop; the Octocat ball is left out (GitHub gave that one to Neverball) |
| AstroMenace | 1 | made for a mouse: `pads.cpp` stands in for its own joystick code, notes every place a page asks the mouse about and lets the stick go from one to the next (A clicks, B is the page's way back, LB and RB the wheel; a weapon is taken up and put down with A). Old OpenGL; always the settings it keeps for small machines |
| Extreme Tux Racer | 1 | `drodin`'s fork (the one its phone versions come from). It is written on SFML, which wants more of a system than the console has: `sfml.h` and `sfml.cpp` are the part of it that the game uses, on SDL and FreeType. `pads.inc` walks its pages by where things stand, writes a name by letters and says at the foot of a page what the buttons do. Old OpenGL; the penguin's balls as display lists; no ice cursor |
| SuperTux | 1 to 4 | the last release, by its path for old OpenGL. Its files are built in sixteen lots, as its makers' own `COMPILE_AMALGATION` has them in one. No network, so no add-ons and no language packs; no level editor, which wants a mouse. A trigger runs as X does, Y lets the item in store down. Two things in it are for no commercial use: a conveyor belt (`belt.py` draws another) and `kill.wav` (Tux's own ouch stands in) |
| Open Surge | 1 or 2 | C on Allegro 5, which stands on our SDL (its own SDL port), OpenGL ES 2, the timers and events in the game's own thread (`sdl_heartbeat`), one tick a picture. SurgeScript, its language, linked in. A second pad brings Neon the cat, in the old levels and the new. `sheet.py` cuts the air off the indoor background (4096 square, twice what a Pi 3 holds) and teaches it how far apart its pieces repeat (`every`). Gone from its menus: whatever wants a browser, a window, a mouse or a touch screen. Its maker holds "Surge the Rabbit", "Open Surge Engine" and "SurgeScript" as marks: this is a changed version |
| Cro-Mag Rally | 1 to 4 | the first of Pangea Software's four, all on one bridge (`shelf/pangea`: SDL 3's names on our SDL 2, Pomme, old OpenGL). **To be given away, not sold.** The cross steers too; two sheets of tracks are laid anew, as they were taller than a Pi 3 can hold; three quarters of its shapes stay with the graphics chip (`still.h`) in place of being sent for each picture |
| Otto Matic | 1 | the same bridge, the same terms. Its settings are those that mean something here (pad, music, camera, language); ground and models stay with the graphics chip |
| Bugdom | 1 | the same bridge, the same terms. Its menus were for an arrow: now the cross goes from one thing to the next and the chosen one swells or glows, left and right change a setting. The corners of its shapes are 16-bit numbers (`shorts`), the only ones a Pi 3's chip reads |
| Nanosaur | 1 | the same bridge, the same terms. The version it is built from opens the pad and then forgets it, so no pad works in it: mended. A name for its scores is written with the cross; its help page says what the buttons do |
| Maelstrom | 1–3, a pad each, together or against each other | C++ on SDL 3, told to our SDL 2 by the same bridge and `shelf/maelstrom/more.h`. Its drawing is ours (`screen.h`): 640 x 480 dots, doubled, then smoothed to the height of the screen. Made for a mouse and a keyboard: the cross now goes about on every page (a frame shows what is picked), numbers change with left and right, a name for the scores is written with the cross; START stops the clock, BACK then gives up (it used to end the game at once). No network, packs of other pictures, zoom or touch |
| The Pandoran War | 1 | **Given away, never sold** (CC BY-NC-SA). Plain C on our SDL 2, drawn at 1280 x 720 onto one sheet and smoothed to the screen. It moved a mouse pointer with the stick: now `pad.c` carries what is picked from button to button, the map of the stars goes from star to star (RB: to the next with something to do), A on a mission or a challenge begins it, and the ship keeps its heading when the stick is let go. One language |
| Pekka Kana 2 | 1 | knows pads by itself; on its map the stick goes from level to level (`map.inc`), where one had to push an arrow; nobody has to write a name; it started only where a language was set |
| Project: Starfighter | 1 | knows pads by itself; BACK leaves, a shoulder changes over; no Pango (`pango.h` does the little it is asked for) |
| Dave Gnukem | 1 | pads press its keys; no count of pictures in the corner; it ends when told to |
| Kenta Cho's nine: Gunroar, Titanion, Torus Trooper, TUMIKI Fighters, A7Xpg, PARSEC47, rRootage, Noiz2sa, Mu-cade | 1; Gunroar's double play 2 | all through `shelf/abagames` (`with=abagames`): `aba.sh` builds them from M-HT's versions for SDL 2, seven in D (`gdc`, its library linked in, `D.txt` its licence), rRootage and Noiz2sa in C; `bulletml/` reads their bullets; `aba.c` has the three things they ask of GLU and the sticks as they are on our pads; `own.d` and `at_home` put their scores into the game's own folder. Drawn with old OpenGL (`oldgl.c`), but for Noiz2sa, which draws its own dots. All: A shoots, B (or X) is the other thing, START stops, BACK stops first and gives up only then, and says so on the screen while it is stopped; in step with the screen; Titanion, Torus Trooper, Mu-cade and rRootage go on to the edges of a wide screen (`wide`). Gunroar's mode for a mouse is out, and its second ship can be another pad's. Mu-cade has its falling and pushing from ODE (BSD, linked in, in singles): its contacts have another shape than in 2006 (`contact.d`) |
| Dink Smallwood | 1 | GNU FreeDink 109.6 and its data (sources of Debian, by `fetch`), C++ on our SDL 2; its own drawing in software, 640 x 480, made larger by the graphics chip. Its twelve pieces of music that were MIDI are played once at the build (`midi.c`: TinySoundFont, the font FluidR3) and go along as Ogg, for the console has no MIDI. SDL_gfx, gnulib and fontconfig are not needed: `gfx.c`, `xalloc.h`. On the title the hand jumps from button to button (`to_button.h`); B leaves any list that has a way out; the help tells of the pad; saves go to the player's folder and not into the game's. The game saves only at its own *Save Machines*. Game and pictures: zlib licence, from their maker; new sounds and music each their own (`README-REPLACEMENTS.txt` goes along); program GPL-3 |
| The Ur-Quan Masters | 1-2 | **Given away, never sold** (game CC BY-NC-SA 2.5, code GPL-2). 0.8.0 (sources of Debian, by `fetch`), plain C on our SDL 2, 320 x 240: every point is drawn four by four and only then made as large as the screen, so it is sharp and even. With all that is said and the music of the 3DO: both lie in `share/content/addons/` as they are, *not* in folders of their own, or they are not found and the game is silently mute. A key for each button and others for the second pad (`keys.h`); what each does is in `menu.key` and `uqm.key`, which `build.sh` writes into the content. *Setup, Controls* says what the buttons do. Out: a network, settings of windows and drivers. Its test goes by the real clock (`REAL = True`): two threads would each push a made-up one on |
| LibreQuake | 1 | 0.09 (its own release, by `fetch`: a beta, thirty-three levels), on QuakeSpasm 0.97.1: plain C on our SDL 2, old OpenGL (`oldgl.c`). A third pack, `pak2.pak`, made by `pak.py`, is read before the game's two: `default.cfg` (buttons and settings of the first time), `quake.rc`, `weapons.cfg` (one direction of the cross for each sort of gun) and a title menu without *Online* and without the manual, which is still empty. Settings and buttons are pages of our own (`menus.c`). **Its light is lifted where it is dark** as the light maps are made (`vv_light`, *Brightness*): the levels were too dark for a television, and the engine's own `gamma` copies the whole screen at every picture. The writing is a share of the screen's height (`vv_size`). A question waits for a new press. It looks for a pad whenever it has none: SDL forgets waiting events, "a pad has come" too, when the game sets its filter for the mouse. No levels for playing against others, no network. Pictures, models and sounds BSD-3-Clause, its game code GPL-2, the engine GPL-2 or later |

## How it hangs together

**On GitHub**: one release of this repository with the tag `shelf`, marked as a pre-release so that it is never "the latest", which is what the console's own updater asks for. In it lie the packs, `<game>-<name>.tar.xz`, and `shelf.tar.xz` with its
`.sha256`: for each game a `.shelf` (`key=value`: what it is, which pack, how large, its SHA-256) and a small `.png`. A pack is never changed: another one has another name, which is that of its contents, so the same thing built twice is no new version.

**On the console** (`src/web.c`, "the shelf"; `src/ui/shelf.c`): `vesper-web shelf list` fetches the sum, and the list only if that differs; `vesper-web get <game>` fetches one pack (it goes on where a broken line stopped), looks its sum over, unpacks it
beside the old one and only then changes them over; `vesper-web drop <game>` takes it away. What a game has saved is in `<data>/home` and stays.

| Where | What |
| --- | --- |
| `<data>/shelf/.list/` | the list as it was last fetched |
| `<data>/shelf/.coming/` | what is on its way |
| `<data>/shelf/<game>/` | a game: its program, `share/`, `licences/`, its three pictures, and `game` (title, how it is started) |
| `<data>/shelf/want` | what is still to be fetched: asked for one after the other, on whatever page one is |
| `<data>/library/<game>.game` | its tile; `shelf=` says which pack it is, so a newer one on the list is offered as one |

**What makes the packs**: `tools/shelf.sh` (its head lists the words), and on GitHub `.github/workflows/shelf.yml`: every push that touches the shelf builds the games that are not out yet as they are here, on an ARM machine, each by itself; packs them;
fetches them the way a console does; plays them. On `main` those that passed are put out. One that fails holds back only itself.

## Adding a game

1. **Read its licence**: code, pictures **and** music must each say that they may be handed out. Note where you read it in [MORE_GAMES.md](MORE_GAMES.md). Some projects want nothing made by a machine sent to them: never send patches anywhere without the owner's word.
2. `shelf/<game>/about` (as the others; `order` sorts the page, `needs` is the oldest console that can run it) and `shelf/<game>/build.sh`: `src <owner/repo> <commit>`, (or `fetch <file> <its sha256> <address> ...`, for what is in no repository of GitHub: more than one address, for they come and go), small changes by `swap <file> <what stands there> <what is to>` (it must be there
   exactly once, so a newer source that no longer fits is noticed) or a `console.patch`, then `compile`, `share`, `licence`.
3. `tools/shelf.sh build <game>`. Every library goes in: a console has libc, libm, libz, and nothing else may be asked for. SDL 2 with its mixer, pictures, letters and network is built once (`tools/sdl.sh`, `libs`).
4. **`shelf/own.c` goes into every one by itself** and does what they have in common: the whole screen, whatever the game thinks of windows; no arrow; the picture's own beat; pads that come and go; word to the console when the first picture is up; an end
   when it is told to end. `OWN=-DLOGICAL` for a game that draws a small picture and leaves the rest black. If it does not know pads, `keys.h` says which key each button presses, for each player.
   What several games share lies in a folder without an `about` (`shelf/pangea`), and each of them says `with=pangea` in its own, so that a change there is a new pack of every one.
   `OLDGL=1` before `compile`: **a game that draws with the OpenGL of the nineties** (glBegin, glVertex, lists) gets `shelf/oldgl.c`: SDL makes its window as ever, and the game is given a context of desktop OpenGL 2.1 on it, which the Pi's driver has beside
   OpenGL ES. `openal` before `compile`: OpenAL Soft goes in as well.
5. `shelf/<game>/play.py`: made-up pads take it from its title into its play (`REAL = True` for a game with threads of its own: it is played by the real clock; `SIZE = '960x540'` for a game in three dimensions, which has no graphics chip in the tests). `SEEN=<folder> python3 tests/shelf_games.py <game>`, and **look at the pictures**: words that name a key, an arrow, a picture in a corner are found by eye.
6. Its three pictures: a function in `tools/shelf_pics.py`, out of the game itself.
7. `tools/shelf.sh pack <folder> <game>; tools/shelf.sh list <folder>; python3 tests/shelf_through.py <folder>`: the whole way it takes. Push; look at the pictures GitHub has kept (`seen-<game>`); merge. No new version of the console is needed.

A game with no pictures yet (`cover.png`) is not on the shelf.

## What is not proven

None of these has been played on a real Raspberry Pi: GitHub's ARM machines build and play them with no screen and SDL's own drawing, not with the Pi's graphics chip. How fast they are there is to be seen; the old ones draw small pictures and ask for little.
