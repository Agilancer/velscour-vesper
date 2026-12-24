The first release of the Velscour Vesper: a games console for the Raspberry Pi 3 and every later 64-bit model.

**To put it on a card**

1. Download `vesper-0.1.0.img.xz` below. Do not unzip it.
2. In [Raspberry Pi Imager](https://www.raspberrypi.com/software/) choose *Choose OS*, then *Use custom*, and pick the file. Say no to its customisation settings. The card needs 8 GB or more.
3. Card in, screen and controller on, power last. The first start takes a little longer.

**What is on it**

- The home screen with eleven living backgrounds, and a start-up film cut to its own soundtrack
- The Web Player: Vesperwrithe, and any other game with a page on GitHub, full screen, with controllers, and without a network after the first time
- Aces of the Hollow, made again for the console at 1920 x 1080
- Jump World Jamie, whole, with no browser
- Xbox, PlayStation, Switch and most other controllers, by cable or Bluetooth, up to four

**What has been tried**

Every part is tested when the card is built, and the finished card is started in an emulated Raspberry Pi 3. On real hardware it has so far run on a Pi 3 Model B V1.2 only. Sound, Wi-Fi and Bluetooth cannot be tested without a real one: if something is off, *Settings, System, Write a report to the card* leaves `vesper-report.txt` on the card's small drive.

`vesper-system-arm64.tar.xz` is what the console fetches by itself when it looks for an update; you do not need it. The `.sha256` files are checksums.
