**Eight consoles of old: Game Boy, Game Boy Advance, NES, Super Nintendo, Master System, Genesis, PlayStation, Sega Saturn.**

**If you have an older version:** *Settings, System, Look for an update*, then restart. Nothing to flash, and nothing is lost.

**New**

- Each of the eight is a tile of its own on home. They come with **no games**: put in the ones you own
- **Putting games in.** Open one of them and press X. Then either plug in a **USB stick** with your games on it, in any folder (`.zip` files and discs in a folder named after their console: `snes`, `psx` ...); or open the **address on the screen** in a browser on
  a computer or a phone, and drop them in. Games on a stick play from there; Y copies one to the console
- The guide button holds a game, as ever, and has more for these: *Keep this moment* and *Back to that moment*, and the next disc for a game that came on several. The right trigger runs a cartridge four times as fast
- *Settings, Screen, The consoles of old*: what is at the sides of the picture, its shape, and the lines of an old tube

**Good to know**

- None of the eight has been played on a real Raspberry Pi 3 yet. The Saturn will be slow there: it asks for a Raspberry Pi 5, if not more. Tell us how the others do
- Discs want a `.cue` with its `.bin`, a `.chd` or a `.pbp`. The PlayStation and the Saturn start without their makers' own start-up files; a few games are better with them (`scph5501.bin`, `saturn_bios.bin`: put them in like a game)
- Two of the emulators, Snes9x and Genesis Plus GX, may be given away but not sold, and so may a console with them on it

**A new card instead:** download `vesper-0.3.0.img.xz`, do not unzip it, and write it with [Raspberry Pi Imager](https://www.raspberrypi.com/software/) (*Choose OS*, *Use custom*; no customisation). Needs 8 GB or more, and works in a Raspberry Pi 3 and every
later 64-bit model.

`vesper-system-arm64.tar.xz` is what the console fetches by itself; you do not need it. The `.sha256` files are checksums.
