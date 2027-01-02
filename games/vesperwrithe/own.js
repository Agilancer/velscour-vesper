// What Vesperwrithe's page has of its own: its two canvases (index.html: the world below, the HUD, the book and the title over it), and its doors, which
// turn on their hinges without WebGL (slab.js stands in for three.js; vw.c draws them).
'use strict';
(() => {
const { H, G, Canvas, byId, page, job } = globalThis.__page; delete globalThis.__page;
byId.world = new Canvas(); byId.view = new Canvas(); byId.world.id = 'world'; byId.view.id = 'view'; page.layers = [{ canvas: byId.world, seen: () => G.document.body.classList.contains('playing') }, { canvas: byId.view }];      // (src/game.css: the world is hidden until he plays. And some foes ask a canvas its name: src/bosses/undercroft.js hangs his hams in the world only)
const plain = Canvas.prototype.getContext, gl2 = { isContextLost: () => false }; Canvas.prototype.getContext = function (k, o) { return k === 'webgl2' ? gl2 : plain.call(this, k, o); };      // (src/doors.js asks whether there is any; src/postfx.js asks for the older one, and does without)
// The game notes every few seconds where it is, for a browser that may fall over (src/blackbox.js). Here the log says it; and written down, it would be the whole save on the card again each time.
const put = G.localStorage.setItem; G.localStorage.setItem = (k, v) => { if (k !== 'vesperwrithe-box') put(k, v); };
// What the game's own scripts do dearly here, done otherwise: [what is looked for in them, what stands in its place]. Its scripts change (the console fetches new versions): what is not found any more is left as it is,
// slower and right, and `vw_quick` in the tests says so. The picture must not change by a dot (tests/vw_parity.mjs).
const QUICK = {
  // each picture that is drawn is stamped with the time, to know which were not wanted for longest: the time of this frame will do. A look at the clock leaves the script engine, and there were four hundred a frame
  stamps: [/\.used=performance\.now\(\)/g, '.used=__then'],
  // the map in the corner was made of all the castle's thousand rooms, sixty times a second: kept for eight ticks (that is how long a lock on it glimmers), or until he is in another place
  mini: [/(function miniMap\((\w+),\w+,\w+\)\{.{0,900}?)drawMap\(\2,x\+4-(\w+)\*(\w+),y\+4-(\w+)\*(\w+),1,(\w+),(\[[^\]]+\])\)/, '$1__mini(G,$2,x,y,$3,$5,(c,x,y)=>drawMap(c,x+4-$3*$4,y+4-$5*$6,1,$7,$8))'],
  // the sheets of foes, lords and arms: a dozen of them or 64 MB are kept, for a phone's sake, and who is met again after that is not to be seen until his has been read anew. A Pi 5 has the room (`H.room()`: how many MB; 0: as the game has it)
  sheets: [/(MAXLAZY\d*)=12,(ROOM\d*)=([^,;]{1,40}),/, '$1=__room?96:12,$2=__room||$3,'],
  // pictures in other colours, made dot by dot: the flash of who is hit, the undead of an area, the night about the moon (vw.c, `dye`)
  tones: [/let (\w+)=(\w+)\.getImageData\(0,0,(\w+)\.width,\3\.height\),(\w+)=\1\.data;for\(let (\w+)=0;\5<\4\.length;\5\+=4\)\{if\(!\4\[\5\+3\]\)continue;let (\w+)=\4\[\5\]\*\.3\+\4\[\5\+1\]\*\.59\+\4\[\5\+2\]\*\.11>(\w+)\?(\w+):(\w+);\4\[\5\]=\6\[0\],\4\[\5\+1\]=\6\[1\],\4\[\5\+2\]=\6\[2\]\}\2\.putImageData\(\1,0,0\),/, '__tones($3,$8,$9,$7),'],
  frame: [/\{let (\w+)=(\w+)\.getImageData\(0,0,\w+\.w,\w+\.h\),(\w+)=\1\.data;for\(let (\w+)=0;\4<\3\.length;\4\+=4\)\{if\(!\3\[\4\+3\]\)continue;let (\w+)=\3\[\4\]\*\.3\+\3\[\4\+1\]\*\.59\+\3\[\4\+2\]\*\.11>(\w+)\[2\]\?\6\[0\]:\6\[1\];\3\[\4\]=\5\[0\],\3\[\4\+1\]=\5\[1\],\3\[\4\+2\]=\5\[2\]\}\2\.putImageData\(\1,0,0\)\}/, '__tones($2.canvas,$6[0],$6[1],$6[2]);'],
  table: [/let (\w+)=(\w+)\.getImageData\(0,0,(\w+)\.width,\3\.height\),(\w+)=\1\.data;for\(let (\w+)=0;\5<\4\.length;\5\+=4\)\{if\(!\4\[\5\+3\]\)continue;let (\w+)=(\w+)\.get\(\4\[\5\]<<16\|\4\[\5\+1\]<<8\|\4\[\5\+2\]\);\6!==void 0&&\(\4\[\5\]=\6>>16,\4\[\5\+1\]=\6>>8&255,\4\[\5\+2\]=\6&255\)\}\2\.putImageData\(\1,0,0\),/, '__table($3,$7),'],
  night: [/(function \w+\((\w+)\)\{if\((\w+)&&\3\.img===\2\.img\)return \3;)(?=.{0,1200}?for\(let \w+ of (\w+)\)\w+\(\w+\)>.{0,600}?canvasOf\(\w+,\w+\+(\w+)\).{0,400}?\.fill\(\w+\((\w+),)/, '$1return $3=__night($2,$4,$5,$6);'],
};
G.__then = 0; G.__room = H.room() * 1048576; G.__quick = (t) => { for (const k in QUICK) { const [a, b] = QUICK[k], u = t.replace(a, b); if (u === t) H.log('quick: ' + k + ' does not fit any more'); t = u; } return t; };
let map = null, mx, my, mt, ms; G.__mini = (g, c, x, y, vx, vy, draw) => {
  if (g.ink) { mt = -1; draw(c, x, y); return; } const t = g.tick >> 3; if (vx !== mx || vy !== my || t !== mt || g.save !== ms) { if (!map) { map = new Canvas(); map.width = 64; map.height = 40; } const m = map.getContext('2d'); m.clearRect(0, 0, 64, 40); draw(m, 0, 0); mx = vx; my = vy; mt = t; ms = g.save; } c.drawImage(map, x, y); };
const dye = (c, kind, cut, v) => { const n = H.dye(kind, cut, new Int32Array(v)); if (n) job(c, n); return n; }, rgb = (v) => v[0] | v[1] << 8 | v[2] << 16, turn = (v) => v >> 16 & 255 | v & 0xff00 | (v & 255) << 16;
G.__tones = (c, light, dark, cut) => dye(c, 1, cut, [rgb(light), rgb(dark)]);
G.__table = (c, m) => dye(c, 2, 0, [...m].flatMap(([a, b]) => [turn(a), turn(b)]));
G.__night = (N, pale, below, fill) => { const h = N.h + below, up = (k) => { const c = new Canvas(); c.width = N.w; c.height = h; c.getContext('2d').drawImage(N.img, 0, 0); dye(c, 3, 0, [k, fill, below, ...pale]); return c; }; return { img: N.img, ok: true, w: N.w, h, L: [null, up(1), up(2)] }; };
G.__slab = (c, ...a) => { const n = H.slab(...a); if (n) job(c, n); };      // (carried out by the drawing's thread, in its turn: the script waits for nothing)
})();
