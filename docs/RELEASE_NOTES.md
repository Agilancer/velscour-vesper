**Vesperwrithe now comes with the console, and needs no browser.**

**If you have 0.1.0:** *Settings, System, Look for an update*, then restart. Nothing to flash. The first time you press A on Vesperwrithe it fetches the game's files, once: about 390 MB. After that it plays with no network.

**New**

- Vesperwrithe runs in the console's own player: the game's own code, its pictures and sound, without a browser round them
- It gets new versions from its GitHub page when you ask: Y on its tile, *Look for an update*. The console tries a version before it takes it, and *Go back to the version before* undoes it
- No mouse arrow is ever seen
- "Find games" is off the home screen; it is still in the Web Player
- "Restart" in the power menu
- A web game that was ready very quickly could stay hidden behind the loading screen. No longer

**Good to know**

- Journeys you began in the browser version are not in this one. They are still there: Y on the tile, *Played by*, *The browser*
- How fast Vesperwrithe is on a real Raspberry Pi 3 is not known yet. It has been played through on other machines and in an emulated Pi

**A new card instead:** download `vesper-0.2.0.img.xz`, do not unzip it, and write it with [Raspberry Pi Imager](https://www.raspberrypi.com/software/) (*Choose OS*, *Use custom*; no customisation). Needs 8 GB or more, and works in a Raspberry Pi 3 and every
later 64-bit model.

`vesper-system-arm64.tar.xz` is what the console fetches by itself; you do not need it. The `.sha256` files are checksums.
