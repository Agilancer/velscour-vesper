// The controller. The game knows a mouse, keys and fingers; this file is bundled with it (entry.js) and plays all three parts for a pad.
// In play the sticks and buttons go to the hero (`play`, run where the game reads its own input). In any window, dialog or title page a gold frame (`ring`) lies round one thing
// at a time and is moved from thing to thing by where they stand (`go`): whatever answers to a press can be reached, so a window the game gains later needs nothing here.
// Pressing means the very events a mouse would send (`press`), so everything behaves as it was written. No arrow is ever shown.
import { G } from './src/state.js';
import { input } from './src/core/input.js';
import { camera } from './src/core/view.js';
import { controls } from './src/game/controls.js';
import { Auto } from './src/game/autoplay.js';
import { smiteArmed } from './src/game/smite.js';
import { Macros } from './src/game/macros.js';
import { UI } from './src/ui/ui.js';
import { HUD } from './src/ui/hud.js';
import { SLOT_LABELS } from './src/data/bar.js';
import { catchCritter } from './src/game/critters.js';
import { SKILLS } from './src/data/skills.js';
import { sfx } from './src/core/audio.js';

const A = 0, B = 1, X = 2, Y = 3, LB = 4, RB = 5, LT = 6, RT = 7, VIEW = 8, MENU = 9, L3 = 10, R3 = 11, UP = 12, DOWN = 13, LEFT = 14, RIGHT = 15;
// what each button casts: [button, slot of the bar]; the second list while LT is held
const PLAIN = [[A, 0], [X, 2], [Y, 3], [B, 4], [RT, 5], [RB, 14]], HELD = [[A, 6], [X, 7], [Y, 8], [B, 9], [RT, 10], [RB, 11], [LEFT, 12], [UP, 13], [RIGHT, 1]];
SLOT_LABELS.splice(0, 15, 'A', 'LT+▶', 'X', 'Y', 'B', 'RT', 'LT+A', 'LT+X', 'LT+Y', 'LT+B', 'LT+RT', 'LT+RB', 'LT+◀', 'LT+▲', 'RB');
const WINDOWS = ['inventory', 'character', 'tree', 'talents', 'book', 'quest'], OPENS = { inventory: 'KeyI', character: 'KeyC', tree: 'KeyK', talents: 'KeyT', book: 'KeyB', quest: 'KeyQ' };

// ---- the pads, all of them as one ----
const now_ = new Float32Array(16), was = new Float32Array(16), held = new Float64Array(16), stick = [0, 0, 0, 0]; let any = false, pads = 0;
const down = (b) => now_[b] > 0.4, hit = (b) => now_[b] > 0.4 && was[b] <= 0.4, left_ = (b) => now_[b] <= 0.4 && was[b] > 0.4;
const read = (dt) => {
  was.set(now_); now_.fill(0); stick.fill(0); pads = 0; any = false;
  for (const p of navigator.getGamepads()) { if (!p || !p.connected) continue; pads++; for (let i = 0; i < 16; i++) { const v = p.buttons[i] ? p.buttons[i].value : 0; if (v > now_[i]) now_[i] = v; } for (let i = 0; i < 4; i++) { const v = p.axes[i] || 0; if (Math.abs(v) > Math.abs(stick[i])) stick[i] = v; } }
  for (let k = 0; k < 4; k += 2) { const m = Math.hypot(stick[k], stick[k + 1]), n = m < 0.22 ? 0 : Math.min(1, (m - 0.22) / 0.7) / m; stick[k] *= n; stick[k + 1] *= n; }      // a stick at rest is never quite still
  for (let i = 0; i < 16; i++) { held[i] = down(i) ? held[i] + dt : 0; if (hit(i)) any = true; }
};
const rumble = (strong, weak, ms) => { for (const p of navigator.getGamepads()) if (p && p.connected && p.vibrationActuator) p.vibrationActuator.playEffect('dual-rumble', { duration: ms, strongMagnitude: strong, weakMagnitude: weak }); };
const key = (code) => { input.pressed.add(code); };

