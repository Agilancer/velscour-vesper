#!/usr/bin/env python3
"""tests/orphaxon_test.py [<k>/<n>] [echo]: Orphaxon as tools/shelf.sh built it (build/shelf/orphaxon), more than its shelf test has time for. Every one of its rooms (or each n-th, from the k-th) under a mashed pad, with no fault, a picture that is one and rock that is
the script's own to the dot; what a picture takes there, the script's part and the most; and the echo: how loud, how long, how wide, beside what a browser makes of the game's own noise. Which rooms were the slowest is said at the end. JOBS=<n> at once (6)."""
import array, importlib.util, math, os, random, re, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
R = Path(__file__).resolve().parent.parent; sys.path.insert(0, str(R / 'tests')); import shelf_games as S
sp = importlib.util.spec_from_file_location('play', R / 'shelf/orphaxon/play.py'); P = importlib.util.module_from_spec(sp); sp.loader.exec_module(P)
def begin():
    g = S.Game('orphaxon', long=900); g.pads(1); ask = P.asker(g)
    for _ in range(60):
        g.wait(10)
        if ask('__O.G.ready&&__O.G.mode==="title"&&__O.G.t>60'): break
    g.tap('a', w=100); ask("(()=>{const h=__O.W.hero;h.hurt=()=>false;h.max=h.hp=999;return 1})()"); return g, ask
def rooms(l):
    g, ask = begin(); out = []; rnd = random.Random(l[0])
    try:
        for r in l:
            P.enter(g, ask, r); g.say('time'); g.hear(''); n, bad = ask(P.SAME); g.say('time'); g.hear('')
            for _ in range(14): b = rnd.choice(['a', 'x', 'b', 'y', 'rt', 'lb']); g.say(f'pad 0 lx {rnd.choice([-32000, 32000, 32000])}', f'pad 0 {b} {32000 if b == "rt" else 1}', 'wait 9', f'pad 0 {b} 0', 'wait 6')
            g.say('pad 0 lx 0', 'time'); t = g.hear(''); m = re.search(r'script ([\d.]+) ms \(most ([\d.]+)\), drawing after it ([\d.]+)', t); c = g.shot(r); out.append((r, ask('__O.W.r.area'), bad, n, S.drawn(c), *map(float, m.groups()), S.held(g.p.pid, False)))
            if ask('__O.G.mode') != 'play': g.tap('a', w=60); ask('__O.G.mode="play"')
        said = [x for x in open(g.home + '/.log').read().splitlines() if re.search('FAULT|no such|not there|cannot be|left as they are|undefined', x)]; return out, said
    finally: g.kill(); shutil.rmtree(g.home, ignore_errors=True)
def echo():
    g, ask = begin(); f = g.home + '/echo.wav'
    ask("(()=>{const c=globalThis.__ac=new AudioContext(),b=c.createBuffer(1,64,48000);b.getChannelData(0)[0]=1;const v=c.createConvolver(),o=c.createGain(),s=c.createBufferSource();v.connect(o).connect(c.destination);s.buffer=b;s.connect(v);s.start(c.currentTime+.02);return 1})()"); g.say(f'wav {f}', 'frames 300', 'wav'); [g.hear('ok') for _ in range(3)]; g.kill()
    a = array.array('h', open(f, 'rb').read()); shutil.rmtree(g.home, ignore_errors=True); l, r = [x / 32768 for x in a[0::2]], [x / 32768 for x in a[1::2]]; e = lambda q: sum(x * x for x in q); i = next(i for i, x in enumerate(l) if x); st = lambda q: math.sqrt(e(q)); t = [10 * math.log10(max(1e-12, e(l[i + int(k * 48000):i + int((k + .25) * 48000)])) / e(l[i:i + 12000])) for k in (.5, 1, 1.5)]
    print(f'the echo: {st(l):.3f} left, {st(r):.3f} right (a browser: 0.406 each); alike {sum(x * y for x, y in zip(l, r)) / st(l) / st(r):+.2f} (0); after 0.5, 1 and 1.5 s {t[0]:.0f}, {t[1]:.0f}, {t[2]:.0f} dB (-5, -11, -20)'); return not (.33 < st(l) < .49 and .33 < st(r) < .49 and -9 < t[0] < -2 and -16 < t[1] < -7)
if __name__ == '__main__':
    n = 0; w = [x for x in sys.argv[1:] if '/' in x]; k, m = map(int, w[0].split('/')) if w else (1, 1); n += echo()
    if 'echo' not in sys.argv:
        g, ask = begin(); all_ = ask(P.ALL + '.filter((r)=>r.big).map((r)=>r.id)')[k - 1::m]; g.kill(); assert all_, 'no rooms'; J = min(int(os.environ.get('JOBS', 6)), len(all_)); L = []
        with ThreadPoolExecutor(J) as x:
            for o, said in x.map(rooms, [all_[i::J] for i in range(J)]): L += o; n += len(said); [print('FAULT', s) for s in said[:9]]
        for r in L:
            if r[2] or not r[4]: n += 1; print(f'FAULT {r[0]}: {r[2]} dots of {r[3]} pictures are not the script\'s' if r[2] else f'FAULT {r[0]}: nothing is to be seen')
        s = sorted(L, key=lambda r: -r[5] - r[7]); print(f'{len(L)} rooms, {sum(r[3] for r in L)} squares of rock; a picture: script {sum(r[5] for r in L) / len(L):.2f} ms, drawing after it {sum(r[7] for r in L) / len(L):.2f} ms; the most a script took {max(r[6] for r in L):.1f} ms; {max(r[8] for r in L)} MB at most'); print('the slowest: ' + ', '.join(f'{r[0]} ({r[1]}) {r[5]:.2f} + {r[7]:.2f}, most {r[6]:.1f}' for r in s[:6]))
    print(f'{n} faults'); sys.exit(n > 0)
