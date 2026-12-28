// The controller. The game knows a mouse and fingers; this file is bundled with it (entry.js) and plays both parts for a pad.
// On any page a frame of light (`ring`) lies round one thing at a time and goes from thing to thing by where they stand (`go`): whatever answers to a press can be reached, so a page the game gains later needs nothing here.
// On the field the stick goes from post to post (`field`), LB and RB choose the hero, and a mark is drawn into the game's own picture, where it costs next to nothing. No arrow is ever shown.
import { D } from './src/state.js';
import { app, show } from './src/ui/app.js';
import { battleCtl, hands } from './src/ui/battle.js';
import { BattleView } from './src/battle/render.js';
import { packOpen } from './src/cards/pack3d.js';
import { sfx } from './src/core/audio.js';

const A = 0, B = 1, X = 2, Y = 3, LB = 4, RB = 5, LT = 6, RT = 7, VIEW = 8, MENU = 9, R3 = 11, UP = 12, DOWN = 13, LEFT = 14, RIGHT = 15, PAGES = ['hub', 'campaign', 'squad', 'summon', 'collection', 'modes', 'rewards'];
const now_ = new Float32Array(16), was = new Float32Array(16), stick = [0, 0, 0, 0]; let any = false, pads = 0;
const down = (b) => now_[b] > 0.4, hit = (b) => now_[b] > 0.4 && was[b] <= 0.4;
const read = () => {      // all the pads as one
  was.set(now_); now_.fill(0); stick.fill(0); pads = 0; any = false;
  for (const p of navigator.getGamepads()) { if (!p || !p.connected) continue; pads++; for (let i = 0; i < 16; i++) { const v = p.buttons[i] ? p.buttons[i].value : 0; if (v > now_[i]) now_[i] = v; } for (let i = 0; i < 4; i++) { const v = p.axes[i] || 0; if (Math.abs(v) > Math.abs(stick[i])) stick[i] = v; } }
  for (let k = 0; k < 4; k += 2) { const m = Math.hypot(stick[k], stick[k + 1]), n = m < 0.22 ? 0 : Math.min(1, (m - 0.22) / 0.7) / m; stick[k] *= n; stick[k + 1] *= n; } for (let i = 0; i < 16; i++) if (hit(i)) any = true;
};
const rumble = (strong, weak, ms) => { for (const p of navigator.getGamepads()) if (p && p.connected && p.vibrationActuator) p.vibrationActuator.playEffect('dual-rumble', { duration: ms, strongMagnitude: strong, weakMagnitude: weak }); };

