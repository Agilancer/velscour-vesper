# Games on the Velscour Vesper

## A web game

Any page works as it is. The console serves it from `http://<id>.localhost:7717` at the same path its site has, full screen, with sound allowed from
the start and controllers through the browser's Gamepad API. What helps:

- **Controllers**: every pad, whatever it is, reaches the game as a standard Xbox 360 pad (`mapping: "standard"`), with rumble through
  `vibrationActuator`. The guide button never arrives: it is the console's. Do not wait for a click or a key before listening to pads.
- **Size**: the page is 1280 x 720 on a Pi 3 or Zero 2 W and 1920 x 1080 on later ones. Fill it, and do not ask for full screen: it is.
- **Pi 3**: assume a 2D canvas drawn mostly by the processor, no WebGL worth having, and 1 GB for everything. Small canvases scaled up by CSS are cheap.
- **Leaving**: the console asks the browser to close, so `pagehide` is the last word. Save as you go.

### vesper.json

A game may say a few things about itself in a `vesper.json` beside its front page. All of it is optional.

```json
{
  "title": "Tomb & Lantern",
  "cover": "art/cover.png",
  "face": "art/round.png",
  "tint": "#335577",
  "query": "console=1",
  "query_low": "lean=1",
  "skip": "tools docs"
}
```

| Key | |
| --- | --- |
| `title` | Its name. Else the web manifest's, else the page's title |
| `cover` | A PNG or JPEG, 16:9 (640 x 360 is plenty). Else the largest icon is set on a card of the game's colour |
| `face` | A square PNG or JPEG for the round place on the home screen (512 x 512; its corners are not seen). Else its icon, else the cover |
| `tint` | The light behind it on the home screen. Else the manifest's `theme_color` |
| `query` | Added to the address, always |
| `query_low` | Added as well when memory is short (less than 1.5 GB, or as the player has set it) |
| `skip` | Folders that are not part of the game; *Keep on this console* leaves them out |

### Where the files come from

A GitHub game is read out of its repository at one commit: GitHub Pages first, the commit's raw files where Pages is behind. If the page at
the site is not a file of the repository (a bundler built it), the site itself is read through and remembered instead.

## A native game

The console starts anything that speaks Wayland. An entry in the library is a file `/data/vesper/library/<id>.game`:

```
title=Something Fast
type=native
exec=/data/games/fast/run
cover=fast.cover
tint=#7a2a26
picture=1080
```

`picture=720` or `1080` gives the game that size of picture while it is played, whatever the console chose for itself (a size set by hand in Settings
stays). When its first picture is up it should tell the console, so that the screens can go: send `shown` to the socket `/run/vesper/ctl`
(`SOCK_SEQPACKET`; `tell_console` in `src/common.c`), or run `/usr/lib/vesper/vesperd ctl shown`. A game that says nothing is taken to be up after ten seconds.

It runs as the user `vesper` (no `input` group: it sees the console's virtual pads and no others), in a group of processes that the menu
holds, lets go and ends as one. When it ends, home comes back.

The same file with `type=web`, `repo=owner/name`, `url=https://...`, `branch=main` is what the Web Player writes.
