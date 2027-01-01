# Secret Handshake Z: the game's own scripts, made one file, and its pictures, at one commit; and the player they run in (games/page, games/shz; docs/NATIVE_GAMES.md)
src Agilancer/shz 6f533d235e0dda29dc2e2d148e5f580ad98c2559
cp "$R/games/shz/alone.js" src/net/lan.js; cp "$R/games/shz/bank.js" src/audio/bank.js; echo 'export const qr = () => null;' >src/net/qr.js      # everybody at one screen: there is no playing over a network here
swap src/main.js "const cv = document" "(async () => { const cv = document"      # (a script that is one file may not wait outside of a function)
swap src/main.js 'let W = 0, H = 0, sc = 2; export const app' 'let W = 0, H = 0, sc = 2; const app'
swap src/main.js 'app.ready = true; frame(t); });' 'app.ready = true; frame(t); }); })();'
swap src/main.js 'window.SHZ = app;' "window.SHZ = app; import('./render/kit.js').then((k) => { app.kit = k; }); import('./core/palette.js').then((k) => { app.colours = k.P; }); import('./art/hero.js').then((k) => { app.hero = k; }); import('./art/atlas.js').then((k) => { app.atlas = k; }); import('./art/tower.js').then((k) => { app.dresser = k; }); import('./render/scenery.js').then((k) => { app.scenery = k; }); import('./audio/bank.js').then((m) => { app.ears = m.state; }); app.bots = async (r) => { const { Bot } = await import('./sim/bot.js'), B = r.world.players.map((p) => new Bot(p.i)); r.drive = (I, dt) => B.forEach((b, i) => { I[i] = b.think(r.world, dt); }); };"      # (for play.py: what was heard, and the game's own bots play)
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
# a place is built in a third of the time: the city's walls are painted in shz.c, its clouds once for an evening, its streets with a table of which are where; a ramp's number is looked up once for a row of the same, and a plate becomes a picture by one table and not by two lists
swap src/render/scenery.js "for (const q of all) for (const k of 'SNEW') q.face(k);" ""
swap src/render/scenery.js 'f: cloudSheet(f.cut, f.sd, f.cols) }))' 'f: (clouds[f.sd] ??= cloudSheet(f.cut, f.sd, f.cols)) }))'
swap src/render/scenery.js 'function streetPlate(seed) {' 'const clouds = {}; function streetPlate(seed) {'
swap src/render/scenery.js 'inX = (x) => xs.find(([a, b]) => x >= a && x < a + b), inY = (y) => ys.find(([a, b]) => y >= a && y < a + b);' 'row = (L, n, f) => Array.from({ length: n }, (_, k) => L.find(([a, b]) => f(k, a, b))), XA = row(xs, w, (x, a, b) => x >= a && x < a + b), YA = row(ys, h, (y, a, b) => y >= a && y < a + b), nX = row(xs, w, (x, q, z) => (x < q && q - x < 8) || (x >= q + z && x - q - z < 7)), nY = row(ys, h, (y, q, z) => (y < q && q - y < 8) || (y >= q + z && y - q - z < 7));'
swap src/render/scenery.js 'const a = inX(x), b = inY(y); if (!a && !b) continue;' 'const a = XA[x], b = YA[y]; if (!a && !b) continue;'
swap src/render/scenery.js 'const nb = ys.find(([q, z]) => (y < q && q - y < 8) || (y >= q + z && y - q - z < 7));' 'const nb = nY[y];'
swap src/render/scenery.js 'const nb = xs.find(([q, z]) => (x < q && q - x < 8) || (x >= q + z && x - q - z < 7));' 'const nb = nX[x];'
swap src/render/scenery.js "id = (r) => (typeof r === 'number' ? r : ID.get(r) ?? 0);" "id = (r) => { if (r === idR) return idN; if (typeof r === 'number') return r; idR = r; return (idN = ID.get(r) ?? 0); }, FLAT = globalThis.__ramps(RAMP, id); var idR, idN;"
swap src/render/scenery.js 'for (let k = 0; k < n; k++) if (this.A[k]) o[k] = RAMP[this.R[k]][this.T[k]]; return o; }' 'const { A, R, T } = this; for (let k = 0; k < n; k++) if (A[k]) o[k] = FLAT[R[k] * 8 + T[k]]; return o; }'
swap src/render/scenery.js 'for (let j = 0; j < h; j++) { const Y = y + j; if (Y < 0 || Y >= this.h) continue; for (let i = 0; i < w; i++) { const X = x + i; if (X < 0 || X >= this.w) continue; const k = Y * this.w + X; if (this.A[k]) o[j * w + i] = RAMP[this.R[k]][this.T[k]]; } } g.putImageData' 'const { A, R, T } = this; for (let j = 0; j < h; j++) { const Y = y + j; if (Y < 0 || Y >= this.h) continue; for (let i = max(0, -x), e = min(w, this.w - x), k = Y * this.w + x + i, q = j * w + i; i < e; i++, k++, q++) if (A[k]) o[q] = FLAT[R[k] * 8 + T[k]]; } g.putImageData'
# (the chip has room for few canvases to draw on: this one has one of four sizes, and is not made anew for every step of a zoom)
swap src/render/stage.js 'if (this.view.width !== w || this.view.height !== h) { this.view.width = w; this.view.height = h; }' 'const far = s < 0.999 ? 0.75 : s < 1.499 ? 1 : s < 1.999 ? 1.5 : 2, vw = Math.ceil(W / far), vh = Math.ceil(H / far); if (this.view.width !== vw || this.view.height !== vh) { this.view.width = vw; this.view.height = vh; }'
# what was needed to build a place is let go of while the picture flies in
swap src/main.js 'app.set = (s) => {' 'app.set = (s) => { globalThis.__sweep();'
# the light: at half the size (a quarter of the dots, twice a picture)
swap src/render/scenery.js 'if (!lm || lm.width !== cam.w || lm.height !== cam.h) { lm = globalThis.__chip(makeCanvas(cam.w, cam.h));' 'const w2 = (cam.w + 1) >> 1, h2 = (cam.h + 1) >> 1; if (!lm || lm.width < w2 || lm.height < h2) { if (lm) { lm.width = w2; lm.height = h2; } else lm = globalThis.__chip(makeCanvas(w2, h2));'
swap src/render/scenery.js 'lg.drawImage(glowSprite(l.r, l.color, 13, 1.7, 0), round(l.x - cam.x - l.r), round(l.y - cam.y - l.r));' 'const r = max(4, round(l.r / 2)); lg.drawImage(glowSprite(r, l.color, 13, 1.7, 0), round((l.x - cam.x) / 2 - r), round((l.y - cam.y) / 2 - r));'
swap src/render/scenery.js "g.globalCompositeOperation = 'multiply'; g.drawImage(lm, 0, 0);" "g.globalCompositeOperation = 'multiply'; g.drawImage(lm, 0, 0, w2, h2, 0, 0, w2 * 2, h2 * 2);"
swap src/render/scenery.js 'g.globalAlpha = 0.15; g.drawImage(lm, 0, 0);' 'g.globalAlpha = 0.15; g.drawImage(lm, 0, 0, w2, h2, 0, 0, w2 * 2, h2 * 2);'
# a line of text that comes a second time is one picture from then on, not up to seven for each letter; a sprite's name is put together without making lists; what was earned is written down every five seconds, not every second
swap src/core/font.js 'export function text(g, s, x, y, o = {}) {' 'export const text = (g, s, x, y, o = {}) => globalThis.__text(textW, letters, g, String(s), x, y, o); function text_(g, s, x, y, o = {}) {'
swap src/core/font.js 'export const LINE = 10;' 'globalThis.__font(GL, code); export const LINE = 10;'
swap src/core/font.js 'const words = new Map(), KEEP = 700; let tick = 0;' 'const letters = (s, color, edge, shadow) => { const c = word(s, color, edge, shadow); words.clear(); return c; }; const words = new Map(), KEEP = 700; let tick = 0;'
swap src/art/atlas.js "const key = \`\${kind}|\${v}|\${all || ''}|\${Object.entries(fill).map((e) => e.join()).join(';')}\`;" "let key = kind + '|' + v + '|' + (all || '') + '|'; for (const q in fill) key += q + ',' + fill[q] + ';';"
# what is asked for a thousand times a picture is found without putting a name together for it (games/shz/own.js, `__find`), and nothing is made for asking. And what is let go of is what nobody has looked at for two seconds: the game lets the eighty go that were used longest ago, and in a late wave, with a hundred of the dead in clothes of their own, all four hundred are in use: then a hundred were coloured anew in one picture, every few seconds
swap src/art/atlas.js 'export function dress(kind, fill = {}, v = 0, all = null) {' 'export function dress(kind, fill, v = 0, all = null) { const n = globalThis.__find.of(kind, fill, v, all), s = n.s; if (s !== null) { s.seen = globalThis.__now; return s; } return globalThis.__find.keep(n, dress_(kind, fill || {}, v, all)); } function dress_(kind, fill, v, all) {'
swap src/art/atlas.js 'if (cache.size > 420) sweep(); return s;' 'if (cache.size > 280) globalThis.__find.tidy(cache); return s;'
swap src/art/atlas.js 'if (flip) { g.save(); g.translate(x, y); g.scale(-1, 1); g.drawImage(img, f[o], f[o + 1], w, h, f[o + 4], f[o + 5], w, h); g.restore(); } else' 'if (flip) globalThis.__mark.flip(g, img, f[o], f[o + 1], w, h, f[o + 4], f[o + 5], x, y); else'
swap src/art/atlas.js 'if (m[color]) return m[color]; const c =' 'if (m[color]) return m[color]; const q = globalThis.__wear.flat(s.c, color); if (q) return (m[color] = q); const c ='
swap src/art/tower.js 'export function towerSheet(id, on, v, look, fill = {}) {' 'export function towerSheet(id, on, v, look, fill) { const n = globalThis.__find.tower(look, id, on, v, fill), s = n.s; if (s !== null) { s.seen = globalThis.__now; return s; } return globalThis.__find.keep(n, sheet(id, on, v, look, fill || {})); } function sheet(id, on, v, look, fill) {'
swap src/art/tower.js 'if (cache.size > 160) for (const e of [...cache.values()].sort((a, b) => a.used - b.used).slice(0, 40)) cache.delete(e.key); return s;' 'if (cache.size > 120) globalThis.__find.tidy(cache); return s;'
swap src/render/kit.js "const K = s.kind, clip = o.clip || Object.keys(K.clips)[0], n = clipLen(s, clip)" "const K = s.kind, clip = o.clip || (K.first ??= Object.keys(K.clips)[0]), n = clipLen(s, clip)"
swap src/render/kit.js "return K ? K.clips[clip || Object.keys(K.clips)[0]][1] : 1;" "return K ? K.clips[clip || (K.first ??= Object.keys(K.clips)[0])][1] : 1;"
swap src/render/kit.js "const key = r + color + hard; let c = L.get(key); if (c) return c;" "let m = L.get(color); if (!m) L.set(color, (m = new Map())); const key = r + hard; let c = m.get(key); if (c) return c;"
swap src/render/kit.js 'L.set(key, c); if (L.size > 400) L.delete(L.keys().next().value); return c; }' 'm.set(key, c); if (++lights > 400) { const k = L.keys().next().value; lights -= L.get(k).size; L.delete(k); } return c; } let lights = 0;'
swap src/render/kit.js "k = w + ',' + h; let c = SH.get(k);" "k = w * 1024 + h; let c = SH.get(k);"
swap src/render/scenery.js "const k = \`\${r}|\${color}|\${steps}|\${pow}|\${weave}\`; let c = glows.get(k); if (c) return c;" "let m = glows.get(color); if (!m) glows.set(color, (m = new Map())); const k = r + 4096 * (steps + 64 * (round(pow * 20) + 64 * round(weave * 20))); let c = m.get(k); if (c) return c;"
swap src/render/scenery.js 'g.putImageData(im, 0, 0); glows.set(k, c); return c; }' 'g.putImageData(im, 0, 0); m.set(k, c); return c; }'
swap src/render/towers.js "export function tallOf(k, v = 0) { const key = k + v; let h = tall.get(key); if (h) return h;" "const NB = {}, NH = {}, nb = (k) => NB[k] ??= k + '_base', nh = (k) => NH[k] ??= k + '_head'; export function tallOf(k, v = 0) { let T = tall.get(k); if (!T) tall.set(k, (T = [])); let h = T[v]; if (h) return h;"
swap src/render/towers.js 'tall.set(key, h); return h; }' 'T[v] = h; return h; }'
swap src/render/towers.js "headOf = (k, v = 0) => { const K = kinds[k + '_head'];" "headOf = (k, v = 0) => { const K = kinds[nh(k)];"
swap src/render/towers.js "const e = kinds[k + '_base']?.info?.eye;" "const e = kinds[nb(k)]?.info?.eye;"
swap src/render/towers.js "const bk = k + '_base', B = kinds[bk]," "const bk = nb(k), B = kinds[bk],"
swap src/render/towers.js "hk = k + '_head', K = kinds[hk], P" "hk = nh(k), K = kinds[hk], P"
# a tower's dark edge and the rim of its light are up to eight silhouettes of its body and of its head, by turns; they are of one colour, so first all of the body and then all of the head are the same picture, and the chip need not change sheets sixteen times
swap src/render/towers.js "const h = tallOf(k, v), parts = (im) => {" "const all = (L, col) => { const a = flat(s, col); for (let q = 0; q < L.length; q++) draw(g, s, i, x + L[q][0], y + L[q][1], false, a); if (H) { const b = flat(H, col), X = x + P.pivot[0], Y = y + P.pivot[1]; for (let q = 0; q < L.length; q++) draw(g, H, j, X + L[q][0], Y + L[q][1], false, b); } }, h = tallOf(k, v), parts = (im) => {"
swap src/render/towers.js "for (const [a, b] of [[-m, 0], [m, 0], [0, -m], [1 - m, 1 - m], [m - 1, 1 - m]]) parts([a, b, SHADE]); }" "all([[-m, 0], [m, 0], [0, -m], [1 - m, 1 - m], [m - 1, 1 - m]], SHADE); }"
swap src/render/towers.js "for (const [m, n] of [[-2, 0], [2, 0], [0, -2], [-1, -1], [1, -1]]) parts([m, n, li.d]); for (const [m, n] of [[-1, 0], [1, 0], [0, -1]]) parts([m, n, c]); }" "all([[-2, 0], [2, 0], [0, -2], [-1, -1], [1, -1]], li.d); all([[-1, 0], [1, 0], [0, -1]], c); }"
# the sparks of a tower's cards, and the studs of its stars: a box for every dot, and its colour set for each. They are pictures of a few dots
swap src/render/towers.js "const B = BITS[n]; for (let b = 0;" "const P = L.pic; if (P) { g.drawImage(P, x - (P.width >> 1), y - (P.height >> 1)); return; } globalThis.__bit(L, BITS[n]); return bit(g, n, x, y, L); const B = BITS[n]; for (let b = 0;"
swap src/render/towers.js "const stud = (g, x, y) => {" "let studs = null; const stud = (G, X, Y) => { if (studs) { G.drawImage(studs, X - 2, Y - 2); return; } studs = Object.assign(document.createElement('canvas'), { width: 5, height: 5 }); const g = studs.getContext('2d'), x = 2, y = 2; studs_(g, x, y); G.drawImage(studs, X - 2, Y - 2); }; const studs_ = (g, x, y) => {"
swap src/run.js 'if (this.t - (this.lastBank || 0) > 1) this.bank();' 'if (this.t - (this.lastBank || 0) > 5) this.bank();'
swap src/render/stage.js 'const s = this.scale; out.imageSmoothingEnabled = false;' 'const s = this.scale; out.imageSmoothingEnabled = s < 1;'      # (four people far apart: the picture is made smaller, and dots left out would be gaps)
# the shadow of the helicopter lies on the roofs alone: cut by one roof after the other (none touches another). A cut of many boxes at once is no box any more, and the processor paints it aside on a whole canvas
swap src/render/scenery.js "g.save(); g.beginPath(); for (const [a, b, w, h] of on) if (seen(cam, a, b, w, h)) g.rect(a - cam.x, b - cam.y, w, h); g.clip(); g.globalAlpha = 0.42; draw(g, body, at(body, 'idle', dir(q.a), 0), x, y, false, flat(body, black)); g.globalAlpha = 0.3; draw(g, rotor, at(rotor, 'idle', 0, floor(t * 22)), x, y, false, flat(rotor, black)); g.restore(); }" "for (const [a, b, w, h] of on) if (seen(cam, a, b, w, h) && a - cam.x < x + 130 && b - cam.y < y + 130 && a - cam.x + w > x - 130 && b - cam.y + h > y - 130) { g.save(); g.beginPath(); g.rect(a - cam.x, b - cam.y, w, h); g.clip(); g.globalAlpha = 0.42; draw(g, body, at(body, 'idle', dir(q.a), 0), x, y, false, flat(body, black)); g.globalAlpha = 0.3; draw(g, rotor, at(rotor, 'idle', 0, floor(t * 22)), x, y, false, flat(rotor, black)); g.restore(); } }"
# ropes, rings, lines and pools of light are a little box for every dot, hundreds to a path: games/shz/shz.c lays them out (`marks`), the same dots; and none beside the screen
swap src/render/scenery.js 'const on = sin(t * 2.4 + k * 2.1 + x0) > -0.82;' 'if (X < -12 || Y < -12 || X > cam.w + 12 || Y > cam.h + 12) continue; const on = sin(t * 2.4 + k * 2.1 + x0) > -0.82;'
swap src/render/scenery.js 'let px = null, py = 0; for (let i = 0; i <= L; i += 2) { const u = i / L, X = round(lerp(x0, x1, u) + sin(u * PI) * sw - cam.x), Y = round(lerp(y0, y1, u) + sin(u * PI) * sag - cam.y); if (px !== null && abs(Y - py) > 1) g.fillRect(px, min(Y, py), 1, abs(Y - py)); g.fillRect(X, Y, 2, 1); px = X; py = Y; }' 'globalThis.__mark.rope(g, x0, y0, x1, y1, sag, sw, L, cam.x, cam.y);'
swap src/render/scenery.js 'g.globalAlpha = al; g.beginPath(); for (let j = -floor(r * 0.8); j <= r * 0.8; j++) { const w = floor(r * sqrt(max(0, 1 - (j / (r * 0.8)) ** 2))); g.rect(round(px) - w, round(py) + j, w * 2, 1); } g.fill();' 'g.globalAlpha = al; globalThis.__mark.pool(g, px, py, r, 0.8, 0);'
swap src/render/more.js 'for (let j = -Math.round(r * 0.6); j <= r * 0.6; j += 1) { const w = Math.round(r * Math.sqrt(Math.max(0, 1 - (j / (r * 0.6)) ** 2))); g.fillRect(Math.round(x) - w, Math.round(y) + j, w * 2, 1); }' 'globalThis.__mark.pool(g, x, y, r, 0.6, 1);'
swap src/render/kit.js 'export function ring(' 'export const ring = (g, x, y, r, color, a = 1, dash = 0, t = 0, sq = 1) => globalThis.__ring(circle, g, x, y, r, color, a, dash, t, sq); export function circle('
swap src/render/kit.js 'export function band(' 'export const band = globalThis.__mark.band; export function band_('
swap src/render/kit.js 'export function line(' 'export const line = globalThis.__mark.line; export function line_('
# its sheets of numbered dots, and the colouring and laying together of figures: games/shz/shz.c, the wardrobe. The sheets are unpacked one after the other, and no whole one is kept
swap src/art/atlas.js 'await Promise.all(names.map(async (n) => {' 'let turn = Promise.resolve(); await Promise.all(names.map((n) => (turn = turn.then(async () => {'
swap src/art/atlas.js 'onProgress?.(++done, names.length);
  }));' 'onProgress?.(++done, names.length);
  }))));'
