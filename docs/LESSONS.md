# What went wrong, and what was learned

Every fault so far that cost time, with its cause. Many odd-looking lines in this project are one of these. Read the matching part before removing one.

## On the owner's real Raspberry Pi 3

| What was seen | Cause | What stands against it now |
| --- | --- | --- |
| **Red light, nothing else** | The download was a zip of several files. Raspberry Pi Imager *copies* such a zip onto the card instead of writing the image, and says it went well | One `.img.xz` in no zip (`archive: false`); `tests/card_test.py` reads the finished card as the firmware does; README says how a right card looks |
| **V V for a minute, then black, green light flickering, no report** | The start showed no picture and nobody was told why | `vesper-ember` and its line of words; four falls or 75 seconds of nothing write a report and say so |
| **"The drawings" fail to load** | `drivers/media` had been thrown out of the kernel modules whole, and `cec` in it is needed by `vc4`, the graphics driver. The emulator has no such chip and never noticed | Modules go only if nothing that stays needs them, else the build stops; the emulated Pi loads every driver a real one needs |
| **Everything works, but no sound** | A Pi's HDMI sound card appears before its screen has been found. In that gap the headphone socket was chosen | The sound is the screen's until every socket says `disconnected`; decided again when a screen or card appears. **Not yet confirmed by the owner** |
| **Undervoltage warning** | The power supply or its cable. The owner has no other | Said on the start screen. A Pi 3 slows itself down then, so slow measurements may be this: look for "Undervoltage" in the report first |
| **Vesperwrithe: a black screen** (0.5.0), the menu very late | The game had been renewed from its repository, where its start had begun to ask for `document.lastModified`. The player had no such thing; the start is an `async` function, so the refused promise was said to nobody, and the trial after fetching counted no fault | The player has it. Refused promises are faults in every test and said in the log; the trial (`vesperwrithe-build`) refuses a version that draws nothing (`seen`); in play, a version that has refused something and shows one colour after 240 pictures gives way to the card's own |
| *(found while looking)* Vesperwrithe: three rooms with rain are not drawn to their end, "undefined is not a function" in every picture | A fault in the script engine's second compiler (JavaScriptCore 2.52): a function made fast with lists of two, and then given one of three, forgets that it was walking a plain list | `games/page/lists.c` writes `[a, b, c]` as `{0: a, 1: b, 2: c}` before the scripts are run (`VW_LISTS=0` leaves it out, to see the fault) |
| *(found while looking)* Vesperwrithe: none of its new recorded sounds are heard, and no test says so | The game began to take its sounds out of large files, by `AbortController` and as MP3s. The player had neither, and the game catches that and plays on without | `tests/vw_sound.py` listens. What a game does without, it does not complain of: when a version is taken over, look at what its scripts newly ask for |
| *(found while looking)* Vesperwrithe's kitchen: the hams on their hooks, which can be cut down, are not there | The foe draws them only where `ctx.canvas.id` is `world`, and the player's canvases had no names | They have. Only `tests/vw_parity.mjs` could see it, and only in that room: after a large change of the game, run it over every fifth room (`every=5`, four parts at most on 8 GB) |
| *(found while looking)* After an update, nothing opens until the console is restarted | The updater cleared away every other version, the running one too | It stays until the update after |
| **21 s to the home screen** | Below | Below |

## The start

The first report of a start that worked: kernel 4.1 s, the rest 17.2 s. The longest were `vesper-data` (8.0 s) and `iwd` (4.0 s).

- **Two seconds in the kernel** were its tracing being set up. Blacklisting only the step that waited moved the wait to the next one that needed it; the four together are gone (`initcall_blacklist`). Seen in the emulator.
- **6.4 seconds while mounting `/data`**: the likeliest cause is ext4 writing zeros for tables it had put off at creation, some 430 MB on a large card, while everything else wanted the card too. `noinit_itable` stops it. This is an explanation that fits, **not proven on the real Pi**.
- **Services nobody waits for** (Wi-Fi, Bluetooth, network, clock) start after the first picture.
- **Reading ahead can cost more than it gives.** The first list was 81 MB and held up the start it was to help. It is now measured: only what the screens were seen to touch, 30 MB.
- **LLVM**: Mesa's one library for all chips pulls in LLVM, which is huge and which no Pi's driver uses. The stand-in answers its few questions; `LLVMIsMultithreaded` must be answered with 1, or Mesa stops.
- The kernel's framebuffer changes hands in mid-start (firmware's picture, then the driver's). Whoever draws on `/dev/fb0` must notice and open it again, or it falls.

## In the emulated Pi

- **Its serial port goes deaf for good** if anything is typed before a program has it open. Five of nine starts looked like a frozen console that in truth ran on. The test waits for the shell.
- **One start in GitHub's build stopped without a word** ten seconds in, once, when QEMU ran on several threads. Never explained, never seen again since it runs on one.
- `findmnt` pads its answer with spaces, so the card was not recognised as ours and `/data` was only memory. Trim what tools say.
- `seatd` is in `/usr/sbin`. A unit naming the wrong path gave no picture; the build now verifies every unit.
- A real pad's older device (`/dev/input/js0`) could be read by games past the console. udev rules close it.
- The build container has no `pgrep` unless `procps` is installed.

## In the programs