// ---- in play ----
let near = null, repeat = 0, hp = 0;
const lying = (l) => !l.taken && !l.gone && !l.dead;
const reach = () => {      // the nearest thing A would use rather than strike: someone to talk to, a chest, a way through, something lying there
  const p = G.player, w = G.world; let best = null, bd = 9; const see = (o, r, what, word) => { const d = Math.hypot(o.x - p.x, o.y - p.y); if (d < r && d < bd) { bd = d; best = { o, what, word }; } };
  for (const n of w.npcs || []) if (!n.hidden && n.use) { const who = n.name || (n.vendor && n.vendor.name); see(n, 2.6, 'use', n.stash || n.altar || /^The |Chest|Box/.test(who) ? who || 'Open' : who ? 'Talk to ' + who : 'Talk'); }
  for (const c of w.chests || []) if (!c.opened) see(c, 2.2, 'use', c.name || 'Open');
  for (const q of w.portals || []) see(q, 2.2, 'use', q.label || q.name || 'Enter');
  if (!best || bd > 1.2) for (const l of w.loot || []) if (lying(l)) see(l, 2.4, 'take', 'Take ' + ((l.item && (l.item.name || l.item.base)) || l.name || (l.gold ? 'gold' : 'it')));
  if (!best) { bd = 9; for (const c of w.critters || []) if (c.alive) see(c, 9, 'catch', 'Catch it: ' + c.K.name); }      // (they run from him: no walking up to one)
  if (best && w.nearestHostile('player', p.x, p.y, 3.2, true)) return best.what === 'take' || !bd ? null : bd < 1 ? best : null;      // (never while somebody stands there with an axe)
  return best;
};
const play = (dt) => {
  const p = G.player, w = G.world; if (!p || !w || p.dead || UI.modal || UI.anyOpen() || wheel || G.paused || G.cine) return;
  const lt = down(LT), aimed = Math.hypot(stick[2], stick[3]) > 0.35; let at = null;
  if (aimed) { const [a, b] = camera.screenToTile(G.W / 2 + stick[2] * 200, G.H / 2 + stick[3] * 200), [c, d] = camera.screenToTile(G.W / 2, G.H / 2), l = Math.hypot(a - c, b - d) || 1; at = [p.x + (a - c) / l * 6, p.y + (b - d) / l * 6]; }
  const foe = aimed ? null : w.nearestHostile('player', p.x, p.y, 10, true); p.aim = at || (foe ? [foe.x, foe.y] : [p.x + Math.cos(p.facing) * 4, p.y + Math.sin(p.facing) * 4]);
  if (smiteArmed()) { if (hit(B)) { G.smiteArmed = false; return; } if (hit(A)) { const t = at || (foe ? [foe.x, foe.y] : null); if (t) { const s = camera.tileToScreen(t[0], t[1]); G.tapHook(s[0], s[1], null); } return; } }
  if (hit(A) && !lt && near) { Auto.noteInput(); if (near.what === 'catch') catchCritter(near.o); else if (near.what === 'take') { p.lootTarget = near.o; p.interact = null; p.attackTarget = null; p.setMoveTarget(near.o.x, near.o.y); } else { p.attackTarget = null; p.interact = near.o; } taking = true; }
  if (!down(A)) taking = false;
  for (const [b, slot] of lt ? HELD : PLAIN) { if (b === A && taking) continue; if (hit(b) || (down(b) && b < 12 && fired.has(b) && p.castLock <= 0)) { fired.add(b); if (G.char.bar[slot]) controls.useSlot(slot, at || undefined); else if (hit(b) && slot) { empty(slot); } } if (!down(b)) fired.delete(b); }
  if (hit(LB)) p.usePotion('hp'); if (!lt) { if (hit(UP)) p.usePotion('rejuv'); if (hit(LEFT)) p.usePotion('mp'); if (hit(RIGHT)) p.usePotion('fury'); if (hit(DOWN)) G.showAutomap = !G.showAutomap; } else if (hit(DOWN)) Macros.run(0);
};
let taking = false; const fired = new Set(); let told_ = 0;
const empty = (slot) => { if (G.time - told_ < 4 && G.time >= told_) return; told_ = G.time; UI.log(`Nothing lies on <b>${SLOT_LABELS[slot]}</b> yet: open the menu with View, then Skills, and choose a button for a skill.`, '#ffd860'); };
const update_ = controls.update; controls.update = function (dt) { play(dt); return update_.call(this, dt); };

