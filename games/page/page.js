// What a page finds around it: canvases (canvas.c draws them), Web Audio (synth.c and music.c play it), pictures and files, pads, a keyboard, storage, timers.
// Only what the games ask for. `__host` is page.c's side; it and `__page` (what a game's own script, run next, may use) are gone once that has run.
'use strict';
(() => {
const G = globalThis, H = G.__host; delete G.__host;
let LIM = 1024; const CAP = H.words;      // LIM: how full a block is handed over; more when many are waiting, so that the script need not

// ---- orders for canvas.c: words in a block, a number or a colour each. Op numbers as in canvas.c ----
const blocks = H.blocks.map((b) => [new Float32Array(b), new Uint32Array(b)]);
let F = blocks[0][0], U = blocks[0][1], p = 0, on = 0, nid = 1, drawnTo = null;      // drawnTo: a Set that is told which canvases are drawn on (the fuller page)
const out = () => { if (p) { const r = H.go(p), b = blocks[r % 100]; LIM = r >= 600 ? 12288 : 1024; F = b[0]; U = b[1]; p = 0; } };      // (r: the next block, and a hundred for each that waits)
const to = (i) => { if (p > LIM) out(); if (on !== i) { F[p++] = 1; F[p++] = on = i; if (drawnTo) drawnTo.add(i); } };
const NAMED = { transparent: 0, black: 0xff000000, white: 0xffffffff, red: 0xff0000ff };
let seen = new Map();
const colour = (s) => {      // -> 0xAABBGGRR, or undefined for what is none
  let c = seen.get(s); if (c !== undefined) return c;
  if (s[0] === '#') {
    const n = parseInt(s.slice(1), 16), l = s.length;
    if (n !== n) return undefined;
    if (l === 7) c = (0xff000000 | (n & 255) << 16 | (n & 0xff00) | n >> 16) >>> 0;
    else if (l === 4) c = (0xff000000 | (n & 15) * 17 << 16 | (n >> 4 & 15) * 17 << 8 | (n >> 8) * 17) >>> 0;
    else if (l === 9) c = ((n & 255) << 24 | (n >>> 8 & 255) << 16 | (n >>> 16 & 255) << 8 | n >>> 24) >>> 0;
    else if (l === 5) c = ((n & 15) * 17 << 24 | (n >> 4 & 15) * 17 << 16 | (n >> 8 & 15) * 17 << 8 | (n >> 12) * 17) >>> 0;
    else return undefined;
  } else {
    const m = /^rgba?\(\s*([-+.\de]+)\s*,\s*([-+.\de]+)\s*,\s*([-+.\de]+)\s*(?:,\s*([-+.\de]+)\s*)?\)$/i.exec(s);
    if (m) { const b = (v) => Math.max(0, Math.min(255, Math.round(+v))), a = m[4] === undefined ? 255 : Math.max(0, Math.min(255, Math.round(+m[4] * 255))); c = (a << 24 | b(m[3]) << 16 | b(m[2]) << 8 | b(m[1])) >>> 0; } else c = NAMED[s.toLowerCase()];
    if (c === undefined || c !== c) return undefined;
  }
  if (seen.size > 6000) seen = new Map(); seen.set(s, c); return c;
};
// a round gradient, about one middle: a picture of it is made once and laid down as one
class Gradient {
  constructor(x, y, a, b) { this._x = x; this._y = y; this._r = [a, b]; this._s = []; this._m = new Map(); }
  addColorStop(k, c) { const v = colour(String(c)); if (v === undefined) return; let i = this._s.length; while (i && this._s[i - 1][0] > k) i--; this._s.splice(i, 0, [k, v]); this._m.clear(); }
  _at(k) { const s = this._s; if (!s.length) return 0; if (k <= s[0][0]) return s[0][1]; for (let i = 1; i < s.length; i++) if (k <= s[i][0]) { const [a, u] = s[i - 1], [b, v] = s[i], f = b > a ? (k - a) / (b - a) : 1; let o = 0; for (let j = 0; j < 32; j += 8) o += Math.round((u >>> j & 255) + ((v >>> j & 255) - (u >>> j & 255)) * f) * 2 ** j; return o >>> 0; } return s[s.length - 1][1]; }
  _pic(x, y, w, h) { const key = [x, y, w, h].join(); let c = this._m.get(key); if (c) return c; c = new Canvas(); c.width = w; c.height = h; const d = new ImageData(w, h), u = new Uint32Array(d.data.buffer), [a, b] = this._r; for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) u[j * w + i] = this._at(Math.max(0, Math.min(1, (Math.hypot(x + i + 0.5 - this._x, y + j + 0.5 - this._y) - a) / (b - a)))); c.getContext('2d').putImageData(d, 0, 0); if (this._m.size > 7) this._m.clear(); this._m.set(key, c); return c; }
}
const COMP = { 'source-over': 0, lighter: 1, 'source-in': 2, 'source-atop': 3, 'destination-in': 4, multiply: 5, 'destination-out': 6, 'destination-over': 7, copy: 8, saturation: 9 };
class ImageData {
  constructor(a, b, c) { if (typeof a === 'number') { this.width = a; this.height = b; this.data = new Uint8ClampedArray(a * b * 4); } else { this.width = b; this.height = c || a.length / 4 / b; this.data = a; } }
}
class Context {
  constructor(c) { this.canvas = c; this._i = c._i; this._k = []; this._fresh(); }
  _fresh() { this._f = '#000000'; this._l = '#000000'; this._lc = 0xff000000; this._w = 1; this._a = 1; this._o = 'source-over'; this._s = true; this._k.length = 0; }
  get fillStyle() { return this._f; }
  set fillStyle(v) {
    if (v === this._f) return;
    if (typeof v === 'string') { const c = colour(v); if (c === undefined) return; this._f = v; to(this._i); F[p] = 5; U[p + 1] = c; p += 2; }
    else if (v instanceof Gradient) this._f = v; else if (v && v._p) { this._f = v; to(this._i); F[p++] = 25; F[p++] = v._p._i; }
  }
  get strokeStyle() { return this._l; }
  set strokeStyle(v) { const c = colour(String(v)); if (c !== undefined) { this._l = v; this._lc = c; } }
  get lineWidth() { return this._w; }
  set lineWidth(v) { if (v > 0) this._w = +v; }
  get globalAlpha() { return this._a; }
  set globalAlpha(v) { v = +v; if (!(v >= 0 && v <= 1) || v === this._a) return; this._a = v; to(this._i); F[p++] = 6; F[p++] = v; }
  get globalCompositeOperation() { return this._o; }
  set globalCompositeOperation(v) { if (v === this._o) return; const n = COMP[v]; if (n === undefined) { H.log('no such blending: ' + v); return; } this._o = v; to(this._i); F[p++] = 7; F[p++] = n; }
  get imageSmoothingEnabled() { return this._s; }
  set imageSmoothingEnabled(v) { v = !!v; if (v === this._s) return; this._s = v; to(this._i); F[p++] = 26; F[p++] = v ? 1 : 0; }
  save() { this._k.push(this._f, this._l, this._lc, this._w, this._a, this._o, this._s); to(this._i); F[p++] = 8; }
  restore() { const k = this._k; if (!k.length) return; this._s = k.pop(); this._o = k.pop(); this._a = k.pop(); this._w = k.pop(); this._lc = k.pop(); this._l = k.pop(); this._f = k.pop(); to(this._i); F[p++] = 9; }
  fillRect(x, y, w, h) { if (this._f instanceof Gradient) { if (w > 0 && h > 0) this.drawImage(this._f._pic(x, y, Math.ceil(w), Math.ceil(h)), x, y); return; } to(this._i); F[p] = 3; F[p + 1] = x; F[p + 2] = y; F[p + 3] = w; F[p + 4] = h; p += 5; }
  clearRect(x, y, w, h) { to(this._i); F[p] = 4; F[p + 1] = x; F[p + 2] = y; F[p + 3] = w; F[p + 4] = h; p += 5; }
  strokeRect(x, y, w, h) { to(this._i); F[p] = 22; F[p + 1] = x; F[p + 2] = y; F[p + 3] = w; F[p + 4] = h; F[p + 5] = this._w; U[p + 6] = this._lc; p += 7; }
  translate(x, y) { to(this._i); F[p++] = 10; F[p++] = x; F[p++] = y; }
  scale(x, y) { to(this._i); F[p++] = 11; F[p++] = x; F[p++] = y; }
  rotate(a) { to(this._i); F[p++] = 12; F[p++] = a; }
  setTransform(a, b, c, d, e, f) { if (a === undefined) { a = d = 1; b = c = e = f = 0; } to(this._i); F[p] = 13; F[p + 1] = a; F[p + 2] = b; F[p + 3] = c; F[p + 4] = d; F[p + 5] = e; F[p + 6] = f; p += 7; }
  resetTransform() { this.setTransform(1, 0, 0, 1, 0, 0); }
  beginPath() { to(this._i); F[p++] = 14; }
  moveTo(x, y) { to(this._i); F[p++] = 15; F[p++] = x; F[p++] = y; }
  lineTo(x, y) { to(this._i); F[p++] = 16; F[p++] = x; F[p++] = y; }
  closePath() { to(this._i); F[p++] = 17; }
  rect(x, y, w, h) { to(this._i); F[p] = 18; F[p + 1] = x; F[p + 2] = y; F[p + 3] = w; F[p + 4] = h; p += 5; }
  ellipse(x, y, rx, ry, turn, a0, a1) { to(this._i); F[p] = 19; F[p + 1] = x; F[p + 2] = y; F[p + 3] = rx; F[p + 4] = ry; F[p + 5] = turn; F[p + 6] = a0; F[p + 7] = a1; p += 8; }
  arc(x, y, r, a0, a1) { this.ellipse(x, y, r, r, 0, a0, a1); }
  fill() { to(this._i); F[p++] = 20; F[p++] = 0; }
  clip(rule) { to(this._i); F[p++] = 21; F[p++] = rule === 'evenodd' ? 1 : 0; }
  drawImage(c, a, b, d, e, f, g, h, i) {
    if (!c || !c._i) return; to(this._i); const w = c.width, l = c.height; F[p] = 23; F[p + 1] = c._i;
    if (h !== undefined) { F[p + 2] = a; F[p + 3] = b; F[p + 4] = d; F[p + 5] = e; F[p + 6] = f; F[p + 7] = g; F[p + 8] = h; F[p + 9] = i; }
    else { F[p + 2] = 0; F[p + 3] = 0; F[p + 4] = w; F[p + 5] = l; F[p + 6] = a; F[p + 7] = b; F[p + 8] = d === undefined ? w : d; F[p + 9] = e === undefined ? l : e; }
    p += 10;
  }
  createRadialGradient(x, y, a, x1, y1, b) { return new Gradient(x1, y1, a, b); }
  createPattern(c) { return { _p: c }; }
  createImageData(w, h) { return typeof w === 'object' ? new ImageData(w.width, w.height) : new ImageData(w, h); }
  putImageData(d, x, y) {      // the dots go along with the order, in strips
    const w = d.width, h = d.height, s = new Uint32Array(d.data.buffer, d.data.byteOffset, w * h), most = Math.max(1, Math.floor((CAP - LIM - 64) / w));
    for (let r = 0; r < h; r += most) { const n = Math.min(most, h - r); if (p + n * w + 8 > CAP) out(); to(this._i); F[p] = 24; F[p + 1] = w; F[p + 2] = n; F[p + 3] = x; F[p + 4] = y + r; U.set(s.subarray(r * w, (r + n) * w), p + 5); p += 5 + n * w; }
  }
  getImageData(x, y, w, h) { const d = new ImageData(w, h); out(); H.read(this._i, x, y, w, h, d.data); return d; }
}
const style = () => ({ setProperty(k, v) { this[k] = v; }, removeProperty(k) { delete this[k]; } });
const nobox = () => ({ left: 0, top: 0, right: 0, bottom: 0, width: 0, height: 0, x: 0, y: 0 });
class Element {
  constructor(tag) { this.tagName = tag.toUpperCase(); this.style = style(); this.dataset = {}; this.children = []; this.offsetWidth = this.offsetHeight = 0; const s = new Set(); this.classList = { add: (...a) => a.forEach((c) => s.add(c)), remove: (...a) => a.forEach((c) => s.delete(c)), contains: (c) => s.has(c), toggle: (c, v) => { if (v === undefined) v = !s.has(c); if (v) s.add(c); else s.delete(c); return v; } }; }
  addEventListener() {} removeEventListener() {} appendChild(c) { return c; } append() {} prepend() {} after() {} before() {} replaceChildren() {} insertBefore(c) { return c; } remove() {} focus() {} blur() {} setPointerCapture() {} releasePointerCapture() {} setAttribute() {} getAttribute() { return null; } querySelector() { return null; } querySelectorAll() { return []; } getBoundingClientRect() { return nobox(); }
}
// The script engine is told how large its pictures are, or it would let those that nobody wants lie. But each time it is told it may stop to look for some: one that is given a size again and again (a page set aside for what glows, sixty times a second) is counted once, by its largest
const weigh = (c, n) => { const had = c._hv || 0; if (n > had) { c._hv = n; H.heavy(n - had); } };
class Canvas {
  constructor() { this._i = nid++; this._w = 300; this._h = 150; this._c = null; this._b = H.own(this._i); this.style = style(); }
  get width() { return this._w; } set width(v) { this._w = v | 0; this._size(); }
  get height() { return this._h; } set height(v) { this._h = v | 0; this._size(); }
  _size() { if (this._c) { weigh(this._c, this._w * this._h * 4); this._c._fresh(); if (p > LIM) out(); F[p] = 2; F[p + 1] = on = this._i; F[p + 2] = this._w; F[p + 3] = this._h; p += 4; } }
  getContext(k, o) { if (k !== '2d') return null; if (!this._c) { this._c = new Context(this); this._size(); if (o && o.alpha === false) { to(this._i); F[p++] = 28; F[p++] = 1; } } return this._c; }
  toDataURL() { return ''; } addEventListener() {} removeEventListener() {} after() {} before() {} remove() {} setAttribute() {} getAttribute() { return null; } focus() {} getBoundingClientRect() { return nobox(); }
}
const coming = new Map(), took = (im, w, h) => { if (im._came) { im._came(w, h); return; } if (w) { im._b = H.own(im._i); im.width = im.naturalWidth = w; im.height = im.naturalHeight = h; im.complete = true; } else im._i = 0; const f = w ? im.onload : im.onerror; if (f) f.call(im, { target: im }); };
class Image {
  constructor(w, h) { this._i = 0; this.width = w || 0; this.height = h || 0; this.naturalWidth = this.naturalHeight = 0; this.complete = false; this.onload = this.onerror = null; this._s = ''; this.style = style(); }
  get src() { return this._s; }
  set src(v) {
    this._s = v = String(v); const i = this._i = nid++; if (!v.startsWith('data:')) { coming.set(i, this); H.picture(i, v, true); return; }
    out(); const r = H.image(i, v); setTimeout(() => took(this, r ? r >> 16 : 0, r & 65535), 0);
  }
  addEventListener(k, f) { this['on' + k] = f; }
  decode() { return this.complete ? Promise.resolve() : new Promise((ok, no) => { const a = this.onload, b = this.onerror; this.onload = (e) => { if (a) a.call(this, e); ok(); }; this.onerror = (e) => { if (b) b.call(this, e); no(new Error('no picture')); }; }); }
}
// A picture out of a file is unpacked when it is first drawn, and let go when it is not (canvas.c). One that is wanted at once is asked for as a bitmap, as in a browser: load.c
// unpacks it beside the game, and it stays until it is closed.
class Bitmap {
  constructor(i, w, h) { this._i = i; this._b = H.own(i); this.width = w; this.height = h; H.heavy(w * h * 4); }
  close() { if (this._i) { if (p > LIM) out(); F[p] = 2; F[p + 1] = on = this._i; F[p + 2] = F[p + 3] = 0; p += 4; this._i = 0; } this.width = this.height = 0; }
}
G.createImageBitmap = (im) => new Promise((ok, no) => { if (!im || !im._i) { no(new Error('no picture')); return; } const i = nid++;
  if (im instanceof Image && !im._s.startsWith('data:')) { coming.set(i, { _i: i, _came: (w, h) => (w ? ok(new Bitmap(i, w, h)) : no(new Error('a picture that cannot be read'))) }); H.picture(i, im._s, false); return; }
  if (p > LIM) out(); F[p] = 2; F[p + 1] = on = i; F[p + 2] = im.width; F[p + 3] = im.height; p += 4; const b = new Bitmap(i, im.width, im.height), c = Object.create(Context.prototype); c.canvas = b; c._i = i; c._k = []; c._fresh(); c.drawImage(im, 0, 0); ok(b); });
const CAME = new Int32Array(H.came), arrive = () => { for (let n; (n = H.come()) > 0;) { const l = CAME.slice(0, n * 3); for (let k = 0; k < l.length; k += 3) { const im = coming.get(l[k]); coming.delete(l[k]); if (l[k + 1]) { if (p > LIM) out(); F[p++] = 27; F[p++] = l[k]; } if (im && im._i === l[k]) took(im, l[k + 1], l[k + 2]); else if (l[k + 1]) H.own(l[k]); } } };

// ---- files: they lie in the game's folder. A piece of music is never handed over as bytes, only as its name (music.c reads it as it is played) ----
const SOUND = /\.(ogg|mp3|wav|m4a)([?#].*)?$/i;
const CUTS = /\.bin([?#].*)?$/i;      // (many sounds in one file: the script takes its own out of it, and it is that piece of the file which is unpacked)
class Bytes { constructor(u, from = -1, n = 1) { this._u = u; this._from = from; this.byteLength = n; } slice(a = 0, b = this.byteLength) { return this._from < 0 ? this : new Bytes(this._u, this._from + a, Math.max(0, Math.min(b, this.byteLength) - a)); } }
G.AbortController = class { constructor() { this.signal = { aborted: false, addEventListener() {}, removeEventListener() {} }; } abort() { this.signal.aborted = true; } };
G.Blob = class { constructor(l = [], o = {}) { this._l = l; this.type = o.type || ''; this.size = l.length; } };
G.fetch = (u) => { u = String(u && u.url || u); const ok = H.there(u); if (!ok) H.log('asked for what is not there: ' + u);
  return Promise.resolve({ ok, status: ok ? 200 : 404, url: u, headers: { get: () => null }, json: () => { const v = H.json(u); return v === undefined ? Promise.reject(new SyntaxError('not JSON: ' + u)) : Promise.resolve(v); }, text: () => Promise.resolve(H.text(u)), arrayBuffer: () => (SOUND.test(u) ? Promise.resolve(new Bytes(u)) : ok && CUTS.test(u) ? Promise.resolve(new Bytes(u, 0, H.size(u))) : Promise.reject(new Error('only as text: ' + u))), blob: () => Promise.resolve(new G.Blob([new Bytes(u)])) }); };
G.URL = class { constructor(u) { this.href = String(u).replace(/^(\.\.\/)+/, ''); this.searchParams = new G.URLSearchParams(this.href.split('?')[1] || ''); } toString() { return this.href; } static createObjectURL(b) { const x = b && b._l && b._l[0]; return x instanceof Bytes ? x._u : ''; } static revokeObjectURL() {} };

// ---- time ----
let now = 0, tid = 1, raf = []; const timers = new Map();
G.performance = { now: () => H.now(), timeOrigin: 0 };
G.setTimeout = (f, ms = 0, ...a) => { timers.set(tid, { f, a, at: now + Math.max(0, +ms || 0), every: 0 }); return tid++; };
G.setInterval = (f, ms = 0, ...a) => { ms = Math.max(4, +ms || 0); timers.set(tid, { f, a, at: now + ms, every: ms }); return tid++; };
G.clearTimeout = G.clearInterval = (i) => { timers.delete(i); };
G.requestAnimationFrame = (f) => { raf.push(f); return raf.length; };
G.cancelAnimationFrame = () => {}; G.queueMicrotask = G.queueMicrotask || ((f) => { Promise.resolve().then(f); });

// ---- events ----
const ears = {};
const listen = (k, f) => { (ears[k] = ears[k] || []).push(f); };
const tell = (k, e = {}) => { e.type = k; e.preventDefault = e.stopPropagation = e.stopImmediatePropagation = () => {}; for (const f of ears[k] || []) f(e); };
G.window = G; G.self = G; G.addEventListener = listen; G.removeEventListener = () => {};
G.innerWidth = H.w; G.innerHeight = H.h; G.devicePixelRatio = 1;
G.screen = { width: H.w, height: H.h, orientation: null };
const here = { search: H.query, get href() { return H.id + H.query; }, set href(v) { H.again(); }, pathname: H.id, protocol: 'file:', hostname: '', hash: '', reload: () => H.again(), replace: () => H.again(), assign: () => H.again() }; Object.defineProperty(G, 'location', { get: () => here, set: () => H.again(), configurable: true });
const byId = {}, page = { layers: [] };      // (a game's own script says which canvases lie on its page)
G.document = { readyState: 'loading', lastModified: H.modified || '01/01/2026 00:00:00', hidden: false, visibilityState: 'visible', body: new Element('body'), documentElement: new Element('html'), fullscreenElement: null, addEventListener: listen, removeEventListener() {},
  createElement: (t) => (t === 'canvas' ? new Canvas() : t === 'audio' ? new Audio_() : new Element(t)), getElementById: (i) => byId[i] || (byId[i] = new Element('div')), querySelector: () => null, querySelectorAll: () => [] };
G.matchMedia = (q) => ({ matches: false, media: q, addEventListener() {}, removeEventListener() {}, addListener() {}, removeListener() {} });
G.getComputedStyle = () => ({ paddingLeft: '0px', paddingRight: '0px', paddingTop: '0px', paddingBottom: '0px', getPropertyValue: () => '' });
G.Image = Image; G.ImageData = ImageData;
G.URLSearchParams = class { constructor(s = '') { this.m = new Map(String(s).replace(/^\?/, '').split('&').filter(Boolean).map((x) => { const i = x.indexOf('='); return (i < 0 ? [x, ''] : [x.slice(0, i), x.slice(i + 1)]).map((v) => decodeURIComponent(v.replace(/\+/g, ' '))); })); } get(k) { return this.m.has(k) ? this.m.get(k) : null; } has(k) { return this.m.has(k); } set(k, v) { this.m.set(k, String(v)); } delete(k) { this.m.delete(k); } toString() { return [...this.m].map(([k, v]) => encodeURIComponent(k) + '=' + encodeURIComponent(v)).join('&'); } };
const say = (...a) => H.log(a.map((x) => (x && x.stack ? x + '\n' + x.stack : typeof x === 'object' ? JSON.stringify(x) : String(x))).join(' '));
G.console = { log: say, warn: say, error: say, info: say, debug() {} };

// ---- storage: one file, written when something in it changes ----
let kept = {}; try { kept = JSON.parse(H.kept || '{}'); } catch (e) { kept = {}; }
const keep = () => H.keep(JSON.stringify(kept));
G.localStorage = { getItem: (k) => (Object.prototype.hasOwnProperty.call(kept, k) ? kept[k] : null), setItem: (k, v) => { v = String(v); if (kept[k] !== v) { kept[k] = v; keep(); } }, removeItem: (k) => { if (k in kept) { delete kept[k]; keep(); } }, clear: () => { kept = {}; keep(); } };

// ---- pads: H.pads holds 4 of them, [there, 4 axes, 17 buttons] each ----
const P = H.pads, pads = [0, 1, 2, 3].map((i) => ({ index: i, id: 'Xbox 360 Controller (STANDARD GAMEPAD Vendor: 045e Product: 028e)', mapping: 'standard', connected: true, timestamp: 0, axes: [0, 0, 0, 0], buttons: Array.from({ length: 17 }, () => ({ pressed: false, touched: false, value: 0 })),
  vibrationActuator: { type: 'dual-rumble', playEffect: (k, o) => { H.rumble(i, o.strongMagnitude || 0, o.weakMagnitude || 0, o.duration || 0); return Promise.resolve('complete'); }, reset() { return Promise.resolve('complete'); } } }));
G.navigator = { maxTouchPoints: 0, userAgent: 'VelscourVesper Chrome/130.0', language: 'en', getGamepads: () => pads.map((q, i) => (P[i * 22] ? q : null)) };
const poll = () => { for (let i = 0; i < 4; i++) { const o = i * 22; if (!P[o]) continue; const q = pads[i]; q.timestamp = now; for (let k = 0; k < 4; k++) q.axes[k] = P[o + 1 + k]; for (let k = 0; k < 17; k++) { const b = q.buttons[k], v = P[o + 5 + k]; b.value = v; b.pressed = b.touched = v > 0.1; } } };

// ---- Web Audio: orders for synth.c, numbers as there ----
const D = new Float64Array(H.synth); let q = 0, an = 1, aw = 0, clock = 0;
const send = () => { if (q) { H.play(q); q = 0; } };
const need = () => { if (q > D.length - 16) send(); };
class Param {
  constructor(n, i, v) { this._n = n; this._i = i; this._v = v; }
  get value() { return this._v; }
  set value(v) { this._v = +v; need(); D[q++] = 5; D[q++] = this._n; D[q++] = this._i; D[q++] = this._v; D[q++] = clock; }
  _e(k, v, t, c) { need(); this._v = v; D[q++] = 6; D[q++] = this._n; D[q++] = this._i; D[q++] = k; D[q++] = v; D[q++] = t; D[q++] = c; return this; }
  setValueAtTime(v, t) { return this._e(0, v, t, 0); }
  linearRampToValueAtTime(v, t) { return this._e(1, v, t, 0); }
  exponentialRampToValueAtTime(v, t) { return this._e(2, v, t, 0); }
  setTargetAtTime(v, t, c) { return this._e(3, v, t, c); }
  cancelScheduledValues(t) { need(); D[q++] = 14; D[q++] = this._n; D[q++] = this._i; D[q++] = t; return this; }
}
class Node {
  constructor(c, kind) { this.context = c; this._n = an++; need(); D[q++] = 1; D[q++] = this._n; D[q++] = kind; }
  connect(d) { need(); if (d instanceof Param) { D[q++] = 3; D[q++] = this._n; D[q++] = d._n; D[q++] = d._i; } else { D[q++] = 2; D[q++] = this._n; D[q++] = d._n; } return d; }
  disconnect() { need(); D[q++] = 4; D[q++] = this._n; }
  _s(k, v) { need(); D[q++] = k; D[q++] = this._n; D[q++] = v; }
}
const BASIC = { sine: 0, square: 1, sawtooth: 2, triangle: 3 }, FILTER = { lowpass: 0, highpass: 1, bandpass: 2, peaking: 3 };
class Gain extends Node { constructor(c) { super(c, 0); this.gain = new Param(this._n, 0, 1); } }
class Osc extends Node {
  constructor(c) { super(c, 1); this.frequency = new Param(this._n, 0, 440); this.detune = new Param(this._n, 1, 0); this._t = 'sine'; this._f = null; this._end = -1; }
  get onended() { return this._f; } set onended(f) { if (f && !this._f && this._end >= 0) ends.push([this._end, this]); this._f = f; }
  get type() { return this._t; } set type(v) { if (BASIC[v] === undefined) { say('no such wave: ' + v); return; } this._t = v; this._s(9, BASIC[v]); }
  setPeriodicWave(w) { this._t = 'custom'; this._s(9, 4 + w._w); }
  start(t = 0) { need(); D[q++] = 7; D[q++] = this._n; D[q++] = Math.max(t, 0); D[q++] = 0; }
  stop(t = 0) { t = Math.max(t, clock); this._s(8, t); if (this._end < 0 && this._f) ends.push([t, this]); this._end = t; }
}
class Biquad extends Node { constructor(c) { super(c, 2); this.frequency = new Param(this._n, 0, 350); this.Q = new Param(this._n, 1, 1); this.gain = new Param(this._n, 2, 0); this._t = 'lowpass'; } get type() { return this._t; } set type(v) { if (FILTER[v] === undefined) { say('no such filter: ' + v); return; } this._t = v; this._s(10, FILTER[v]); } }
class Delay extends Node { constructor(c) { super(c, 3); this.delayTime = new Param(this._n, 0, 0); } }
class Compressor extends Node { constructor(c) { super(c, 4); ['threshold', 'knee', 'ratio', 'attack', 'release'].forEach((k, i) => { this[k] = new Param(this._n, i, [-24, 30, 12, 0.003, 0.25][i]); }); } }
class Player extends Node {
  constructor(c) { super(c, 5); this._to = []; this._r = null; this.buffer = null; this.loop = false; this.onended = null; this.playbackRate = new Param(this._n, 0, 1); }
  start(t = 0, off = 0) { const b = this.buffer; if (b && b._song) { this._say(t, off); return; } if (b && b._snd) { H.want(b._snd); this._s(11, -b._snd); } else if (b) { if (b._b < 0) lay_(b); used[b._b] = ++uses; this._s(11, b._b); } if (b && !this.loop) ends.push([Math.max(t, clock) + (b.duration - off) / Math.max(0.01, this.playbackRate.value), this]); if (this.loop) this._s(12, 1); need(); D[q++] = 7; D[q++] = this._n; D[q++] = Math.max(t, 0); D[q++] = off; }
  _say(t, off) { const s = this._r = new Song(this.context, false), at = Math.max(t, clock), [h, sec] = H.song(this.buffer._song, this.loop, off); for (const d of this._to) s.connect(d); s._play(h, true); need(); D[q++] = 7; D[q++] = s._n; D[q++] = at; D[q++] = 0; if (!this.loop) ends.push([at + sec - off, this]); }
  connect(d) { this._to.push(d); return super.connect(d); }
  disconnect() { super.disconnect(); if (this._r) this._r._s(8, 0); this._to.length = 0; }
  stop(t = 0) { this._s(8, Math.max(t, clock)); if (this._r) this._r._s(8, Math.max(t, clock)); for (const e of ends) if (e[1] === this) e[0] = Math.min(e[0], Math.max(t, clock)); }
}
const ends = [];      // what will be over: [when, whom to tell]
const lies = [], used = []; let uses = 0; const lay_ = (b) => { let i = lies.length; if (i === 64) { i = 0; for (let k = 1; k < 64; k++) if (used[k] < used[i]) i = k; lies[i]._b = -1; } lies[i] = b; b._b = i; H.wave(i, b._d[0], b.sampleRate); };      // synth.c keeps 64 of the game's own; the one that was not heard for longest makes room
class Song extends Node {      // what plays a recording: one that starts once (a buffer unpacked from a file), or an <audio>, which stays
  constructor(c, el) { super(c, 8); this._el = el; }
  _play(i, on) { need(); D[q++] = 15; D[q++] = this._n; D[q++] = i; D[q++] = on ? 1 : 0; D[q++] = this._el ? 1 : 0; }
  disconnect() { need(); D[q++] = 16; D[q++] = this._n; }
}
class Audio_ extends Element {      // where it stands: _at when it was last set going, and what the clock has gone since then
  constructor(u) { super('audio'); this.loop = this.muted = false; this.volume = 1; this.preload = 'auto'; this.duration = NaN; this.onended = this.onerror = null; this._u = u || ''; this._h = 0; this._n = null; this._p = true; this._at = this._since = 0; }
  get src() { return this._u; } set src(v) { this._u = String(v); this._shut(); this._at = 0; this._p = true; this.duration = NaN; }
  get readyState() { return this._u ? 4 : 0; } get ended() { return !this.loop && this._where() >= this.duration - 0.02; } get paused() { return this._p || this.ended; }
  _where() { const t = this._at + (this._p ? 0 : clock - this._since); return this.duration > 0 ? (this.loop ? t % this.duration : Math.min(t, this.duration)) : t; }
  get currentTime() { return this._where(); } set currentTime(v) { const on = !this.paused; this._shut(); this._at = Math.max(0, +v || 0); this._p = true; if (on) this.play().catch(() => {}); }
  removeAttribute(k) { if (k === 'src') this.src = ''; } load() {} canPlayType(t) { return /ogg/.test(t) ? 'probably' : ''; }
  _shut() { if (this._h && this._n) this._n._play(0, false); this._h = 0; }
  play() { if (this.ended) { this._shut(); this._at = 0; this._p = true; } if (!this._h) { if (!this._u || !this._n) return Promise.reject(new Error('nothing to play')); [this._h, this.duration] = H.song(this._u, !!this.loop, this._at); if (!this._h) { const e = new Error('no such sound'); e.name = 'NotSupportedError'; return Promise.reject(e); } } if (this._p) { this._p = false; this._since = clock; } this._n._play(this._h, true); return Promise.resolve(); }
  pause() { this._at = this._where(); this._p = true; if (this._h && this._n) this._n._play(this._h, false); }
}
G.Audio = Audio_;
const unpack = (b, ok, no) => { const u = b && b._u; if (u && b._from >= 0) { const [h, sec] = H.sound(u, b._from, b.byteLength); if (h) { H.want(h); const r = { _song: '', _snd: h, _d: [], duration: sec, length: Math.round(sec * H.rate), sampleRate: H.rate, numberOfChannels: 2, getChannelData: () => new Float32Array(0) }; if (ok) ok(r); return Promise.resolve(r); } }
  if (!u || !/\.ogg/i.test(u) || !H.there(u)) { const e = new Error('cannot be unpacked'); e.name = 'EncodingError'; if (no) no(e); return Promise.reject(e); } let [h, sec] = H.sound(u); const s = sec > 0 && sec <= 16 ? h : 0; if (!s) { [h, sec] = H.song(u, false, 0); H.unsong(h); } const r = { _song: s ? '' : u, _snd: s, _d: [], duration: sec, length: Math.round(sec * H.rate), sampleRate: H.rate, numberOfChannels: 2, getChannelData: () => new Float32Array(0) }; if (ok) ok(r); return Promise.resolve(r); };
class Panner extends Node { constructor(c) { super(c, 6); this.pan = new Param(this._n, 0, 0); } }
G.AudioContext = class {
  constructor() { this.sampleRate = H.rate; this.state = 'running'; this.onstatechange = null; this.destination = new Node(this, 7); clock = H.clock(); }
  get currentTime() { return clock; }
  resume() { this.state = 'running'; need(); D[q++] = 13; D[q++] = 0; return Promise.resolve(); }
  suspend() { this.state = 'suspended'; need(); D[q++] = 13; D[q++] = 1; return Promise.resolve(); }
  createGain() { return new Gain(this); } createOscillator() { return new Osc(this); } createBiquadFilter() { return new Biquad(this); } createDelay() { return new Delay(this); } createDynamicsCompressor() { return new Compressor(this); } createBufferSource() { return new Player(this); } createStereoPanner() { return new Panner(this); } createMediaElementSource(el) { return (el._n = new Song(this, el)); } decodeAudioData(b, ok, no) { return unpack(b, ok, no); } close() { return this.suspend(); }
  createBuffer(ch, n, r) { const d = Array.from({ length: ch }, () => new Float32Array(n)); return { _d: d, _b: -1, length: n, sampleRate: r, duration: n / r, numberOfChannels: ch, getChannelData: (i) => d[i] }; }
  createPeriodicWave(re, im) { const n = Math.min(64, re.length), a = new Float32Array(n * 2); a.set(re.subarray(0, n)); a.set(im.subarray(0, n), n); H.wave(-1 - aw, a); return { _w: aw++ }; }
};
G.OfflineAudioContext = class { constructor(c, n, r) { this.sampleRate = r; this.destination = null; } decodeAudioData(b, ok, no) { return unpack(b, ok, no); } };

// ---- what page.c calls ----
// a canvas that lies on the page: where its style puts it, unless `seen` says it is hidden
const px = (v) => parseFloat(v) || 0, lay = (i, l) => { const c = l.canvas, s = c.style, o = i * 8; H.show[o] = c._i; H.show[o + 1] = px(s.left); H.show[o + 2] = px(s.top); H.show[o + 3] = px(s.width); H.show[o + 4] = px(s.height); H.show[o + 5] = !l.seen || l.seen() ? 1 : 0; };
H.on.frame = (t) => {      // one picture
  now = t; clock = H.clock(); G.__then = H.now(); poll(); arrive(); for (let i = ends.length - 1; i >= 0; i--) if (ends[i][0] <= clock) { const n = ends.splice(i, 1)[0][1]; if (n.onended) n.onended({ target: n }); }
  for (const [i, x] of timers) if (x.at <= now) { if (x.every) { x.at += x.every; if (x.at < now) x.at = now + x.every; } else timers.delete(i); x.f(...x.a); }
  const l = raf; raf = []; for (let i = 0; i < l.length; i++) l[i](t);
  for (let i = 0; i < page.layers.length; i++) lay(i, page.layers[i]); out(); send();
};
H.on.ready = () => { document.readyState = 'interactive'; tell('DOMContentLoaded'); document.readyState = 'complete'; tell('load'); out(); send(); };
H.on.key = (code, down) => { clock = H.clock(); const m = /^(?:Key|Digit)(.)$/.exec(code); tell(down ? 'keydown' : 'keyup', { code, key: m ? m[1].toLowerCase() : code === 'Space' ? ' ' : code, repeat: false }); send(); };
H.on.size = (w, h) => { G.innerWidth = G.screen.width = w; G.innerHeight = G.screen.height = h; tell('resize'); out(); };
H.on.settle = () => { const n = coming.size; arrive(); out(); return n; };
H.on.end = () => { tell('pagehide'); };
H.on.flush = () => { out(); send(); };
//@full (a fuller page, where a game needs one: games/velscour/, put in here when it is built)
G.__page = { H, G, Canvas, Element, byId, page, out, job: (c, n) => { to(c._i); F[p++] = 41; F[p++] = n; }, send, tell, listen, now: () => now };
})();
