// What Orphaxon's page has of its own: the canvas it is shown on, a turn of the canvas that page.js has not, its rock (orphaxon.c), an echo, and sound from the first picture on.
'use strict';
(() => {
const { H, G, Canvas, Element, byId, tell, job } = globalThis.__page; delete globalThis.__page;
// the canvas on the page: nothing is drawn on it but the small one, larger; the graphics chip does that
const page = byId.c = new Element('canvas'), show = H.show; page.width = H.w; page.height = H.h;
page.getContext = () => ({ canvas: page, imageSmoothingEnabled: false, drawImage(c, x, y, w, h) { show[0] = c._i; show[1] = Math.round((G.innerWidth - w) / 2); show[2] = Math.round((G.innerHeight - h) / 2); show[3] = w; show[4] = h; } });
// (the game turns only what stands as it was: between a save() and a restore(), and nothing was turned before)
Object.getPrototypeOf(new Canvas().getContext('2d')).transform = function (a, b, c, d, e, f) { this.setTransform(a, b, c, d, e, f); };
// ---- the rock: what `paint` in its src/big.js does, called there in its place (shelf/orphaxon/build.sh) ----
const N = 128, kept = new WeakMap(), B = new Uint32Array(N * N), F = new Uint32Array(N * N), dots = (u) => new G.ImageData(new Uint8ClampedArray(u.buffer), N, N), bd = dots(B), fd = dots(F);
const five = (l, n) => Array.from({ length: n }, (_, i) => (l && l[i]) || 0);
G.__rock = (r, s, q, cx, cy, noise, canvas) => {
  const m = s.m, X = cx * N, Y = cy * N; let k = kept.get(q); if (!k) { k = { g: Uint8Array.from(r.g), z: Int32Array.from(s.props.flatMap((p) => [p.w, p.h])), d: s.props.map((p) => p.d) }; kept.set(q, k); }
  const o = q.out.filter((o) => o.x0 < X + N && o.x1 > X && o.y0 < Y + N && o.y1 > Y), t = q.plats.filter((p) => p[0] < X + N && p[0] + p[2] > X && p[1] < Y + N && p[1] + s.plat.h > Y);
  const w = Float64Array.from([X, Y, r.w, r.h, r.open ? 1 : 0, m.rough || 0, m.lean || 0, m.bright ? 1 : 0, m.snow ? 1 : 0, m.blade ? 1 : 0, m.top ? 1 : 0, m.topAt || 0, m.drip ? 1 : 0, s.front.w, s.front.h, s.back.w, s.back.h, s.plat.w, s.plat.h, o.length, t.length,
    ...five(m.lip, 4), ...five(m.under, 2), ...five(m.side, 2), ...five(m.top, 6), ...five(m.drip, 5), ...o.flatMap((o) => [o.i, o.x0, o.y0, o.y1, o.k === 'tall' ? 1 : 0]), ...t.flat()]);
  const any = H.rock(w, k.g, q.keep, q.near, q.deep, noise, s.DN, s.front.d, s.back.d, s.plat.d, B, F, k.z, ...k.d); if (any === undefined) throw new Error('the rock cannot be painted');
  const lay = (d) => { const [c, x] = canvas(N, N); x.putImageData(d, 0, 0); return { img: c, x: X, y: Y }; }; return { b: lay(bd), f: any ? lay(fd) : null };
};
// ---- the dark over a picture, with its holes, and the lights' own pictures (`drawWorld` in its src/world.js, `glow` in its src/engine.js) ----
G.__dark = (c, deep, l) => { const v = new Int32Array(l.length * 4); l.forEach(([x, y, r, k], i) => { r = Math.max(8, Math.round(r / 8) * 8); v[i * 4] = Math.round(x - r); v[i * 4 + 1] = Math.round(y - r); v[i * 4 + 2] = r; v[i * 4 + 3] = Math.round(Math.max(0, Math.min(1, k)) * 255); }); const n = H.dark(Math.round(deep * 255), v); if (n) job(c, n); };
G.__glow = H.glow;
// ---- the echo. The game folds its sounds with 2.6 seconds of fading noise, left and right: a quarter of a million products for every sample. Here eight delays feed each other (each gets back what all the others give, none twice), behind
// two that smear what comes in: as long, as loud and as wide, for about what three voices cost. `LOUD` makes it as strong as the browser's, which evens every such noise out to one strength (tests/orphaxon_test.py measures it)
const LAST = 3.9, LOUD = 0.055, WAYS = [0.0149, 0.0193, 0.0241, 0.0293, 0.0347, 0.0401, 0.0463, 0.0531], SMEAR = [0.0053, 0.0021];
const A = G.AudioContext.prototype, make = A.createBuffer; A.createBuffer = function (ch, n, r) { return ch === 2 ? { getChannelData: () => new Float32Array(1) } : make.call(this, ch, n, r); };      // (only the noise of the echo has two sides: it is not needed)
A.createConvolver = function () {
  const gain = (v, ...to) => { const g = this.createGain(); g.gain.value = v; for (const t of to) g.connect(t); return g; }, delay = (t) => { const d = this.createDelay(1); d.delayTime.value = Math.round(t * H.rate) / H.rate; return d; }, side = (v, to) => { const p = this.createStereoPanner(); p.pan.value = v; p.connect(to); return p; };
  const end = gain(1), L = side(-1, end), R = side(1, end), l = [gain(LOUD, L), gain(-LOUD, L)], r = [gain(LOUD, R), gain(-LOUD, R)], ways = WAYS.map(delay), halves = () => [gain(1, ...ways.slice(0, 4)), gain(1, ...ways.slice(4))], back = gain(-2 / ways.length, ...halves());
  ways.forEach((d, i) => d.connect(gain(10 ** (-3 * WAYS[i] / LAST), d, back, l[i >> 2], r[i & 1])));
  let head = gain(1, ...halves()); for (const t of SMEAR) { const d = delay(t), out = gain(1, head), into = gain(1, d, gain(-0.6, out)); d.connect(gain(0.6, into)); d.connect(out); head = into; }      // (what comes in goes on at once, turned over, and again and again after it)
  head.connect = (d) => end.connect(d); return head;
};
// ---- the controllers: one plays, whichever of them it is, and the buttons are called what is printed on that one (vesperd says whose it is) ----
const PADS = G.navigator.getGamepads.bind(G.navigator), CALL = {      // A B X Y LB RB LT RT View; and where the names stand for a place, not a letter
  x: ['A', 'B', 'X', 'Y', 'LB', 'RB', 'LT', 'RT', 'View'], s: ['Cross', 'Circle', 'Square', 'Triangle', 'L1', 'R1', 'L2', 'R2', 'Share'], p: ['Cross', 'Circle', 'Square', 'Triangle', 'L1', 'R1', 'L2', 'R2', 'Create'], n: ['B', 'A', 'Y', 'X', 'L', 'R', 'ZL', 'ZR', 'Minus'], j: ['the lower button', 'the right button', 'the left button', 'the upper button', 'SL', 'SR', 'the trigger', 'SR', 'the shoulder button'] };
let hand = 0, made = 'x', asked = -1e9; const one = { id: '', index: 0, connected: true, mapping: 'standard', timestamp: 0, axes: [0, 0, 0, 0], buttons: Array.from({ length: 17 }, () => ({ pressed: false, touched: false, value: 0 })), get vibrationActuator() { return PADS()[hand]?.vibrationActuator; } };
G.navigator.getGamepads = () => {
  const l = PADS(), busy = (p) => p && (p.buttons.some((b) => b.pressed) || p.axes.some((v) => Math.abs(v) > 0.5)); let h = busy(l[hand]) ? hand : l.findIndex(busy); if (h < 0) h = l[hand] ? hand : l.findIndex(Boolean); if (h < 0) return [null, null, null, null];
  const p = l[h], t = G.performance.now(); if (h !== hand || t - asked > 1000) { asked = t; const m = H.makes(); if (m) made = String.fromCharCode((m / 2 ** (8 * h)) & 255); hand = h; } one.id = p.id; one.timestamp = p.timestamp; for (let i = 0; i < 4; i++) one.axes[i] = p.axes[i]; for (let i = 0; i < 17; i++) one.buttons[i] = p.buttons[i]; return [one, null, null, null];
};
G.__btn = (s) => { const c = CALL[made] || CALL.x; return s.replace(/\b(A|B|X|Y|LB|RB|LT|RT|View)\b/g, (w) => c[CALL.x.indexOf(w)]); };
const ready = H.on.ready; H.on.ready = () => { ready(); tell('keydown', { code: '', repeat: true }); };      // (a browser wants a key pressed before it makes a sound; a console does not)
})();
