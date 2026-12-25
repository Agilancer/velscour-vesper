# Games made elsewhere

The owner chose C-Dogs SDL, and then **all of the games in [MORE_GAMES.md](MORE_GAMES.md) that may be shipped** (25 December 2026). Each is built from its makers' own source at a fixed commit, with a small patch and one file of ours. Nothing of theirs
lies in this repository: not their code, not their pictures. The three pictures of a tile are the exception, made from the game's own art and credited in the script that makes them.

**Never send anything back to a project that asks for no machine-made contributions.** C-Dogs SDL does (its `CONTRIBUTING.md`): what we mended stays in our patch; no issue, no comment, no pull request. Look for such a line before writing to any project, and ask the owner first in any case.

## What each needs

| | |
| --- | --- |
| `games/<id>/SOURCE` | whose, and the commit |
| `games/<id>/console.patch` | what is changed in their files, as little as will do |
| `games/<id>/own.c` | what a game on this console does ([NATIVE_GAMES.md](NATIVE_GAMES.md), "Another native game"), and the hooks a test drives it by |
| `tools/<id>.sh <work> <result>` | builds it, with SDL 2 inside (`tools/sdl.sh`), and lays out its files and every licence. Left alone if it is there already |
| `tools/<id>_cover.py` | its pictures, photographed in the game |
| `share/library/<id>.game` | its tile |
| `tests/<id>_play.py` | plays it |

Then a line each in the `Makefile`'s `install`, `image/build.sh`, `tools/setup.sh`, `.github/workflows/console.yml` (its cache and its test), `tests/old_card.py`, `tests/pi_boot.py`.

**Its libraries go into the program.** An update brings `/usr/lib/vesper` and `/usr/share/vesper` to a console that is out there, and no libraries. SDL opens Wayland, EGL and ALSA itself when it runs; those are on every card.

## C-Dogs SDL

`cxong/cdogs-sdl` at `3b0d8f5`. Run and gun from above: fifteen campaigns (160 missions), four arenas, one to four players on one screen. Code GPL-2.0 or later, much of it BSD-2-Clause; pictures and sounds CC0, CC BY, CC BY-SA, each noted beside the file.
Left out: everything made for Wolfenstein's files, one synthesiser whose licence forbids selling, maps built after Doom's and Counter-Strike's, the authors' own test campaigns.

**Mended in it**, each found by the test:

- the table of its events lacked a line, so every later event was treated as its neighbour, and the end of a round read past the table and fell;
- after a round of dogfight it never left the page with the scores;
- with three players and four objectives the summary fell, and the fourth player's score was never shown; three or four rows ran into each other;
- the festive hats' Easter was reckoned from memory nobody had filled: bunny ears on some days that are not Easter.

**Made faster for a Pi 3** (four players, counted in instructions: from 16 million a turn to 5; seventy turns a second):

- its pictures, a texture each, lie together on a few sheets (`vv_spot`): some 80 changes of texture for a picture on the screen and not 1,200;
- two layers as large as the screen, on which nothing has been drawn for years, were sent to the graphics chip for every picture: no more;
- Easter was reckoned anew for every person in every picture, and everybody's clothes were looked up by a name made of nine colours: both are remembered;
- the compass and the lines of sight look at the map directly.

Ninety pictures of fifteen campaigns, taken before and after with the same players and the same clock, are the same to the last dot.

**The test's two clocks.** `CDOGS_DRIVE=1` plays by the real one, `CDOGS_DRIVE=2` by one of its own that goes only as far as it is told: as fast as the machine can, and the same way every time (`CDOGS_SEED`). `tests/cdogs_play.py` plays every mission and arena
so, in half a minute; with the program built by `SANE=1 tools/cdogs.sh build/cdogs-san-src build/cdogs-san` it is a search for faults.

**Not proven:** how it runs on a real Pi 3, and its sound there.
