// The whole 2D context (page.js has only what Vesperwrithe and Jamie ask for). It stands inside page.js, where its last lines are (`//@full` there), and speaks to canvas.c with the same orders.
// The state is kept here and told only when something is drawn with it: a game says `save`, `translate`, `globalAlpha` far oftener than it matters. Only a clip is saved and restored over there.
// Orders: 29 quad 30 cubic 31 round box 32 gradient 33 stroke 34 tile 35 text 36 box shadow 37 changed part 38 drawn by the chip 39 colours through a table, soft 40 the game's own change of colours.
const CSSC = {}; 'aliceblue f0f8ff antiquewhite faebd7 aqua 00ffff aquamarine 7fffd4 azure f0ffff beige f5f5dc bisque ffe4c4 black 000000 blanchedalmond ffebcd blue 0000ff blueviolet 8a2be2 brown a52a2a burlywood deb887 cadetblue 5f9ea0 chartreuse 7fff00 chocolate d2691e coral ff7f50 cornflowerblue 6495ed cornsilk fff8dc crimson dc143c cyan 00ffff darkblue 00008b darkcyan 008b8b darkgoldenrod b8860b darkgray a9a9a9 darkgreen 006400 darkgrey a9a9a9 darkkhaki bdb76b darkmagenta 8b008b darkolivegreen 556b2f darkorange ff8c00 darkorchid 9932cc darkred 8b0000 darksalmon e9967a darkseagreen 8fbc8f darkslateblue 483d8b darkslategray 2f4f4f darkturquoise 00ced1 darkviolet 9400d3 deeppink ff1493 deepskyblue 00bfff dimgray 696969 dimgrey 696969 dodgerblue 1e90ff firebrick b22222 floralwhite fffaf0 forestgreen 228b22 fuchsia ff00ff gainsboro dcdcdc ghostwhite f8f8ff gold ffd700 goldenrod daa520 gray 808080 green 008000 greenyellow adff2f grey 808080 honeydew f0fff0 hotpink ff69b4 indianred cd5c5c indigo 4b0082 ivory fffff0 khaki f0e68c lavender e6e6fa lawngreen 7cfc00 lemonchiffon fffacd lightblue add8e6 lightcoral f08080 lightcyan e0ffff lightgray d3d3d3 lightgreen 90ee90 lightgrey d3d3d3 lightpink ffb6c1 lightsalmon ffa07a lightseagreen 20b2aa lightskyblue 87cefa lightyellow ffffe0 lime 00ff00 limegreen 32cd32 linen faf0e6 magenta ff00ff maroon 800000 mediumblue 0000cd mediumpurple 9370db midnightblue 191970 mintcream f5fffa mistyrose ffe4e1 moccasin ffe4b5 navajowhite ffdead navy 000080 oldlace fdf5e6 olive 808000 orange ffa500 orangered ff4500 orchid da70d6 palegoldenrod eee8aa palegreen 98fb98 paleturquoise afeeee papayawhip ffefd5 peachpuff ffdab9 peru cd853f pink ffc0cb plum dda0dd powderblue b0e0e6 purple 800080 rebeccapurple 663399 red ff0000 rosybrown bc8f8f royalblue 4169e1 saddlebrown 8b4513 salmon fa8072 sandybrown f4a460 seagreen 2e8b57 seashell fff5ee sienna a0522d silver c0c0c0 skyblue 87ceeb slateblue 6a5acd slategray 708090 snow fffafa springgreen 00ff7f steelblue 4682b4 tan d2b48c teal 008080 thistle d8bfd8 tomato ff6347 turquoise 40e0d0 violet ee82ee wheat f5deb3 white ffffff whitesmoke f5f5f5 yellow ffff00 yellowgreen 9acd32'.split(' ').forEach((w, i, a) => { if (i & 1) { const n = parseInt(w, 16); CSSC[a[i - 1]] = (0xff000000 | (n & 255) << 16 | (n & 0xff00) | n >> 16) >>> 0; } }); CSSC.transparent = 0;
const by = (v) => (v <= 0 ? 0 : v >= 255 ? 255 : Math.round(v)), hue2 = (p, q, t) => { if (t < 0) t += 1; if (t > 1) t -= 1; return t < 1 / 6 ? p + (q - p) * 6 * t : t < 1 / 2 ? q : t < 2 / 3 ? p + (q - p) * (2 / 3 - t) * 6 : p; };
const inks = new Map();
const ink = (s) => {      // any colour CSS knows -> 0xAABBGGRR, or undefined
  let c = inks.get(s); if (c !== undefined) return c; if (typeof s !== 'string') return undefined; const t = s.trim();
  if (t[0] === '#') c = /^#([\da-f]{3,4}|[\da-f]{6}|[\da-f]{8})$/i.test(t) ? colour(t) : undefined;
  else { const m = /^(rgb|hsl)a?\(([^()]*)\)$/i.exec(t); if (m) {
    const v = m[2].split(/[\s,/]+/).filter(Boolean); if (v.length < 3) return undefined; let a = v[3] === undefined ? 1 : parseFloat(v[3]); if (v[3] && v[3].endsWith('%')) a /= 100; const A = by(a * 255); let r, g, b;
    if (m[1].toLowerCase() === 'rgb') [r, g, b] = v.slice(0, 3).map((x) => (x.endsWith('%') ? parseFloat(x) * 2.55 : parseFloat(x))); else { const h = (((parseFloat(v[0]) * (/turn$/.test(v[0]) ? 360 : /[^g]rad$/.test(v[0]) ? 57.29578 : 1)) % 360) + 360) % 360 / 360, S = Math.max(0, Math.min(1, parseFloat(v[1]) / 100)), l = Math.max(0, Math.min(1, parseFloat(v[2]) / 100)), Q = l < 0.5 ? l * (1 + S) : l + S - l * S, P0 = 2 * l - Q; r = hue2(P0, Q, h + 1 / 3) * 255; g = hue2(P0, Q, h) * 255; b = hue2(P0, Q, h - 1 / 3) * 255; }
    if (r === r && g === g && b === b && A === A) c = (A << 24 | by(b) << 16 | by(g) << 8 | by(r)) >>> 0;
  } else { const k = CSSC[t.toLowerCase()]; c = k; } }
  if (c === undefined || c !== c) return undefined; if (inks.size > 8000) inks.clear(); inks.set(s, c); return c;
};
const hex2 = (v) => (v < 16 ? '0' : '') + v.toString(16), named = (c) => { const a = c >>> 24, r = c & 255, g = c >> 8 & 255, b = c >> 16 & 255; return a === 255 ? '#' + hex2(r) + hex2(g) + hex2(b) : `rgba(${r}, ${g}, ${b}, ${+(Math.round(a / 255 * 100) / 100 * 255 + 0.5 | 0) === a ? Math.round(a / 255 * 100) / 100 : Math.round(a / 255 * 1000) / 1000})`; };

