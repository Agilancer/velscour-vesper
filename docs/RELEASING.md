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
| `vesper-<version>.img.xz` (about 750 MB) | Writing a card with Raspberry Pi Imager |
| `vesper-system-arm64.tar.xz` (about 47 MB; `tests/old_card.py` refuses 48, since old updaters give up after five minutes) | The console's updater. **The name must not change** |
| the same names with `.sha256` | Checksums; the updater needs its own |

The card cannot lie in the repository itself: GitHub refuses files over 100 MB. A run's artifacts are thrown away after 30 days; releases stay.

## The three jobs

| Job | Machine | What it does |
| --- | --- | --- |
| `check` | Ubuntu | Builds with `-Werror`, the Web Player's test, the scripts' test, shellcheck |
| `image` | 64-bit ARM, in a Debian 13 container | `image/build.sh`, the native games' tests, a card of 0.1.0 taking the update, the whole console by its buttons, reads the finished card back, starts it in an emulated Pi 3 |
| `release` | Ubuntu | Gathers the files `image` left and checks their checksums on every branch; on `main` puts them out |

About forty-five minutes in all, twenty-five of them the Pi that is not there. `tools/ci.sh` waits for a commit's run and prints what matters. Artifacts: `vesper-<version>.img.xz` (the card),
`for-a-release` (the rest), `seen-on-the-pi` (pictures and serial log of the emulated Pi, also when it failed).

The card is uploaded **by itself, in no zip** (`archive: false`). A zip of several files is *copied* onto the card by Raspberry Pi Imager instead
of written, Imager says it went well, and the Pi shows a red light and nothing else. This has happened to the owner.

## What `image/build.sh` does

It must run as root on 64-bit ARM in a Debian 13 that may `chroot`:

```sh
docker run --rm --privileged -v "$PWD:/src" -w /src debian:trixie image/build.sh out
```

1. Installs its tools; fetches Raspberry Pi's archive key and checks its fingerprint.
2. Builds the programs for a Cortex-A53 (the Pi 3's processor; every later one runs that too).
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
2. If its number is higher than its own, fetches `vesper-system-arm64.tar.xz` and its checksum and unpacks it to `/data/system/<version>`. A line that breaks is taken up where it broke; what has come stays in `/data/system/coming` when it is stopped.
3. The version that is running stays on the card until the update after that: its screens and games are still started from it. (Up to 0.5.0 it was deleted at once, and nothing would open until the console was restarted.)
4. The next start uses the new one (`vesper-start`). If it does not come up three times running, the card's own version is used again.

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
