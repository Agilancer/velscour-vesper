// What Secret Handshake Z's page has of its own: how large it is, a name for each controller, its picture packs, and sound from the first picture on.
'use strict';
(() => {
const { H, G, Canvas, byId, page, tell, job } = globalThis.__page; delete globalThis.__page;
// ---- the canvas: 540 rows, however many the television has, and the graphics chip makes it that large (at 1080 and at 2160 every dot is a square of the same size) ----
const c = byId.c = new Canvas(), size = (w, h) => { const rows = Math.max(540, Math.round(900 * h / w)); c.style.left = c.style.top = '0px'; c.style.width = w + 'px'; c.style.height = h + 'px'; G.innerWidth = Math.round(rows * w / h); G.innerHeight = rows; };
c.getContext('2d', { alpha: false }); page.layers.push({ canvas: c }); size(H.w, H.h); H.on.size = (w, h) => { size(w, h); tell('resize'); H.on.flush(); };
// ---- what is drawn anew for every picture and never read back is for the graphics chip (games/page/chip.c; shz.c, `drawn`) ----
const CHIP = 1; G.__chip = (c) => { c.getContext('2d'); job(c, CHIP); return c; }; G.__chip(c);
// ---- the city below the rooftops (shz.c, `below`): called where the game's own painter stands (shelf/shz/build.sh) ----
const towns = new WeakMap(), cars = new Int32Array(1200), { abs } = Math; let under = null, seen = null; G.__now = 0;
G.__below = (S, g, cam, vx, vy, ox, oy, FO, each, o) => {
  let k = towns.get(S); if (k === undefined) {
    const n = [o.air.length, o.all.length, o.st.w, o.st.h, o.fogs[1].s, ...o.fogs.flatMap((f) => [...f.f.add].map((v) => v >>> 0)), ...o.fogs.flatMap((f) => [...f.f.keep])]; for (const q of o.air) n.push(q.x, q.y, q.w, q.h); for (const q of o.all) n.push(q.x0, q.y0, q.x1, q.y1, q.sT, q.top ? q.top.w : 0, q.top ? q.top.h : 0);
    k = H.city(Float64Array.from(n), o.st.d, ...o.carPic.flat().map((p) => p.d), ...o.fogs.map((f) => f.f.d), ...o.all.flatMap((q) => ['S', 'N', 'E', 'W'].map((f) => q.face(f)).concat(q.top ? [q.top.d] : []))); if (k < 0) throw new Error('the city cannot be built'); towns.set(S, k); if (!G.__exact) { for (const q of o.all) { q.F = {}; if (q.top) q.top.d = null; } o.st.d = null; }      // (the script's own painter is not needed any more, but where a test compares the two)
  }
  if (!under || under.width !== cam.w || under.height !== cam.h) { under = new Canvas(); under.width = cam.w; under.height = cam.h; under.getContext('2d'); seen = null; }
  // painted anew when it has moved by a few dots or is a twentieth of a second old; in between it is pushed along (its edges lie under the roofs' then: `EDGE` in shz.c)
  const dx = seen ? seen.x - cam.x : 0, dy = seen ? seen.y - cam.y : 0; if (seen && seen.S === S && abs(dx) < 7 && abs(dy) < 7 && G.__now - seen.t < 50 && G.__now >= seen.t && !G.__exact) { g.drawImage(under, Math.round(dx * .6), Math.round(dy * .6)); return; }
  let m = 0; each((c, d, x, y) => { if (m < 400) { cars[m * 3] = c * 4 + d; cars[m * 3 + 1] = x; cars[m * 3 + 2] = y; m++; } }); const w = H.below(k, cam.x, cam.y, vx, vy, ox, oy, FO[0], FO[1], FO[2], FO[3], FO[4], FO[5], cars, m); if (w) { job(under, w); seen = { S, x: cam.x, y: cam.y, t: G.__now }; } g.drawImage(under, 0, 0);
};
// ---- lines of text (the game's src/core/font.js, `text`): a line that is wanted a second time within two seconds is painted once and kept ----
const lines = new Map(), KEEP = 500; let sweep = 0;
G.__line = (letters, width, g, s, x, y, o) => {
  if (s.length < 2 && !o.outline) return letters(g, s, x, y, o); const sc = o.scale || 1, key = s + '\n' + sc + (o.color || '') + '|' + (o.outline || '') + '|' + (o.shadow ?? ''), now = G.__now; let l = lines.get(key);
  if (!l) { lines.set(key, { t: now, c: null, w: 0 }); if (lines.size > KEEP && now > sweep) { sweep = now + 1000; for (const [k, q] of lines) if (now - q.t > 2000) lines.delete(k); } return letters(g, s, x, y, o); }
  if (!l.c) { if (now - l.t > 2000) { l.t = now; return letters(g, s, x, y, o); } if (now === l.t) return letters(g, s, x, y, o); l.w = width(s, sc); if (l.w < 1 || l.w > 1000) return letters(g, s, x, y, o); l.c = new Canvas(); l.c.width = l.w + 3 * sc; l.c.height = 11 * sc; letters(l.c.getContext('2d'), s, sc, sc, { color: o.color, outline: o.outline, shadow: o.shadow, scale: sc }); }
  l.t = now; g.drawImage(l.c, Math.round(x - l.w * (o.align || 0)) - sc, Math.round(y) - sc); return l.w;
};
// ---- a rope from a to b that sags and sways (src/render/scenery.js, `hung`), and a ring round somebody (src/render/kit.js, `ring`) ----
G.__rope = (g, cam, x0, y0, x1, y1, sag, sw, L) => {
  const { round, sin, PI } = Math, W = cam.w, B = cam.h, box = (x, y, w, h) => { if (x < W && y < B && x + w > 0 && y + h > 0) g.fillRect(x, y, w, h); }; let from = 0, px = null, py = 0;
  for (let i = 0; i <= L; i += 2) { const u = i / L, s = sin(u * PI), X = round(x0 + (x1 - x0) * u + s * sw - cam.x), Y = round(y0 + (y1 - y0) * u + s * sag - cam.y); if (px === null) from = X; else if (Y !== py || abs(X - px) > 2) { box(Math.min(from, px), py, abs(px - from) + 2, 1); if (abs(Y - py) > 1) box(px, Math.min(Y, py), 1, abs(Y - py)); from = X; } px = X; py = Y; }
  if (px !== null) box(Math.min(from, px), py, abs(px - from) + 2, 1);
};
const rings = new Map(); G.__ring = (circle, g, x, y, r, color, a, dash, t, sq) => {
  r = Math.round(r * 2) / 2; const ph = dash ? Math.floor((((t * 3) % 2 + 2) % 2) * 4) : 0, key = r + color + dash + '|' + ph + '|' + sq, c = rings.get(key), n = Math.ceil(r) + 1; if (r < 1 || r > 200) return circle(g, x, y, r, color, a, dash, t, sq);
  if (!c) { if (rings.size > 300) rings.clear(); rings.set(key, 1); return circle(g, x, y, r, color, a, dash, t, sq); } let p = c; if (c === 1) { p = new Canvas(); p.width = p.height = n * 2 + 1; circle(p.getContext('2d'), n, n, r, color, 1, dash, ph / 12, sq); rings.set(key, p); }
  g.globalAlpha = a; g.drawImage(p, Math.round(x) - n, Math.round(y) - n); g.globalAlpha = 1;
};
// ---- four controllers, one for each player. To a browser two of the same make are one name; here each says which of the four it is, so that a player who comes back is given their own again ----
const all = G.navigator.getGamepads; G.navigator.getGamepads = () => { const l = all(); l.forEach((q, i) => { if (q && !q.mine) { q.mine = true; q.id = `Velscour Vesper Pad ${i + 1} (xbox STANDARD GAMEPAD)`; } }); return l; };
// ---- a recording by its name, without waiting (games/shz/bank.js): short ones are unpacked when they are wanted, long ones read as they play ----
G.__sound = (u, long) => { let [h, sec] = long ? H.song(u, false, 0) : H.sound(u); if (long) H.unsong(h); return h ? { _song: long ? u : '', _snd: long ? 0 : h, _d: [], duration: sec, length: Math.round(sec * H.rate), sampleRate: H.rate, numberOfChannels: 2 } : null; };
// ---- clearing up, a moment after a new place stands: a run begins with a flight over it, and nobody steers yet. Without it 140 MB of what the place was made with lie about ----
let clear = 0; G.__sweep = () => { clearTimeout(clear); clear = setTimeout(() => H.sweep(), 300); };
// ---- how many may play here (shz.c, `h_seats`) ----
G.__seats = H.seats();
// ---- its packs of pictures come as files ----
const bitmap = G.createImageBitmap; G.createImageBitmap = async (b) => { if (!(b instanceof G.Blob)) return bitmap(b); const im = new G.Image(); im.src = G.URL.createObjectURL(b); await im.decode(); return bitmap(im); };
const ready = H.on.ready; H.on.ready = () => { ready(); tell('keydown', { code: '', key: '', repeat: false }); };      // (a browser wants a key pressed before it makes a sound; a console does not)
})();
