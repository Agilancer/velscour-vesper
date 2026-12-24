// The console's Aces against the game's own rules: whole journeys played by both out of the same seeds, and every event, hand and draw compared.
//   node tests/aces_parity.mjs <an aces checkout> [how many journeys]
import { execFileSync, spawn } from 'node:child_process';
import { dirname, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { mkdtempSync, readFileSync, writeSync, rmSync } from 'node:fs';
import { tmpdir, availableParallelism } from 'node:os';
const HERE = dirname(fileURLToPath(import.meta.url)), A = resolve(process.argv[2] || HERE + '/../../aces');
if (process.argv[3] === 'play') {
  const C = await import(pathToFileURL(A + '/src/cards.js')), D = await import(pathToFileURL(A + '/src/data.js')), B_ = await import(pathToFileURL(A + '/src/battle.js')), Q = await import(pathToFileURL(A + '/src/run.js'));
  D.setBestiary(JSON.parse(readFileSync(A + '/assets/bestiary.json')));
  let out = []; const put = (...a) => { out.push(a.join('')); if (out.length > 4000) flush(); }, flush = () => { const b = Buffer.from(out.join('\n') + '\n'); for (let i = 0; i < b.length;) i += writeSync(1, b, i); out = []; };
  if (process.argv[4] === 'lines') {
    const R = C.rng(7); for (let i = 0; i < 60000; i++) { const c = []; for (let j = 0; j < 5; j++) { const w = R() < .2, near = R() < .5; const r = near ? 10 + R.int(5) : 2 + R.int(13), s = R() < .5 ? 1 : R.int(4); c.push({ id: j + 1, w, r, s }); } const e = C.evalLine(c); put(e.rank, ' ', e.mult, ' ', e.suits); }
    flush(); process.exit(0);
  }
  const T = ['deal', 'guard', 'hurt', 'over', 'heal', 'turn', 'frozen', 'fskill', 'status', 'place', 'line', 'pass', 'back', 'unseal', 'redraw', 'skill', 'swap', 'potion'], WHY = [undefined, 'burn', 'line', 'thorns', 'skill', 'tithe'], ST = ['burn', 'chill', 'frozen', 'cleansed'];
  const FS = Object.keys(B_.FOE_SKILLS), SK = Object.keys(B_.SKILLS), IT = D.ITEMS.map(i => i.id), STY = Object.keys(D.STYLES), TR = Object.keys(D.TRAITS), CL = Object.keys(D.CLASSES), KIND = ['fight', 'elite', 'boss'], it = id => id ? IT.indexOf(id) : -1;
  const cd = c => !c ? '-' : c.seal ? 'x' + c.seal : `${c.id}${c.w ? (c.fleeting ? 'f' : 'w') : 'c'}${c.r}.${c.w ? (c.j === 'little' ? 1 : 0) : c.s}`, n = x => x ? 1 : 0;
  let last = 1; const own = c => c && c.id;
  const tell = ev => { for (const e of ev) {
    const t = T.indexOf(e.t), id = e.t === 'fskill' ? FS.indexOf(e.id) : e.t === 'skill' ? SK.indexOf(e.id) : e.t === 'status' ? ST.indexOf(e.s) : 0, w = e.t === 'over' ? e.win : e.w || 0;
    let s = [t, w, e.t === 'place' ? e.hi : e.n || 0, WHY.indexOf(e.why), e.t === 'skill' ? (e.cell ?? -1) : e.t === 'line' ? 0 : e.cell || 0, id, e.k || 0].join(' ');
    if (own(e.card)) s += ' ' + cd(e.card); if (e.drew) s += ' drew ' + e.drew;
    if (e.t === 'line') { s += ` ${e.hand.rank}/${e.hand.mult}/${e.hand.suits}`; const h = e.hit; if (h) s += ` ${h.dmg} x${h.mult} ${h.lv.join('')} m${n(h.mark)} c${n(h.chilled)} b${h.burn ? h.burn.d : 0} h${h.heal || 0} s${h.chill || 0} f${n(h.freeze)} r${n(h.capped)} +${n(e.combo)}`; }
    else for (const c of e.cells || []) s += Array.isArray(c) ? ` ${c[0]}:${cd(c[1])}` : ` ${c}:`;
    put(s);
  } };
  const state = B => put(`= ${B.R.state()} ${B.turn} ${B.deck.length} ${B.over}` + B.sides.map(S => ` | ${S.hp}/${S.max} ${S.res} ${S.st.burn ? S.st.burn.d : 0},${S.st.burn ? S.st.burn.t : 0},${S.st.chill},${S.st.frozen},${S.st.mark},${S.st.guard}` + S.hand.map(c => ' ' + cd(c)).join('')).join(''));
  const whole = r => put(`run ${r.chapter} ${r.row} ${r.n} hp${r.hp} g${r.gold} p${r.potions} l${r.lvl} x${r.xp} w${it(r.weapon)} a${it(r.armour)} c${r.charms.map(c => it(c) + ',').join('')}`);
  const foe = f => put(`foe ${f.idx} ${KIND.indexOf(f.kind)} ${f.hp}/${f.max} a${f.atk} r${f.armor} h${f.handSize} ${f.cunning.toFixed(6)} s${STY.indexOf(f.style)} t${f.traits.map(t => TR.indexOf(t) + ',').join('')}`);
  for (const a of process.argv.slice(4)) {
    const seed = +a, r = Q.newRun(CL[seed % 6], '', seed * 7919 + 13, Math.floor(seed / 6) % 3); let base = null; whole(r);
    while (!r.done) {
      const nd = r.map[r.row + 1];
      if (nd.foe) for (;;) {
        foe(nd.foe); const { B, ev } = B_.newBattle(Q.heroSide(r), { ...nd.foe, ai: nd.foe.ai }, C.rng((r.seed ^ (r.n++ * 2654435761)) | 0)); tell(ev); state(B); let turns = 0;
        while (B.over < 0 && turns++ < 300) { tell(B_.autoTurn(B)); state(B); }
        if (B.over === 0 || (nd.falls || 0) >= 5) { const s = Q.winFight(r, nd, B.sides[0].hp, B.sides[0].potions); put(`won g${s.gold} s${s.stars} u${s.ups.length} ${n(s.capped)}${n(s.fine)}${n(s.potion)}${n(s.fullBelt)}`, (s.picks || []).map(p => ' ' + it(p)).join('')); if (s.picks && s.picks.length) Q.take(r, s.picks[r.gold % s.picks.length], r.gold % 3); break; }
        Q.fallFight(r, nd, B.sides[0].potions);
      } else if (nd.type === 'shop') {
        const s = Q.shopStock(r); put(`shop f${it(s.featured)} p${s.potion} g${s.forge}`, s.items.map(p => ' ' + it(p)).join(''));
        s.items.forEach((id, i) => { const p = Q.price(D.ITEM[id]); if (r.gold >= p) { r.gold -= p; Q.take(r, id, i % 3); } }); if (r.gold >= s.forge) { r.gold -= s.forge; Q.forge(r, r.chapter & 1 ? 'atk' : 'hp'); }
      } else if (nd.type === 'camp') { if (r.chapter % 3 === 0) Q.temper(r); else if (r.chapter % 3 === 1) Q.hone(r); else Q.toughen(r); }
      else { const o = Q.offers(r, C.rng(r.seed + r.n++ * 31), 3, 0, null, false); put('shrine', o.map(p => ' ' + it(p)).join('')); if (o.length) Q.take(r, o[0], 1); }
      Q.advance(r); whole(r);
    }
  }
  flush(); process.exit(0);
}
const tmp = mkdtempSync(tmpdir() + '/aces-'), bin = tmp + '/parity'; let bad = 0, seen = 0;
execFileSync('cc', ['-O2', '-std=c11', '-ffp-contract=off', ...(process.env.SANE ? ['-g', '-fsanitize=address,undefined', '-fno-sanitize-recover'] : []), HERE + '/aces_parity.c', HERE + '/../games/aces/rules.c', '-o', bin, '-lm'], { stdio: 'inherit' });
if (execFileSync('node', [HERE + '/../tools/aces_data.mjs', A]).toString() !== readFileSync(HERE + '/../games/aces/data.inc', 'utf8')) { bad++; console.log('FAULT the tables: games/aces/data.inc is not what tools/aces_data.mjs makes of this checkout'); } else console.log('ok    the tables');
const run = (cmd, args) => new Promise(done => { const p = spawn(cmd, args, { stdio: ['ignore', 'pipe', 'inherit'] }), b = []; p.stdout.on('data', d => b.push(d)); p.on('close', c => done(c ? `ended with ${c}\n` + Buffer.concat(b) : Buffer.concat(b).toString())); });
const one = async what => {
  const t = Date.now(), [js, c] = await Promise.all([run('node', [fileURLToPath(import.meta.url), A, 'play', what]), run(bin, [what])]); seen += js.length;
  if (js === c && js.length > 1000) return console.log(`ok    ${what === 'lines' ? 'sixty thousand lines read' : 'journey ' + what} (${js.split('\n').length} events, ${((Date.now() - t) / 1000).toFixed(1)} s)`);
  bad++; const x = js.split('\n'), y = c.split('\n'), i = x.findIndex((l, k) => l !== y[k]); console.log(`FAULT ${what}: they part at line ${i}\n` + x.slice(Math.max(0, i - 4), i).map(l => '        ' + l).join('\n') + `\n  game  ${x[i]}\n  vv    ${y[i]}`);
};
const N = +process.argv[3] || 12, todo = ['lines', ...Array.from({ length: N }, (_, i) => String(i))]; await Promise.all(Array.from({ length: Math.max(1, availableParallelism() - 1) }, async () => { while (todo.length) await one(todo.shift()); }));
rmSync(tmp, { recursive: true }); console.log(bad + ' faults'); process.exit(bad ? 1 : 0);
