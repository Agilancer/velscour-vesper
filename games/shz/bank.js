// Secret Handshake Z's recordings on a console. This stands where its src/audio/bank.js does when it is packed (shelf/shz/build.sh) and says the same to those who ask: every take is a file of its own (shelf/shz/sounds.py), unpacked when it is first heard, and tunes are read as they play.
import { clamp } from '../core/util.js';
let C = null, bus = null, book = null; const last = new Map(), turn = new Map(), voices = new Set(), takes = new Map();
export const state = { played: {}, late: 0, music: [], packs: 1, of: 1 };
const take = (f, long) => { let b = takes.get(f); if (b === undefined) takes.set(f, (b = globalThis.__sound(`assets/sound/${f}.ogg`, long))); return b; };
export async function open(ctx, out, onReady) { C = ctx; bus = out; try { book = await (await fetch('assets/sound/index.json')).json(); } catch (e) { console.error('FAULT no recorded sound', e.message); } onReady?.(); }
export const has = (id) => !!book?.cues[id];
/** Play a cue. true: it is taken care of (or it was too soon for another). o: v loud, p pitch, pan, top (always heard), gap (seconds between two), wait (seconds until it sounds), as (counts as this cue when it comes to gaps). */
export function play(id, o = {}) {
  const Q = book?.cues[id]; if (!Q) return false; const t = C.currentTime, me = o.as || id, gap = o.gap ?? Q[0] / 1000; if (t - (last.get(me) ?? -99) < gap || voices.size >= (o.top ? 30 : 22)) return true;
  const i = turn.get(id) ?? (Math.random() * Q[1]) | 0, b = take(`${id}-${i % Q[1]}`); if (!b) return false; last.set(me, t); turn.set(id, i + 1); state.played[id] = (state.played[id] || 0) + 1;
  const s = C.createBufferSource(), g = C.createGain(); s.buffer = b; s.playbackRate.value = clamp((o.p || 1) * (o.same ? 1 : 0.97 + Math.random() * 0.06), 0.45, 1.85); g.gain.value = 0.84 * (o.v ?? 1); s.connect(g); let end = g;
  if (o.pan) { end = C.createStereoPanner(); end.pan.value = clamp(o.pan, -0.8, 0.8); g.connect(end); } end.connect(bus); voices.add(s); s.onended = () => { voices.delete(s); end.disconnect(); }; s.start(t + (o.wait || 0)); return true;
}
let on = [], now = null;
const fade = (q, T = 0.7) => { const t = C.currentTime, p = q.g.gain; p.cancelScheduledValues(t); p.setValueAtTime(p.value, t); p.linearRampToValueAtTime(0, t + T); q.s.stop(t + T + 0.05); setTimeout(() => { q.s.disconnect(); q.g.disconnect(); }, T * 1000 + 300); };
/** ids: what should be heard, the tune first and then the place. Something already playing plays on. */
export async function score(ids, out, fallback) {
  const key = ids.join(); if (!C || !book) { fallback(true); return; } if (key === now) return; now = key; const t = C.currentTime, next = []; fallback(ids.length > 0 && !book.loops.includes(ids[0]));
  ids.forEach((id, i) => { const was = on.find((q) => q.id === id); if (was) { next.push(was); return; } const b = book.loops.includes(id) && take(id, true); if (!b) return; const s = C.createBufferSource(), g = C.createGain(); s.buffer = b; s.loop = true; g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(i ? 0.5 : 1, t + 0.8); s.connect(g); g.connect(out); s.start(t + 0.01); next.push({ id, s, g }); });
  on.filter((q) => !next.includes(q)).forEach((q) => fade(q)); on = next; state.music = on.map((q) => q.id);
}