class DOMMatrix {
  constructor(m) { const v = m && m.length >= 6 ? m : [1, 0, 0, 1, 0, 0]; this.a = v[0]; this.b = v[1]; this.c = v[2]; this.d = v[3]; this.e = v[4]; this.f = v[5]; }
  get m11() { return this.a; } get m12() { return this.b; } get m21() { return this.c; } get m22() { return this.d; } get m41() { return this.e; } get m42() { return this.f; }
  multiply(o) { return new DOMMatrix([this.a * o.a + this.c * o.b, this.b * o.a + this.d * o.b, this.a * o.c + this.c * o.d, this.b * o.c + this.d * o.d, this.a * o.e + this.c * o.f + this.e, this.b * o.e + this.d * o.f + this.f]); }
  multiplySelf(o) { return Object.assign(this, this.multiply(o)); } translate(x, y = 0) { return this.multiply({ a: 1, b: 0, c: 0, d: 1, e: x, f: y }); } translateSelf(x, y) { return Object.assign(this, this.translate(x, y)); } scale(x, y = x) { return this.multiply({ a: x, b: 0, c: 0, d: y, e: 0, f: 0 }); } scaleSelf(x, y) { return Object.assign(this, this.scale(x, y)); }
  rotate(g) { const r = g * Math.PI / 180, k = Math.cos(r), s = Math.sin(r); return this.multiply({ a: k, b: s, c: -s, d: k, e: 0, f: 0 }); }
  inverse() { const k = this.a * this.d - this.b * this.c; return new DOMMatrix([this.d / k, -this.b / k, -this.c / k, this.a / k, (this.c * this.f - this.d * this.e) / k, (this.b * this.e - this.a * this.f) / k]); } invertSelf() { return Object.assign(this, this.inverse()); }
  transformPoint(q) { return { x: this.a * q.x + this.c * q.y + this.e, y: this.b * q.x + this.d * q.y + this.f }; }
}
G.DOMMatrix = DOMMatrix;

class Grad {      // kind 0 along a line, 1 round, 2 about a point
  constructor(kind, c) { this._k = kind; this._c = c; this._s = []; this._z = 0; }
  addColorStop(k, s) { k = +k; const v = ink(String(s)); if (v === undefined || !(k >= 0 && k <= 1)) throw new Error('a gradient of ' + k + ' ' + s); const l = this._s; let i = l.length; while (i && l[i - 1][0] > k) i--; if (i === l.length) l.push([k, v]); else l.splice(i, 0, [k, v]); this._z++; }
  _tell(line, pre) { const c = this._c, s = this._s; F[p] = 32; F[p + 1] = (line ? 1 : 0) + (pre ? 2 : 0); F[p + 2] = this._k; for (let i = 0; i < 6; i++) F[p + 3 + i] = c[i] || 0; F[p + 9] = s.length; p += 10; for (let i = 0; i < s.length; i++) { F[p] = s[i][0]; U[p + 1] = s[i][1]; p += 2; } }
}
class Pattern { constructor(c, how) { this._p = c; this._m = null; this._z = 0; } setTransform(m) { this._m = m ? [m.a, m.b, m.c, m.d, m.e, m.f] : null; this._z++; } _tell() { const m = this._m; F[p] = 34; F[p + 1] = this._p._i; F[p + 2] = 1; F[p + 3] = m ? m[0] : 1; F[p + 4] = m ? m[1] : 0; F[p + 5] = m ? m[2] : 0; F[p + 6] = m ? m[3] : 1; F[p + 7] = m ? m[4] : 0; F[p + 8] = m ? m[5] : 0; p += 9; } }
const COMPS = { ...COMP, screen: 10, color: 11 }, WHOLE = new Set(['source-in', 'destination-in', 'copy', 'source-out', 'destination-atop']);

