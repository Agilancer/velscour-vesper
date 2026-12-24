// The sounds of Aces of the Hollow, played ahead of time: the game makes them out of nothing each time it starts, which
// a Pi 3 has better things to do than. Mono, 44100 a second, 16 bits; every take of every sound the game asks for.
//   node tools/aces_sounds.mjs <an aces checkout> <out folder>      (tools/aces_pack.py runs it)
import { readFileSync, writeFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
const A = resolve(process.argv[2]), O = resolve(process.argv[3]), { FOLEY, SR, render } = await import(pathToFileURL(`${A}/src/foley.js`));
if (SR !== 44100) throw new Error('the sounds have another pace now');
const src = ['main', 'strikes', 'fx', 'audio'].map(f => readFileSync(`${A}/src/${f}.js`, 'utf8')).join('\n'), asked = new Set([...src.matchAll(/'([a-z_]+)'/g)].map(m => m[1]));
const list = [], parts = []; let at = 0;
for (const [name, l] of Object.entries(FOLEY)) {
  if (!asked.has(name)) continue;
  for (let v = 0; v < l.n; v++) { const x = render(name, v), o = new Int16Array(x.length); for (let i = 0; i < x.length; i++) o[i] = Math.max(-32767, Math.min(32767, Math.round(x[i] * 32767))); list.push(`${name} ${v} ${at} ${o.length}`); parts.push(Buffer.from(o.buffer)); at += o.length; }
}
writeFileSync(`${O}/sounds.txt`, list.join('\n') + '\n'); writeFileSync(`${O}/sounds.raw`, Buffer.concat(parts));
console.log(`${list.length} takes of ${new Set(list.map(l => l.split(' ')[0])).size} sounds, ${(at / SR).toFixed(1)} s`);
