# Making a card and putting out a version

## How a version comes out

1. Work on a branch. Every push (of more than `.md` files) builds the card and tests it on GitHub: `.github/workflows/console.yml`.
2. Raise `VV_VERSION` in `src/common.h`, and write `docs/RELEASE_NOTES.md` anew (it becomes the release's text and names the file).
3. Raise the number in `share/os` if the programs now need something only a newly written card has (see below).
4. Open a pull request into `main`, wait for green, merge.
5. The run on `main` builds and tests once more, then puts out `v<version>` under Releases. Nothing is uploaded by hand.

If `v<version>` is out already, the release step says so and leaves it as it is: a merge without a new number changes nothing under Releases.
**While `main` is building a version, merge nothing that changes `.github/workflows`.** GitHub lets a run put out a tag only if the workflow files of its commit are those of `main` as it is by then; else its last step ends with `403: Resource not
accessible by integration`, after everything was built and tested. 0.5.1 went that way (0.5.2 was merged on top of it, with one more test in `console.yml`), and never came out. Any other merge meanwhile does no harm: of the runs that wait, only the newest stays, and it puts out the same number.
A merge that only touches `.md` files starts no run. To start one by hand: Actions, *console*, *Run workflow*, or
`gh api -X POST repos/Agilancer/velscour-vesper/actions/workflows/console.yml/dispatches -f ref=main`.

## What a release holds

| File | For |
| --- | --- |
| `vesper-<version>.img.xz` (about 800 MB) | Writing a card with Raspberry Pi Imager: the card for every 64-bit Pi |
| `vesper-<version>-pi5.img.xz` | The card for the Raspberry Pi 5 alone (5, 500, Compute Module 5): see below |
| `vesper-system-arm64.tar.xz` (about 47 MB; `tests/old_card.py` refuses 48, since old updaters give up after five minutes) | The console's updater. **The name must not change** |
| `vesper-rest-arm64.tar.xz` | What is large and can be done without for a while: the emulators that came with 0.10.0 and their tiles. Fetched by updaters from 0.10.0 on, together with the first |
| `vesper-system-pi5.tar.xz`, `vesper-rest-pi5.tar.xz` | The same two for a console written from the Pi 5's card (`share/flavour` says which a console asks for) |
| the same names with `.sha256` | Checksums; the updater needs its own |

The card cannot lie in the repository itself: GitHub refuses files over 100 MB. A run's artifacts are thrown away after 30 days; releases stay.

## The five jobs

| Job | Machine | What it does |
| --- | --- | --- |
| `check` | Ubuntu | Builds with `-Werror`, the Web Player's test, the scripts' test, shellcheck |
| `cores` | 64-bit ARM, twenty-two at a time | The sixteen emulators of `tools/cores.sh`, for each of the two cards, side by side; kept from run to run until that script or a patch changes |
| `image` | 64-bit ARM, in a Debian 13 container | `image/build.sh`, the native games' tests, a card of 0.1.0 taking the update, the whole console by its buttons, reads the finished card back, starts it in an emulated Pi 3 |
| `image-pi5` | 64-bit ARM, in a Debian 13 container | `FLAVOUR=pi5 image/build.sh`, reads the finished card back, and, where the machine's processor knows a Pi 5's words, plays the consoles of old and Aces with the programs made for it. **No Pi 5 is started**: QEMU has none |
| `release` | Ubuntu | Gathers the files the two left and checks their checksums on every branch; on `main` puts them out |

About forty-five minutes in all, twenty-five of them the Pi that is not there; the first run after `tools/cores.sh` has changed builds the emulators first. `tools/ci.sh` waits for a commit's run and prints what matters. Artifacts: `vesper-<version>.img.xz` (the card),
`for-a-release` (the rest), `seen-on-the-pi` (pictures and serial log of the emulated Pi, also when it failed).

The card is uploaded **by itself, in no zip** (`archive: false`). A zip of several files is *copied* onto the card by Raspberry Pi Imager instead
of written, Imager says it went well, and the Pi shows a red light and nothing else. This has happened to the owner.

## What `image/build.sh` does

It must run as root on 64-bit ARM in a Debian 13 that may `chroot`:

```sh
docker run --rm --privileged -v "$PWD:/src" -w /src debian:trixie image/build.sh out
```

1. Installs its tools; fetches Raspberry Pi's archive key and checks its fingerprint.
2. Builds the programs for a Cortex-A53 (the Pi 3's processor; every later one runs that too). With `FLAVOUR=pi5` for a Cortex-A76, and then only the Pi 5's kernel, device trees and start-up files go on the card.
3. Fetches both games at their commits and packs them; runs Aces' parity test on this processor.
4. Makes the system with `mmdebstrap`: Debian 13, with Raspberry Pi's kernel, firmware, Mesa and Chromium. The list `P` holds every package.
5. Takes the kernels apart: the firmware loads them directly, and there is no initramfs.
6. Lays `image/rootfs` and our own programs over it; enables, disables and masks services; fails if a unit names a program that is not there.
7. Throws out what a console has no use for. Kernel modules go only if nothing that stays needs them, and the build stops if one is lost.
8. Makes the LLVM stand-in and the two reading lists (`tools/no_llvm.sh`, `tools/warm.py`), the latter by running the screens and looking what they touch.
9. Lays the partitions together without a loop device, and packs everything.

Versions are whatever Debian and Raspberry Pi serve that day; the last build had cage 0.3.1, Chromium 156, Mesa 26.2.8 and kernel 6.18.65. A build that breaks
with no change of ours most likely met a new version: compare the start of the `image` log with the last green one.

## How a console updates itself

It looks by itself: some seconds after home is up and there is a network, then every six hours (`update_tick` in `src/ui/update.c`; never while a game is played, for the screens are not there then). When there is a newer one a notice stands on home, and X opens the page *Update*
(as does *Settings, System*): what is new, taken from the notes of the release, and A to install it. Nothing is fetched unasked. The page shows how far it is; one can go on playing meanwhile. `vesper-update` does the work, by way of `vesperd`:

1. Asks GitHub for the newest release of the repository in the setting `updates`. (`vesper-update look` stops here.)
2. If its number is higher than its own, fetches `vesper-system-<flavour>.tar.xz` and, if the release has one, `vesper-rest-<flavour>.tar.xz`, with their checksums, and unpacks both to `/data/system/<version>`. A line that breaks is taken up where it broke; what has come stays in `/data/system/coming` when it is stopped.
3. The version that is running stays on the card until the update after that: its screens and games are still started from it. (Up to 0.5.0 it was deleted at once, and nothing would open until the console was restarted.)
4. The next start uses the new one (`vesper-start`). If it does not come up three times running, the card's own version is used again.

**Two files, and why.** An updater up to 0.5.x gives a download five minutes and no more, so `vesper-system-arm64.tar.xz` must stay under 48 MB, and it was at 47.1 when eight more emulators asked to come in. So a version is cut in two in `image/build.sh`:
what every console must have at once, and *the rest*. A console that an old updater brought to 0.10.0 or later has only the first: `share/rest.due` is there and `share/rest.here` is not. `vesperd` then runs `vesper-update rest` twelve seconds after home is up
(only if no game was started meanwhile; else at the next start), which fetches the rest of the version that is running and lays it into its folder file by file, the tiles last. Until then a console of old whose core is still to come has no tile (`sys_there` in `src/systems.c`).
What goes into the rest is one list in `image/build.sh`; put there only what the console does without gracefully.

**The card for the Pi 5 alone** has the same two parts of the same size as the card for all, so one can be written over the other and `/data` is found again. What differs: every program, emulator and port is made for the Cortex-A76 (`VV_CPU`, read by `tools/cores.sh`, `tools/sdl.sh`, `tools/cdogs.sh`),
and only its own device trees are on it. Both cards give a Pi 5 the same kernel as the others, `kernel8.img`, and not Raspberry Pi's `kernel_2712.img`, whose pages of 16 KB the emulators cannot do with. The games on the shelf are the same packs for both. **Nothing of it has run on a real Pi 5**: it is built, read back, and its programs are run on GitHub's ARM machines.

**How far it is** is told in `<run>/update.status`, a line each: `phase` (`looking`, `newest`, `new`, `fetching`, `checking`, `installing`, `settling`, `ready`, `failed`), `version`, `has`, `bytes`, `ofbytes`, `words` (for the player), `at` (seconds since the start). GitHub's answer lies in `<run>/update.json`.

**The notes of a release are read on the television**: of `docs/RELEASE_NOTES.md` the page shows the first line if it is bold from end to end, bold lines that stand alone as headings, and the points (`- `) under them. Paragraphs are left out, and everything from *A new card instead* on. So put what the player should know into points, in short, plain words.

Up to 0.5.1 a console looks only when asked, and shows nothing but a line at its top; from 0.5.2 on it does all this.

An update carries `/usr/lib/vesper` and `/usr/share/vesper` only. **It cannot bring** a new kernel, a Debian package, a unit file, a boot setting, or the native games'
packs (`/usr/share/aces`, `/usr/share/jwj`; Vesperwrithe's is fetched by the game's own updater). When a version needs any of those, raise `share/os`: older cards then say that a new card is needed
instead of breaking. **The owner wants every version to reach the consoles that are out there**: so link a new library in, or fetch what is missing, and leave `share/os` alone (`tests/old_card.py` proves it on a real card of 0.1.0). Writing a new card keeps `/data`: games, saves, Wi-Fi and controllers, as long as the card is not erased first.

The updater is tested against a made-up GitHub (`tests/system_test.sh`, `tests/update_test.py`; with `ui` through the screens, on a desk). Real consoles have taken 0.1.0 to 0.5.0 with the one before it.

## Telling the owner how to write a card

1. Download `vesper-<version>.img.xz` from Releases. Do not unzip it.
2. Raspberry Pi Imager: *Choose OS*, *Use custom*, pick the file; the card; *no* to customisation.
3. Card in, screen and controller on, power last.

A small drive named `VESPER` with `bootcode.bin` in it is a card written right. Red light only: the file was copied, not written.
