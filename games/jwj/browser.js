// What a page finds around it, for Jump World Jamie: canvases (canvas.c draws them), Web Audio (synth.c plays it), pads, a keyboard, storage, timers.
// Only what the game asks for. `__host` is main.c's side; it is gone once this has run.
'use strict';
(() => {
const G = globalThis, H = G.__host; delete G.__host;
const LIM = 1024, CAP = H.words;

// ---- orders for canvas.c: words in a block, a number or a colour each. Op numbers as in canvas.c ----
const blocks = H.blocks.map((b) => [new Float32Array(b), new Uint32Array(b)]);
let F = blocks[0][0], U = blocks[0][1], p = 0, on = 0, nid = 1;
const out = () => { if (p) { const b = blocks[H.go(p)]; F = b[0]; U = b[1]; p = 0; } };
const to = (i) => { if (p > LIM) out(); if (on !== i) { F[p++] = 1; F[p++] = on = i; } };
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
const COMP = { 'source-over': 0, lighter: 1, 'source-in': 2, 'source-atop': 3, 'destination-in': 4, multiply: 5, 'destination-out': 6, 'destination-over': 7, copy: 8 };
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
    else if (v && v._p) { this._f = v; to(this._i); F[p++] = 25; F[p++] = v._p._i; }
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
  fillRect(x, y, w, h) { to(this._i); F[p] = 3; F[p + 1] = x; F[p + 2] = y; F[p + 3] = w; F[p + 4] = h; p += 5; }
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
  createPattern(c) { return { _p: c }; }
  createImageData(w, h) { return typeof w === 'object' ? new ImageData(w.width, w.height) : new ImageData(w, h); }
  putImageData(d, x, y) {      // the dots go along with the order, in strips
    const w = d.width, h = d.height, s = new Uint32Array(d.data.buffer, d.data.byteOffset, w * h), most = Math.max(1, Math.floor((CAP - LIM - 64) / w));
    for (let r = 0; r < h; r += most) { const n = Math.min(most, h - r); if (p + n * w + 8 > CAP) out(); to(this._i); F[p] = 24; F[p + 1] = w; F[p + 2] = n; F[p + 3] = x; F[p + 4] = y + r; U.set(s.subarray(r * w, (r + n) * w), p + 5); p += 5 + n * w; }
  }
  getImageData(x, y, w, h) { const d = new ImageData(w, h); out(); H.read(this._i, x, y, w, h, d.data); return d; }
}
const style = () => ({ setProperty() {}, removeProperty() {} });
const nobox = () => ({ left: 0, top: 0, right: 0, bottom: 0, width: 0, height: 0, x: 0, y: 0 });
class Element {
  constructor(tag) { this.tagName = tag.toUpperCase(); this.style = style(); this.dataset = {}; this.children = []; this.offsetWidth = this.offsetHeight = 0; const s = new Set(); this.classList = { add: (...a) => a.forEach((c) => s.add(c)), remove: (...a) => a.forEach((c) => s.delete(c)), contains: (c) => s.has(c), toggle: (c, v) => { if (v === undefined) v = !s.has(c); if (v) s.add(c); else s.delete(c); return v; } }; }
  addEventListener() {} removeEventListener() {} appendChild(c) { return c; } insertBefore(c) { return c; } remove() {} setAttribute() {} getAttribute() { return null; } querySelector() { return null; } querySelectorAll() { return []; } getBoundingClientRect() { return nobox(); }
}
class Canvas {
  constructor() { this._i = nid++; this._w = 300; this._h = 150; this._c = null; this._b = H.own(this._i); this.style = style(); }
  get width() { return this._w; } set width(v) { this._w = v | 0; this._size(); }
  get height() { return this._h; } set height(v) { this._h = v | 0; this._size(); }
  _size() { if (this._c) { this._c._fresh(); if (p > LIM) out(); F[p] = 2; F[p + 1] = on = this._i; F[p + 2] = this._w; F[p + 3] = this._h; p += 4; } }
  getContext(k) { if (k !== '2d') return null; if (!this._c) { this._c = new Context(this); this._size(); } return this._c; }
  toDataURL() { return ''; } addEventListener() {} getBoundingClientRect() { return nobox(); }
}
// the canvas on the page: nothing is drawn on it but the small one, larger; the graphics chip does that
const page = new Element('canvas'), show = H.show; page.width = H.w; page.height = H.h;
page.getContext = () => ({ canvas: page, imageSmoothingEnabled: false, fillStyle: '#000', fillRect() {}, drawImage(c, sx, sy, sw, sh, dx, dy, dw, dh) { show[0] = c._i; show[1] = dx; show[2] = dy; show[3] = dw; show[4] = dh; } });
class Image {
  constructor() { this._i = 0; this.width = this.height = this.naturalWidth = this.naturalHeight = 0; this.complete = false; this.onload = this.onerror = null; this._s = ''; }
  get src() { return this._s; }
  set src(v) {
    this._s = v; const i = nid++; out(); const r = H.image(i, v);
    if (r) { this._i = i; this._b = H.own(i); this.width = this.naturalWidth = r >> 16; this.height = this.naturalHeight = r & 65535; this.complete = true; }
    setTimeout(() => { const f = r ? this.onload : this.onerror; if (f) f.call(this, { target: this }); }, 0);
  }
  addEventListener(k, f) { this['on' + k] = f; }
  decode() { return Promise.resolve(); }
}

// ---- time ----
let now = 0, tid = 1, raf = []; const timers = new Map();
G.performance = { now: () => H.now(), timeOrigin: 0 };
G.setTimeout = (f, ms = 0, ...a) => { timers.set(tid, { f, a, at: now + Math.max(0, +ms || 0), every: 0 }); return tid++; };
G.setInterval = (f, ms = 0, ...a) => { ms = Math.max(4, +ms || 0); timers.set(tid, { f, a, at: now + ms, every: ms }); return tid++; };
G.clearTimeout = G.clearInterval = (i) => { timers.delete(i); };
G.requestAnimationFrame = (f) => { raf.push(f); return raf.length; };
G.cancelAnimationFrame = () => {};

// ---- events ----
const ears = {};
const listen = (k, f) => { (ears[k] = ears[k] || []).push(f); };
const tell = (k, e = {}) => { e.type = k; e.preventDefault = e.stopPropagation = () => {}; for (const f of ears[k] || []) f(e); };
G.window = G; G.self = G; G.addEventListener = listen; G.removeEventListener = () => {};
G.innerWidth = H.w; G.innerHeight = H.h; G.devicePixelRatio = 1;
G.screen = { width: H.w, height: H.h, orientation: null };
G.location = { search: H.query, href: 'jwj' + H.query, protocol: 'file:', hostname: '', hash: '' };
const byId = { game: page };
G.document = { readyState: 'loading', hidden: false, visibilityState: 'visible', body: new Element('body'), documentElement: new Element('html'), fullscreenElement: null, addEventListener: listen, removeEventListener() {},
  createElement: (t) => (t === 'canvas' ? new Canvas() : new Element(t)), getElementById: (i) => byId[i] || (byId[i] = new Element('div')), querySelector: () => null, querySelectorAll: () => [] };
G.getComputedStyle = () => ({ paddingLeft: '0px', paddingRight: '0px', paddingTop: '0px', paddingBottom: '0px', getPropertyValue: () => '' });
G.Image = Image; G.ImageData = ImageData;
G.URLSearchParams = class { constructor(s = '') { this.m = new Map(String(s).replace(/^\?/, '').split('&').filter(Boolean).map((x) => { const i = x.indexOf('='); return (i < 0 ? [x, ''] : [x.slice(0, i), x.slice(i + 1)]).map((v) => decodeURIComponent(v.replace(/\+/g, ' '))); })); } get(k) { return this.m.has(k) ? this.m.get(k) : null; } has(k) { return this.m.has(k); } set(k, v) { this.m.set(k, String(v)); } };
const say = (...a) => H.log(a.map((x) => (x && x.stack ? x + '\n' + x.stack : typeof x === 'object' ? JSON.stringify(x) : String(x))).join(' '));
G.console = { log: say, warn: say, error: say, info: say, debug() {} };

// ---- storage: one file, written when something in it changes ----
let kept = {}; try { kept = JSON.parse(H.kept || '{}'); } catch (e) { kept = {}; }
const keep = () => H.keep(JSON.stringify(kept));
G.localStorage = { getItem: (k) => (Object.prototype.hasOwnProperty.call(kept, k) ? kept[k] : null), setItem: (k, v) => { v = String(v); if (kept[k] !== v) { kept[k] = v; keep(); } }, removeItem: (k) => { if (k in kept) { delete kept[k]; keep(); } }, clear: () => { kept = {}; keep(); } };

// ---- pads: H.pads holds 4 of them, [there, 4 axes, 17 buttons] each ----
const P = H.pads, pads = [0, 1, 2, 3].map((i) => ({ index: i, id: 'Xbox 360 Controller (STANDARD GAMEPAD Vendor: 045e Product: 028e)', mapping: 'standard', connected: true, timestamp: 0, axes: [0, 0, 0, 0], buttons: Array.from({ length: 17 }, () => ({ pressed: false, touched: false, value: 0 })),
  vibrationActuator: { type: 'dual-rumble', playEffect: (k, o) => { H.rumble(i, o.strongMagnitude || 0, o.weakMagnitude || 0, o.duration || 0); return Promise.resolve('complete'); }, reset() { return Promise.resolve('complete'); } } }));
G.navigator = { maxTouchPoints: 0, userAgent: 'VelscourVesper', language: 'en', getGamepads: () => pads.map((q, i) => (P[i * 22] ? q : null)) };
const poll = () => { for (let i = 0; i < 4; i++) { const o = i * 22; if (!P[o]) continue; const q = pads[i]; q.timestamp = now; for (let k = 0; k < 4; k++) q.axes[k] = P[o + 1 + k]; for (let k = 0; k < 17; k++) { const b = q.buttons[k], v = P[o + 5 + k]; b.value = v; b.pressed = b.touched = v > 0.1; } } };

// ---- Web Audio: orders for synth.c, numbers as there ----
const D = new Float64Array(H.synth); let q = 0, an = 1, ab = 0, aw = 0, clock = 0;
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
const BASIC = { sine: 0, square: 1, sawtooth: 2, triangle: 3 }, FILTER = { lowpass: 0, highpass: 1, bandpass: 2 };
class Gain extends Node { constructor(c) { super(c, 0); this.gain = new Param(this._n, 0, 1); } }
class Osc extends Node {
  constructor(c) { super(c, 1); this.frequency = new Param(this._n, 0, 440); this.detune = new Param(this._n, 1, 0); this._t = 'sine'; this.onended = null; }
  get type() { return this._t; } set type(v) { if (BASIC[v] === undefined) { say('no such wave: ' + v); return; } this._t = v; this._s(9, BASIC[v]); }
  setPeriodicWave(w) { this._t = 'custom'; this._s(9, 4 + w._w); }
  start(t = 0) { need(); D[q++] = 7; D[q++] = this._n; D[q++] = Math.max(t, 0); D[q++] = 0; }
  stop(t = 0) { this._s(8, Math.max(t, clock)); }
}
class Biquad extends Node { constructor(c) { super(c, 2); this.frequency = new Param(this._n, 0, 350); this.Q = new Param(this._n, 1, 1); this._t = 'lowpass'; } get type() { return this._t; } set type(v) { if (FILTER[v] === undefined) { say('no such filter: ' + v); return; } this._t = v; this._s(10, FILTER[v]); } }
class Delay extends Node { constructor(c) { super(c, 3); this.delayTime = new Param(this._n, 0, 0); } }
class Compressor extends Node { constructor(c) { super(c, 4); ['threshold', 'knee', 'ratio', 'attack', 'release'].forEach((k, i) => { this[k] = new Param(this._n, i, [-24, 30, 12, 0.003, 0.25][i]); }); } }
class Player extends Node {
  constructor(c) { super(c, 5); this.buffer = null; this.loop = false; this.onended = null; this.playbackRate = { value: 1, setValueAtTime() {}, exponentialRampToValueAtTime() {}, linearRampToValueAtTime() {} }; }
  start(t = 0, off = 0) { const b = this.buffer; if (b && b._b < 0) { b._b = ab++; H.wave(b._b, b._d[0]); } if (b) this._s(11, b._b); if (this.loop) this._s(12, 1); need(); D[q++] = 7; D[q++] = this._n; D[q++] = Math.max(t, 0); D[q++] = off; }
  stop(t = 0) { this._s(8, Math.max(t, clock)); }
}
class Panner extends Node { constructor(c) { super(c, 6); this.pan = new Param(this._n, 0, 0); } }
G.AudioContext = class {
  constructor() { this.sampleRate = H.rate; this.state = 'running'; this.destination = new Node(this, 7); clock = H.clock(); }
  get currentTime() { return clock; }
  resume() { this.state = 'running'; need(); D[q++] = 13; D[q++] = 0; return Promise.resolve(); }
  suspend() { this.state = 'suspended'; need(); D[q++] = 13; D[q++] = 1; return Promise.resolve(); }
  createGain() { return new Gain(this); } createOscillator() { return new Osc(this); } createBiquadFilter() { return new Biquad(this); } createDelay() { return new Delay(this); } createDynamicsCompressor() { return new Compressor(this); } createBufferSource() { return new Player(this); } createStereoPanner() { return new Panner(this); }
  createBuffer(ch, n, r) { const d = Array.from({ length: ch }, () => new Float32Array(n)); return { _d: d, _b: -1, length: n, sampleRate: r, duration: n / r, numberOfChannels: ch, getChannelData: (i) => d[i] }; }
  createPeriodicWave(re, im) { const n = Math.min(64, re.length), a = new Float32Array(n * 2); a.set(re.subarray(0, n)); a.set(im.subarray(0, n), n); H.wave(-1 - aw, a); return { _w: aw++ }; }
};

// ---- what tools/jwj_pack.py has handed over ----
G.__fast = { light: H.light, dark: H.dark }; if (H.dump) G.__dump = H.dump;
if (H.baked) { let m = null, a = null; const read = () => { if (!m) { m = JSON.parse(H.mapinfo()); a = H.map(); } return m; };
  G.__baked = { planes: (n) => { read(); return [0, 1, 2, 3, 4, 5, 6].map((i) => new Uint8Array(a, i * n, n)); }, get samples() { return read().samples; },
    world: (c) => { read(); out(); H.spread(c._i, 7, m.w, m.h, new Uint32Array(m.land)); c._c._fresh(); c._c._s = true; c._c.imageSmoothingEnabled = false; }, water: (k, x, y, d) => { read(); if (!m.wet) m.wet = new Uint32Array(m.water); H.water(8 + k, x, y, m.w, m.h, m.wet, d); } }; }

// ---- what main.c calls ----
H.on.frame = (t) => {      // one picture
  now = t; clock = H.clock(); poll();
  for (const [i, x] of timers) if (x.at <= now) { if (x.every) { x.at += x.every; if (x.at < now) x.at = now + x.every; } else timers.delete(i); x.f(...x.a); }
  const l = raf; raf = []; for (let i = 0; i < l.length; i++) l[i](t);
  out(); send();
};
// After every fall the game paints its level again, from the first stone to the last: a second and more on a small processor. What it paints hangs on the tiles
// alone and nobody draws on it afterwards, so the last few are kept (24 MB at most).
const remember = (J) => {
  if (!J || !J.tiles || !J.tiles.prerender) return; const paint = J.tiles.prerender, old = []; J.tiles.prerender = function (r) {
    if (!(r.tiles instanceof Uint8Array && r.bg instanceof Uint8Array)) return paint.call(this, r); const same = (a, b) => { for (let i = 0; i < a.length; i++) if (a[i] !== b[i]) return false; return true; }, open = !!(r.def && r.def.openTop);
    let i = old.findIndex((o) => o.theme === r.theme && o.w === r.w && o.h === r.h && o.open === open && same(o.tiles, r.tiles) && same(o.bg, r.bg)), o; if (i >= 0) o = old.splice(i, 1)[0]; else { const tiles = r.tiles.slice(), bg = r.bg.slice(); paint.call(this, r); o = { theme: r.theme, w: r.w, h: r.h, open, tiles, bg, back: r.backCanvas, front: r.terrainCanvas }; }
    r.backCanvas = o.back; r.terrainCanvas = o.front; old.unshift(o); let n = 0; for (i = 0; i < old.length; i++) { n += old[i].w * old[i].h * 2048; if (i && n > 24e6) { old.length = i; break; } }
  };
};
H.on.ready = () => { remember(G.J); document.readyState = 'interactive'; tell('DOMContentLoaded'); document.readyState = 'complete'; tell('load'); out(); send(); };
H.on.key = (code, down) => { clock = H.clock(); tell(down ? 'keydown' : 'keyup', { code, key: code, repeat: false }); send(); };
H.on.size = (w, h) => { page.width = G.innerWidth = G.screen.width = w; page.height = G.innerHeight = G.screen.height = h; tell('resize'); out(); };
H.on.flush = () => { out(); send(); };
})();
