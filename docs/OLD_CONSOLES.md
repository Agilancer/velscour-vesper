# The consoles of old

Seventeen machines, each a tile of its own on home. Since the first: Game Boy (and Color), Game Boy Advance, NES, Super Nintendo, Master System (and Game Gear, SG-1000), Genesis, PlayStation, Sega Saturn.
Since 0.10.0 (the owner's wish of 31 December 2026, with the Raspberry Pi 5 in mind): Nintendo 64, GameCube, Dreamcast, PlayStation 2, WonderSwan (and Color), PSP, Neo Geo Pocket, Neo Geo Pocket Color, Nintendo DS.
The console brings **none of their makers' games and no maker's start-up files**, and must never: the owner puts in the ones they own. It does bring eight free ones, written by others for these machines and given away with their source (`games/homebrew/LIST`, [PORTS.md](PORTS.md)); the Master System, the PlayStation and the Saturn have none.

## The parts

| | |
| --- | --- |
| `src/systems.c`, `src/systems.h` | The table of them: names, core, what their games' files end in, what a folder for them may be called, which way round their buttons lie. Everything below reads it |
| `games/retro/player.c` | The player, installed as `<lib>/retro <system>`: opens the core and the game, draws, sounds, pads, saves |
| `tools/cores.sh` | The emulators themselves ("cores"), each built from its own source at a commit named there. Nothing of theirs is in this repository |
| `src/ui/roms.c` | The page of a console: its games, and *Add games* |
| `system/bin/vesper-sticks` | USB sticks, laid out under `/run/vesper-usb` to be read and nothing else |
| `src/drop.c`, `share/drop.html` | *From another computer*: a page any browser in the house can open, only while *Add games* is on the screen |
| `share/library/<system>.game` | Its tile (`type=system`), with three pictures that `tools/make_systems.py` draws |
| `tests/roms.py` | Seventeen small games made for the tests, byte by byte: red; yellow if a save was found; green while A is held; a hum |

## Where games are looked for

1. `/data/vesper/roms/<system>/`: on the console. What is copied off a stick or sent from a browser lands here, and saves never do.
2. A USB stick, in any folder. What a file ends in says whose it is (`.nes`, `.sfc`, `.gba` ...). Endings that say too little (`.zip`, `.bin`, `.cue`, `.chd`, `.iso`) count in a folder named after the console, in any of the usual spellings.
3. `roms/<system>/` on the card's small part (`VESPER`), which any computer can open. It has about 100 MB free.

`roms.c` looks in a thread of its own. A disc's `.cue` stands for the files it names; a lone `.bin` is a disc by itself; discs named `(Disc 1)`, `(Disc 2)` ... become one game (an `.m3u` in `roms/<system>/.sets`), and the pause
menu has *Put the next disc in*. `Name (USA) (Rev 1) [!].sfc` is shown as `Name`; two that come out the same are shown in full.

A maker's own start-up file (`ask` in the table: `scph5501.bin`, `saturn_bios.bin`, `gba_bios.bin`, `disksys.rom`) found on a stick or on the card is copied to `/data/vesper/roms/bios`, where the cores look. None is needed, but for discs of the Famicom Disk System (`.fds`).

## The player

- **Speed**: where the game's pictures and the screen's come within 2.5 % of each other (60 a second: nearly everything), one is shown for each of the other and the sound is stretched by up to .6 %, which nobody hears. Else it goes by the clock.
- **The picture** is enlarged by whole dots, sharply, with the last half dot smoothed. At its sides lies its own light, or black. *Settings, Screen, The consoles of old*: sides, shape, a tube's lines.
- **Saves** are written a second after the game did so, and when it ends: `home/.local/share/retro/<system>/<file's name>.srm`; `.rtc` a clock; `.moment` what *Keep this moment* kept.
- **Signals**: `USR1` keep this moment, `USR2` go back to it, `HUP` the next disc, `TERM` save and leave. The pause menu sends them by way of `vesperd` (`tell keep`, `tell back`, `tell disc`).
- **The right trigger** runs a game four times as fast while it is held (not one on discs).
- What went wrong is one line for a person in `<run>/web/<system>.status`, and home says it.

| Pad | Game Boy, GBA, NES | Super Nintendo | Master System | Genesis | PlayStation | Saturn |
| --- | --- | --- | --- | --- | --- | --- |
| A | A | B | 1 | B | Cross | A |
| B | B | A | 2 | C | Circle | B |
| X | B | Y | 1 | A | Square | X |
| Y | A | X | 2 | Y | Triangle | Y |
| LB, RB | L, R (GBA) | L, R | | X, Z | L1, R1 | Z, C |
| LT, RT | faster: RT | faster: RT | faster: RT | faster: RT | L2, R2 | L, R |

## The cores, and what may be done with them

| Core | For | Licence |
| --- | --- | --- |
| mGBA | Game Boy, Color, Advance | MPL-2.0 |
| Beetle WonderSwan | WonderSwan, Color | GPL-2.0 |
| Beetle NeoPop | Neo Geo Pocket, Color (two tiles, one core) | GPL-2.0 |
| melonDS | Nintendo DS | GPL-3.0 |
| Mupen64Plus-Next (GLideN64) | Nintendo 64 | GPL-2.0 |
| Flycast | Dreamcast | GPL-2.0 |
| PPSSPP | PSP | GPL-2.0 or later |
| Dolphin | GameCube | GPL-2.0 or later |
| LRPS2 (from PCSX2) | PlayStation 2 | GPL-3.0 |
| FCEUmm | NES | GPL-2.0 |
| Snes9x; Snes9x 2010 on a Pi 3 and its like | Super Nintendo | **Their own: free to hand out, not to be sold** |
| Genesis Plus GX | Master System, Genesis | **Their own: free to hand out, not to be sold** |
| PCSX-ReARMed | PlayStation | GPL-2.0 |
| Yabause | Saturn | GPL-2.0 |

Each lies in `/usr/lib/vesper/cores` with its licence and with `<core>.source`: where its source is, and the very commit. They are built unchanged.
**A console with Snes9x or Genesis Plus GX on it may be given away, not sold.** Whoever wants to sell one leaves those out of `tools/cores.sh` and the table, or finds others.

## The machines of three dimensions

The Nintendo 64, the GameCube, the Dreamcast, the PlayStation 2 and the PSP are not painted dot by dot: their cores draw with the graphics chip. The player hands such a core a canvas (`E_HW`: `hw_ask`, `hw_room`) in an OpenGL context of its own that shares its pictures with the player's (`hw_make`, `theirs`, `ours`:
the core remembers how it left the chip, and so does the player), lets it draw, and shows the canvas like any other picture, the light at its sides taken from it by the chip as well (`around_chip`). For the tests, where there is no window, a context with no screen is made (`headless`) and the canvas read back.

