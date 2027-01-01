// What Jump World Jamie's page has of its own: the canvas it is shown on, and what tools/jwj_pack.py and tools/jwj_bake.py have handed over to C (jwj.c).
'use strict';
(() => {
const { H, G, Element, byId, out } = globalThis.__page; delete globalThis.__page;
// the canvas on the page: nothing is drawn on it but the small one, larger; the graphics chip does that
const page = byId.game = new Element('canvas'), show = H.show; page.width = H.w; page.height = H.h;
page.getContext = () => ({ canvas: page, imageSmoothingEnabled: false, fillStyle: '#000', fillRect() {}, drawImage(c, sx, sy, sw, sh, dx, dy, dw, dh) { show[0] = c._i; show[1] = dx; show[2] = dy; show[3] = dw; show[4] = dh; } });
const size = H.on.size; H.on.size = (w, h) => { page.width = w; page.height = h; size(w, h); };
G.__fast = { light: H.light, dark: H.dark }; if (H.dump) G.__dump = H.dump;
if (H.baked) { let m = null, a = null; const read = () => { if (!m) { m = JSON.parse(H.mapinfo()); a = H.map(); } return m; };
  G.__baked = { planes: (n) => { read(); return [0, 1, 2, 3, 4, 5, 6].map((i) => new Uint8Array(a, i * n, n)); }, get samples() { return read().samples; },
    world: (c) => { read(); out(); H.spread(c._i, 7, m.w, m.h, new Uint32Array(m.land)); c._c._fresh(); c._c._s = true; c._c.imageSmoothingEnabled = false; }, water: (k, x, y, d) => { read(); if (!m.wet) m.wet = new Uint32Array(m.water); H.water(8 + k, x, y, m.w, m.h, m.wet, d); } }; }
// After every fall the game paints its level again, from the first stone to the last: a second and more on a small processor. What it paints hangs on the tiles
// alone and nobody draws on it afterwards, so the last few are kept (24 MB at most).
// And it paints a level in one go when its card has been shown, with the screen black: four fifths of the time it takes to get in. The card stands for two and a half seconds in which the script has next to nothing to do, so the level is painted then, as many tiles for each picture
// as there is time for, and the other rooms behind its doors after it, a few milliseconds a picture, while he plays. For that `prerender` is taken apart as the script is loaded (QUICK: what is looked for, what stands in its place); where that does not fit any more it stays as the game has it, and the log says so.
const QUICK = { 'src/tiles.js': [
  ['    prerender(room) {\n      const th = THEMES[room.theme] || THEMES.meadow;\n      const B = makeBuf(room.w * TS, room.h * TS);\n      const back = makeBuf(room.w * TS, room.h * TS);\n      const depth = groundDepth(room);\n      for (let ty = 0; ty < room.h; ty++) for (let tx = 0; tx < room.w; tx++) {\n',
   '    prerender(room) { const k = this.__begin(room); this.__some(k, 0); this.__end(k); },\n    __begin: (room) => ({ room, th: THEMES[room.theme] || THEMES.meadow, B: makeBuf(room.w * TS, room.h * TS), back: makeBuf(room.w * TS, room.h * TS), depth: groundDepth(room), at: 0 }),\n    __end(k) { k.room.backCanvas = bufToCanvas(k.back); k.room.terrainCanvas = bufToCanvas(k.B); },\n    __some(k, until) {\n      const { room, th, B, back, depth } = k, all = room.w * room.h;\n      for (; k.at < all; k.at++) { if (until && !(k.at & 3) && __clock() > until) return false; const ty = Math.floor(k.at / room.w), tx = k.at - ty * room.w;\n'],
  ['          default: break;\n        }\n      }\n      room.backCanvas = bufToCanvas(back);\n      room.terrainCanvas = bufToCanvas(B);\n    },\n', '          default: break;\n        }\n      }\n      return true;\n    },\n'] ] };
G.__clock = H.now; G.__quick = (name, t) => { const l = QUICK[name]; if (!l) return t; let u = t; for (const [a, b] of l) { if (u.split(a).length !== 2) { H.log('quick: ' + name + ' does not fit any more'); return t; } u = u.replace(a, () => b); } return u; };
let ahead = null; const remember = (J) => {
  if (!J || !J.tiles || !J.tiles.prerender) return; const T = J.tiles, paint = T.prerender, old = [], able = !!(T.__begin && T.__some && T.__end && J.Room); let dry = false, job = null, rooms = [], of = 0, rest_ = 0;
  const same = (a, b) => { if (a.length !== b.length) return false; for (let i = 0; i < a.length; i++) if (a[i] !== b[i]) return false; return true; }, open = (r) => !!(r.def && r.def.openTop), is = (o, r) => o.theme === r.theme && o.w === r.w && o.h === r.h && o.open === open(r) && same(o.tiles, r.tiles) && same(o.bg, r.bg), size = (o) => o.w * o.h * 2048;
  const keep = (r, first) => { const o = { theme: r.theme, w: r.w, h: r.h, open: open(r), tiles: r.tiles.slice(), bg: r.bg.slice(), back: null, front: null }; return { o, done() { o.back = r.backCanvas; o.front = r.terrainCanvas; if (first) old.unshift(o); else old.push(o); tidy(); } }; }, tidy = () => { let n = 0; for (let i = 0; i < old.length; i++) { n += size(old[i]); if (i && n > 24e6) { old.length = i; break; } } };
  T.prerender = function (r) {
    if (dry) return; if (!(r.tiles instanceof Uint8Array && r.bg instanceof Uint8Array)) return paint.call(this, r);
    if (job && is(job.k.o, r)) { T.__some(job.p, 0); T.__end(job.p); job.k.done(); job = null; } const i = old.findIndex((o) => is(o, r)); let o; if (i >= 0) { o = old.splice(i, 1)[0]; old.unshift(o); } else { const k = keep(r, true); paint.call(this, r); k.done(); o = k.o; } r.backCanvas = o.back; r.terrainCanvas = o.front;
  };
  if (able) ahead = (from) => {      // after a picture's script: what there is time for
    const g = J.game, s = g.sceneName; if (s !== 'intro' && s !== 'play') { job = null; rooms.length = 0; of = 0; return; } const d = J.LEVELS[g.levelIndex - 1]; if (!d) return;
    if (s === 'intro' && of !== g.levelIndex) { of = g.levelIndex; job = null; rooms = Object.keys(d.rooms).sort((a, b) => (b === 'main') - (a === 'main')); rest_ = 0; } if (s === 'play' && (of !== g.levelIndex || ++rest_ < 90)) return; const until = from + (s === 'intro' ? 11 : 6);
    try {
      if (!job) { if (!rooms.length || H.now() > from + 4) return; const name = rooms.shift(); let r; dry = true; try { r = new J.Room({ def: d }, name, d.rooms[name]); } finally { dry = false; } if (old.some((o) => is(o, r)) || (name !== 'main' && old.reduce((n, o) => n + size(o), 0) + size(r) > 22e6)) return; const k = keep(r, name === 'main'); job = { k, p: T.__begin(r) }; }
      if (T.__some(job.p, until)) { T.__end(job.p); job.k.done(); job = null; }
    } catch (e) { dry = false; job = null; rooms.length = 0; H.log('ahead: ' + e); }
  };
};
const frame = H.on.frame; H.on.frame = (t) => { const a = H.now(); frame(t); if (ahead) { ahead(a); out(); } };
const ready = H.on.ready; H.on.ready = () => { remember(G.J); ready(); if (G.J && J.audio) J.audio.unlock(); };      // (a browser wants a key pressed before it makes a sound; a console does not)
})();
