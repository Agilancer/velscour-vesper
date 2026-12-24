# Other games that could ship with the console

Asked for by the owner: open source games that are easy to bring over **and whose art and sound may be handed out with the console**. None is on it yet: they choose.
Every licence here was read in the game's own repository in December 2026, at the commit named, unless it says otherwise. Read it again before shipping: licences and files change.

"May it be sold" matters if a console with it on the card is ever sold and not given away. (Snes9x and Genesis Plus GX, which are on the card already, may not: [OLD_CONSOLES.md](OLD_CONSOLES.md).)

## They already run: one file each, on the emulators

| Game | For | What it is | Licence | Sold? |
| --- | --- | --- | --- | --- |
| [Tobu Tobu Girl](https://github.com/SimonLarsen/tobutobugirl) `048a22c` | Game Boy | A fast little jumping game | Code MIT, art and music CC BY 4.0 | yes |
| [µCity](https://github.com/AntonioND/ucity) `71fb08e` | Game Boy Color | Build a city | Code GPL-3.0 or later, art and music CC BY-SA 4.0 | yes |
| [Skyland](https://github.com/evanbowman/skyland-beta) `51a38c7` | Game Boy Advance | Castles in the sky at war | MPL-2.0 by its README; ask about the music before shipping | yes |

## Easy

Small C or C++ programs that draw a 2D picture: a Pi 3 does it without effort.

| Game | What it is | Licence | Sold? | The work |
| --- | --- | --- | --- | --- |
| [Freedoom](https://github.com/freedoom/freedoom) `cf61a52` | Two whole Doom games with their own art, sound and levels | BSD-3-Clause; an engine such as Chocolate Doom is GPL-2.0 | yes | The engine draws 320 x 200 by itself: give it our window, sound and pads |
| [C-Dogs SDL](https://github.com/cxong/cdogs-sdl) `3b0d8f5` | Run and gun from above, **one to four players on one screen** | Code GPL-2.0 (parts BSD), art and sound CC0, CC BY, CC BY-SA | yes | SDL2 linked in |
| [Maelstrom](https://github.com/libsdl-org/Maelstrom) `55d22d7` | The Macintosh's asteroids, by its own author, with pads and play together | Code zlib, art and animations CC BY 3.0 | yes | SDL3 linked in |
| [Project: Starfighter](https://github.com/pr-starfighter/starfighter) `315d045` | A space shooter with missions and a shop | Code GPL-3.0 or later; art and sound each CC0, CC BY, CC BY-SA, public domain or GPL | yes | SDL2 linked in |
| [Anarch](https://codeberg.org/drummyfish/Anarch) (from descriptions, not read in its repository) | A tiny Doom-like, ten levels | CC0: everything | yes | An afternoon: plain C that asks for nothing |

## Some work

| Game | What it is | Licence | Sold? | The work |
| --- | --- | --- | --- | --- |
| [Neverball, Neverputt](https://github.com/Neverball/neverball) `bdb5707` | Tilt the floor, roll the ball; and minigolf for four | GPL-2.0 or later; two fonts and one ball have terms of their own: leave the ball out | yes | Its drawing is for OpenGL ES 1.1: a thin layer over ours |
| [Open Surge](https://github.com/alemart/opensurge) `162f8a6` | A fast platform game in the manner of the 16-bit ones | GPL-3.0; art and music CC BY, CC0, CC BY-SA, MIT, file by file in a list | yes | Allegro 5 linked in; speed on a Pi 3 to be seen |
| [SuperTux](https://github.com/SuperTux/supertux) `372379e` | The penguin's great platform game | GPL-3.0, most of its data CC BY-SA as well | yes | Large, many libraries; the lighter drawing path |
| [LibreQuake](https://github.com/lavenderdotpet/LibreQuake) `b8a85ba` | Quake's game made anew. Not finished yet (0.09 beta) | Models, textures, sounds BSD-3-Clause; its game code GPL-2.0 | yes | An engine for our graphics chip |
| Extreme Tux Racer (from Debian's copyright file) | Down the snow on one's belly | GPL-2.0 or later | yes | Old OpenGL: its drawing has to be written over |

## To give away, not to sell

| Game | What it is | Licence | The work |
| --- | --- | --- | --- |
| [Cro-Mag Rally](https://github.com/jorio/CroMagRally) `370fc17` | Kart racing through the Stone, Bronze and Iron Ages, **four on one screen** | CC BY-NC-SA 4.0, with Pangea Software's permission | Old OpenGL: its drawing has to be written over. Then the next ones are half done |
| [Otto Matic](https://github.com/jorio/OttoMatic) `636056a`, [Bugdom](https://github.com/jorio/Bugdom) `7d7ad99`, [Nanosaur](https://github.com/jorio/Nanosaur) `29c451b` | The same maker's adventures: a robot, a bug, a dinosaur | the same | the same |
| [The Pandora War](https://github.com/stephenjsweeney/tbftss) `79d1a78` | A space shooter in missions, with a story | Art and sound CC BY-NC-SA 3.0; one font for non-commercial use only | SDL2 linked in |

## Left out, and why

- **Nova the Squirrel** (NES): its licence would allow it, but its author asks not to have it bundled with other people's programs, nor used in projects made with AI. So no.
- **OpenTyrian**: the program is GPL-2.0, but for Tyrian's own files there is one sentence ("play it all you want and share it with friends"). Kind, but not enough to ship it on without asking.
- **Cave Story, Sonic and Mario fan games, OpenBOR packs**: the art belongs to somebody who has not given it away.
- **Point-and-click games under ScummVM** (Beneath a Steel Sky, Flight of the Amazon Queen: free to hand out with their notices): they are played with a pointer, and a pad is a poor one.

## What would be first

**Freedoom**: two long games, no strings, the least work. Then **C-Dogs SDL**, for four on a sofa. **Tobu Tobu Girl** and **µCity** cost next to nothing now that the Game Boy is there, and would give its page something to show on the first day.