| | Pi 4 | Pi 5 |
| --- | --- | --- |
| Nintendo 64, GameCube, PlayStation 2 | slow | the N64 smooth for most games; **the GameCube and the PlayStation 2 ask much even here**: some games smooth, many not |
| Dreamcast, PSP, Nintendo DS | most of it | smooth |
| WonderSwan, Neo Geo Pocket | full speed | full speed |

**A Pi 3 has none of the nine** (`late` in the table; the owner's word of 1 January 2027: "don't worry about adding the new consoles to the Pi 3"). Most are too much for it, and three need OpenGL ES 3, which its chip has not. It shows no tile of them (`sys_there`) and is not made to fetch their file (`vesper-update`); a card that moves to a greater Pi
shows them, or asks for them, there.

That table is **what is known of these cores elsewhere, not what was measured**: none has run on a real Pi from this card. On a Pi 5 (and on a desk) the player asks the cores for a larger picture inside (`SET5`: twice the machine's own for the N64, the Dreamcast and the PSP).
PPSSPP's and Dolphin's own files (fonts, lists of games' quirks) lie in `<lib>/cores/<core>.sys` and are given a way into `<data>/roms/bios`, where the cores look (`lay`). The Dreamcast's own start-up files, if the owner has them, are `dc_boot.bin` and `dc_flash.bin`; the DS's `bios7.bin`, `bios9.bin`, `firmware.bin`. None is needed.
**The PlayStation 2's is** (`scph39001.bin` or the like, 4 MB, out of the player's own machine): no emulator of it that is any good does without. `sys_lacks` knows whether it is there, and the page says what is missing; `+` before the names in `ask` marks such a console. It was chosen over ARMSX2 (Vulkan only as a core) and Play! (needs no such file, but runs far fewer games).
The DS shows its two screens side by side; the right stick moves the pen and pressing it touches. The nine new machines' cores and tiles come in the update's second file (`docs/RELEASING.md`, "Two files"): a console that an old updater brought to 0.10.0 shows their tiles some minutes after its first start with a network.

## How fast

On a desk computer a picture takes between .3 and 3 ms. **Nothing of this has been measured on a real Pi 3 yet.** From what is known of these cores there: Game Boy to Genesis and the PlayStation should run at full speed; the Super
Nintendo with the smaller core should, with a few games slowing down; **the Saturn will be slow on a Pi 3 or 4** (no core for it has a fast path for 64-bit ARM), and its page says so. `RT_STATS=1` in an entry's `exec` line writes the numbers into the log.

## Trying it

```sh
tools/cores.sh build/cores-src build/cores             # once, some minutes (tools/setup.sh games does it too)
python3 tests/retro_play.py                             # each of the eight: picture, pad, sound, save, kept moment, a broken file
python3 tests/systems_test.py                           # by its buttons on the desk: tiles, sticks, a browser's games, discs, the pause menu
python3 tests/roms.py /tmp/roms                         # the test games as files, to look at one by hand
python3 tools/make_systems.py [id]                      # draws a tile's pictures anew
```

**Another console**: a line in `src/systems.c` (and `NSYS` in `systems.h`); its core in `tools/cores.sh` (look at the licence first); an entry in `share/library`; a picture in `tools/make_systems.py`; a game of its own in `tests/roms.py`. An update brings
only `/usr/lib/vesper` and `/usr/share/vesper`: a core may need no library that a card written long ago does not have (`tests/old_card.py`).

## What is changed in a core

**Yabause** (`games/retro/yabause.patch`): it draws with a dozen threads, and each looked for work and *then* went to sleep. A call that came between the two was lost, and the game stood still for good: about once in a hundred starts on a busy machine.
Now a call is remembered until it is heard, and the flags are set in the order they are read. To see the fault, put a pause of 3 ms before the lock in `YabThreadSleep`: the old one stands still every time, the mended one never (24 of 24). While it
waits, the main thread now lets others run.

**LRPS2**, the PlayStation 2's (`games/retro/ps2.patch`): a see-through picture on this machine is laid over what is there by a strength the chip must be told beside the colour. The Pis' chips have no way for that second number, so the core blended in the shader, and for that had the chip put down and take up the whole picture between every two
pieces that overlap. Now the strength goes out in the colour's own fourth part, and where that part is wanted for itself a second draw in the same pass writes it. Counted with Mesa's own driver for the Pi 5 (on its `drm-shim`): a mesh of 120 see-through triangles took 123 passes over the picture and takes 3; layers of sprites 47, now 3. The pictures are the same to within
a rounding; where the strength is above one (more than 128) they are what every desktop card draws at this setting and not the finer thing the shader did. 130 other scenes are unchanged, and the core's own test of 300,000 drawn lots says that with the way off nothing differs. **What it gains in a real game on a real Pi is not measured.**

**Dolphin**, the GameCube's (`games/retro/dolphin.patch`): it marked its place in its buffers in the middle of a picture, and to the Pis' driver each such mark means "finish all that is drawn so far"; now the marks are set at the picture's end. Of the numbers a draw needs only those that changed are sent (4 KB less most times). A picture that is the same as the last one is not
drawn again. And its makefile took a Cortex-A76's own words away again. Counted the same way, in a home-made scene of 236 draws: 4.0 passes for 5.2, and 9.2 MB moved for 13.7 each sixtieth of a second. Pictures the same.

**melonDS** (`games/retro/melonds.patch`): a game's save was written two seconds after the game made it, and only while it ran: whoever saved and left at once lost it. Now what is waiting is written when it is left.

Mr. Boom's patch: [PORTS.md](PORTS.md). `tools/cores.sh` builds a core again when its patch has changed.