// ---- the frame of light ----
const el = (cls, html, up) => { const e = document.createElement('div'); e.className = cls; if (html) e.innerHTML = html; (up || document.body).appendChild(e); return e; };
const ring = el('pad-ring hidden', '<i></i><i></i><i></i><i></i><b class="pad-gleam"></b>'), hint = el('pad-hint hidden'), chip = (b) => `<i class="pb pb-${b.replace(/[^A-Za-z]/g, '')}">${b}</i>`; let at_ = null, box = null, inRoot = null, hinted = '', gleam = 0; const kept = new Map();
const shown = (e) => { const r = e.getBoundingClientRect(); return r.width > 3 && r.height > 3 ? r : null; };
const answers = (e) => { const t = e.localName; if (t === 'button' || t === 'select' || t === 'input') return !e.disabled && e.type !== 'hidden'; if (e.classList.contains('modal-bg') || e.classList.contains('modal') || e.classList.contains('screen')) return false; return !!(e.onclick || e.dataset.pad !== undefined); };
const top_ = () => {      // where the frame may go now: what lies on top
  if (list) return list.box; const p = document.getElementById('pack3d'); if (p) return p; const l = document.querySelectorAll('#ui > .modal-bg'); if (l.length) return l[l.length - 1]; const d = document.querySelector('#ui .dlg'); if (d) return d; return battleCtl() ? null : document.querySelector('#ui > .screen');
};
const things = (root) => { const o = []; if (root.id === 'pack3d' && root.dataset.state !== 'done' && root.dataset.state !== 'look') return o; for (const e of root.querySelectorAll('*')) { if (!answers(e)) continue; const r = shown(e); if (r && (r.width < 1100 || r.height < 420)) o.push([e, r]); } return o; };
const scroller = (e) => { for (let x = e; x && x.nodeType === 1; x = x.parentNode) if (x.scrollHeight > x.clientHeight + 2 && x._s && x._s.scr) return x; return null; };
const send = (e, type) => { const r = box || e.getBoundingClientRect(); e.dispatchEvent(new PointerEvent(type, { bubbles: type !== 'pointerenter' && type !== 'pointerleave', cancelable: true, pointerId: 77, pointerType: 'mouse', button: 0, clientX: r.left + r.width / 2, clientY: r.top + r.height / 2 })); };
const leave = () => { if (at_ && at_.isConnected) send(at_, 'pointerleave'); };
const frame_ = () => { if (!at_ || !box) { ring.classList.add('hidden'); return; } const s = ring.style, g = 5; s.left = Math.round(box.left - g) + 'px'; s.top = Math.round(box.top - g) + 'px'; s.width = Math.round(box.width + 2 * g) + 'px'; s.height = Math.round(box.height + 2 * g) + 'px'; ring.classList.remove('hidden'); };
const inView = (e) => { const s = scroller(e.parentNode); if (!s) return; const a = s.getBoundingClientRect(), r = e.getBoundingClientRect(), pad = Math.min(46, Math.max(0, (a.height - r.height) / 2 - 2)), foot = s.classList.contains('screen') ? 10 : pad; if (r.top < a.top + pad) s.scrollTop -= a.top + pad - r.top; else if (r.bottom > a.bottom - foot) s.scrollTop += r.bottom - a.bottom + foot; e.scrollIntoView({ block: 'nearest' }); };
const hold = (e, quiet) => { if (at_ !== e) { leave(); if (at_ && !quiet) sfx('lock_unlock', 0.12); } at_ = e; inView(e); box = e.getBoundingClientRect(); frame_(); send(e, 'pointerenter'); const big = box.width > 70 && box.height > 90; ring.classList.toggle('card', big); ring.classList.remove('go'); if (big) { gleam = 0.05; } };
const drop_ = () => { leave(); at_ = box = null; ring.classList.add('hidden'); };
const first = (l) => { const w = l.find(([e]) => e.dataset.pad === 'first') || (inRoot && inRoot.classList.contains('modal-bg') && (l.find(([e]) => e.classList.contains('green')) || l.find(([e]) => e.localName === 'button' && !e.classList.contains('red') && !e.classList.contains('close')))) || l.find(([e]) => /(^|\s)(cta|big|frontier)(\s|$)/.test(e.className)) || l.find(([e]) => e.localName === 'button' && e.classList.contains('dot') && e.closest('.screen') && !/tab/.test(e.className)); if (w) return w[0]; let b = null, s = 1e9; for (const [e, r] of l) { if (e.classList.contains('close') || /tab/.test(e.className)) continue; const v = r.top * 2 + r.left * 0.5; if (v < s) { s = v; b = e; } } return b || (l[0] && l[0][0]); };
const closest_ = (l, r) => { let b = null, s = 1e9; const x = r.left + r.width / 2, y = r.top + r.height / 2; for (const [e, q] of l) { const v = Math.hypot(q.left + q.width / 2 - x, q.top + q.height / 2 - y); if (v < s) { s = v; b = e; } } return b; };
const nextOf = (l, r, dx, dy, own) => {      // the nearest that way, and hardly aside
  const cx = r.left + r.width / 2, cy = r.top + r.height / 2; let b = null, s = 1e9;
  for (const [e, q] of l) { if (e === own || (own && own.contains && e.contains && e.contains(own))) continue; const ex = q.left + q.width / 2, ey = q.top + q.height / 2, far = dx ? (ex - cx) * dx : (ey - cy) * dy; if (far < 3) continue; const gap = dx ? Math.max(0, dx > 0 ? q.left - r.right : r.left - q.right) : Math.max(0, dy > 0 ? q.top - r.bottom : r.top - q.bottom), over = dx ? Math.min(q.bottom, r.bottom) - Math.max(q.top, r.top) : Math.min(q.right, r.right) - Math.max(q.left, r.left), aside = over > 2 ? Math.abs(dx ? ey - cy : ex - cx) * 0.25 : -over * 2.2 + 26, v = gap + far * 0.12 + aside; if (v < s) { s = v; b = e; } }
  return b;
};
const go = (dx, dy) => {
  const root = top_(); if (!root) return; const l = things(root); if (!l.length) return; if (!at_ || !box) { hold(first(l)); return; } const b = nextOf(l, at_.getBoundingClientRect(), dx, dy, at_); if (b) { hold(b); return; }
  const s = dy && scroller(at_); if (s) { s.scrollTop += dy * 120; box = at_.getBoundingClientRect(); frame_(); }      // (nothing more that way: what stands there can still be read)
};
const named = (root) => (root.dataset.screen ? root.dataset.screen + (root.dataset.screen === 'collection' ? (root.querySelector('.tabs .on') || root).textContent.slice(0, 9) : '') : '');
const settle = () => {      // the page may have been made anew under it
  const root = top_(); if (root !== inRoot) { const old = inRoot, same = old && root && root.dataset.screen && old.dataset && old.dataset.screen === root.dataset.screen ? box : null; inRoot = root; if (at_) { at_ = null; } const l = root && pads ? things(root) : []; const k = root && root.dataset.screen ? kept.get(named(root)) : null, b = l.length ? (same ? closest_(l, same) : k ? closest_(l, k) : first(l)) : null; if (b) hold(b, true); else { box = null; ring.classList.add('hidden'); } return; }
  if (!root) return; if (at_ && (!at_.isConnected || at_.disabled || !shown(at_))) { const l = things(root), b = l.length && box ? closest_(l, box) : null; at_ = null; if (b) hold(b, true); else drop_(); } else if (!at_ && pads) { const l = things(root); if (l.length) hold(first(l), true); } else if (at_) { const r = at_.getBoundingClientRect(); if (Math.abs(r.left - box.left) + Math.abs(r.top - box.top) + Math.abs(r.width - box.width) + Math.abs(r.height - box.height) > 1) { box = r; frame_(); } }
  if (at_ && root.dataset.screen) kept.set(named(root), box);
};
const press = (e) => { send(e, 'pointerdown'); send(e, 'pointerup'); if (e.isConnected) e.click(); };
const slide = (e, d) => { const st = +e.step || 1, a = +(e.min || 0), b = +(e.max || 100), n = Math.max(st, Math.round((b - a) / 20 / st) * st); e.value = String(Math.max(a, Math.min(b, +e.value + d * n))); e.dispatchEvent(new Event('input', { bubbles: true })); e.dispatchEvent(new Event('change', { bubbles: true })); if (e.oninput && !e._ev?.has('input')) e.oninput({ target: e }); };
const shot = (root, q) => { const b = root.querySelector(q); if (b && !b.disabled && shown(b)) { press(b); return true; } return false; };
const back = () => {      // B
  if (list) { shutList(); return; } const root = top_(); if (!root) return; if (root.id === 'pack3d') { const s = root.dataset.state; if (s === 'look') shot(root, '[data-k=close]'); else if (root.dataset.near && at_) press(at_); else if (s === 'done') press([...root.querySelectorAll('.p3-ui button')].pop()); return; }
  if (root.classList.contains('modal-bg')) { if (root.querySelector('.result')) return; const k = [...root.querySelectorAll('button')].reverse().find((q) => /^(back|cancel|close|done|later|ok|no|return|resume|✕|not now)/i.test(q.textContent.trim()) && !q.disabled && shown(q)); if (k) press(k); else root.click(); return; }
  if (root.classList.contains('dlg')) return; const n = app.cur; if (n === 'title' || n === 'hub') return; sfx('door_open', 0.35); show(n === 'hero' ? 'collection' : 'hub');
};
const page = (d) => { const i = PAGES.indexOf(app.cur === 'hero' ? 'collection' : app.cur); sfx('door_open', 0.35); show(PAGES[((i < 0 ? 0 : i) + d + PAGES.length) % PAGES.length]); };
const tab = (d) => { const root = inRoot; if (!root) return; const g = root.querySelector('.regions, .tabs'); if (!g) return; const l = [...g.querySelectorAll('.region-tab, .tab')], i = l.findIndex((e) => e.classList.contains('on')), e = l[(Math.max(0, i) + d + l.length) % l.length]; if (e && !e.classList.contains('locked')) { box = null; at_ = null; e.click(); inRoot = null; const t = document.querySelector('#ui .regions .on, #ui .tabs .on'); if (t) inView(t); } else sfx('sword_blocked', 0.25); };