// ---- what stands under the bar: buttons where the game has painted keys ----
const PAD_ = { A: 'a', B: 'b', X: 'x', Y: 'y' }, face = (s) => PAD_[s] ? `<i class="k-${PAD_[s]}">${s}</i>` : `<i>${s}</i>`;
const label = () => { for (const s of HUD.slots) { const m = s.map, w = typeof m === 'string' ? { hp: 'LB', mp: '◀', rejuv: '▲', fury: '▶' }[m] : SLOT_LABELS[m], e = document.createElement('div'); e.className = 'pad-key'; e.innerHTML = w.split('+').map(face).join(''); s.d.appendChild(e); } };
const hud_ = HUD.init; HUD.init = function () { hud_.call(this); label(); };

// ---- the frame that goes from thing to thing ----
const el = (cls, html, up) => { const e = document.createElement('div'); e.className = cls; if (html) e.innerHTML = html; (up || document.body).appendChild(e); return e; };
const ring = el('pad-ring hidden'), hint = el('pad-hint hidden'), say = el('pad-say hidden'); let at_ = null, box = null, inRoot = null, dragging = false, hinted = '', said = '';
const shown = (e) => { const r = e.getBoundingClientRect(); return r.width > 3 && r.height > 3 ? r : null; };
const HOLDS = /(^|\s)(panel|panel-head|panel-body|screen|dialog-box|seizure-warning-splash|class-big)(\s|$)/;
const answers = (e) => {      // does it answer to a press?
  const t = e.localName; if (e.classList.contains('seizure-warning-prompt')) return true; if (t === 'button' || t === 'select' || t === 'input' || t === 'textarea' || t === 'summary') return !e.disabled && e.type !== 'hidden'; if (t === 'canvas' && e.id === 'game') return false; if (HOLDS.test(e.className)) return false;
  if (t === 'label') return false; const ev = e._ev; return !!(e.onclick || e.onpointerdown || e.oncontextmenu || (ev && (ev.has('click') || ev.has('pointerdown') || ev.has('contextmenu') || ev.has('pointerup'))) || (t === 'a' && e.getAttribute('href')) || (e._drop && e._ev) || e.dataset.pad);
};
const top_ = () => {      // where the frame may go now: what lies on top
  if (keys) return keys.box; if (list) return list.box; if (wheel) return wheel; const splash = document.querySelector('.seizure-warning-splash'); if (splash) return splash;
  if (UI.isTouchTip && !UI.tipEl.classList.contains('hidden') && UI.tipEl.querySelector('button')) return UI.tipEl;
  const l = document.getElementById('screens').children; for (let i = l.length - 1; i >= 0; i--) if (!l[i].classList.contains('hidden') && shown(l[i])) return l[i];
  return G.mode === 'game' && UI.anyOpen() ? UI.panelsEl : null;
};
const things = (root) => { const o = []; for (const e of root.querySelectorAll('*')) { if (dragging ? !e._drop : !answers(e)) continue; const r = shown(e); if (r && (r.width < 900 || r.height < 420)) o.push([e, r]); } if (root === UI.panelsEl) for (const e of document.querySelectorAll('#hud-slots .slot')) { if (dragging && !e._drop) continue; const r = shown(e); if (r) o.push([e, r]); } return o; };
const scroller = (e) => { for (let x = e; x && x.nodeType === 1; x = x.parentNode) if (x.scrollHeight > x.clientHeight + 2 && x._s && x._s.scr) return x; return null; };
const send = (e, type, o = {}) => { const r = box || e.getBoundingClientRect(); return e.dispatchEvent(new PointerEvent(type, { bubbles: type !== 'pointerenter' && type !== 'pointerleave', cancelable: true, pointerId: 77, pointerType: 'mouse', button: 0, clientX: r.left + r.width / 2, clientY: r.top + r.height / 2, ...o })); };
const leave = () => { if (at_ && at_.isConnected && !dragging) send(at_, 'pointerleave'); };
const hold = (e, quiet) => {      // the frame goes round e
  if (at_ !== e) { leave(); if (at_ && !quiet) sfx('ui', 0.25, 1.5); } at_ = e; e.scrollIntoView({ block: 'nearest' }); box = e.getBoundingClientRect(); frame_(); if (dragging) { send(e, 'pointermove'); return; }
  if (!UI.isTouchTip) { send(e, 'pointerenter'); send(e, 'pointerover'); if (!UI.tipEl.classList.contains('hidden')) UI.placeTipAtAnchor(e); }
};
const frame_ = () => { if (!at_ || !box) { ring.classList.add('hidden'); return; } const s = ring.style; s.left = Math.round(box.left - 4) + 'px'; s.top = Math.round(box.top - 4) + 'px'; s.width = Math.round(box.width + 8) + 'px'; s.height = Math.round(box.height + 8) + 'px'; ring.classList.remove('hidden'); ring.classList.toggle('held', dragging); };
const drop_ = () => { leave(); at_ = box = null; ring.classList.add('hidden'); };
const first = (l) => {      // where it stands when a page opens: the button that is what one came for, a skill that can be learnt, what is marked, else what is highest, then furthest left
  const w = l.find(([e]) => e.dataset.pad === 'first' || e.classList.contains('seizure-warning-prompt')) || l.find(([e]) => e.localName === 'button' && /^(enter|descend|set sail|board)\b/i.test(e.textContent.trim())) || l.find(([e]) => e.classList.contains('avail')) || l.find(([e]) => /(^|\s)(selected|active|on|sel)(\s|$)/.test(e.className) && e.localName !== 'button'); if (w) return w[0]; let b = null, s = 1e9; for (const [e, r] of l) { if (/panel-close/.test(e.className) || e.closest('#hud-slots')) continue; const v = r.top * 2 + r.left * 0.5; if (v < s) { s = v; b = e; } } return b || (l[0] && l[0][0]);
};
const closest_ = (l, r) => { let b = null, s = 1e9; const x = r.left + r.width / 2, y = r.top + r.height / 2; for (const [e, q] of l) { const v = Math.hypot(q.left + q.width / 2 - x, q.top + q.height / 2 - y); if (v < s) { s = v; b = e; } } return b; };
const go = (dx, dy) => {      // to the next thing that way: near in that direction, and hardly aside
  const root = top_(); if (!root) return; const l = things(root); if (!l.length) return; if (!at_ || !box) { hold(first(l)); return; } const r = at_.getBoundingClientRect(), cx = r.left + r.width / 2, cy = r.top + r.height / 2; let b = null, s = 1e9;
  for (const [e, q] of l) { if (e === at_ || e.contains(at_)) continue; const ex = q.left + q.width / 2, ey = q.top + q.height / 2, far = dx ? (ex - cx) * dx : (ey - cy) * dy; if (far < 3) continue;
    const gap = dx ? Math.max(0, dx > 0 ? q.left - r.right : r.left - q.right) : Math.max(0, dy > 0 ? q.top - r.bottom : r.top - q.bottom), over = dx ? Math.min(q.bottom, r.bottom) - Math.max(q.top, r.top) : Math.min(q.right, r.right) - Math.max(q.left, r.left), aside = over > 2 ? Math.abs(dx ? ey - cy : ex - cx) * 0.25 : -over * 2.2 + 26; const v = gap + far * 0.12 + aside; if (v < s) { s = v; b = e; } }
  if (b) hold(b);
};
const settle = () => {      // the page may have been made anew under it
  let root = top_(); if (root && root.classList.contains('title-screen') && !root.classList.contains('title-ready')) root = null; if (root !== inRoot) { inRoot = root; if (at_) drop_(); if (root && pads) { const l = things(root); if (l.length) hold(first(l), true); } return; } if (!root) return;
  if (at_ && (!at_.isConnected || !shown(at_))) { const l = things(root), b = l.length && box ? closest_(l, box) : null; at_ = null; if (b) hold(b, true); else drop_(); } else if (!at_ && pads) { const l = things(root); if (l.length) hold(first(l), true); } else if (at_) { const r = at_.getBoundingClientRect(); if (Math.abs(r.left - box.left) + Math.abs(r.top - box.top) + Math.abs(r.width - box.width) + Math.abs(r.height - box.height) > 1) { box = r; frame_(); } }
};
const press = (e, o) => { send(e, 'pointerdown', o); send(e, 'pointerup', o); if (e.isConnected) { if (o && o.shiftKey) send(e, 'click', o); else e.click(); } };
const right = (e) => { send(e, 'pointerdown', { button: 2 }); send(e, 'pointerup', { button: 2 }); send(e, 'contextmenu', { button: 2 }); };
const slide = (e, d) => { const st = +e.step || 1, a = +(e.min || 0), b = +(e.max || 100), n = Math.max(st, Math.round((b - a) / 20 / st) * st); e.value = String(Math.max(a, Math.min(b, +e.value + d * n))); e.dispatchEvent(new Event('input', { bubbles: true })); e.dispatchEvent(new Event('change', { bubbles: true })); };
const back = () => {      // B
  if (dragging) { letGo(true); return; } if (keys) { keys.done(); return; } if (list) { shutList(); return; } if (wheel) { shutWheel(); return; }
  if (UI.isTouchTip && !UI.tipEl.classList.contains('hidden')) { UI.hideTip(); return; } const root = top_(); if (!root) return;
  if (root === UI.panelsEl) { const l = [...UI.panels.keys()]; sfx('ui'); if (l.length > 1 && at_) { const own = at_.closest('.panel'); if (own && own.dataset.panel !== 'inventory') { UI.closePanel(own.dataset.panel); return; } } UI.closeAll(); return; }
  if (root.classList.contains('seizure-warning-splash')) { root.click(); return; } const n = document.body, k = [...root.querySelectorAll('button')].reverse().find((q) => /^(back|cancel|close|done|later|ok|no|return|leave|not now|resume)\b/i.test(q.textContent.trim()) && !q.disabled && shown(q));
  if (k) { press(k); return; } n.dispatchEvent(new KeyboardEvent('keydown', { bubbles: true, code: 'Escape', key: 'Escape' })); n.dispatchEvent(new KeyboardEvent('keyup', { bubbles: true, code: 'Escape', key: 'Escape' }));
};
const lift = () => { if (!at_ || dragging) return; const e = at_; send(e, 'pointerdown'); document.dispatchEvent(new PointerEvent('pointermove', { pointerId: 77, pointerType: 'mouse', clientX: box.left + box.width / 2 + 9, clientY: box.top + box.height / 2 + 9 })); if (UI.ghost.classList.contains('hidden')) { document.dispatchEvent(new PointerEvent('pointercancel', { pointerId: 77 })); sfx('error'); return; } dragging = true; sfx('ui'); frame_(); };
const letGo = (off) => { const r = box, x = r.left + r.width / 2, y = r.top + r.height / 2; dragging = false; document.dispatchEvent(new PointerEvent(off ? 'pointercancel' : 'pointerup', { pointerId: 77, pointerType: 'mouse', clientX: x, clientY: y })); frame_(); };
const choose = () => {      // A
  if (!at_) return; if (dragging) { letGo(false); return; } const e = at_, t = e.localName; if (t === 'select') { openList(e); return; } if (t === 'textarea' || (t === 'input' && /^(text|search|email|url|number|password)$/.test(e.type))) { openKeys(e); return; } if (t === 'input' && e.type === 'range') return; if (heroCard(e)) { if (!e.classList.contains('sel')) press(e); hold(begin_()); return; } press(e);
};
const heroCard = (e) => e && e.classList.contains('class-card') && !e.closest('.del-mode'), begin_ = () => document.querySelector('.class-screen .btn.big');      // the choice of a hero: whoever the frame rests on is shown, A goes on to Begin, Menu begins at once
let rests = 0;
const turn = (d) => {      // LB and RB: from window to window
  const open_ = [...UI.panels.keys()], i = WINDOWS.findIndex((n) => open_.includes(n) || (n === 'tree' && open_.some((q) => /tree|skill/.test(q) && q !== 'book'))); if (open_.some((n) => /vendor|stash|reliquary|jewelbox|keep/.test(n))) return tab(d); UI.closeAll(); key(OPENS[WINDOWS[(Math.max(0, i) + d + WINDOWS.length) % WINDOWS.length]]); drop_(); inRoot = null;
};
const tab = (d) => { const root = top_(); if (!root) return; const g = [...root.querySelectorAll('.tabs, .tab-row, .settings-tabs, .rel-tabs, [role="tablist"]')].find(shown); if (!g) return; const l = [...g.children].filter((e) => answers(e) && shown(e)), i = l.findIndex((e) => /(^|\s)(on|active|selected|sel)(\s|$)/.test(e.className)); const e = l[(Math.max(0, i) + d + l.length) % l.length]; if (e) { leave(); at_ = null; box = e.getBoundingClientRect(); press(e); at_ = null; const m = things(root), n = closest_(m, box); if (n) hold(n, true); } };