swap src/art/atlas.js ", c = makeCanvas(bmp.width, bmp.height), g = c.getContext('2d', { willReadFrequently: true }); g.drawImage(bmp, 0, 0);
      const d = new Uint32Array(g.getImageData(0, 0, bmp.width, bmp.height).data.buffer); packs[n] = { w: bmp.width, h: bmp.height, d, ramps: meta.ramps }; bmp.close?.();" "; packs[n] = { w: bmp.width, h: bmp.height, ramps: meta.ramps };"
swap src/art/atlas.js 'else kinds[k] = { name: k, pack: n, ...m, per: m.n * m.views.length };' 'else kinds[k] = { name: k, pack: n, ...m, per: m.n * m.views.length, sheet: globalThis.__wear.kind(bmp, m.frames, n) }; bmp.close?.();'
swap src/art/atlas.js 'F = K.frames, x0 = F[o], y0 = F[o + 1]; return { w: F[o + 2], h: F[o + 3], ox: F[o + 4], oy: F[o + 5], d: p.d, W: p.w, x0, y0, ramps: p.ramps, get(x, y) { return p.d[(y0 + y) * p.w + x0 + x]; } }; }' 'F = K.frames, w = F[o + 2], h = F[o + 3]; return { w, h, ox: F[o + 4], oy: F[o + 5], d: globalThis.__wear.raw(K.sheet, frame, w * h), W: w, x0: 0, y0: 0, ramps: p.ramps }; }
/** The same without its dots: what the wardrobe has to know of it. */
export function part(kind, frame) { const K = kinds[kind], o = frame * 6, F = K.frames; return { k: K.sheet, i: frame, w: F[o + 2], h: F[o + 3], ox: F[o + 4], oy: F[o + 5], ramps: packs[K.pack].ramps }; }'
swap src/art/atlas.js "c = makeCanvas(W, H), g = c.getContext('2d'), id = g.createImageData(W, H), out = new Uint32Array(id.data.buffer);
  for (let i = 0; i < n; i++) { const o = (base + i) * 6, sx = F[o], sy = F[o + 1], w = F[o + 2], h = F[o + 3], dx = f[i * 6], dy = f[i * 6 + 1]; for (let b = 0; b < h; b++) for (let a = 0; a < w; a++) { const q = p.d[(sy + b) * p.w + sx + a]; if (q >>> 24) out[(dy + b) * W + dx + a] = lut[q & 255][(q >> 8) & 7]; } }
  g.putImageData(id, 0, 0); s = {" "c = makeCanvas(W, H); c.getContext('2d'); globalThis.__wear.dress(c, K.sheet, base, n, f, lut); s = {"
swap src/art/hero.js 'const LIT = [];' 'const LIT = []; globalThis.__wear.palette(COL, INK_ID);'
swap src/art/hero.js 'F.push(composeFrame(LY.map((l) => { const r = raw(l.kind, l.base + i);' 'F.push((LY.map((l) => { const r = part(l.kind, l.base + i);'
swap src/art/hero.js 'const { c, f } = lay(F); s = {' 'const { c, f } = globalThis.__wear.lay(F); s = {'
swap src/art/hero.js 'import { kinds, raw, at } from' 'import { kinds, part, at } from'
swap src/art/tower.js 'F.push(composeFrame(L.map(' 'F.push((L.map('
swap src/art/tower.js 'r = raw(l.K.name, l.base + j);' 'r = part(l.K.name, l.base + j);'
swap src/art/tower.js 's = { kind: K, ...lay(F), n:' 's = { kind: K, ...globalThis.__wear.lay(F), n:'
swap src/art/tower.js 'import { kinds, raw, dress } from' 'import { kinds, part, dress } from'
swap src/render/scenery.js 'let c = m.get(k); if (c) return c;' 'let c = m.get(k); if (c) return c; if (!weave && r === round(r)) { c = globalThis.__wear.glow(r, C(color), steps, pow); m.set(k, c); return c; }'
swap src/render/kit.js 'g.beginPath(); for (let y = -Math.floor(q); y <= q; y++) { const w = Math.floor(Math.sqrt(q * q - y * y)); g.rect(r - w, r + y, w * 2, 1); } g.fill();' 'globalThis.__mark.disc(g, r, q);'
"$R/tools/esbuild.sh" "$B/esbuild"; "$B/esbuild" src/main.js --bundle --format=iife --charset=utf8 --log-level=warning --outfile="$O/game.js"; mkdir -p "$O/assets"; cp assets/*.json assets/*.png "$O/assets/"; rm -f "$O/assets/icon.png"; python3 -I "$R/shelf/shz/sounds.py" assets/sound "$O/assets/sound"
cd "$R"; make -s CFLAGS="-O2 -pipe $CPU" build/shz-game; install -s -m755 build/shz-game "$O/shz"