// ---- a list in place of a <select>'s own ----
let list = null; const openList = (s) => { const w = el('pad-over'), b = el('pad-list', '', w); for (const o of s.options) { const q = document.createElement('button'); q.className = 'btn'; if (o.selected) q.dataset.pad = 'first'; q.textContent = o.text; q.onclick = () => { shutList(); s.value = o.value; s.dispatchEvent(new Event('change', { bubbles: true })); if (s.onchange && !s._ev?.has('change')) s.onchange({ target: s }); }; b.appendChild(q); } list = { w, box: b, from: s }; };
const shutList = () => { const f = list.from; list.w.remove(); list = null; inRoot = top_(); at_ = null; if (f.isConnected) hold(f, true); };

// ---- the field ----
let post = null, seat = -1, told = null, ctl = null, heart = 0, spin = 0;
const rectOf = (v, p) => { const [x, y] = v.toScreen(p.x + 0.5, p.y + 0.5, p.h); return { left: x - 9, right: x + 9, top: y - 9, bottom: y + 9, width: 18, height: 18 }; }, posts = (c) => c.b.map.posts.map((p) => [p, rectOf(c.view, p)]), unitOn = (c, p) => c.b.units.find((u) => u.post === p || (u.post && u.post.id === p.id));
const aim = (c, p) => { post = p; if (c.slot !== null) hands.setPreview(p && c.b.postFree(p.id) ? p : null); else { const u = p && unitOn(c, p); if (u) { if (c.sel !== u) hands.selectUnit(u); } else if (c.sel) { c.sel = null; c.view.sel = null; } } hands.updateHud(true); if (c.view.userZoom > 1.02 && p) { const r = rectOf(c.view, p), x = r.left + 9, y = r.top + 9, mx = x < 240 ? 240 - x : x > 1040 ? 1040 - x : 0, my = y < 190 ? 190 - y : y > 520 ? 520 - y : 0; if (mx || my) c.view.panBy(mx, my); } };
const pickHero = (c, d) => { const n = c.b.squad.length; let i = c.slot !== null ? c.slot : d > 0 ? -1 : n; for (let k = 0; k < n; k++) { i = (i + d + n) % n; if (!c.b.deployed(i)) break; } if (c.b.deployed(i)) { sfx('sword_blocked', 0.25); return; } c.sel = null; c.view.sel = null; c.slot = i; seat = i; c.view.highlight = true; sfx('lock_unlock', 0.25); aim(c, post); };
const field = (c, dt) => {
  if (ctl !== c) { ctl = c; post = null; heart = c.b.heart; } if (!c.hud || c.done || c.paused) return; if (!post) { let b = null, s = 1e9; for (const [p, r] of posts(c)) { const v = Math.hypot(r.left - 640, r.top - 330) + (c.b.postFree(p.id) ? 0 : 400); if (v < s) { s = v; b = p; } } post = b; }
  if (c.b.heart < heart) rumble(0.8, 0.5, 220); heart = c.b.heart; spin += dt; const w = c.hud.works.children;
  if (down(LT)) { for (const [b, i] of [[X, 0], [Y, 1], [B, 2]]) if (hit(b) && w[i]) { if (w[i].disabled) sfx('sword_blocked', 0.3); else w[i].click(); } return; }
  const v = way_(dt); if (v) { const q = nextOf(posts(c), rectOf(c.view, post), v[0], v[1], post); if (q) { sfx('lock_unlock', 0.12); aim(c, q); } }
  if (hit(LB)) pickHero(c, -1); if (hit(RB)) pickHero(c, 1); if (hit(MENU)) { hands.pauseMenu(); return; } if (hit(VIEW)) c.hud.top.querySelector('[data-k=auto]').click(); if (hit(RT)) c.hud.top.querySelector('[data-k=spd]').click(); if (hit(Y) && !c.hud.call.classList.contains('hidden')) c.hud.call.click();
  if (hit(R3)) { const z = c.view.userZoom > 1.3; c.view.resetView(); if (!z) { const r = rectOf(c.view, post); c.view.zoomBy(1.7, r.left + 9, r.top + 9); } } if (stick[2] || stick[3]) c.view.panBy(-stick[2] * 620 * dt, -stick[3] * 620 * dt);
  const u = post && unitOn(c, post); if (hit(B)) { if (c.slot !== null) { c.slot = null; hands.setPreview(null); aim(c, post); } else { c.sel = null; c.view.sel = null; hands.updateHud(true); } }
  else if (hit(A)) { if (c.slot !== null) { if (post && c.b.postFree(post.id)) { const s = c.slot; hands.deployAt(post); if (c.slot === null) { rumble(0.35, 0.3, 110); aim(c, post); } else c.slot = s; } else if (u) { c.slot = null; hands.setPreview(null); aim(c, post); } else sfx('sword_blocked', 0.3); } else if (u) { if (c.sel !== u) hands.selectUnit(u); else { const e = c.hud.panel.querySelector('[data-k=emp]'); if (e && !e.disabled) { e.click(); rumble(0.2, 0.3, 90); } else sfx('sword_blocked', 0.3); } } else if (post && c.b.postFree(post.id)) hands.postPicker(post); }
  else if (hit(X) && u && c.sel === u) { c.hud.panel.querySelector('[data-k=ret]')?.click(); aim(c, post); }
};
const draw_ = BattleView.prototype.draw; let mark = null; const markOf = () => { if (mark) return mark; mark = document.createElement('canvas'); mark.width = mark.height = 160; const c = mark.getContext('2d'); c.translate(80, 80); const g = c.createRadialGradient(0, 0, 10, 0, 0, 78); g.addColorStop(0, 'rgba(90,170,255,0)'); g.addColorStop(0.62, 'rgba(90,170,255,.35)'); g.addColorStop(1, 'rgba(90,170,255,0)'); c.fillStyle = g; c.fillRect(-80, -80, 160, 160); c.strokeStyle = '#ffe9a8'; c.lineWidth = 6; for (let i = 0; i < 4; i++) { c.beginPath(); c.arc(0, 0, 54, i * Math.PI / 2 + 0.28, (i + 1) * Math.PI / 2 - 0.28); c.stroke(); } c.fillStyle = '#ffffff'; for (let i = 0; i < 4; i++) { c.save(); c.rotate(i * Math.PI / 2); c.translate(62, 0); c.beginPath(); c.moveTo(-9, 0); c.lineTo(5, -8); c.lineTo(5, 8); c.closePath(); c.fill(); c.restore(); } return mark; };
BattleView.prototype.draw = function () {      // the mark on the post, under everything the page says
  const r = draw_.call(this), c = battleCtl(); if (!c || c.view !== this || !post || !pads || c.done || !c.hud) return r; const [x, y] = this.toScreen(post.x + 0.5, post.y + 0.5, post.h), g = document.getElementById('game').getContext('2d'), z = this.zoom * 78 * (1 + 0.05 * Math.sin(spin * 5)); g.save(); g.setTransform(D.dpr, 0, 0, D.dpr, 0, 0); g.globalCompositeOperation = 'lighter'; g.translate(x, y); g.scale(1, 0.52); g.rotate(spin * 0.9); g.globalAlpha = 0.95; g.drawImage(markOf(), -z / 2, -z / 2, z, z); g.restore(); g.save(); g.setTransform(D.dpr, 0, 0, D.dpr, 0, 0); g.globalCompositeOperation = 'source-over'; const h = Math.abs(Math.sin(spin * 3)) * 6 * this.zoom, q = 9 * Math.max(0.8, this.zoom), t = y - (unitOn(c, post) ? 104 : 34) * this.zoom - h; g.fillStyle = '#ffe9a8'; g.strokeStyle = '#1a1230'; g.lineWidth = 3; g.beginPath(); g.moveTo(x, t + q); g.lineTo(x - q, t - q * 0.7); g.lineTo(x + q, t - q * 0.7); g.closePath(); g.stroke(); g.fill(); g.restore(); return r;
};

