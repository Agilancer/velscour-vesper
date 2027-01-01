# How the console works

Every program, file and message of the Velscour Vesper, and why each is the way it is. For the short rules see
[CLAUDE.md](../CLAUDE.md); for the history of the odd-looking parts see [LESSONS.md](LESSONS.md).

- [The whole of it](#the-whole-of-it)
- [The programs](#the-programs)
- [The start, step by step](#the-start-step-by-step)
- [A game from its tile to its end](#a-game-from-its-tile-to-its-end)
- [The words on the socket](#the-words-on-the-socket)
- [Controllers](#controllers)
- [The Web Player](#the-web-player)
- [The screens](#the-screens)
- [Sound](#sound)
- [Network and Bluetooth](#network-and-bluetooth)
- [The card, and what is kept](#the-card-and-what-is-kept)
- [Files with key=value](#files-with-keyvalue)
- [Memory, processor and card](#memory-processor-and-card)
- [Who may do what](#who-may-do-what)
- [Environment variables](#environment-variables)

## The whole of it

```
firmware ─ kernel 6.18 ─ systemd
                          ├ vesper-ember      the V V and a line of words, on the kernel's own picture, until there are screens
                          ├ vesper-data       finds or makes /data, reads vesper.txt, then is done
                          ├ seatd             lets the compositor have the screen
                          └ vesper-start ─ vesperd (root, about 1 MB, never stops)
                                            ├ cage (the Wayland compositor: one full-screen window at a time)
                                            ├ vesper-ui     home, loading screen, menu. Only there while it is looked at
                                            └ the game      in a cgroup of its own
                                               ├ aces | jwj | vesperwrithe               native games
                                               └ vesper-web ─ vesper-browser ─ chromium   web games
   2.5 s after the first picture:  vesper-later.target = bluetooth, iwd, networkd, resolved, timesyncd
```

There is no login, no desktop, no sound server, no package manager on the card and no logging to it.

## The programs

| Program | Source | Runs as | What it does |
| --- | --- | --- | --- |
| `vesperd` | `src/vesperd.c`, `src/pads.c` | root | Starts and restarts the compositor, the screens and the game; reads the controllers; holds a game under the menu; runs the small scripts; turns the power off |
| `vesper-ui` | `src/ui/*.c` | vesper | The screens. Started as `boot`, `home` or `menu` |
| `vesper-web` | `src/web.c` | vesper | The Web Player: finds, fetches, keeps and serves web games, and opens the browser on them |
| `vesper-ember` | `src/ember.c` | root | What is on the screen while it starts; also reads the screens' programs ahead |
| `aces`, `jwj`, `vesperwrithe` | `games/` | vesper | The native games ([NATIVE_GAMES.md](NATIVE_GAMES.md)) |
| `cdogs` | `games/cdogs/`, `tools/cdogs.sh` | vesper | C-Dogs SDL, made elsewhere, built from its own source ([PORTS.md](PORTS.md)) |
| `retro` | `games/retro/player.c` | vesper | Plays the consoles of old, with the cores in `<lib>/cores` ([OLD_CONSOLES.md](OLD_CONSOLES.md)) |
| `vesper-drop` | `src/drop.c` | vesper | Takes games in from a browser, only while *Add games* is on the screen |
| `vesper-start` | `system/bin` | root | Chooses between the card's own programs and an update, waits for the graphics driver, starts `vesperd` |
| `vesper-data` | `system/bin` | root | The card's writable part, the owner's `vesper.txt`, squeezed memory |
| `vesper-sound` | `system/bin` | root | Which sound card everything plays on |
| `vesper-screen` | `system/bin` | vesper | The picture's size |
| `vesper-browser` | `system/bin` | vesper | Chromium with its flags |
| `vesper-apply` | `system/bin` | root | Runs the last two after a setting was changed |
| `vesper-update` | `system/bin` | root | Fetches a newer release |
| `vesper-report` | `system/bin` | root | Writes `vesper-report.txt` |
| `vesper-sticks` | `system/bin` | root | Lays out USB sticks under `/run/vesper-usb`, to be read only |
| `vesper-files` | `src/files.c` | root | What the page *Files* asks for: copy, move, delete, make a folder, rename, let a drive go. Makes a stick writable for as long as it writes to it. Reads `<run>/files.job`, tells `<run>/files.status`, hears `<run>/files.answer` |
| `vesper-lib` | `system/bin` | | Sourced by the others: paths, `note`, `say`, `setting`, `boot_in`, `card` |

Installed in `/usr/lib/vesper`; what they show and play is in `/usr/share/vesper`; the games' packs in `/usr/share/aces`, `/usr/share/jwj` and `/usr/share/vesperwrithe`.

## The start, step by step

1. **Firmware** reads `config.txt` from the card's first part: 64-bit, no splash of its own, the `vc4-kms-v3d` graphics
   overlay, sound on, 32 MB for the graphics firmware on a Pi 3. It loads `kernel8.img` (every Pi, the 5
   too: the emulators need its memory pages of 4 KB, `image/build.sh`) and `splash.cpio`, which holds nothing but the first picture.
2. **The kernel** draws that picture over the whole screen (`fullscreen_logo`), then mounts the root, read-only. What `cmdline.txt` adds:
   - `cpufreq.default_governor=performance`: full speed from the first second;
   - `kpti=0`: a protection against Meltdown, which no Pi's processor has, switched off;
   - `initcall_blacklist=...`: four steps that set up the kernel's own tracing, two seconds of every start;
   - `fsck.mode=skip`, `quiet`, no cursor, no console text.
3. **systemd** starts two things that wait for nothing:
   - `vesper-ember` draws the V V and the current line of words straight onto `/dev/fb0`. It takes the words from
     `/run/vesper-note` (`note "..."` in a script, `note()` in C), adds the seconds once something takes ten, and warns when
     the supply is too weak. When the graphics driver replaces the firmware's picture with its own, it notices and draws on
     the new one. Meanwhile a child of it reads `share/warm` ahead: just those parts of the programs the screens will touch.
   - `vesper-data` finds the card's third part, checks it (`e2fsck -p`) and mounts it on `/data`. On the very first start it
     makes it out of all that is left of the card. Then it reads `vesper.txt`, sets the clock no earlier than it was last
     time, and sets up squeezed memory in the background.
4. **`vesper.service`** starts as soon as `vesper-data`, `seatd` and the drivers (`uinput`, `uhid`, `joydev`, `vc4`, `v3d`) are there. It waits for no target.
5. **`vesper-start`** picks the update in `/data/system/current` if there is one that is newer than the card's own and has
   not failed three times running; waits up to four seconds for a screen's connector; runs `vesper-sound`; becomes `vesperd`.
6. **`vesperd`** starts `cage`, which runs `vesperd anchor`: a tiny copy that writes the display's name into
   `xdg/display` and sleeps, so that the compositor stays when no window is open. It has `vesper-screen` settle the picture's size, then starts `vesper-ui boot`.
7. **`vesper-ui`** shows its first picture and says `up`. `vesperd` tells `vesper-ember` to rest (`note(".")`), and the start-up film plays into home.
8. **2.5 seconds later** `vesperd` starts `vesper-later.target`: Bluetooth, Wi-Fi, network, names, clock. (`vesper-later.timer` does it after 40 seconds if there never was a picture.)
9. **When home has been idle** for some 16 seconds, `vesperd` reads `share/warm-2` ahead: the native games, then the browser. It stops while 150 MB are still free, and at once when a game is started.

**When it fails.** `vesperd` starts whatever falls again. After three falls of the compositor or the screens it goes without
the graphics chip (`WLR_RENDERER=pixman`, `LIBGL_ALWAYS_SOFTWARE=1`). After four, or after 75 seconds with nothing to be
seen, it writes a report to the card and says so on the screen (`lost_cause`). An update that does not come up three times running is put aside.

## A game from its tile to its end

`vesperd` is always in one of four states (`vesperd ctl state` prints it):

```
home ── launch ──> loading ── shown ──> playing ── guide button ──> held ── resume ──> playing
  ^                   |                    |                          |
  └───────────────────┴────── ended ───────┴────────── quit ──────────┘
```

1. A on a tile: `start()` in `pages.c`. The tile grows to the whole screen (`load_draw`), and `launch <id>` goes to
   `vesperd` (at once for a web game; after the tile has opened for a native one, which is there in no time).
2. `vesperd` reads the game's entry, sets the picture's size if the entry has `picture=`, and starts the game as `vesper` in the cgroup `game`.
3. The game comes up behind the loading screen.
   - Native: it says `shown` itself (`tell_console`). One that never does is taken to be up after ten seconds.
   - Web: the browser first shows `share/boot.html`, the very same picture as the loading screen, and that page fetches `/.vesper/up`; the screens see `phase=page` in the status file and hand over unseen.
4. On `shown` the state becomes *playing*: controllers go to the game, the screens note the time in the game's entry
   (`been_played`: the last played game stands first on home) and leave memory. The processor stays at full speed.
5. The guide button (or Back and Start held for 0.9 s; or a controller that was playing goes away; or the power button):
   `vesperd` lets go of every virtual button, freezes the cgroup (`cgroup.freeze`: a held game uses no processor at all) and starts `vesper-ui menu` over it.
6. *Resume*: the cgroup is let go. *Quit*: it is let go, asked to stop (`SIGTERM`; a browser writes its saves on the way out), and after four seconds ended for good (`cgroup.kill`).
7. When the game's first process ends, everything left in its cgroup is ended, the picture's size goes back, and `vesper-ui home` starts with the tile folding back into its place. If it fell, home says so.

## The words on the socket

`<run>/ctl` is a Unix socket (`SOCK_SEQPACKET`): one line of text a message, both ways. Only root and `vesper` may open it.
Try them by hand with `vesperd ctl <words>` (on the desk: `tools/desk.sh do <words>`).

| To `vesperd` | |
| --- | --- |
| `hello` | Answers with the controllers |
| `state` | Answers `state <home, loading, playing or held> <game or -> ui=<pid> game=<pid> pads=<n>` |
| `launch <id>` | Start a game |
| `shown` | "My picture is up": from a native game or the loading screen |
| `up` | The screens have shown their first picture |
| `menu`, `resume`, `quit` | The menu over a game; back to the game; end it |
| `sticks` | Look for USB sticks (`vesper-sticks`); `job done <code>` follows |
| `files`, `files stop` | Do what `<run>/files.job` says (`vesper-files`), or stop it; `filed <code>` follows. Never begun while a game is there, but it goes on if one is started |
| `tell <keep, back or disc>` | A word to the game that is being played: keep this moment, go back to it, the next disc (signals `USR1`, `USR2`, `HUP`) |
| `apply`, `report` | Run that script; `job done <code>` follows |
| `update`, `update look`, `update stop` | The console's own newest version: fetch it, only ask whether there is one, stop fetching. An errand beside the others, for it takes minutes; `updated <code>` follows. How far it is stands in `<run>/update.status` (see *RELEASING*) |
| `poweroff`, `reboot` | |
| `learn on`, `learn off`, `teach <pad> a=b304 up=a17- ...` | Teaching a controller its buttons |
| `press <key>`, `hold <key> <0 or 1>`, `type <text>` | For tests: a button from nowhere |

| From `vesperd`, to everyone who listens | |
| --- | --- |
| `key <name> <1 down, 0 up> <pad, -1 a keyboard>` | Names: `a b x y lb rb back start guide l3 r3 up down left right lt rt` |
| `text <letters>` | A keyboard typed |
| `pads <n>` and a line each: `slot\|name\|battery or -1\|known or guessed\|vendor:product` | A controller came or went |
| `raw <pad> <what>` | While teaching: `b304` a button, `a17-` an axis toward its low end |
| `shown`, `ended <id> <code>` | The game is up; the game is over (0: as asked) |
| `job <what> ...`, `updated <code>`, `busy`, `power button`, `taught <1 or 0>` | |

## Controllers

`src/pads.c`, inside `vesperd`. Only `vesperd` opens real controllers; a game sees virtual ones.

- Every game sees up to four **virtual Xbox 360 pads** (`Velscour Vesper Pad 1` to `4`, made with `uinput`), whatever is
  really in the player's hands. A web game's Gamepad API therefore always says `mapping: "standard"`.
- A pad keeps its place through a flat battery or a dropped link: a controller that comes back with the same name and address gets its old place.
- The guide button never reaches a game. Rumble asked of the virtual pad is played on the real one.
- **Which button is which** (`map_pad`): the kernel's names for gamepads; X and Y by letter for Xbox pads, by place for Sony's
  and Nintendo's drivers. A pad whose make has no driver of its own is looked up in `share/pads.txt`: 288 controllers out of the
  list SDL 2 carries (zlib; `tools/make_pads.py`), by place and not by letter. One Joy-Con by itself is held on its side. A joystick
  nobody knows gets the old twelve-button order and is marked `guessed`; what the player teaches it is kept in
  `<data>/pads/<vendor>-<product>.map` and goes over everything else.
- **Whose names the buttons bear** (x Xbox, s PlayStation, p PlayStation 5, n Nintendo, j a Joy-Con on its side; `-` nobody) stands in
  `<run>/pads`, a letter for each of the four places, for a game that wants to call them so. Orphaxon does.
- `tests/pads_test.c` presses every button of every make, as its driver names it, and listens at the virtual pad's end.
- **Keyboards** are read too (arrows, Enter, Escape, Tab = Y, Delete = X, Page Up and Down = LB and RB, the Windows key, Home page or F12 = guide), but are never held back from a game.
- `pads_route(true or false)` says who hears them; everything held is let go first, so no game is left running to the right.
- udev (`70-vesper.rules`) gives the player's group the virtual pads and nothing else.

## The Web Player

`src/web.c`. The browser never asks the internet for the game's own files. It asks this program, on this machine:
`http://<id>.localhost:7717/<the path the site has>`.

**Adding** (`add <owner/repo or address>`): finds the page, its title, manifest, icon and `vesper.json`
([GAMES.md](GAMES.md)), and writes `<data>/library/<id>.game`. `scan <name>` lists a GitHub name's repositories that publish a page.

**Settling** (`settle`), each time a game starts:

1. Ask GitHub for the branch's newest commit (6 seconds at most if there is one at home already).
2. If it is another than the one kept, fetch git's own listing of that commit: every file with its hash and size. It is
   written to `<data>/web/<id>/listing`. A game is played at exactly one commit; versions never mix.
3. The first time, check that the site *is* the repository's files: its front page must be one of them, byte for byte
   (in the root, in `docs/`, or on `gh-pages`). If not (a bundler built it), the site itself is read through and remembered page by page in `<data>/web/<id>/pages`.
4. With no network, the listing at home is played.

**Files** lie in `<data>/web/store/<2 letters>/<git hash>`, shared by all games. Each is fetched when first asked for, from
the site or else from GitHub's raw files at that commit, checked against its hash, and kept. Scripts and pages are fetched
all together before the browser asks (`warm`). *Keep on this console* fetches the rest; when that is most of the game, as one packed archive (`whole`). What no listing names any more is thrown out (`gc`).

**The browser** is Chromium with one page, one renderer and no errands of its own (`system/bin/vesper-browser` explains
every group of flags). Each game has a profile of its own (`<data>/web/<id>/browser`), so a game's saves stay when the
game changes and when it is removed from the library. The address never changes, and with it the saves stay.

**How it goes** is told in `<run>/web/<id>.status`: `phase`, `step` (words for the player), `files`, `of`, `bytes`, `ofbytes`, `error`.

The server answers only for `localhost` names, only `GET` and `HEAD`, and only files of the listing.

## The screens

One program, C and OpenGL ES 2.0, drawn in a measure of its own: 1080 units from top to bottom, whatever the screen.

| File | What is in it |
| --- | --- |
| `main.c` | The loop, the library (`games_load`), what comes over the socket (`hear`), page changes (`draw`), when the screensaver comes and goes (`resting`), the film machine for tests |
| `ports.c` | `home_list`: what stands on home, in which order; the folder's tile (the games' faces in two rows, going by while it is in hand); its page |
| `pages.c` | Home, backgrounds, library, find, loading, menu, settings. Each is a `Page`: `open`, `draw`, `key`, `tick`, and how the background lies under it |
| `widgets.c` | Rows, the on-screen keyboard, a game's sheet, questions, toasts, teaching a controller, the bar at the top and the hints at the foot |
| `scene.c` | The living backgrounds: a table `S` of scenes, each a list of layers with their speed |
| `skies.c`, `skies.h` | The backgrounds with no pictures: forty-two of them, their programs for the graphics chip (each with a richer form for a Pi 5) and what is drawn over them |
| `shine.c` | Light that runs round what is in hand, sparks, names that arrive letter by letter, the band of light between two pages, the dust on home, the light the game in hand throws. `calm()`: none of it; `rich()`: a Pi 5, which gets the costlier form of each |
| `resident.c` | Who lives on Home: the reader of `share/resident/doings.txt`, the five and their things, the page where one is chosen |
| `boot.c` | The start-up film |
| `show.c` | The screensaver: the stage, its people, its specks, and the reader of `share/show/skits.txt` |
| `gfx.c`, `gfx.h` | Drawing: a batch of quads, rounded boxes, glows, pictures, letters (`stb_truetype`), the background's canvas and its effects. The native games draw with it too |
| `window.c` | The Wayland window and its EGL context, shared with the games |
| `sound.c` | The console's sounds, those chosen in their place, and the clock the film runs on |
| `net.c` | Wi-Fi and Bluetooth over the system bus; nothing in it ever waits |
| `keynames.c` | The names of keys |

- **A frame is drawn only when something moves** (`moving`, set by `ease`, `spr` and whatever else is on its way). Else the screens draw at a third of the pace, less after a minute, and hardly at all once the picture is dimmed.
- **The background** is drawn 360 rows high, pixel on pixel, and laid over the screen enlarged; `back_lay` frosts and darkens it as each page wants.
- **The film** follows the sound card's clock, not the wall's: `sound_heard()` says how far the ear is. Its beats are in `share/sounds/start-up.cues`. With no sound it runs on the ordinary clock.
- **The loading screen exists twice**, in `load_draw` and in `share/boot.html`. They must stay the same to the pixel: the browser takes over from the screens with that picture.
- **The screensaver** (the Vesper Theatre) begins after `rest` minutes on any page but the loading screen and a game's menu. Everybody on its stage, the curtain and every speck is a piece of one of ten pictures 2048 wide and of 256 colours (`tools/show_pack.py`): `show/cast.png` holds the curtain and the specks, `cast2` and `cast3` the people of the first three games, `cast4` and `cast5` Secret Handshake Z's, `cast6` to `cast10` Velscour's. All but the first are fetched on the side behind the closed curtain when an act first needs it (`here`) and let go with the theatre (1 to 14 MB each while it plays), so a frame is a few
  batches. That picture is loaded when the lights have gone down, and given back when a button wakes the console; the button does nothing else. Where pictures come slower than 24 a second it halves its specks, up to three times, and leaves out the reflections. After an hour, or
  with `saver=mark`, or where the cast was never baked, the mark alone wanders in the dark.
- **The Resident** asks for no picture of its own: it never sets `moving`, so it moves in the thirty pictures a second that Home draws for its background anyway (ten with *Moving backgrounds* off), and costs a dozen or two of quads in each. Home tells it where it can
  stand (`Ledge`: the tiles' tops, the cards' tops) and how far to the right the line over the tiles goes, which it keeps clear of. Its two pictures are read a second after Home is up. What has been seen of it is written to `<data>/residents` when the screens leave, at most every ten minutes besides.
- A new picture for the screens comes from `tools/make_art.py`, a new background from `tools/make_backgrounds.py`. Never by hand.

## Sound

There is no sound server: whoever plays has the ALSA device to itself. `vesper-sound` writes which card that is into
`/run/vesper-etc/asound.conf` (`/etc/asound.conf` points there):

- the setting *Heard from* first; by itself: the screen that is plugged in, else a USB sound card, else the headphone socket;
- a Pi's HDMI sound turns up before the screen it belongs to has been found: until every socket has said `disconnected`, the sound is the screen's;
- it runs when a sound card or a screen appears (udev), before `vesperd` starts, and when the setting changes. Running screens notice and move over (`sound_follow`).

The screens' volume is the card's own mixer control where it has one, else a software one (`mixer_volume`). Sounds are 48 kHz, stereo, 16 bit WAV files.

**Which sound is whose choice**: `sound_move`, `sound_select`, `sound_back`, `sound_error`, `sound_open`, `sound_launch`, `sound_power-off`, `sound_start-up` in the settings. Empty: the console's own. `none`: silence. A name: `share/sounds/more/<name>.wav`, out of a game, in one
(`more/list.txt` says what they are called). `mine/<file>`: a `.wav` from the folder `sounds` on the small part of the card, of any rate, 8, 16, 24 or 32 bits, up to eight seconds of it. If a chosen file is gone, the console's own is heard. The start-up can only be its own or silent: its film is cut to it.

## Network and Bluetooth

`iwd` (Wi-Fi), `systemd-networkd` and `resolved` (addresses and names), `bluez` (controllers). The screens talk to `iwd` and
BlueZ over D-Bus (`net.c`); `rootfs/etc/dbus-1/system.d/vesper.conf` lets the player do that. Wi-Fi's country comes from
`vesper.txt`. `modprobe.d/vesper.conf` holds two things older Xbox controllers and the Pi's Wi-Fi chip need. Networks with a company login (802.1x) are not supported.

## The card, and what is kept

| Part | | Holds |
| --- | --- | --- |
| 1 | 256 MB, FAT, label `VESPER`, `/boot/firmware`, read-only | Firmware, kernels, `config.txt`, `cmdline.txt`, `vesper.txt` (the owner's), `vesper-report.txt` |
| 2 | 2.5 GB, ext4, `/`, always read-only | The system |
| 3 | all the rest, ext4, label `VVDATA`, `/data` | Everything that is kept. Made on the first start; found again when the card is written anew |

```
/data/vesper/                 $VV_DATA, owned by the player
  settings.conf               what the owner has changed
  library/<id>.game           games added, or changes laid over a shipped one; <id>.icon .cover .face .hero beside it
  web/store/ab/<hash>         files of web games, by git's hash
  web/<id>/listing pages/ browser/
  pads/<vendor>-<product>.map controllers that were taught
  home/                       $HOME of the games: home/.local/share/aces, home/.local/share/jwj/save.json
  roms/<system>/              games of the consoles of old; roms/bios the makers' own start-up files, if somebody has them
  games/vesperwrithe/        newer versions of the game, fetched when asked for: <commit>/, current, before ([NATIVE_GAMES.md](NATIVE_GAMES.md))
/data/system/<version>/       updates; `current` points at the one to use, `tries` counts its starts
/data/var/{bluetooth,iwd,systemd/timesync}    paired controllers, Wi-Fi, the clock; bound over /var/lib
```

Not kept: `/run`, `/tmp`, `/var` and the log (memory only). Pulling the plug can hurt nothing but `/data`, which has a
journal, is checked at each start, and to which whole files are written beside and then moved into place.

## Files with key=value

`Kv` in `src/common.c`. `#` begins a comment. Later files go over earlier ones.

**Settings**: `share/settings.default` under `<data>/settings.conf`.

| Key | Values | |
| --- | --- | --- |
| `volume` | 0 to 100 | |
| `screen` | `auto` `720` `1080` | `auto`: 720 on a Pi 3, 3 A+, CM3 and Zero 2, else 1080 |
| `sound_out` | `auto` `hdmi` `headphones` | |
| `ui_sounds`, `motion` | `on` `off` | The console's own sounds; moving backgrounds |
| `effects` | `full` `calm` | Lights, sparks, dust, reflections and leaning tiles on the screens (`shine.c`) |
| `own_first` | `on` `off` | The owner's own games always stand on the left of Home: every `.game` with `own=1`, or whose `by` or whose repository's owner is the `github` of the settings. Among themselves, and all the others after them, the last played first |
| `ports_folder` | `on` `off` | The ports (every `native` game that is not the owner's own) lie in one tile of home, right after the owner's games, and on a page of their own behind it (`ports.c`). `off`: each has its tile on home |
| `background` | a scene's id from `scene.c` | `castle` unless chosen |
| `low_memory` | `auto` `on` `off` | Adds a web game's `query_low`; `auto`: under 1.5 GB |
| `resident` | `wick` `grimble` `nyx` `tumble` `pym` `none` | Who lives on Home (`resident.c`); `wick` unless chosen |
| `rest` | minutes, 0 never | When the screensaver begins |
| `saver` | `show` `mark` | The Vesper Theatre, or the mark in the dark |
| `sound_move` and seven more | empty, `none`, a name, `mine/<file>` | See *Sound* |
| `retro_sides` (`glow` `black`), `retro_shape` (`right` `wide`), `retro_lines` (`off` `on`) | The picture of the consoles of old |
| `clock`, `zone` | `12` `24`; `Europe/Paris` ... | |
| `github` | a GitHub name | Whose games *Find games on GitHub* lists, in the Web Player |
| `updates` | `owner/repo` | Where `vesper-update` looks |
| `told`, `seen` | a version | The newest one the player has been told of; the one whose first start has been said. Written by the screens |

**A game's entry**: `<share>/library/<id>.game` under `<data>/library/<id>.game`.

| Key | |
| --- | --- |
| `title`, `by`, `tint` | Its name, whose it is, the light behind its tile |
| `type` | `web` (if none is given), `native`, or `system`: a console of old, with a page of games |
| `rom`, `rom_name` | `system`: the game that was last chosen on its page |
| `order` | Where it stands among those that have never been played |
| `exec` | Native: a shell line. `$VV_LIB` is the console's programs' folder |
| `build`, `takes` | Native, with `repo` and `branch`: how a newer version is put together, and what is fetched for it. Such a game has *Look for an update* |
| `url`, `repo`, `branch` | Web: the site, the repository, its branch |
| `cover`, `face`, `hero`, `icon` | Pictures: 16:9, square, wide for the loading screen and background, its own icon. A `hero` ending in `-dots.png` is enlarged with square pixels |
| `picture` | `720` or `1080`: the size of picture while it is played |
| `query`, `query_low`, `skip` | See GAMES.md |
| `low_memory`, `graphics` (`auto` `gpu` `cpu`), `fps` | Set on the game's sheet (Y on its tile) |
| `played`, `kept`, `added`, `unlike`, `hidden` | Kept by the console: when last played, the commit kept whole, when added, a commit that is not its site, removed though it ships |

**`vesper.txt`** on the small part: `wifi_name`, `wifi_password`, `country`. The Wi-Fi of it is taken over once, and again when it changes.

## Memory, processor and card

- **Memory on a Pi 3** (1 GB, of which Linux sees 948 MB): 32 MB go to the graphics firmware instead of 76. Unused memory is squeezed into
  `zram` with lz4 (three quarters of the memory on a small machine). When memory runs out the game goes before the screens, and `vesperd` last (`oom_score_adj`).
- **Processor**: `performance` while a game loads or is played and for two minutes after the last button, else `ondemand` (`tempo` in `vesperd.c`). The game's cgroup has eight times the usual weight.
- **Card**: `/data` is mounted `noatime,commit=10,noinit_itable`. The last word keeps ext4 from writing some 430 MB of zeros in the first minutes. The log is in memory.
- **LLVM**: Mesa is one library for all graphics chips and is bound to LLVM for some that are not a Pi's. Everything but the
  browser gets a stand-in with nothing in it (`<lib>/gl`, `tools/no_llvm.sh`), which makes each program start sooner and 8 MB smaller. Once anything has fallen, the real one is used, to be sure (`V.fell`).

## Who may do what

- `vesperd` is root. The compositor, the screens, the games and the browser are the user `vesper` (uid 1000; groups `video`, `render`, `audio`; no password, no login; not in `input`).
- The root is read-only; the package manager is not on the card; nobody can log in, over the network or at a keyboard.
- The browser runs in its own sandbox. The Web Player's server listens on the machine itself only. **One thing listens on the network, and only while *Add games* is on the screen**: `vesper-drop`. It takes files the table of systems knows, under plain names, into `roms/` and nowhere else; it answers only to
  the console's own address, and a page from elsewhere cannot make a browser send it anything (the header `X-Vesper`).
- An update is checked against the checksum beside it, which comes from the same release over HTTPS. It is not signed: whoever can publish a release in the repository named by `updates` can change the console.
- A report has hardware addresses, network names and passwords taken out.

## Environment variables

For trying things out; none is set on a console, except by `vesperd` for its children.

| Variable | |
| --- | --- |
| `VV_DATA`, `VV_RUN`, `VV_SHARE`, `VV_LIB` | The four folders. `/data/vesper`, `/run/vesper`, `/usr/share/vesper`, `/usr/lib/vesper` |
| `VV_DEV=1` | On a desk: no root, no reading ahead, the note file in `$VV_RUN` |
| `VV_FILM`, `VV_FOR`, `VV_KEYS`, `VV_NOINTRO`, `VV_BARE` | Filming the screens (`tools/movie.sh`); no start-up film; no furniture, for the backgrounds' small pictures |
| `VV_LAST`, `VV_WHY` | From `vesperd` to the screens: the game that was there, and why they were started (`guide`, `lost`, `fell`, `again`, ...) |
| `VV_EMBER=<WxH:out.ppm:seconds>`, `VV_POWER=<file>` | `vesper-ember` into a file; a made-up supply sensor |
| `VV_MODEL=<file>`, `VV_RAM=<MB>` | Pretend to be another machine |
| `VV_API`, `VV_RAW`, `VV_PACK`, `VV_PAGES`, `VV_PORT` | The Web Player against another GitHub, on another port (`tests/web_test.py`) |
| `VV_SYSTEM`, `VV_RELEASES`, `VV_ASOUND`, `VV_DRM` | The scripts against a made-up world (`tests/system_test.sh`) |
| `BROWSER` | Which browser `vesper-browser` starts |
| `RT_*`, `DROP_PORT` | The player of the consoles of old (its header lists them); the port of the page that takes games in |
| `ACES*`, `JWJ*` | The native games: see [NATIVE_GAMES.md](NATIVE_GAMES.md) |

On a real console `/run/vesper-etc/env` is read by `vesper-start` if it exists (the emulated Pi's test uses it).
