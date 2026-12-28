#!/usr/bin/env python3
"""tests/show_test.py [cast.txt [skits.txt]]: reads the screensaver's acts (share/show/skits.txt) as the stage does and says what is wrong with them:
nobody by that name, a move he does not have, a word the stage does not know, somebody told to do the next thing long before he has got where he was going, somebody who is on the stage before he came to it,
a line or a name too long for it, two acts of one name, an act that is over at once or never."""
import os, re, sys
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); C = sys.argv[1] if len(sys.argv) > 1 else R + '/build/show/cast.txt'
SK = sys.argv[2] if len(sys.argv) > 2 else R + '/share/show/skits.txt'; have, who, bad, acts, n, ids, act, t = {}, None, 0, 0, 0, set(), None, 0
for c in filter(os.path.exists, [C] + [C.replace('cast.', f'cast{i}.') for i in range(2, 11)]) if os.path.exists(C) else ():      # (the guests are lists of their own: tools/show_guests.py)
    for l in open(c):
        f = l.split()
        if f[0] == 'who': f[1] in have and sys.exit(f'two are called {f[1]}'); who = have.setdefault(f[1], set())
        elif f[0] == 'clip': who.add(f[1])
C_ = open(R + '/src/ui/show.c').read(); k = C_.index('    if (stage) {'); STAGE = set(re.findall(r'IS\("([^"]+)"\)', C_[k:C_.index('a->on = true;', k)])); VERBS = set(re.findall(r'IS\("([^"]+)"\)', C_[C_.index('a->on = true;', k):])); SPECKS = set(re.findall(r'\{"(\w+)", [A-Z_]+2?, [\d.]', open(R + '/src/ui/show.c').read())) | {'card', 'coin', 'gem', 'off'}
SCENES = set(re.findall(r'^  \{"(\w+)", "', open(R + '/src/ui/scene.c').read(), re.M))
def fault(*a): global bad; bad += 1; print('FAULT', *a)
def words(p): return re.findall(r'"[^"]*"|[^\s;"]+', p)
def over():
    if act and not 9 <= t <= 100: fault(act, f'is {t:.0f} s long')
for l in open(SK, encoding='utf8'):
    l = l.strip()
    if not l or l.startswith('/'): continue
    if m := re.match(r'act (\w+) "([^"]+)" (\w+)$', l): over(); act, t, x, there = m[1], 0, {}, {}; acts += 1; act in ids and fault(act, 'is there twice'); ids.add(act); (len(act) > 23 or len(m[2]) > 40) and fault(act, 'too long a name'); m[3] in SCENES or fault(act, 'no background', m[3]); continue
    if l.startswith('act '): fault(l[:60], 'is no head of an act'); continue
    len(l.encode()) > 590 and fault(act, f'{t:.1f}', 'too long a line'); d, rest = l.split(' ', 1); t += float(d); a = None; n += 1
    for p in re.findall(r'(?:"[^"]*"|[^;"])+', rest):
        w = words(p)
        if not w: continue
        if w[0] == '*': a = '*'; w = w[1:]
        elif (w[0].split('#')[0] in have if have else w[0].split('#')[0] not in (VERBS | STAGE) - {'card'}) and not (a == '*' and w[0] == 'card') or a is None:      # (with no cast baked, whoever is no word of the stage's is somebody)
            a = w[0]; w = w[1:]
        if a != '*' and have and a.split('#')[0] not in have: fault(act, f'{t:.1f}', 'nobody is called', a); break
        if not w: continue
        v, q = w[0], w[1:]; mine = have.get(a.split('#')[0], set())
        if v not in (STAGE if a == '*' else VERBS): fault(act, f'{t:.1f}', a, 'cannot', v); continue
        if a == '*' and v == 'card' and not re.search(r'\bcard\s+"', p): fault(act, f'{t:.1f}', 'after a * card is a title ("..."), not the prop: name the prop before the *')
        if v in ('do', 'hold', 'loop') and have:
            for c in q: c in mine or fault(act, f'{t:.1f}', a, 'has no move', c)
        if v == 'say' and (not q or q[0][0] != '"' or len(q[0].encode()) > 88): fault(act, f'{t:.1f}', a, 'says', 'nothing' if not q else 'too much')
        if a != '*' and v not in ('at', 'with', 'face', 'layer', 'size', 'paper', 'off', 'rate', 'fade') and a not in x: x[a] = 0; fault(act, f'{t:.1f}', a, 'was never put anywhere: at')
        if v == 'with': x.setdefault(a, 0)
        if v in ('burst', 'trail', 'rain') and q and q[0] not in SPECKS: fault(act, f'{t:.1f}', 'no speck', q[0])
        if v in ('at', 'fly', 'go', 'back', 'do', 'hold', 'loop', 'knock', 'with') and a in there and v not in ('knock', 'with', 'fly') and there[a][0] - t > .3 and abs(there[a][2]) < 320 and v != 'at':
            fault(act, f'{t:.1f}', a, f'is told to {v} {there[a][0] - t:.1f} s before he gets to {there[a][2]:.0f}')
        if v == 'at': x[a] = float(q[0]); there.pop(a, 0)
        elif v in ('go', 'back'): s = float(q[1]) if len(q) > 1 and re.match(r'[\d.]+$', q[1]) else 60; there[a] = (t + abs(float(q[0]) - x.get(a, 0)) / s, x.get(a, 0), float(q[0])); x[a] = float(q[0])
        elif v == 'fly': x[a] = float(q[0]); there.pop(a, 0)
        elif v in ('do', 'hold', 'loop', 'knock', 'with') and a in there: g = there.pop(a); x[a] = g[2]
over(); print(f'{bad} faults in {acts} acts of {n} lines'); sys.exit(bad > 0)