// ---- which button turns the pages: told where they are ----
const tell = () => { const n = document.querySelector('#ui .navbar'); if (!n || n._told || !pads) return; n._told = true; const put = (up, b, end) => { const e = document.createElement('i'); e.className = `pb pb-${b} way`; e.textContent = b; if (end) up.appendChild(e); else up.insertBefore(e, up.firstChild); }; put(n, 'LB'); put(n, 'RB', true); const c = document.querySelector('#ui .topbar [data-k=settings]'); if (c) { const e = document.createElement('i'); e.className = 'pb pb-Menu'; e.textContent = 'Menu'; c.parentNode.insertBefore(e, c); } const g = document.querySelector('#ui .screen .regions, #ui .screen .tabs'); if (g && !g._told) { g._told = true; const h = document.querySelector('#ui .region-head h2'); if (h) { h.insertAdjacentHTML('beforeend', ` ${chip('LT')}${chip('RT')}`); return; } const u = g.parentNode, w = document.createElement('i'); w.className = 'pb pb-LT tabs-way'; w.textContent = 'LT'; u.insertBefore(w, g); const v = document.createElement('i'); v.className = 'pb pb-RT tabs-way'; v.textContent = 'RT'; u.insertBefore(v, g.nextSibling); } };

// ---- once a picture ----
const RATE = 0.11, WAIT = 0.34; let last = 0, wayT = 0, way = '';
const way_ = (dt) => {      // the stick and the cross, one step at a time, then faster
  const x = down(LEFT) ? -1 : down(RIGHT) ? 1 : Math.abs(stick[0]) > 0.5 && Math.abs(stick[0]) >= Math.abs(stick[1]) ? Math.sign(stick[0]) : 0, y = x ? 0 : down(UP) ? -1 : down(DOWN) ? 1 : Math.abs(stick[1]) > 0.5 ? Math.sign(stick[1]) : 0, w = x + ',' + y;
  if (!x && !y) { way = ''; return null; } if (w !== way) { way = w; wayT = WAIT; } else if ((wayT -= dt) > 0) return null; else wayT = RATE; return [x, y];
};
const HINT = (c) => {
  if (!pads) return ''; if (list) return `${chip('A')} choose ${chip('B')} back`; const r = inRoot;
  if (!r) { if (!c || !c.hud || c.paused || c.done) return ''; if (down(LT)) return `${chip('X')} ${chip('Y')} ${chip('B')} raise a work`; const u = post && unitOn(c, post); return c.slot !== null ? `${chip('A')} deploy ${chip('LB')}${chip('RB')} hero ${chip('B')} never mind` : u ? `${chip('A')} empower ${chip('X')} retreat ${chip('LB')}${chip('RB')} hero` : `${chip('A')} choose a hero ${chip('LB')}${chip('RB')} next hero`; }
  if (r.id === 'pack3d') { const s = r.dataset.state; return s === 'pack' ? `${chip('A')} tear it open ${chip('X')} reveal all` : s === 'cards' ? `${chip('A')} next card ${chip('X')} reveal all` : s === 'look' ? `${chip('R')} turn ${chip('A')} choose ${chip('B')} close` : `${chip('A')} choose ${chip('B')} done`; }
  if (r.classList.contains('dlg')) return `${chip('A')} go on`; if (r.classList.contains('modal-bg')) return `${chip('A')} choose${r.querySelector('.result') ? '' : ` ${chip('B')} back`}`; const n = app.cur; if (n === 'title') return '';
  return `${chip('A')} choose${n === 'hub' ? '' : ` ${chip('B')} back`}`;
};
const tick = (t) => {
  requestAnimationFrame(tick); const dt = Math.min(0.1, (t - last) / 1000 || 0); last = t; read(); const load = document.getElementById('loading'); if (load && !load.classList.contains('done')) return; settle(); tell(); const root = inRoot, c = battleCtl();
  if (gleam > 0 && (gleam -= dt) <= 0) ring.classList.add('go');
  if (!root) { if (c) field(c, dt); } else if (root.id === 'pack3d' && !/done|look/.test(root.dataset.state)) { if (hit(A) || hit(B)) root.click(); else if (hit(X)) root.querySelector('[data-k=skip]')?.click(); } else if (app.cur === 'title' && root.dataset.screen === 'title') { if (any) root.click(); } else if (root.classList.contains('dlg')) { if (at_) drop_(); if (hit(A) || hit(B)) root.click(); else if (hit(X)) shot(root, '[data-k=auto]'); else if (hit(Y) || hit(MENU)) shot(root, '[data-k=skip]'); }
  else {
    const v = way_(dt); if (v) { if (v[0] && at_ && at_.localName === 'input') slide(at_, v[0]); else go(v[0], v[1]); } if (Math.abs(stick[3]) > 0.1 && root.id !== 'pack3d') { const s = scroller(at_ || root) || scroller(root) || [...root.querySelectorAll('*')].find((e) => shown(e) && scroller(e) === e); if (s) { s.scrollTop += stick[3] * 900 * dt; if (at_) { box = at_.getBoundingClientRect(); frame_(); } } }
    const menu = !!root.dataset.screen; if (hit(A)) { if (at_) { if (at_.localName === 'select') openList(at_); else if (at_.localName !== 'input') press(at_); } } else if (hit(B)) back(); else if (hit(X) && menu) { const k = at_ && at_.closest('.sq-tile'); if (k) shot(k, '.sq-info'); } else if (menu && hit(LB)) page(-1); else if (menu && hit(RB)) page(1); else if (menu && hit(LT)) tab(-1); else if (menu && hit(RT)) tab(1); else if (menu && hit(MENU)) { sfx('door_open', 0.35); show(app.cur === 'settings' ? 'hub' : 'settings'); } else if (!menu && !list && hit(MENU)) back();
  }
  ring.classList.toggle('away', !!(root && root.dataset.near)); const h = HINT(c); if (h !== hinted) { hinted = h; hint.innerHTML = h; hint.classList.toggle('hidden', !h); hint.classList.toggle('field', !root); }
};
requestAnimationFrame(tick);
if (pads === 0) document.body.classList.add('pad');
export const Pad = { state: () => ({ pads, root: inRoot && (inRoot.id || inRoot.dataset.screen || inRoot.className), at: at_ && (at_.className || at_.localName), text: at_ && at_.textContent.trim().slice(0, 40), post: post && post.id, list: !!list, pack: packOpen() }) }; globalThis.__pad = Pad;
