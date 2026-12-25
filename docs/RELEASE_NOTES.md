**Vesperwrithe starts again.**

**If you have an older version:** *Settings, System, Look for an update*, then **restart at once** (*Power, Restart*). Nothing to flash, and nothing is lost. The download is about 45 MB.

**Mended**

- **Vesperwrithe: a black screen instead of the game.** Its newest version from GitHub asked for something the console's player did not have, and stopped without a word. It plays now; there is nothing to fetch again, and your saves are as they were
- A version of a game that cannot start here is found out when it is fetched, and not taken: the one you have plays on
- **After an update nothing would open** until the console was restarted: the updater cleared away the very version that was still running. From this one on it stays until the next start. (On the way to this version the old updater still does it: that is why to restart at once)
- An update is no longer given up after five minutes on a slow line

**Next:** the console will tell you by itself when there is an update, and show how far it is.

**A new card instead:** download `vesper-0.5.1.img.xz`, do not unzip it, and write it with [Raspberry Pi Imager](https://www.raspberrypi.com/software/) (*Choose OS*, *Use custom*; no customisation). Needs 8 GB or more, and works in a Raspberry Pi 3 and every
later 64-bit model.

`vesper-system-arm64.tar.xz` is what the console fetches by itself; you do not need it. The `.sha256` files are checksums.
