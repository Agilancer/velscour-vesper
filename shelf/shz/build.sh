# Secret Handshake Z: the game's own scripts, made one file, and its pictures, at one commit; and the player they run in (games/page, games/shz; docs/NATIVE_GAMES.md)
src Agilancer/shz e6c498ca6ac9955d623f79117125273dd7abe3fa
cp "$R/games/shz/alone.js" src/net/lan.js; cp "$R/games/shz/bank.js" src/audio/bank.js; echo 'export const qr = () => null;' >src/net/qr.js      # everybody at one screen: there is no playing over a network here
swap src/main.js "const cv = document" "(async () => { const cv = document"      # (a script that is one file may not wait outside of a function)
swap src/main.js 'let W = 0, H = 0, sc = 2; export const app' 'let W = 0, H = 0, sc = 2; const app'
swap src/main.js 'app.ready = true; frame(t); });' 'app.ready = true; frame(t); }); })();'
swap src/main.js 'window.SHZ = app;' "window.SHZ = app; import('./audio/bank.js').then((m) => { app.ears = m.state; }); app.bots = async (r) => { const { Bot } = await import('./sim/bot.js'), B = r.world.players.map((p) => new Bot(p.i)); r.drive = (I, dt) => B.forEach((b, i) => { I[i] = b.think(r.world, dt); }); };"      # (for play.py: what was heard, and the game's own bots play)
# four controllers of the same make are four people: the browser's game takes one that presses what another has just pressed for a second name of that one
swap src/core/input.js 'd.echo = d.live && !d.taken &&' 'd.echo = false && d.live && !d.taken &&'
swap src/main.js 'last = now; if (!app.hold)' 'last = now; globalThis.__now = now; if (!app.hold)'      # (games/shz/own.js: once a picture, not for every line of text)
# what it says of keyboards, mice and browsers
swap src/ui/menu.js "input.touchMode ? 'Tap to play' : 'Press Enter, click, or press A on a gamepad'" "'Press A to play'"
swap src/ui/menu.js "'1 to 4 players on one screen: every pad or keyboard half can join'" "'1 to ' + globalThis.__seats + ' players on one screen: a controller for everybody'"
# two may play on a Pi 3, four on every later one (games/shz/shz.c, h_seats)
swap src/run.js 'if (this.pilots.length >= 4 ||' 'if (this.pilots.length >= globalThis.__seats ||'
swap src/run.js 'this.world.players.filter((p) => p.on).length >= 4)' 'this.world.players.filter((p) => p.on).length >= globalThis.__seats)'
swap src/run.js 'this.overlay || n > 3 ||' 'this.overlay || n >= globalThis.__seats ||'
swap src/run.js 'this.world.players.filter((p) => p.on).length > 3)' 'this.world.players.filter((p) => p.on).length >= globalThis.__seats)'
swap src/ui/menu.js 'this.seats.length >= 4' 'this.seats.length >= globalThis.__seats'
swap src/ui/menu.js '!input.touchMode && n < 4' 'n < globalThis.__seats'
swap src/ui/menu.js 'if (live) text' 'if (live && n < globalThis.__seats) text'
swap src/ui/menu.js "press A on each one\`" "press A on \${globalThis.__seats - n < live ? (globalThis.__seats - n > 1 ? 'two' : 'one') + ' of them' : 'each one'}\`"
swap src/ui/menu.js 'More players: press Enter, Numpad 0, or A on a gamepad' 'More players: press A on another controller'
swap src/ui/menu.js 'if (P) { if (im.button('"'exp'" 'if (false) { if (im.button('"'exp'"      # (there is no clipboard, and nowhere to paste)
swap src/ui/menu.js "if (im.button('imp'" "if (false && im.button('imp'"
# the graphics chip draws it (games/shz/own.js, `__chip`)
swap src/render/stage.js 'this.view = makeCanvas(16, 16);' 'this.view = globalThis.__chip(makeCanvas(16, 16));'
swap src/render/scenery.js 'lm = makeCanvas(cam.w, cam.h);' 'lm = globalThis.__chip(makeCanvas(cam.w, cam.h));'
swap src/render/scenery.js 'else { pit.begin(cam);' 'else if (globalThis.__below) globalThis.__below(S, g, cam, vx, vy, ox, oy, FO, eachCar, { air, all, st, fogs, carPic }); else { pit.begin(cam);'      # (games/shz/shz.c)
swap src/render/scenery.js 'glp = AbyssGL.make(fogs, st)' 'glp = null'
# (the chip has room for few canvases to draw on: they grow, and are not made anew for every step of a zoom)
swap src/render/stage.js 'if (this.view.width !== w || this.view.height !== h) { this.view.width = w; this.view.height = h; }' 'const far = s < 0.999 ? 0.75 : 1, vw = Math.ceil(W / far), vh = Math.ceil(H / far); if (this.view.width !== vw || this.view.height !== vh) { this.view.width = vw; this.view.height = vh; }'
# what was needed to build a place is let go of while the picture flies in; and fewer dressed figures are kept
swap src/main.js 'app.set = (s) => {' 'app.set = (s) => { globalThis.__sweep();'
swap src/art/atlas.js 'if (cache.size > 420) sweep();' 'if (cache.size > 280) sweep();'
# the light: at half the size (a quarter of the dots, twice a picture)
swap src/render/scenery.js 'if (!lm || lm.width !== cam.w || lm.height !== cam.h) { lm = globalThis.__chip(makeCanvas(cam.w, cam.h));' 'const w2 = (cam.w + 1) >> 1, h2 = (cam.h + 1) >> 1; if (!lm || lm.width < w2 || lm.height < h2) { if (lm) { lm.width = w2; lm.height = h2; } else lm = globalThis.__chip(makeCanvas(w2, h2));'
swap src/render/scenery.js 'lg.drawImage(glowSprite(l.r, l.color, 13, 1.7, 0), round(l.x - cam.x - l.r), round(l.y - cam.y - l.r));' 'const r = max(4, round(l.r / 2)); lg.drawImage(glowSprite(r, l.color, 13, 1.7, 0), round((l.x - cam.x) / 2 - r), round((l.y - cam.y) / 2 - r));'
swap src/render/scenery.js "g.globalCompositeOperation = 'multiply'; g.drawImage(lm, 0, 0);" "g.globalCompositeOperation = 'multiply'; g.drawImage(lm, 0, 0, w2, h2, 0, 0, w2 * 2, h2 * 2);"
swap src/render/scenery.js 'g.globalAlpha = 0.15; g.drawImage(lm, 0, 0);' 'g.globalAlpha = 0.15; g.drawImage(lm, 0, 0, w2, h2, 0, 0, w2 * 2, h2 * 2);'
# a line of text that comes a second time is one picture from then on, not up to seven for each letter; a sprite's name is put together without making lists; what was earned is written down every five seconds, not every second
swap src/core/font.js 'export function text(g, s, x, y, o = {}) {' 'export const text = (g, s, x, y, o = {}) => globalThis.__line(letters, textW, g, String(s), x, y, o); function letters(g, s, x, y, o = {}) {'
swap src/art/atlas.js "const key = \`\${kind}|\${v}|\${all || ''}|\${Object.entries(fill).map((e) => e.join()).join(';')}\`;" "let key = kind + '|' + v + '|' + (all || '') + '|'; for (const q in fill) key += q + ',' + fill[q] + ';';"
swap src/run.js 'if (this.t - (this.lastBank || 0) > 1) this.bank();' 'if (this.t - (this.lastBank || 0) > 5) this.bank();'
swap src/render/stage.js 'const s = this.scale; out.imageSmoothingEnabled = false;' 'const s = this.scale; out.imageSmoothingEnabled = s < 1;'      # (four people far apart: the picture is made smaller, and dots left out would be gaps)
# ropes and rings are a rectangle for every dot: a rope's level pieces are one each, and none beside the screen; a ring is a picture from its second time on
swap src/render/scenery.js 'const on = sin(t * 2.4 + k * 2.1 + x0) > -0.82;' 'if (X < -12 || Y < -12 || X > cam.w + 12 || Y > cam.h + 12) continue; const on = sin(t * 2.4 + k * 2.1 + x0) > -0.82;'
swap src/render/scenery.js 'let px = null, py = 0; for (let i = 0; i <= L; i += 2) { const u = i / L, X = round(lerp(x0, x1, u) + sin(u * PI) * sw - cam.x), Y = round(lerp(y0, y1, u) + sin(u * PI) * sag - cam.y); if (px !== null && abs(Y - py) > 1) g.fillRect(px, min(Y, py), 1, abs(Y - py)); g.fillRect(X, Y, 2, 1); px = X; py = Y; }' 'globalThis.__rope(g, cam, x0, y0, x1, y1, sag, sw, L);'
swap src/render/kit.js 'export function ring(' 'export const ring = (g, x, y, r, color, a = 1, dash = 0, t = 0, sq = 1) => globalThis.__ring(circle, g, x, y, r, color, a, dash, t, sq); function circle('
# its sheets of pictures are numbers of ramps and steps: two bytes a dot hold them, but for the heroes', which have a depth too; and they are unpacked one after the other
swap src/art/atlas.js 'await Promise.all(names.map(async (n) => {' 'let turn = Promise.resolve(); await Promise.all(names.map((n) => (turn = turn.then(async () => {'
swap src/art/atlas.js 'onProgress?.(++done, names.length);
  }));' 'onProgress?.(++done, names.length);
  }))));'
swap src/art/atlas.js 'packs[n] = { w: bmp.width, h: bmp.height, d, ramps: meta.ramps };' "let e = d; if (n !== 'heroes') { e = new Uint16Array(d.length); for (let i = 0; i < e.length; i++) if (d[i]) e[i] = (d[i] & 255) | ((d[i] >> 8 & 7) << 8) | 32768; } packs[n] = { w: bmp.width, h: bmp.height, d: e, ramps: meta.ramps }; c.width = c.height = 1;"
swap src/art/atlas.js 'if (q >>> 24) out' 'if (q >> 15) out'
swap src/render/scenery.js 'if (e >>> 24) { p.R[k]' 'if (e >> 15) { p.R[k]'
"$R/tools/esbuild.sh" "$B/esbuild"; "$B/esbuild" src/main.js --bundle --format=iife --charset=utf8 --log-level=warning --outfile="$O/game.js"; mkdir -p "$O/assets"; cp assets/*.json assets/*.png "$O/assets/"; rm -f "$O/assets/icon.png"; python3 -I "$R/shelf/shz/sounds.py" assets/sound "$O/assets/sound"
cd "$R"; make -s CFLAGS="-O2 -pipe $CPU" build/shz-game; install -s -m755 build/shz-game "$O/shz"