// ---- a list in place of a <select>'s own ----
let list = null; const openList = (s) => { const w = el('pad-over'), b = el('pad-list', '', w); for (const o of s.options) { const q = document.createElement('button'); q.className = 'btn' + (o.selected ? ' red' : ''); if (o.selected) q.dataset.pad = 'first'; q.textContent = o.text; q.disabled = o.disabled; q.onclick = () => { shutList(); s.value = o.value; s.dispatchEvent(new Event('input', { bubbles: true })); s.dispatchEvent(new Event('change', { bubbles: true })); }; b.appendChild(q); } list = { w, box: b, from: s }; };
const shutList = () => { const f = list.from; list.w.remove(); list = null; inRoot = top_(); if (f.isConnected) hold(f, true); sfx('ui'); };

// ---- a keyboard on the screen ----
let keys = null; const ROWS = ['1234567890', 'qwertyuiop', "asdfghjkl'", 'zxcvbnm-. '];
const openKeys = (i) => {
  const w = el('pad-over'), b = el('pad-keys', '', w), line = el('pad-line', '', b); let big = !i.value; const max = i.maxLength > 0 ? i.maxLength : 60, tell = () => { i.dispatchEvent(new Event('input', { bubbles: true })); draw(); }, draw = () => { line.textContent = i.value + '|'; for (const q of b.querySelectorAll('[data-c]')) q.textContent = q.dataset.c === ' ' ? '␣' : big ? q.dataset.c.toUpperCase() : q.dataset.c; };
  const add = (c) => { if (i.value.length < max) { i.value += big ? c.toUpperCase() : c; big = c === ' '; tell(); } else sfx('error'); }, del = () => { i.value = i.value.slice(0, -1); if (!i.value) big = true; tell(); }, put = (up, t, f, cls = '') => { const q = document.createElement('button'); q.className = 'btn ' + cls; q.textContent = t; q.onclick = f; up.appendChild(q); return q; };
  for (const r of ROWS) { const row = el('pad-row', '', b); for (const c of r) { const q = put(row, c, () => add(c)); q.dataset.c = c; if (c === 'g') q.dataset.pad = 'first'; } } const row = el('pad-row', '', b); put(row, 'Shift (Y)', () => { big = !big; draw(); }, 'wide'); put(row, 'Delete (X)', del, 'wide'); put(row, 'Done (Menu)', () => done(), 'wide red');
  const done = () => { w.remove(); keys = null; i.dispatchEvent(new Event('change', { bubbles: true })); inRoot = top_(); if (i.isConnected) hold(i, true); sfx('ui'); }; keys = { box: b, done, del, shift: () => { big = !big; draw(); } }; draw();
};

