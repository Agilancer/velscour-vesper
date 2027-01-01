# Velscour Vesper

**VV** is a games console made of a Raspberry Pi. It switches on into its own screens, is driven with a controller from the
first moment, plays games straight out of their GitHub repositories, and gets out of the way while they run.

![The home screen: the games in a row over Castle Velscour](docs/home.jpg)

![Switching on: the black hole, the V V in its black sun, and through it into home](docs/start-up.jpg)

Runs on every 64-bit Raspberry Pi from one card: **3 B, 3 B+, 3 A+, Zero 2 W, 4 B, 400, 5, 500** and the matching compute modules.
There is a second card for the **Raspberry Pi 5** alone (5, 500, Compute Module 5), with everything on it made for that one's processor.

## Putting it on a card

1. Get `vesper-<version>.img.xz` from the [newest release](../../releases/latest), or `vesper-<version>-pi5.img.xz` if it is for a Raspberry Pi 5. Do not unzip it. (What is being worked on is at the foot of the newest
   green run under [Actions](../../actions), for whoever is signed in to GitHub.)
2. Write it to a microSD card of 8 GB or more with [Raspberry Pi Imager](https://www.raspberrypi.com/software/): *Choose OS*, *Use custom*.
   When Imager asks about customisation settings, say no: they are for Raspberry Pi OS. Written right, the card shows up on a computer as a small
   drive named `VESPER` with `config.txt` in it. If it holds a file ending in `.img.xz` instead, the file was copied, not written: a Pi shows only its red light.
3. No cable for the network? Open the card on the computer (the small part named `VESPER`) and fill in `vesper.txt`, or do it later on
   the console with a controller.
4. Card in, screen and controller on, power last. The first start takes a little longer: it makes room for games out of the rest of the card.

Writing a newer image over an old card keeps games, saves, Wi-Fi and paired controllers, as long as the card is not erased first.

## Controllers

| Controller | How |
| --- | --- |
| Xbox 360, Xbox One, Xbox Series, by USB cable | Plug it in |
| Xbox One S / Series, by Bluetooth | Settings, Controllers, *Add a controller*, then hold the small pairing button until the X flashes fast |
| PlayStation 3, 4 and 5, Switch Pro, a single Joy-Con (on its side), 8BitDo, Logitech, Hori, Stadia, Steam and some three hundred others | By cable, or by Bluetooth as above with that controller's own pairing buttons. Every button is in its place at once |
| Anything else with buttons | Plug it in; *Set up a controller's buttons* teaches it to the console |
| Xbox Wireless **USB adapter** (the dongle for One/Series) | Not supported: it needs firmware that may not be handed out. Use Bluetooth or a cable |

The **guide button** (the Xbox or PS button) holds the game and brings up the menu; Back and Start held together do the same on a pad
that has none. Up to four can play. A keyboard works everywhere too: arrows, Enter, Escape, and the Windows key for the menu.

## The consoles of old

Game Boy (and Color), Game Boy Advance, NES, Super Nintendo, Master System, Genesis, PlayStation, Sega Saturn, Nintendo 64, GameCube, Dreamcast, PlayStation 2, PSP, Nintendo DS, WonderSwan (and Color), Neo Geo Pocket and Neo Geo Pocket Color, each a tile of its own. Five of them come with a free game or two, written for these machines in our own day and given away by their makers (Annalog on the NES is a whole adventure). **No game of the consoles' own makers comes with them**: put in the ones you own. Open one, press X, and take the way that suits you:

- **A USB stick.** Games in any folder, stick into the console: they are in the list at once and play from there. Y copies one over. (`.zip` files and discs go in a folder named after their console: `snes`, `psx` ...)
- **From another computer or a phone.** The page shows an address; open it in any browser in the house and drop the games in.
- **The card itself.** The small drive `VESPER` has a folder `roms` with one for each console. Room for cartridges, hardly for a disc.

![The home screen with the consoles of old, a console's games, and adding some](docs/old-consoles.jpg)

Games save as they always did, and the guide button has more: *Keep this moment* and *Back to that moment*. The right trigger runs a cartridge four times as fast. Discs want `.cue` with `.bin`, `.chd` or `.pbp`; several discs of one game are one
game, and the menu changes them. The Saturn, the Dreamcast, the PSP and the Nintendo DS are too much for a Raspberry Pi 3: they run, slowly. The Nintendo 64, the GameCube and the PlayStation 2 need a Pi 4 at least and are meant for a Pi 5, where the last two
still run only some of their games well. The PlayStation 2 wants the start-up file (BIOS) out of your own. More in [docs/OLD_CONSOLES.md](docs/OLD_CONSOLES.md).

## Backgrounds

Fifty-three to choose from under *Settings, Screen, Background*, all alive. Nine are Vesperwrithe's own skies: its castle, the road, its burning city, the willow, the old oak, Bellmourn by night and at dawn,
the cloister, the northern lights. One shows whichever game is in hand. The other forty-three are no pictures at all: the console works them out as it goes, and no two move alike. The Black Sun was the first;
then the Blood Moon, the Watcher, the Rift, the Rose Window, the Silk of Night, Black Sun Drive, the Forge Below, the Long Fall, the Great Clock (it tells the time), the Drowned Nave, the Star Chart and the Storm Wyrm;
and thirty more: the Maelstrom, the Heart of the Mountain, the Vigil, the Galvanic Ladder, the Tolling, the Hoarfrost, the Drowning Ink, the Singing Plate, the Saint's Kaleidoscope, the Vault of Seals, the Witchfire,
the Wrecker's Light, the Great Organ, the Harbinger, the Pale Colossus, the Reliquary, the Falling Litany, the Harmonograph, the Murmuration, the Ghost Fleet, the Geode, the Weeping Tarn, the Labyrinth, the Sleepless City,
the Thorn Infinite, the Quickening, the Henge, the Whispering Field, the Endless Stair and the Ascension. All of them run on a Raspberry Pi 3. A Raspberry Pi 5 draws them sharper (in as many rows as the screen has, up to 1080)
and with more in them: more layers, finer grain, more of whatever flies, falls or glows.

## The Resident

Somebody lives on Home: a small figure who walks along the tiles and does as they please. There are five to choose from under *Settings, Screen, Who lives on Home*: **Wick** (a stub of candle), **Grimble** (a gargoyle's pup), **Nyx** (a cat in boots),
**Sir Tumble** (a small knight in large armour) and **Pym** (a ghost of good family), or nobody. Between them they know 471 things to do, some only at night, at Christmas, or when a certain game is in hand. RB calls them.

![The five residents, and one of them at home](docs/resident.jpg)

## The Vesper Theatre

Leave the console alone for five minutes and a curtain comes down. When it opens, the people of the games come out: 318 little plays, in a new order each
time. They duel, they dance, they go bowling, and there is a goose. Three hundred of them belong to the people and monsters of *Secret Handshake Z* and *Velscour*, whether you have those games or not. Any button ends it. *Settings, Screen* says when it begins, has it show the quiet mark in the dark
instead, and has *See it now*.

![The Duel, Swan Lake, a house of cards and everybody at once; below, guests from Secret Handshake Z and Velscour](docs/theatre.jpg)

## Sounds

*Settings, Sound, Choose each of the console's sounds*: moving about, choosing, going back, what cannot be done, opening a page, starting a game, turning off, switching on. Each can keep its
own, have one of about seventy out of the games, or none; you hear each as you come to it. For sounds of **your own**, make a folder named `sounds` on the card's small part (`VESPER`) with a computer and put `.wav` files in it.

## More games

*More games*, the first card under the tiles, is a shelf of free games you can have or leave: rabbits that land on each other's heads for four players, beach volleyball, worms with bazookas, two whole Freedooms, a haunted abbey, a long adventure with a
sword. A fetches one, and it stands among your tiles when it is here; Y puts it back; START gets them all. You can go on playing and choosing while they come. New ones appear there by themselves, with no update of the console. Who made each, and on what
terms, stands beside it ([docs/SHELF.md](docs/SHELF.md)).

## The Web Player

It opens from its tile on home. *Find games on GitHub* lists every repository of a GitHub name that publishes a page; *Add by address*
takes `owner/repository` or any web address. A game is

- **pinned** to one commit while it is played, and looks for a newer one each time it starts;
- **fetched once**: what it has loaded stays on the card and starts from there, even with no network. *Keep on this console* fetches the rest ahead of time;
- **checked**: every file against git's own hash of it.

Saves belong to the game's place on the console and stay through updates. To make a game feel at home here, see [docs/GAMES.md](docs/GAMES.md).

## Aces of the Hollow

The console's own game comes on the card: [Aces of the Hollow](https://github.com/Agilancer/aces), the poker battle game, made again as a program for the
Pi's graphics chip, 1920 x 1080, across the whole screen and played with a controller. Same rules, same foes, same five lands as the
browser game (they are played against each other, event by event, when the card is built). No network needed.

![A fight on the Slab](docs/aces.jpg)

| | |
| --- | --- |
| D-pad or stick, LB / RB | Choose a card, a stone, a thing |
| A / B | Lay it / take it back |
| X / Y | Your calling's skill / a draught |
| LT / RT | Redraw / end the turn |
| Back / Start | Your foe's notes / menu |

It saves by itself, in the middle of a fight too.

## Jump World Jamie

[Jump World Jamie](https://github.com/Agilancer/jwj) is on the card as well: all of its levels, lords and side games, and no browser. The game's own code runs in a
small player made for such games (`games/page`), which draws, sounds and saves as a browser would, dot for dot, and leaves out the rest of the browser. No network needed.

![Jump World Jamie](share/library/jwj-wide.png)

A jumps, X and Y use the two items, Start pauses.

## Vesperwrithe

[Vesperwrithe](https://github.com/Agilancer/vesperwrithe) comes with the console as well, and needs no browser either: the same player runs the game's own code.

- **New versions when you ask for them.** Y on its tile, *Look for an update*: the console gets what has changed on the game's GitHub page, tries it, and only then takes it. *Go back to the version
  before* undoes it. Nothing is fetched unless you ask.
- **A console that was updated, not flashed anew**, does not have the game's files yet. The first A on its tile fetches them, once: about 390 MB.
- **Your old journeys** were kept by the browser and are not in this one. They are still there: Y, *Played by: The browser*.

## New versions of the console

It looks by itself whether there is one, a moment after it is switched on and a few times a day. When there is, a notice stands at the upper right of Home: X opens it and says what is new, A installs it. A ring shows how far it is, and you can play on
meanwhile (B); X stops it, and it goes on later from where it was. *Restart now* finishes it. Nothing is downloaded unless you say so. *Settings, System, Look for an update* opens the same page at any time.

## What it costs

The point of the console is that games get the machine. While one runs, what is left of the console is the supervisor (`vesperd`, about 1 MB),
the compositor and the file server; the screens are gone from memory until the guide button is pressed, and a held game uses no processor time at all.
There is no desktop, no login, no sound server and nothing that wakes up by itself. On machines with 1 GB the unused part of a game's memory is
squeezed (zram), games that know how are asked to be lean, and the picture is 1280 x 720, which the television makes large again for nothing.

The start waits for nothing it does not need: the screens come as soon as the card's writable part has been looked over, while their programs are already being read;
the radios and the network come a moment after the first picture. With the home screen up and nothing to do, the games are read into free memory, so that they start at once.

## When something is wrong

*Settings, System, Write a report to the card* leaves `vesper-report.txt` on the part of the card any computer can read. If the screens cannot start at
all, the console writes it by itself. It holds no passwords, network names or hardware addresses.

## Working on it

**Start with [docs/HANDOFF.md](docs/HANDOFF.md)**: where everything stands, what is proven and what is not, and what comes next.

| | |
| --- | --- |
| [docs/DEVELOPING.md](docs/DEVELOPING.md) | One command to set up, the whole console on a virtual screen, every test and tool |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | How it all works: programs, start, messages, files |
| [docs/RELEASING.md](docs/RELEASING.md) | How a card is made and a version put out |
| [docs/NATIVE_GAMES.md](docs/NATIVE_GAMES.md) | Aces of the Hollow, Jump World Jamie, Vesperwrithe, and the next one |
| [docs/OLD_CONSOLES.md](docs/OLD_CONSOLES.md) | The eight emulated machines: where games are looked for, the player, the cores and their licences |
| [docs/GAMES.md](docs/GAMES.md) | Making a web game feel at home |
| [docs/LESSONS.md](docs/LESSONS.md) | Every fault so far and its cause |
| [CLAUDE.md](CLAUDE.md) | The short rules, for Claude |

Fonts: Marcellus and Barlow on the console's screens, Cinzel and Alegreya Sans in Aces (all SIL Open Font License). `stb_image` and `stb_truetype` are public domain. The image contains Debian, Raspberry Pi and
Chromium packages under their own licences.

The consoles of old are emulated by mGBA (MPL-2.0), FCEUmm, PCSX-ReARMed and Yabause (GPL-2.0), Snes9x and Genesis Plus GX (free to hand out, **not to be sold**), all built unchanged from their sources; each lies on the console with its
licence and a line that says where its source is. The names of the machines belong to their makers, who have nothing to do with this.