// ---- fonts: `font` in, which of ours and how large out ----
const FACES = H.fonts || [], fonts = new Map();      // [family, weight, italic] in the order page.c opened them
const face = (fam, weight, it) => { let best = 0, far = 1e9; for (let i = 0; i < FACES.length; i++) { const f = FACES[i]; if (f[0] !== fam) continue; const d = Math.abs(f[1] - weight) + (f[2] !== it ? 5000 : 0) + (weight >= 600 && f[1] < 600 ? 300 : 0); if (d < far) { far = d; best = i; } } return best; };
const family = (l) => { for (const x of String(l).split(',')) { const n = x.trim().replace(/^["']|["']$/g, '').toLowerCase(); if (n === 'cinzel') return 'cinzel'; if (n === 'alegreya sans' || n === 'sans-serif' || n === 'system-ui' || n === 'segoe ui' || n === 'arial') return 'sans'; if (n === 'alegreya' || n === 'georgia' || n === 'serif' || n === 'times new roman') return 'serif'; if (n === 'monospace' || n === 'consolas' || n === 'courier new' || n === 'ui-monospace') return 'mono'; } return 'sans'; };
const mets = new Map(), met = (i) => { let m = mets.get(i); if (!m) mets.set(i, m = H.metrics(i)); return m; };      // [up, down, how much of the em is above the line, how high an x is], of one px
const fontOf = (s) => { let f = fonts.get(s); if (f) return f; const m = /^\s*((?:[\w-]+\s+)*)([\d.]+)(px|pt|em|rem)(?:\s*\/\s*[\w.%]+)?\s+(.+)$/i.exec(s); if (!m) return null; let w = 400, it = false; for (const x of m[1].toLowerCase().split(/\s+/)) if (x === 'bold' || x === 'bolder') w = 700; else if (x === 'italic' || x === 'oblique') it = true; else if (/^\d00$/.test(x)) w = +x; f = { i: face(family(m[4]), w, it), px: parseFloat(m[2]) * (m[3] === 'pt' ? 4 / 3 : m[3] === 'px' ? 1 : 16), s }; { const [u, d, e] = met(f.i); f.em = e; f.up = Math.round(u * f.px) / f.px; f.down = Math.round(d * f.px) / f.px; } if (fonts.size > 400) fonts.clear(); fonts.set(s, f); return f; };
let widths = new Map(), widths0 = new Map(); const wide = (i, px_, s, gap = 0) => { const k = i + '|' + px_ + '|' + gap + '|' + s; let w = widths.get(k); if (w === undefined) { w = widths0.get(k); if (w === undefined) w = H.wide(i, px_, s, gap); if (widths.size > 6000) { widths0 = widths; widths = new Map(); } widths.set(k, w); } return w; };

class State {
  constructor() { this.a = 1; this.b = 0; this.c = 0; this.d = 1; this.e = 0; this.f = 0; this.fill = '#000000'; this.fc = 0xff000000; this.fo = null; this.line = '#000000'; this.lc = 0xff000000; this.lo = null; this.w = 1; this.cap = 0; this.join = 0; this.miter = 10; this.dash = NONE; this.off = 0; this.alpha = 1; this.comp = 0; this.cn = 'source-over'; this.sm = true; this.q = 'low'; this.font = FONT0; this.al = 'start'; this.bl = 'alphabetic'; this.sb = 0; this.sc = 0; this.sx = 0; this.sy = 0; this.fx = null; this.nat = false; }
  from(s) { this.a = s.a; this.b = s.b; this.c = s.c; this.d = s.d; this.e = s.e; this.f = s.f; this.fill = s.fill; this.fc = s.fc; this.fo = s.fo; this.line = s.line; this.lc = s.lc; this.lo = s.lo; this.w = s.w; this.cap = s.cap; this.join = s.join; this.miter = s.miter; this.dash = s.dash; this.off = s.off; this.alpha = s.alpha; this.comp = s.comp; this.cn = s.cn; this.sm = s.sm; this.q = s.q; this.font = s.font; this.al = s.al; this.bl = s.bl; this.sb = s.sb; this.sc = s.sc; this.sx = s.sx; this.sy = s.sy; this.fx = s.fx; this.nat = false; return this; }
}
const NONE = [], FONT0 = { i: 0, px: 10, s: '10px sans-serif', up: 0.9, down: 0.3, em: 0.8 };
class Told { constructor() { this.fresh(); this.k = []; } fresh() { this.a = 1; this.b = 0; this.c = 0; this.d = 1; this.e = 0; this.f = 0; this.al = 1; this.co = 0; this.sm = 1; this.fc = 0xff000000; this.fo = null; this.fz = 0; this.lo = null; this.lz = 0; } }      // what canvas.c has been told
const CAPS = { butt: 0, round: 1, square: 2 }, CAPN = ['butt', 'round', 'square'], JOINS = { miter: 0, round: 1, bevel: 2 }, JOINN = ['miter', 'round', 'bevel'];
const LUMS = [0.213, 0.715, 0.072], sat = (v) => [LUMS[0] + (1 - LUMS[0]) * v, LUMS[1] - LUMS[1] * v, LUMS[2] - LUMS[2] * v, 0, LUMS[0] - LUMS[0] * v, LUMS[1] + (1 - LUMS[1]) * v, LUMS[2] - LUMS[2] * v, 0, LUMS[0] - LUMS[0] * v, LUMS[1] - LUMS[1] * v, LUMS[2] + (1 - LUMS[2]) * v, 0];
const same3 = (v, o) => [v, 0, 0, o, 0, v, 0, o, 0, 0, v, o], filters = new Map();
const filterOf = (s) => {      // 'brightness(1.4) blur(3px)' -> [{ m: 3 x 4, b: how soft, d: a shadow [x, y, blur, colour] }]
  if (!s || s === 'none') return null; let l = filters.get(s); if (l) return l; l = []; for (const [, fn, arg] of s.matchAll(/([a-z-]+)\(((?:[^()]|\([^()]*\))*)\)/g)) { let v = parseFloat(arg); if (v !== v) v = 1; if (/%\s*$/.test(arg)) v /= 100;
    if (fn === 'brightness') l.push({ m: same3(v, 0) }); else if (fn === 'contrast') l.push({ m: same3(v, 0.5 - 0.5 * v) }); else if (fn === 'saturate') l.push({ m: sat(v) }); else if (fn === 'grayscale') l.push({ m: sat(1 - Math.min(1, v)) }); else if (fn === 'invert') l.push({ m: same3(1 - 2 * v, v) }); else if (fn === 'blur') l.push({ b: v });
    else if (fn === 'sepia') { const k = 1 - Math.min(1, v); l.push({ m: [0.393 + 0.607 * k, 0.769 - 0.769 * k, 0.189 - 0.189 * k, 0, 0.349 - 0.349 * k, 0.686 + 0.314 * k, 0.168 - 0.168 * k, 0, 0.272 - 0.272 * k, 0.534 - 0.534 * k, 0.131 + 0.869 * k, 0] }); }
    else if (fn === 'hue-rotate') { const h = /[^g]rad/.test(arg) ? v : /turn/.test(arg) ? v * 2 * Math.PI : v * Math.PI / 180, c = Math.cos(h), z = Math.sin(h); l.push({ m: [0.213 + c * 0.787 - z * 0.213, 0.715 - c * 0.715 - z * 0.715, 0.072 - c * 0.072 + z * 0.928, 0, 0.213 - c * 0.213 + z * 0.143, 0.715 + c * 0.285 + z * 0.140, 0.072 - c * 0.072 - z * 0.283, 0, 0.213 - c * 0.213 - z * 0.787, 0.715 - c * 0.715 + z * 0.715, 0.072 + c * 0.928 + z * 0.072, 0] }); }
    else if (fn === 'opacity') l.push({ o: v }); else if (fn === 'drop-shadow') { const c = /(#[\da-f]+|(?:rgb|hsl)a?\([^)]*\)|\b[a-z]+)\s*$/i.exec(arg.trim()), n = arg.replace(c ? c[0] : '', ' ').match(/-?[\d.]+/g) || []; l.push({ d: [+n[0] || 0, +n[1] || 0, +n[2] || 0, (c && ink(c[1])) ?? 0xff000000] }); } }
  if (!l.length) l = null; if (filters.size > 500) filters.clear(); filters.set(s, l); return l;
};
const softer = (i, m, b) => { to(i); F[p] = 39; for (let k = 0; k < 12; k++) F[p + 1 + k] = m ? m[k] : k === 0 || k === 5 || k === 10 ? 1 : 0; F[p + 13] = b || 0; p += 14; }, hue1 = (c) => [0, 0, 0, (c & 255) / 255, 0, 0, 0, (c >>> 8 & 255) / 255, 0, 0, 0, (c >>> 16 & 255) / 255];      // (hue1: all of one colour, by how much there is of it: then only that has to be softened, and not three colours besides)
let spareC = null; const aside = (w, h) => { if (!spareC) spareC = new Off(1, 1); spareC.width = w; spareC.height = h; return spareC; };      // a canvas for a moment

class Full {
  constructor(c) { this.canvas = c; this._i = c._i; this._k = []; this._n = 0; this._s = new State(); this._t = new Told(); this._path = null; }
  _fresh() { this._n = 0; this._s = new State(); this._t.fresh(); this._t.k.length = 0; }
  reset() { this.canvas._size(); }
  isContextLost() { return false; } getContextAttributes() { return { alpha: true }; }
  // ---- telling ----
  _m() { const s = this._s, t = this._t; to(this._i); if (s.a !== t.a || s.b !== t.b || s.c !== t.c || s.d !== t.d || s.e !== t.e || s.f !== t.f) { F[p] = 13; F[p + 1] = t.a = s.a; F[p + 2] = t.b = s.b; F[p + 3] = t.c = s.c; F[p + 4] = t.d = s.d; F[p + 5] = t.e = s.e; F[p + 6] = t.f = s.f; p += 7; } }
  _p() { const s = this._s, t = this._t; this._m(); if (s.alpha !== t.al) { F[p] = 6; F[p + 1] = t.al = s.alpha; p += 2; } if (s.comp !== t.co) { F[p] = 7; F[p + 1] = t.co = s.comp; p += 2; } }
  _q() { const s = this._s, t = this._t, v = s.sm ? s.q === 'low' ? 1 : 2 : 0; if (v !== t.sm) { F[p] = 26; F[p + 1] = t.sm = v; p += 2; } }
  _f() { const s = this._s, t = this._t, o = s.fo; this._p(); if (o) { if (t.fo !== o || t.fz !== o._z) { o._tell(false); t.fo = o; t.fz = o._z; } if (o._p) this._q(); } else if (t.fo || t.fc !== s.fc) { F[p] = 5; U[p + 1] = t.fc = s.fc; t.fo = null; p += 2; } }
  _g() { const s = this._s, t = this._t; this._p(); const o = s.lo instanceof Grad ? s.lo : null; if (o !== t.lo || (o && o._z !== t.lz)) { if (o) { o._tell(true); t.lz = o._z; } else { F[p] = 32; F[p + 1] = 1; for (let k = 2; k < 10; k++) F[p + k] = 0; p += 10; } t.lo = o; } }
  _strokes() { const s = this._s, d = s.dash; F[p] = 33; F[p + 1] = s.w; F[p + 2] = s.cap; F[p + 3] = s.join; F[p + 4] = s.miter; F[p + 5] = s.off; U[p + 6] = s.lc; F[p + 7] = 0; F[p + 8] = d.length; p += 9; for (let i = 0; i < d.length; i++) F[p++] = d[i]; }
  // ---- the state ----
  save() { const k = this._k, n = this._n++; if (n >= k.length) k.push(new State()); const o = k[n]; o.from(this._s); o.nat = this._s.nat; this._s.nat = false; }
  restore() { if (!this._n) return; const o = this._k[--this._n], s = this._s, nat = s.nat; s.from(o); s.nat = o.nat; if (nat) { to(this._i); F[p++] = 9; Object.assign(this._t, this._t.k.pop()); } }
  clip(a, b) { let r = a; if (a instanceof Path2D) { this._replay(a); r = b; } if (!this._s.nat) { this._s.nat = true; const t = this._t; to(this._i); F[p++] = 8; t.k.push({ a: t.a, b: t.b, c: t.c, d: t.d, e: t.e, f: t.f, al: t.al, co: t.co, sm: t.sm, fc: t.fc, fo: t.fo, fz: t.fz, lo: t.lo, lz: t.lz }); } this._m(); F[p++] = 21; F[p++] = r === 'evenodd' ? 1 : 0; }
  translate(x, y) { const s = this._s; s.e += s.a * x + s.c * y; s.f += s.b * x + s.d * y; }
  scale(x, y) { const s = this._s; s.a *= x; s.b *= x; s.c *= y; s.d *= y; }
  rotate(r) { const s = this._s, k = Math.cos(r), z = Math.sin(r), a = s.a, b = s.b; s.a = a * k + s.c * z; s.b = b * k + s.d * z; s.c = s.c * k - a * z; s.d = s.d * k - b * z; }
  transform(a, b, c, d, e, f) { const s = this._s, A = s.a, B = s.b, C = s.c, D = s.d; s.a = A * a + C * b; s.b = B * a + D * b; s.c = A * c + C * d; s.d = B * c + D * d; s.e += A * e + C * f; s.f += B * e + D * f; }
  setTransform(a, b, c, d, e, f) { const s = this._s; if (typeof a === 'object') { s.a = a.a; s.b = a.b; s.c = a.c; s.d = a.d; s.e = a.e; s.f = a.f; } else if (a === undefined) { s.a = s.d = 1; s.b = s.c = s.e = s.f = 0; } else { s.a = a; s.b = b; s.c = c; s.d = d; s.e = e; s.f = f; } }
  resetTransform() { const s = this._s; s.a = s.d = 1; s.b = s.c = s.e = s.f = 0; }
  getTransform() { const s = this._s, m = new DOMMatrix(); m.a = s.a; m.b = s.b; m.c = s.c; m.d = s.d; m.e = s.e; m.f = s.f; return m; }
  get fillStyle() { const s = this._s; return s.fo || (s.fill = named(s.fc)); }
  set fillStyle(v) { const s = this._s; if (typeof v === 'string') { const c = inks.get(v) ?? ink(v); if (c !== undefined) { s.fc = c; s.fo = null; } } else if (v instanceof Grad || v instanceof Pattern) s.fo = v; }
  get strokeStyle() { const s = this._s; return s.lo || named(s.lc); }
  set strokeStyle(v) { const s = this._s; if (typeof v === 'string') { const c = inks.get(v) ?? ink(v); if (c !== undefined) { s.lc = c; s.lo = null; } } else if (v instanceof Grad) s.lo = v; }
  get lineWidth() { return this._s.w; } set lineWidth(v) { if (v > 0 && v < 1e9) this._s.w = +v; }
  get lineCap() { return CAPN[this._s.cap]; } set lineCap(v) { const k = CAPS[v]; if (k !== undefined) this._s.cap = k; }
  get lineJoin() { return JOINN[this._s.join]; } set lineJoin(v) { const k = JOINS[v]; if (k !== undefined) this._s.join = k; }
  get miterLimit() { return this._s.miter; } set miterLimit(v) { if (v > 0) this._s.miter = +v; }
  get lineDashOffset() { return this._s.off; } set lineDashOffset(v) { if (v === +v && isFinite(v)) this._s.off = v; }
  setLineDash(l) { for (let i = 0; i < l.length; i++) if (!(l[i] >= 0)) return; this._s.dash = l.length ? Array.from(l).concat(l.length & 1 ? l : []) : NONE; } getLineDash() { return this._s.dash.slice(); }
  get globalAlpha() { return this._s.alpha; } set globalAlpha(v) { v = +v; if (v >= 0 && v <= 1) this._s.alpha = v; }
  get globalCompositeOperation() { return this._s.cn; } set globalCompositeOperation(v) { const s = this._s; if (v === s.cn) return; const n = COMPS[v]; if (n === undefined) { H.log('no such blending: ' + v); return; } s.cn = v; s.comp = n; }
  get imageSmoothingEnabled() { return this._s.sm; } set imageSmoothingEnabled(v) { this._s.sm = !!v; } get imageSmoothingQuality() { return this._s.q; } set imageSmoothingQuality(v) { this._s.q = v; }
  get font() { return this._s.font.s; } set font(v) { if (v === this._s.font.s) return; const f = fontOf(v); if (f) this._s.font = f; }
  get textAlign() { return this._s.al; } set textAlign(v) { this._s.al = v; } get textBaseline() { return this._s.bl; } set textBaseline(v) { this._s.bl = v; }
  get shadowBlur() { return this._s.sb; } set shadowBlur(v) { if (v >= 0) this._s.sb = +v; } get shadowColor() { return named(this._s.sc); } set shadowColor(v) { const c = ink(v); if (c !== undefined) this._s.sc = c; }
  get shadowOffsetX() { return this._s.sx; } set shadowOffsetX(v) { this._s.sx = +v || 0; } get shadowOffsetY() { return this._s.sy; } set shadowOffsetY(v) { this._s.sy = +v || 0; }
  get filter() { return this._s.fx ? this._s.fx.s : 'none'; } set filter(v) { const l = filterOf(v); this._s.fx = l ? { s: v, l } : null; }
  // ---- what must go by another canvas: a filter, or a shadow under a shape ----
  _by() { const s = this._s; return s.fx !== null || (s.sc >>> 24 && (s.sb > 0 || s.sx || s.sy)); }
  _aside(draw) { const s = this._s, fx = s.fx, sb = s.sb, sc = s.sc, w = this.canvas.width, h = this.canvas.height, T = aside(w, h), x = T.getContext('2d'); x._s.from(s); const q = x._s; q.alpha = 1; q.comp = 0; q.cn = 'source-over'; q.fx = null; q.sc = 0; draw(x);
    if (fx) for (const f of fx.l) { if (f.d) continue; if (f.o !== undefined) { x.save(); x.resetTransform(); x._s.comp = COMPS['destination-in']; x._s.cn = 'destination-in'; x._s.fc = by(f.o * 255) << 24 >>> 0; x._s.fo = null; x.fillRect(0, 0, w, h); x.restore(); continue; } softer(T._i, f.m, f.b); }
    this.save(); this.resetTransform(); const t = this._s; t.fx = null; t.sc = 0;
    if (sc >>> 24 && (sb > 0 || s.sx || s.sy)) { const S = new Off(w, h), y = S.getContext('2d'); y.drawImage(T, 0, 0); y._s.comp = COMPS['source-in']; y._s.cn = 'source-in'; y._s.fc = sc; y.fillRect(0, 0, w, h); if (sb > 0) softer(S._i, hue1(sc), sb / 2); this.drawImage(S, t.sx, t.sy); S.width = S.height = 0; }
    this.drawImage(T, 0, 0); this.restore(); }
  // ---- boxes ----
  fillRect(x, y, w, h) { if (this._by()) { this._aside((c) => c.fillRect(x, y, w, h)); return; } this._f(); F[p] = 3; F[p + 1] = x; F[p + 2] = y; F[p + 3] = w; F[p + 4] = h; p += 5; }
  clearRect(x, y, w, h) { this._m(); F[p] = 4; F[p + 1] = x; F[p + 2] = y; F[p + 3] = w; F[p + 4] = h; p += 5; }
  strokeRect(x, y, w, h) { const keep_ = this._path; this.beginPath(); this.rect(x, y, w, h); this.stroke(); this._path = keep_; this.beginPath(); }
  // ---- the path ----
  beginPath() { to(this._i); F[p++] = 14; }
  closePath() { to(this._i); F[p++] = 17; }
  moveTo(x, y) { this._m(); F[p] = 15; F[p + 1] = x; F[p + 2] = y; p += 3; }
  lineTo(x, y) { this._m(); F[p] = 16; F[p + 1] = x; F[p + 2] = y; p += 3; this._x = x; this._y = y; }
  rect(x, y, w, h) { this._m(); F[p] = 18; F[p + 1] = x; F[p + 2] = y; F[p + 3] = w; F[p + 4] = h; p += 5; }
  quadraticCurveTo(a, b, x, y) { this._m(); F[p] = 29; F[p + 1] = a; F[p + 2] = b; F[p + 3] = x; F[p + 4] = y; p += 5; }
  bezierCurveTo(a, b, c, d, x, y) { this._m(); F[p] = 30; F[p + 1] = a; F[p + 2] = b; F[p + 3] = c; F[p + 4] = d; F[p + 5] = x; F[p + 6] = y; p += 7; }
  ellipse(x, y, rx, ry, turn, a0, a1, back) { if (rx < 0 || ry < 0) throw new RangeError('an ellipse of ' + rx + ' x ' + ry); const T = Math.PI * 2; let w = a1 - a0; if (!back) { if (w >= T) w = T; else { w %= T; if (w < 0) w += T; } } else if (-w >= T) w = -T; else { w %= T; if (w > 0) w -= T; } this._m(); F[p] = 19; F[p + 1] = x; F[p + 2] = y; F[p + 3] = rx; F[p + 4] = ry; F[p + 5] = turn; F[p + 6] = a0; F[p + 7] = a0 + w; p += 8; }
  arc(x, y, r, a0, a1, back) { this.ellipse(x, y, r, r, 0, a0, a1, back); }
  roundRect(x, y, w, h, r = 0) { const l = typeof r === 'number' ? [r, r, r, r] : r.length === 1 ? [r[0], r[0], r[0], r[0]] : r.length === 2 ? [r[0], r[1], r[0], r[1]] : r.length === 3 ? [r[0], r[1], r[2], r[1]] : r; this._round(x, y, w, h, l); }
  _round(x, y, w, h, r) { this._m(); F[p] = 31; F[p + 1] = x; F[p + 2] = y; F[p + 3] = w; F[p + 4] = h; F[p + 5] = r[0]; F[p + 6] = r[1]; F[p + 7] = r[2]; F[p + 8] = r[3]; p += 9; }
  _replay(q) { this.beginPath(); q._on(this); }
  fill(a, b) { let r = a; if (a instanceof Path2D) { this._replay(a); r = b; } if (this._by()) { this._aside((c) => { c._f(); F[p++] = 20; F[p++] = r === 'evenodd' ? 1 : 0; }); return; } this._f(); F[p++] = 20; F[p++] = r === 'evenodd' ? 1 : 0; }
  stroke(a) { if (a instanceof Path2D) this._replay(a); if (this._by()) { this._aside((c) => { c._g(); c._strokes(); }); return; } this._g(); this._strokes(); }
  // ---- words ----
  measureText(s) { const f = this._s.font, w = wide(f.i, f.px, String(s)); return { width: w, actualBoundingBoxLeft: 0, actualBoundingBoxRight: w, actualBoundingBoxAscent: f.px * 0.7, actualBoundingBoxDescent: f.px * 0.2, fontBoundingBoxAscent: f.up * f.px, fontBoundingBoxDescent: f.down * f.px }; }
  _word(s, x, y, most, line) {
    s = String(s).replace(/[\t\n\r\f\v]/g, ' '); if (!s) return; const S = this._s, f = S.font, bl = S.bl, al = S.al; if (S.fx) { this._aside((c) => c._word(s, x, y, most, line)); return; } let w = 0; if (al !== 'start' && al !== 'left' || most !== undefined) w = wide(f.i, f.px, s);
    y += bl === 'alphabetic' ? 0 : bl === 'middle' ? (f.em - 0.5) * f.px : bl === 'top' ? f.em * f.px : bl === 'hanging' ? f.up * f.px * 0.8 : (f.em - 1) * f.px; if (most !== undefined && w > most && most > 0) { this.save(); this.translate(x, y); this.scale(most / w, 1); const t = this._s; t.bl = 'alphabetic'; this._word(s, 0, 0, undefined, line); this.restore(); return; }
    x -= al === 'center' ? w / 2 : al === 'right' || al === 'end' ? w : 0; const cp = Array.from(s, (c) => c.codePointAt(0)); if (cp.length > 500) cp.length = 500; const L = line ? S.w : 0;
    if (S.sc >>> 24 && (S.sb > 0 || S.sx || S.sy)) { this._p(); const z = Math.sqrt(Math.abs(S.a * S.d - S.b * S.c)) || 1; this._put(f, x + S.sx / z, y + S.sy / z, L, S.sb / z, true, S.sc, cp, 0); } if (line) { this._g(); this._put(f, x, y, L, 0, true, S.lc, cp, 0); } else { this._f(); this._put(f, x, y, 0, 0, false, 0, cp, 0); }
  }
  _put(f, x, y, line, blur, own, col, cp, gap) { F[p] = 35; F[p + 1] = f.i; F[p + 2] = f.px; F[p + 3] = gap; F[p + 4] = x; F[p + 5] = y; F[p + 6] = line; F[p + 7] = blur; F[p + 8] = 0; F[p + 9] = own ? 1 : 0; U[p + 10] = col; F[p + 11] = cp.length; p += 12; for (let i = 0; i < cp.length; i++) U[p + i] = cp[i]; p += cp.length; }
  fillText(s, x, y, most) { this._word(s, x, y, most, false); } strokeText(s, x, y, most) { this._word(s, x, y, most, true); }
  // ---- pictures ----
  drawImage(c, a, b, d, e, f, g, h, i) {
    const n = c && c._i; if (!n) return; if (this._by()) { this._aside((t) => t.drawImage(c, a, b, d, e, f, g, h, i)); return; } const w = c.naturalWidth || c.width, l = c.naturalHeight || c.height; this._p(); this._q(); F[p] = 23; F[p + 1] = n;
    if (h !== undefined) { F[p + 2] = a; F[p + 3] = b; F[p + 4] = d; F[p + 5] = e; F[p + 6] = f; F[p + 7] = g; F[p + 8] = h; F[p + 9] = i; } else { F[p + 2] = 0; F[p + 3] = 0; F[p + 4] = w; F[p + 5] = l; F[p + 6] = a; F[p + 7] = b; F[p + 8] = d === undefined ? w : d; F[p + 9] = e === undefined ? l : e; } p += 10;
  }
  createLinearGradient(a, b, c, d) { return new Grad(0, [a, b, c, d]); } createRadialGradient(a, b, r, c, d, q) { return new Grad(1, [a, b, r, c, d, q]); } createConicGradient(a, x, y) { return new Grad(2, [x, y, a]); } createPattern(c, how) { return c && c._i ? new Pattern(c, how) : null; }
  createImageData(w, h) { return typeof w === 'object' ? new ImageData(w.width, w.height) : new ImageData(Math.abs(w) | 0, Math.abs(h) | 0); }
  getImageData(x, y, w, h) { x |= 0; y |= 0; w |= 0; h |= 0; const d = new ImageData(w, h); out(); H.read(this._i, x, y, w, h, d.data); return d; }
}
Full.prototype.arcTo = function (x1, y1, x2, y2, r) { const x0 = this._x, y0 = this._y, a = [x0 - x1, y0 - y1], b = [x2 - x1, y2 - y1], la = Math.hypot(...a), lb = Math.hypot(...b); if (!(r > 0) || !la || !lb || Math.abs(a[0] * b[1] - a[1] * b[0]) < 1e-6 * la * lb) { this.lineTo(x1, y1); return; } const c = (a[0] * b[0] + a[1] * b[1]) / la / lb, t = r / Math.tan(Math.acos(c) / 2), px1 = x1 + a[0] / la * t, py1 = y1 + a[1] / la * t, px2 = x1 + b[0] / lb * t, py2 = y1 + b[1] / lb * t, k = r / Math.sin(Math.acos(c) / 2), m = [a[0] / la + b[0] / lb, a[1] / la + b[1] / lb], lm = Math.hypot(...m), cx = x1 + m[0] / lm * k, cy = y1 + m[1] / lm * k, s = Math.atan2(py1 - cy, px1 - cx), e = Math.atan2(py2 - cy, px2 - cx); this.lineTo(px1, py1); let w = e - s; while (w > Math.PI) w -= 2 * Math.PI; while (w < -Math.PI) w += 2 * Math.PI; this.arc(cx, cy, r, s, s + w, w < 0); this._x = px2; this._y = py2; };
{ const move = Full.prototype.moveTo; Full.prototype.moveTo = function (x, y) { move.call(this, x, y); this._x = x; this._y = y; }; Full.prototype.putImageData = Context.prototype.putImageData; }
class Path2D {      // the steps, taken again on whatever it is drawn on
  constructor(o) { this._l = []; if (o instanceof Path2D) this._l = o._l.slice(); else if (typeof o === 'string') svgPath(o, this); }
  addPath(o, m) { this._l.push(['_with', o._l.slice(), m]); }
  _on(c) { for (const q of this._l) { switch (q.length) { case 1: c[q[0]](); break; case 3: if (q[0] === '_with') { c.save(); if (q[2]) c.transform(q[2].a, q[2].b, q[2].c, q[2].d, q[2].e, q[2].f); Path2D.prototype._on.call({ _l: q[1] }, c); c.restore(); } else c[q[0]](q[1], q[2]); break; case 5: c[q[0]](q[1], q[2], q[3], q[4]); break; default: c[q[0]](q[1], q[2], q[3], q[4], q[5], q[6], q[7], q[8]); } } }
}
for (const k of ['closePath', 'moveTo', 'lineTo', 'rect', 'quadraticCurveTo', 'bezierCurveTo', 'arcTo', 'arc', 'ellipse', 'roundRect']) Path2D.prototype[k] = function (...a) { this._l.push([k, ...a]); };
const svgPath = (s, o) => {      // an SVG path's text: M L H V C S Q T A Z
  const t = s.match(/[a-zA-Z]|[-+]?(?:\d*\.\d+|\d+\.?)(?:e[-+]?\d+)?/gi) || []; let i = 0, c = '', x = 0, y = 0, sx = 0, sy = 0, qx = 0, qy = 0, last = ''; const n = () => +t[i++];
  while (i < t.length) { if (/[a-z]/i.test(t[i])) c = t[i++]; const r = c === c.toLowerCase(), X = r ? x : 0, Y = r ? y : 0, C = c.toUpperCase();
    if (C === 'M') { x = X + n(); y = Y + n(); o.moveTo(x, y); sx = x; sy = y; c = r ? 'l' : 'L'; } else if (C === 'L') { x = X + n(); y = Y + n(); o.lineTo(x, y); } else if (C === 'H') { x = X + n(); o.lineTo(x, y); } else if (C === 'V') { y = Y + n(); o.lineTo(x, y); } else if (C === 'Z') { o.closePath(); x = sx; y = sy; }
    else if (C === 'C' || C === 'S') { let a = 2 * x - qx, b = 2 * y - qy; if (C === 'C') { a = X + n(); b = Y + n(); } else if (!/[CS]/.test(last)) { a = x; b = y; } qx = X + n(); qy = Y + n(); x = X + n(); y = Y + n(); o.bezierCurveTo(a, b, qx, qy, x, y); } else if (C === 'Q' || C === 'T') { if (C === 'Q') { qx = X + n(); qy = Y + n(); } else if (/[QT]/.test(last)) { qx = 2 * x - qx; qy = 2 * y - qy; } else { qx = x; qy = y; } x = X + n(); y = Y + n(); o.quadraticCurveTo(qx, qy, x, y); }
    else if (C === 'A') { let rx = Math.abs(n()), ry = Math.abs(n()); const ph = n() * Math.PI / 180, big = n(), sw = n(), x2 = X + n(), y2 = Y + n(), k = Math.cos(ph), z = Math.sin(ph), dx = (x - x2) / 2, dy = (y - y2) / 2, u = k * dx + z * dy, v = -z * dx + k * dy, L = u * u / rx / rx + v * v / ry / ry; if (L > 1) { rx *= Math.sqrt(L); ry *= Math.sqrt(L); } const R = (rx * ry) ** 2, W = (rx * v) ** 2 + (ry * u) ** 2, m = Math.sqrt(Math.max(0, (R - W) / W)) * (big === sw ? -1 : 1), cu = m * rx * v / ry, cv = -m * ry * u / rx, a0 = Math.atan2((v - cv) / ry, (u - cu) / rx); let da = Math.atan2((-v - cv) / ry, (-u - cu) / rx) - a0; if (sw && da < 0) da += 2 * Math.PI; if (!sw && da > 0) da -= 2 * Math.PI; o.ellipse(k * cu - z * cv + (x + x2) / 2, z * cu + k * cv + (y + y2) / 2, rx, ry, ph, a0, a0 + da, !sw); x = x2; y = y2; }
    else break; last = C; }
};
G.Path2D = Path2D; G.CanvasRenderingContext2D = Full;
// a canvas that lies nowhere on the page
class Off {
  constructor(w, h) { const i = nid++; Object.defineProperties(this, { _i: { value: i, writable: true }, _w: { value: w | 0, writable: true }, _h: { value: h | 0, writable: true }, _c: { value: null, writable: true }, _b: { value: H.own(i), writable: true } }); }      // (not to be listed: the game copies all it finds on a canvas over to its bitmap)
  get width() { return this._w; } set width(v) { this._w = v | 0; this._size(); } get height() { return this._h; } set height(v) { this._h = v | 0; this._size(); }
  _size() { if (this._c) { weigh(this._c, this._w * this._h * 4); this._c._fresh(); if (p > LIM) out(); F[p] = 2; F[p + 1] = on = this._i; F[p + 2] = this._w; F[p + 3] = this._h; p += 4; } }
  getContext(k, o) { if (k !== '2d') return null; if (!this._c) { this._c = new Full(this); this._size(); if (o && o.alpha === false) { to(this._i); F[p++] = 28; F[p++] = 1; } } return this._c; }
  transferToImageBitmap() { const b = new Off(this._w, this._h); b._c = this._c; b._i = this._i; b._b = this._b; b.close = () => { b.width = b.height = 0; }; this._i = nid++; this._b = H.own(this._i); this._c = null; return b; }
}
// the game's own `recolor`, done over there: its table of colours is worked out in C
const recolour = (c, src, sx, sy, sw, sh, q) => { const x = c.getContext('2d'); x.drawImage(src, sx, sy, sw, sh, 0, 0, sw, sh); to(c._i); const t = q.tint || [0, 0, 0, 0], k = q.colorize || [0, 0], l = q.livery || [0, 0, 0]; F[p] = 40; const v = [q.hue || 0, q.sat ?? 1, q.light || 0, q.contrast ?? 1, t[0], t[1], t[2], t[3], (q.tint ? 1 : 0) + (q.colorize ? 2 : 0) + (q.livery ? 4 : 0), k[0], k[1], l[0], l[1], l[2] ? 1 : 0]; for (let i = 0; i < 14; i++) F[p + 1 + i] = v[i]; p += 15; return c; };
G.__bend = H.strong && H.chip ? (x, pic, ...v) => { x._p(); F[p] = 43; F[p + 1] = pic._i; for (let i = 0; i < 14; i++) F[p + 2 + i] = v[i]; p += 16; } : null;      // a ring of a picture, drawn larger or smaller (chip.c, `ring_`): only where the machine is strong enough for what asks for it
G.__recolor = recolour; G.__sweep = () => H.sweep();
Canvas.prototype.getContext = Off.prototype.getContext;