- **A `//` in the middle of a long line swallowed the code after it** (`src/web.c`). Nothing recorded when a game was played, so home never had the last played game first. It was there from the first commit, compiled without a warning, and was found only while these notes were written. `tests/home_test.sh` now watches it. Comments go at the end of a line.
- Sites made by a bundler (their files are not the repository's) crashed the Web Player's server, and a search used a name after it was freed: both found by `tests/web_test.py`.
- The compositor draws an arrow of its own wherever a program has not hidden it, as soon as anything with a pointer is there; the touchpad of a PlayStation pad is enough. Now every arrow it or the browser can find is an empty
  picture (`share/cursors`).
- A web game that was ready sooner than its loading page was drawn stayed hidden behind "loading". `share/boot.html` now says that it is up before it leaves.
- A window behind another gets no pictures to draw: a second `vesper-ui` on the desk stands still for ever unless it films (`VV_FILM`). To measure one, let the desk start it.
- Letting go of a button is a word of its own. *See it now* was ended by the release of the very A that had called for it; a test that only looked at the page would not have seen it.
- `make clean` also deletes the packed games (`build/aces`, `build/jwj`, `build/vesperwrithe`) and what is baked out of them (`build/show`, `build/sounds`); the desk then shows their tiles, but they cannot start.
- A script that runs `make` with errors hidden goes on with the **old** program. Look at the build's own output before believing a test.
- A quick native game was up before its tile had opened. It is started after that now (`send_at` in `pages.c`).
- A compound literal given to an effect in Aces dies when the call returns; the sanitizers found it.
- **Two old mistakes in the page player's canvas** wrote and read past a picture's end for weeks without a fault to be seen: a box beyond the clip (`bare`), and a picture asked for a part that lies beside it (`draw`). `tests/page_strips.c` found both within
  seconds, by orders by luck under the address sanitizer. Games ask for reasonable things; a test by luck does not.
- **A figure that swings by 150 MB is not luck.** Velscour's memory was put down to "how busy the machine is" and one real, small saving was made; the next run was worse than any before. The test had been in a different place each time, and most of it was the script engine's compilers at work on one
  enormous function ([VELSCOUR.md](VELSCOUR.md), "What its scripts' compilers take"). Put a test on fixed ground first, then measure, then explain.
- **Who waits for a thing must say so before it sleeps.** A picture was there, its waiter not yet awake, and another thread threw it out to make room: freed twice, once in five minutes of play. Every test but the long soak had passed. `tests/page_early.c` finds it in a second.
- The thread sanitizer hangs with JavaScriptCore in the program (it stops its threads by signals). Test `canvas.c` alone with it, as `page_strips.c` does.
- What the canvas's timing says of the **last order in a block** includes waiting for the script. A dear `GIFT` or `CLEAR` there is not dear.
- **On a Pi 3's graphics chip**: writing over a buffer that is still being drawn from makes the chip finish everything first, so each batch gets a new one. A full-screen effect may cost about 100 instructions a dot at 1280 x 720 before it eats half a frame. Count with Mesa's own compiler (`VC4_DEBUG=qpu` on its `drm-shim`).
- **A film or test at fewer than 20 pictures a second plays in slow motion**: `DT` in `main.c` never counts a picture for more than a twentieth of a second. `tests/show_play.sh` filmed at 4 and saw the first twelve seconds of a minute. And several windows on one virtual screen starve each other: whoever is behind another is asked for no pictures. A compositor each (`cage` with `WLR_BACKENDS=headless`).

## In the workflow

- An artifact with `archive: false` is known by its **file name**, and only `download-artifact@v8` or later can fetch it.
- A run belongs to the newest push of its branch; older ones are cancelled, except on `main`, so that a release is never cut off.
- A push of nothing but `.md` files starts no run.
- In a Claude session in the cloud `gh pr` and other GraphQL commands are refused; `gh api` works. Artifacts and large files cannot be fetched there, which is why the workflow itself puts out releases.

## About the look

Kept so that nobody goes there again:

1. First interface: plain, dark and sleek. The owner asked to go back towards it after the second.
2. Second: made out of the 3D-printed case's actual parts. Rejected outright: *inspiration*, not the models themselves.
3. Third, the present one: big tiles over a living background, glass, gold hairlines, *like the Xbox Series X*, with Vesperwrithe's skies behind. Accepted.

## Reading a report

`vesper-report.txt` lies on the drive named `VESPER`. In it, in this order:

| Part | Look for |
| --- | --- |
| first lines | Version, board, kernel, how long it had been up |
| `memory` | `available` under 100 MB with nothing running is wrong |
| `temperature ...` | Thousandths of a degree first (39704 is 39.7 °C). Then `too weak at some time: 1`, or a number other than 0: the supply was too weak |
| `disk` | `/data` must be a real part of the card, not `tmpfs` |
| `screens` | Which socket is `connected`, and at what size |
| `sound` | The cards the kernel has; which one was chosen, and why. `no soundcards` means a driver is missing |
| `things plugged in` | Controllers by name |
| `services` | Failed ones; `systemd-analyze`, and the slowest twenty |
| `settings` | What the owner has changed |
| `kernel` | `Undervoltage`, `vc4`, `mmc`, `brcmfmac`, `xpad`. Its last 400 lines |
| `log` | Lines of `vesperd`, `vesper-*`, `cage`, and the game's own words |

Addresses, network names and passwords have been taken out. Treat it as the owner's all the same: never commit one.
