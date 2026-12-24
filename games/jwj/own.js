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
const remember = (J) => {
  if (!J || !J.tiles || !J.tiles.prerender) return; const paint = J.tiles.prerender, old = []; J.tiles.prerender = function (r) {
    if (!(r.tiles instanceof Uint8Array && r.bg instanceof Uint8Array)) return paint.call(this, r); const same = (a, b) => { for (let i = 0; i < a.length; i++) if (a[i] !== b[i]) return false; return true; }, open = !!(r.def && r.def.openTop);
    let i = old.findIndex((o) => o.theme === r.theme && o.w === r.w && o.h === r.h && o.open === open && same(o.tiles, r.tiles) && same(o.bg, r.bg)), o; if (i >= 0) o = old.splice(i, 1)[0]; else { const tiles = r.tiles.slice(), bg = r.bg.slice(); paint.call(this, r); o = { theme: r.theme, w: r.w, h: r.h, open, tiles, bg, back: r.backCanvas, front: r.terrainCanvas }; }
    r.backCanvas = o.back; r.terrainCanvas = o.front; old.unshift(o); let n = 0; for (i = 0; i < old.length; i++) { n += old[i].w * old[i].h * 2048; if (i && n > 24e6) { old.length = i; break; } }
  };
};
const ready = H.on.ready; H.on.ready = () => { remember(G.J); ready(); if (G.J && J.audio) J.audio.unlock(); };      // (a browser wants a key pressed before it makes a sound; a console does not)
})();