// ---- View: everything at a glance ----
let wheel = null; const shutWheel = () => { if (wheel) { wheel.parentNode.remove(); wheel = null; inRoot = null; drop_(); } };
const openWheel = () => {
  const w = el('pad-over'), b = el('pad-wheel', '', w), put = (pic, name, f, mark) => { const q = document.createElement('button'); q.className = 'pad-tile'; q.innerHTML = `${pic.length > 1 ? `<img src="assets/ui/btn_${pic}.webp" alt="" draggable="false">` : `<em>${pic}</em>`}<span>${name}</span>${mark ? `<b>${mark}</b>` : ''}`; q.onclick = () => { shutWheel(); sfx('ui'); f(); }; b.appendChild(q); return q; }, c = G.char || {}, on = (id) => { const e = document.getElementById(id); return e && !e.classList.contains('hidden'); };
  put('bag', 'Inventory', () => key('KeyI')).dataset.pad = 'first'; put('stats', 'Character', () => key('KeyC'), c.statPoints || ''); put('skills', 'Skills', () => key('KeyK'), c.skillPoints || ''); put('talent', 'Talents', () => key('KeyT'), c.talentPoints || ''); put('book', 'Skill book', () => key('KeyB')); put('quest', 'Quests', () => key('KeyQ'));
  put('auto', Auto.on ? 'Auto-play: on' : 'Auto-play', () => key('KeyP')); if (on('hearth-btn')) put('⌂', 'Hearthstone', () => key('KeyH')); if (on('madness-btn')) put('☠', 'Madness', () => key('KeyG')); if (on('smite-btn')) put('⚡', 'Smite', () => key('KeyF')); put('✥', 'Controls', help); put('☰', 'Game menu', () => key('Escape')); wheel = b;
};
const chip = (b) => `<i class="pb pb-${b.replace(/[^A-Za-z]/g, '')}">${b}</i>`;
const help = () => UI.dialog({ title: 'The controller', cls: 'pad-help', buttons: [{ label: 'Close' }], html: `<div class="ph">
  <div><b>In play</b><p>${chip('L')} walk &nbsp; ${chip('R')} aim (let go: the nearest foe)</p><p>${chip('A')} strike, talk, open, take</p><p>${chip('X')} ${chip('Y')} ${chip('B')} ${chip('RT')} ${chip('RB')} skills</p><p>${chip('LT')} held: nine more, on the same buttons and ${chip('◀')} ${chip('▲')} ${chip('▶')}</p><p>${chip('LB')} healing potion</p><p>${chip('▲')} rejuvenation &nbsp; ${chip('◀')} mana &nbsp; ${chip('▶')} fury</p><p>${chip('▼')} map &nbsp; ${chip('LT')}+${chip('▼')} first macro</p><p>${chip('L')} held down: auto-play &nbsp; ${chip('R')} pressed: nearer, further</p><p>${chip('View')} all windows &nbsp; ${chip('Menu')} game menu</p></div>
  <div><b>In windows</b><p>${chip('L')} from thing to thing &nbsp; ${chip('R')} scroll</p><p>${chip('A')} choose; on an item: what can be done with it</p><p>${chip('X')} use, wear, sell, buy, learn at once</p><p>${chip('Y')} pick up; ${chip('A')} lays it down, ${chip('B')} puts it back</p><p>${chip('LB')} ${chip('RB')} the window before, the next</p><p>${chip('LT')} ${chip('RT')} the leaf before, the next</p><p>${chip('B')} back</p><p class="dim">To give a skill another button: ${chip('View')}, Skill book, ${chip('Y')} on the skill, ${chip('A')} on a place of the bar.</p></div></div>` });

