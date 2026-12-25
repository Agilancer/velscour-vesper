# Other games that could ship with the console

Asked for by the owner: open source games that are easy to bring over **and whose art and sound may be handed out with the console**. They chose C-Dogs SDL first, then **all of them** (25 December 2026). What is done is in [PORTS.md](PORTS.md).
Every licence here was read in the game's own repository in December 2026, at the commit named, unless it says otherwise (*packaged*: read in the copyright file Ubuntu and Debian keep for the game, file by file). Read it again before shipping: licences and files change.

"May it be sold" matters if a console with it on the card is ever sold and not given away. (Snes9x and Genesis Plus GX, which are on the card already, may not: [OLD_CONSOLES.md](OLD_CONSOLES.md).)

## They already run: one file each, on the emulators

| Game | For | What it is | Licence | Sold? |
| --- | --- | --- | --- | --- |
| [Tobu Tobu Girl](https://github.com/SimonLarsen/tobutobugirl) `048a22c` | Game Boy | A fast little jumping game | Code MIT, art and music CC BY 4.0 | yes. **Not yet**: it is built with a compiler of 2002 (GBDK 2.96a) |
| [µCity](https://github.com/AntonioND/ucity) `71fb08e` | Game Boy Color | Build a city | Code GPL-3.0 or later, art and music CC BY-SA 4.0 | yes. **On the console** since 0.4.0 |
| [Skyland](https://github.com/evanbowman/skyland-beta) `51a38c7` | Game Boy Advance | Castles in the sky at war | MPL-2.0 by its README; ask about the music before shipping | yes. **Not yet**: the music, and it needs devkitARM |

## Easy

Small C or C++ programs that draw a 2D picture: a Pi 3 does it without effort.

| Game | What it is | Licence | Sold? | The work |
| --- | --- | --- | --- | --- |
| [Freedoom](https://github.com/freedoom/freedoom) `cf61a52` | Two whole Doom games with their own art, sound and levels | BSD-3-Clause; an engine such as Chocolate Doom is GPL-2.0 | yes | On the shelf |
| [C-Dogs SDL](https://github.com/cxong/cdogs-sdl) `3b0d8f5` | Run and gun from above, **one to four players on one screen** | Code GPL-2.0 (parts BSD), art and sound CC0, CC BY, CC BY-SA | yes | On the console since 0.4.0 |
| [Maelstrom](https://github.com/libsdl-org/Maelstrom) `55d22d7` | The Macintosh's asteroids, by its own author, with pads and play together | Code zlib, art and animations CC BY 3.0 | yes | On the shelf |
| [Project: Starfighter](https://github.com/pr-starfighter/starfighter) `315d045` | A space shooter with missions and a shop | Code GPL-3.0 or later; art and sound each CC0, CC BY, CC BY-SA, public domain or GPL | yes | On the shelf |
| [Anarch](https://codeberg.org/drummyfish/Anarch) (from descriptions, not read in its repository) | A tiny Doom-like, ten levels | CC0: everything | yes | An afternoon: plain C that asks for nothing |

## Some work

| Game | What it is | Licence | Sold? | The work |
| --- | --- | --- | --- | --- |
| [Neverball, Neverputt](https://github.com/Neverball/neverball) `bdb5707` | Tilt the floor, roll the ball; and minigolf for four | GPL-2.0 or later; two fonts and one ball have terms of their own: leave the ball out | yes | On the shelf |
| [Open Surge](https://github.com/alemart/opensurge) `162f8a6` | A fast platform game in the manner of the 16-bit ones | GPL-3.0; art and music CC BY, CC0, CC BY-SA, MIT, file by file in a list | yes | On the shelf |
| [SuperTux](https://github.com/SuperTux/supertux) `372379e` | The penguin's great platform game | GPL-3.0, most of its data CC BY-SA as well | yes | On the shelf |
| [LibreQuake](https://github.com/lavenderdotpet/LibreQuake) `b8a85ba` | Quake's game made anew. Not finished yet (0.09 beta) | Models, textures, sounds BSD-3-Clause; its game code GPL-2.0 | yes | On the shelf |
| Extreme Tux Racer (from Debian's copyright file) | Down the snow on one's belly | GPL-2.0 or later | yes | On the shelf |

## To give away, not to sell

| Game | What it is | Licence | The work |
| --- | --- | --- | --- |
| [Cro-Mag Rally](https://github.com/jorio/CroMagRally) `370fc17` | Kart racing through the Stone, Bronze and Iron Ages, **four on one screen** | CC BY-NC-SA 4.0, with Pangea Software's permission | On the shelf ([SHELF.md](SHELF.md)): given away, never sold |
| [Otto Matic](https://github.com/jorio/OttoMatic) `636056a`, [Bugdom](https://github.com/jorio/Bugdom) `7d7ad99`, [Nanosaur](https://github.com/jorio/Nanosaur) `29c451b` | The same maker's adventures: a robot, a bug, a dinosaur | the same | On the shelf as well |
| [Nanosaur 2](https://github.com/jorio/Nanosaur2) `56cac5b`, [Bugdom 2](https://github.com/jorio/Bugdom2) `a0e5976`, [Billy Frontier](https://github.com/jorio/BillyFrontier) `3c0b52a`, [Mighty Mike](https://github.com/jorio/MightyMike) `fd98a62` | The other four: a flying dinosaur (**two on one screen**), a grasshopper, a gunslinger, a toy soldier | the same | On the shelf as well |
| [The Pandora War](https://github.com/stephenjsweeney/tbftss) `79d1a78` | A space shooter in missions, with a story | Art and sound CC BY-NC-SA 3.0; one font for non-commercial use only | On the shelf |

## The third search: "even more open source games" (December 2026)

PortMaster's index once more (for what was passed over), LibreGameWiki's lists, itch.io's pages of games under the GPL, Gentoo's and Ubuntu's archives; games for several on one sofa first. Each licence is read in the game's own repository before it is built; what turns out not to be allowed is listed below the table.

| Game | What it is | Players here | Licence | Sold? | The work |
| --- | --- | --- | --- | --- | --- |
| [OpenMRac](https://github.com/Franticware/OpenMRac) `c301961` | Small cars on short tracks | **up to 4** | BSD-2-Clause, data CC0 | yes | On the shelf |
| [Triplane Classic](https://github.com/vranki/triplane) `9944e62` | Dogfights of the first war, 1996 | **up to 4** | GPL-3.0 or later, everything | yes | On the shelf |
| [Armagetron Advanced](https://github.com/ArmagetronAd/armagetronad) `c8489cf` (0.2.9.3.1) | Light cycles | **up to 4**, and the machine's | GPL-2.0 or later, everything | yes | On the shelf |
| [Block Attack - Rise of the Blocks](https://github.com/blockattack/blockattack-game) `14085a8` | Swapping blocks in a rising stack | 1 or 2 | GPL-2.0 or later, everything | yes | On the shelf |
| [SDL Sopwith](https://github.com/fragglet/sdl-sopwith) `044d9e6` | The biplane game of 1984 | 1, 2 by network (here on one screen) | GPL-2.0 or later; its tune replaced by a free one | yes | On the shelf |
| [TecnoballZ](https://github.com/brunonymous/tecnoballz) 0.93.1 | Brick breaker from the Amiga: fifty levels, eleven guardians, a shop | 1 to 6 in turns | GPL-3.0 or later, music and sounds as well | yes | On the shelf |
| Luola 1.3.2 (luolamies.org; Ubuntu's and Debian's archives) | Cave flying: small ships, five guns, 36 special weapons, a pilot who can get out; ten levels | 2 to 4, split screen | GPL-2.0 or later, its levels as well | yes | On the shelf |
| [GNUjump](https://www.gnu.org/software/gnujump/) 1.0.8 | A falling tower: leap from floor to floor, faster and faster | 1 to 4, one screen | GPL-3.0 or later; one set of its pictures is not its own and stays out | yes | On the shelf |
| Alien Blaster 1.1.0 (Ubuntu's and Debian's archives) | Fly over sea and desert and shoot what flies and crawls; two bosses; an arcade for points | 1 or 2 together | GPL-2.0 or later, all of it | yes | On the shelf |
| Dodgin' Diamond II 0.2.2 (Ubuntu's and Debian's archives) | An old-school shooter: three stages that begin again, two bosses, bullets everywhere | 1 or 2 together | GPL-2.0 or later, all of it | yes | On the shelf |
| I Have No Tomatoes 1.55 (Ubuntu's and Debian's archives) | Smash tomatoes with bombs, fire and lightning, ten fields of a minute each | 1 or 2 together | zlib, all of it | yes | On the shelf |
| Don Ceferino Hazaña 0.97.8 (Ubuntu's and Debian's archives) | A gaucho bursts green slime from space with a knife on a rope, for his cow; thirty levels, in the manner of Pang | 1 (here 1 or 2 together) | GPL-2.0 or later, all of it | yes | On the shelf |
| Chromium B.S.U. 0.9.16.1 (Ubuntu's and Debian's archives) | A shooter from above, in which no enemy may get past; three grounds that go round, a great ship at the end of each | 1 | Clarified Artistic License (not to be sold by itself), sounds Expat | yes | On the shelf |
| Meritous 1.5 (Ubuntu's and Debian's archives) | A crawl through a dome of three thousand rooms: charge the circuit, let it go, find three weapons and a seal | 1 | GPL 3 or later; its songs replaced | yes | On the shelf |
| Kobo Deluxe 0.5.1 (Ubuntu's and Debian's archives) | A shooter in eight directions through fifty stages of fortresses: shoot out the cores that hold them together | 1 | GPL 2 or later, all of it | yes | On the shelf |
| Tower Toppler 1.3 (Ubuntu's and Debian's archives) | A little green climber walks round towers that turn under him, up to the last door before the time is out | 1 | GPL 3 or later, all of it; two of its nine missions left out, whose towers are those of a bought game | yes | On the shelf |
| LBreakoutHD 1.1.6 (Ubuntu's and Debian's archives) | Brick breaker by the maker of LBreakout2, drawn anew in full HD: its own thirty levels, sixteen hundred by its players, six mini games | 1-4, taking turns | GPL 3 or later, pictures free or in the public domain; about half of the level sets left out (borrowed heroes, brands, emblems, crude names) | yes | On the shelf |
| Frozen Bubble 2.212 (Ubuntu's and Debian's archives) | Penguins shoot bubbles: a hundred levels, random ones, training, matches against each other or the machine's penguins | 1-4 on one screen | GPL 2, all of it | yes, with an engine of our own in place of its Perl | On the shelf |
| [Violetland](https://github.com/ooxi/violetland) `a03bd44` | An arena shooter from above: hordes by day and by night, eight guns, talents to learn | 1 (1-4 by us) | Code GPL 3, pictures and sounds CC BY-SA 3.0 | yes, with an engine of our own on SDL 2 | On the shelf |
| [Tux Football](http://tuxfootball.sourceforge.net) 0.3.1 | Football from above in the manner of the home computers: fast, a ball that bends | 1 (1-4 by us) | GPL 2 or later: code, pictures, sounds and songs | yes, with an engine of our own on `shelf/stage` | On the shelf |

Left out: **Njam** (GPL-2.0). Its heroes are Pac-Man and his ghosts, plainly drawn, and those belong to somebody else. **Tennix** (GPL 2). Its courts are photographs of real stadiums full of brands, and nobody says where its music is from.

## The second, wider search (December 2026)

Where it looked: the homebrew databases of Game Boy, GBA and NES (`gbdev/database`, `gbadev-org/games`, `nesdev-org/homebrew-db`: half of the first, all of the others), every game in Ubuntu's archive that stands on a
light toolkit (230 of them; whatever is in it may be handed out), PortMaster's index of 1553 ports for handhelds, LibreGameWiki, itch.io, and a dozen searches for what those lack. The best of it, best first:

| Game | What it is | Players here | Licence | Sold? | The work |
| --- | --- | --- | --- | --- | --- |
| [Mr. Boom](https://github.com/Javanaise/mrboom-libretro) `92d4edc` | Bombs in a maze | **up to 8** | MIT, everything (*packaged* says so too) | yes | On the console since 0.4.0 |
| [Flare: Empyrean Campaign](https://github.com/flareteam/flare-game) `962c99a` | Action RPG in the manner of Diablo, with pads | 1 | Engine GPL-3.0 or later, art and data CC BY-SA 3.0 | yes | On the shelf |
| [OpenLiero](https://github.com/gliptic/liero) `a2ed03c` with lierolibre's sounds | Two worms, a cave, forty weapons | 2 | Its data WTFPL, code BSD-2-Clause (*packaged*) | yes | On the shelf |
| [Azimuth](https://github.com/mdsteele/azimuth) `b919661` | A search through a planet by spaceship, in the manner of Metroid | 1 | GPL-3.0 or later, no foreign art | yes | On the shelf |
| [The Legend of Edgar](https://github.com/riksweeney/edgar) `94d76eb` | A long platform adventure | 1 | GPL-2.0 or later, sounds CC0, CC BY, CC BY-SA (*packaged*) | yes | On the shelf |
| [Jump 'n Bump](https://github.com/LibreGames/jumpnbump) `d2600b6` | Rabbits jump on one another's heads | **up to 4** | GPL-2.0 or later, levels CC0 | yes | On the shelf |
| [Blobby Volley 2](https://github.com/danielknobe/blobbyvolley2) `c28c5fa` | Beach volleyball of two blobs | 2 | GPL-2.0 or later (*packaged*) | yes | On the shelf |
| [L'Abbaye des Morts](https://github.com/nevat/abbayedesmorts-gpl) `c971eb0` | A monk, a haunted abbey, one afternoon | 1 | Code GPL-3.0, graphics and sounds CC BY 3.0 | yes | On the shelf |
| [Pekka Kana 2](https://github.com/danilolc/pk2) `b1c5597` | A rooster's platform game of the nineties | 1 | MIT / BSD-2-Clause | yes | On the shelf |
| [Dave Gnukem](https://github.com/davidjoffe/dave_gnukem) `fbda206` | Side-scrolling shooter after the first Duke Nukem | 1 | MIT or GPL, some pieces CC BY 3.0 | yes | On the shelf |
| [Dink Smallwood](https://www.gnu.org/software/freedink/) (*packaged*) | Role-playing with a pig farmer | 1 | Program GPL-3.0 or later, its data zlib | yes | On the shelf |
| [FreeGish](https://github.com/freegish/freegish) `a4538a8` | A ball of tar that sticks, slips and grows heavy | 2 | Code GPL-2.0, the rest CC BY-SA 3.0 unless a folder says otherwise | yes | On the shelf |
| [AstroMenace](https://github.com/viewizard/astromenace) `bbdb3ac` | 3D space shooter | 2 | Code GPL-3.0, models and most else CC BY-SA 4.0, some GPL-3.0 | yes | On the shelf |
| [SuperTuxKart](https://github.com/supertuxkart/stk-code) `edc2278` | The well-known kart racer | up to 8 | Code GPL-3.0, tracks and karts each their own free licence | yes | On the shelf (version 1.5). Reported at about 30 pictures a second at 720p on a Pi 3 with its old renderer |
| [OpenArena](https://openarena.ws) 0.8.8 on [Spearmint](https://github.com/zturtleman/spearmint) `c48bdf6` | Arena shooter, **four on one screen** | up to 4 | Engine GPL-3.0 or later, OpenArena's files GPL-2.0 or later (as Debian's packages say) | yes | On the shelf |
| [Cortex Command](https://github.com/cortex-command-community/Cortex-Command-Community-Project) `d2a0953` | Soldiers and robots in earth that can be dug away | up to 4 | AGPL-3.0 | yes | Much, and heavy for a Pi 3 |
| Kenta Cho's nine: [Gunroar](https://github.com/M-HT/gunroar), [Titanion](https://github.com/M-HT/titanion), [Torus Trooper](https://github.com/M-HT/Torus_Trooper), [TUMIKI Fighters](https://github.com/M-HT/TUMIKI_Fighters), [A7Xpg](https://github.com/M-HT/a7xpg), [PARSEC47](https://github.com/M-HT/parsec47), [rRootage](https://github.com/M-HT/rrootage), [Noiz2sa](https://github.com/M-HT/noiz2sa), [Mu-cade](https://github.com/M-HT/mucade) | Abstract shooters | 1 | BSD-2-Clause | yes | On the shelf, all nine |
| The Ur-Quan Masters (*its content's licence from Debian's file*) | Star Control II: explore, trade, fight; duels for two | 2 | Code GPL-2.0, content CC BY-NC-SA 2.5 | **no** | On the shelf |
| [Frogatto & Friends](https://github.com/frogatto/frogatto) `5ae22a1` | A frog's platform adventure | 1 | Levels, art and sound CC BY-NC-SA 4.0 | **no** | Some |

**A first game for the old consoles**, so that hardly a page is empty on the first day. **On the console since 0.4.0** ([PORTS.md](PORTS.md)):

| For | Game | Licence |
| --- | --- | --- |
| Game Boy, Color | µCity (above); [Carazu](https://github.com/mholtkamp/carazu) `70ff274`. Not [Dawn Will Come](https://github.com/eishiya/DawnWillCome): only GB Studio, a program with windows, builds it | GPL-3.0 or later; GPL-3.0 |
| Game Boy Advance | [The Hat Chooses the Wizard, The Dungeon Puzzler's Lament](https://github.com/agbrs/agb) `952821f`. Not their Purple Night and Hyperspace Roll: nothing says whose their songs are | MPL-2.0, music CC BY |
| NES | [Annalog](https://github.com/mdsteele/annalog) `f4600b7`: **a whole new Metroid-like adventure** (its author sells it too, and gives it away here); [Thwaite](https://github.com/pinobatch/thwaite-nes) `00e3674` | GPL-3.0 or later, both |
| Super Nintendo | [Castle Platformer](https://github.com/undisbeliever/castle_platformer) `79e2eb4` | MIT, art CC0 |
| Genesis | [Dragon's Castle](https://github.com/sikthehedgehog/dragon) `72ef51b` | zlib |
| Master System, PlayStation, Saturn | nothing found whose licence is plain | |

**Only with a letter first:** [Hurrican](https://github.com/HurricanGame/Hurrican) `0d91d1f`, a splendid Turrican-like for two. Its readme lets anyone hand it out free of charge and whole, but asks for the author's written leave to
put it on "any data storage medium", which a card is.

## Left out, and why

- **Nova the Squirrel** (NES): its licence would allow it, but its author asks not to have it bundled with other people's programs, nor used in projects made with AI. So no.
- **OpenTyrian**: the program is GPL-2.0, but for Tyrian's own files there is one sentence ("play it all you want and share it with friends"). Kind, but not enough to ship it on without asking.
- **Cave Story, Sonic and Mario fan games, OpenBOR packs**: the art belongs to somebody who has not given it away.
- **Candy Crisis**: the program is GPL-2.0, but its page says of the pictures and the music only that they belong to those who made them.
- **Marathon** (Aleph One): Bungie gave leave to hand out its files to that project, not to everyone.
- **DungeonRush**: its author has lost track of whose pictures and sounds are in it. **Taisei**: needs newer graphics than a Pi 3 has.
- **Point-and-click games under ScummVM** (Beneath a Steel Sky, Flight of the Amazon Queen: free to hand out with their notices): they are played with a pointer, and a pad is a poor one.

## What would be first

**C-Dogs SDL**, **Mr. Boom** and **the first games for the old consoles** are in 0.4.0. Then, since forty games do not fit one system update, **a shelf** (0.5.0): each larger game a download of its own that the console fetches when it is asked to, and removes again. On it first **Freedoom**, two long games with no strings; then **Flare**, the largest and most beautiful of the easy ones.