// ---- once a picture ----
const RATE = 0.11, WAIT = 0.34; let last = 0, wayT = 0, way = '';
const steer = (dt) => {      // the stick and the cross, one step at a time, then faster
  const x = down(LEFT) ? -1 : down(RIGHT) ? 1 : Math.abs(stick[0]) > 0.5 && Math.abs(stick[0]) >= Math.abs(stick[1]) ? Math.sign(stick[0]) : 0, y = x ? 0 : down(UP) ? -1 : down(DOWN) ? 1 : Math.abs(stick[1]) > 0.5 ? Math.sign(stick[1]) : 0, w = x + ',' + y;
  if (!x && !y) { way = ''; return; } if (w !== way) { way = w; wayT = WAIT; } else if ((wayT -= dt) > 0) return; else wayT = RATE; if (x && at_ && at_.localName === 'input' && at_.type === 'range') slide(at_, x); else go(x, y);
};
const HINT = () => {
  if (!pads) return ''; if (keys) return `${chip('A')} letter ${chip('X')} delete ${chip('Y')} shift ${chip('Menu')} done`; if (dragging) return `${chip('A')} lay it here ${chip('B')} put it back`; if (list || wheel) return `${chip('A')} choose ${chip('B')} back`; const r = inRoot; if (!r) return '';
  if (r === UI.tipEl) return `${chip('A')} choose ${chip('B')} back`; if (r === UI.panelsEl) { const e = at_, item = e && e._ev && e._ev.has('contextmenu'); return `${chip('A')} choose ${item ? `${chip('X')} at once ${chip('Y')} pick up ` : ''}${chip('B')} close ${chip('LB')}${chip('RB')} windows`; } if (r.classList.contains('title-screen') || r.classList.contains('seizure-warning-splash')) return `${chip('A')} choose`; if (r.classList.contains('class-screen')) return `${chip('A')} choose ${chip('Menu')} begin ${chip('B')} back`; return `${chip('A')} choose ${chip('B')} back`;
};
const awake = () => { const t = document.querySelector('.title-screen'); if (t && !document.querySelector('.seizure-warning-splash') && !t.nextElementSibling && !t.classList.contains('title-ready') && any) { t.dispatchEvent(new PointerEvent('pointerdown', { bubbles: true, pointerType: 'mouse' })); t.dispatchEvent(new PointerEvent('pointerup', { bubbles: true, pointerType: 'mouse' })); t.click(); return true; } return false; };
const tick = (t) => {
  requestAnimationFrame(tick); const dt = Math.min(0.1, (t - last) / 1000 || 0); last = t; read(dt); if (pads && input.lastPointerType !== 'pad') input.lastPointerType = 'pad'; if (any) document.body.classList.add('pad'); const load = document.getElementById('loading'); if (load && !load.classList.contains('hidden')) { if (at_) drop_(); return; }
  if (awake()) return; settle(); const root = inRoot;
  if (!root || !heroCard(at_) || at_.classList.contains('sel') || way) rests = 0; else if ((rests += dt) > 0.12) press(at_);
  if (root) {
    if (input.joy.active) input.endJoy(); steer(dt); if (Math.abs(stick[3]) > 0.1) { const s = scroller(at_ || root) || [...root.querySelectorAll('*')].find((e) => shown(e) && scroller(e) === e); if (s) { s.scrollTop += stick[3] * 900 * dt; if (at_) { box = at_.getBoundingClientRect(); frame_(); } } }
    if (hit(A)) choose(); else if (hit(B)) back(); else if (hit(X)) { if (keys) keys.del(); else if (at_ && !dragging) right(at_); } else if (hit(Y)) { if (keys) keys.shift(); else if (dragging) letGo(false); else lift(); } else if (!dragging && !keys && !list) { if (hit(MENU)) { if (wheel) shutWheel(); else if (root === UI.panelsEl) UI.closeAll(); else if (root.classList.contains('class-screen')) press(begin_()); else back(); } else if (hit(VIEW)) { if (wheel) shutWheel(); else if (root === UI.panelsEl) UI.closeAll(); } else if (root === UI.panelsEl || wheel) { if (hit(LB)) { shutWheel(); turn(-1); } else if (hit(RB)) { shutWheel(); turn(1); } else if (hit(LT)) tab(-1); else if (hit(RT)) tab(1); } else if (hit(LT) || hit(LB)) tab(-1); else if (hit(RT) || hit(RB)) tab(1); } else if (keys && hit(MENU)) keys.done();
  } else if (G.mode === 'game' && G.player) {
    const j = input.joy; if (stick[0] || stick[1]) { j.active = true; j.vx = stick[0]; j.vy = stick[1]; } else if (j.active) { j.active = false; j.vx = j.vy = 0; }
    if (!G.cine) { if (hit(VIEW)) { sfx('ui'); openWheel(); } if (hit(MENU)) key('Escape'); if (hit(R3)) { const z = G.settings.zoom || 1; G.settings.zoom = z > 1.15 ? 0.8 : z < 0.95 ? 1 : 1.3; camera.computeZoom(); } if (held[L3] > 0.6 && held[L3] - dt <= 0.6) { key('KeyP'); rumble(0.2, 0.3, 120); } }
    if ((repeat -= dt) <= 0) { repeat = 0.15; near = !G.player.dead && !G.cine && pads ? reach() : null; } const p = G.player; if (p.hp < hp - p.maxHp * 0.06) rumble(Math.min(1, (hp - p.hp) / p.maxHp * 2.5), 0.3, 160); hp = p.hp;
  }
  const s = near && !root ? `${chip('A')} ${near.word.replace(/[<&]/g, '')}` : ''; if (s !== said) { said = s; say.innerHTML = s; say.classList.toggle('hidden', !s); } const h = HINT(); if (h !== hinted) { hinted = h; hint.innerHTML = h; hint.classList.toggle('hidden', !h); }
};
requestAnimationFrame(tick);
export const Pad = { state: () => ({ pads, root: inRoot && (inRoot.id || inRoot.className), at: at_ && (at_.id || at_.className || at_.localName), text: at_ && at_.textContent.trim().slice(0, 40), near: near && near.word, dragging, keys: !!keys, list: !!list, wheel: !!wheel }), SKILLS };
