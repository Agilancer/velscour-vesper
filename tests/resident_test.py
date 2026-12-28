#!/usr/bin/env python3
"""What the residents of Home do (share/resident/doings.txt), read through: every movement, thing, speck and condition in it is there, nobody is made to say more than fits, and each has hundreds of things to do."""
import os, re, sys
from PIL import Image
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); S = R + '/share/resident/'; bad = 0
def no(*a): global bad; bad += 1; print('FAULT', *a)
c = open(R + '/src/ui/resident.c', encoding='utf8').read()
def names(var): return re.findall(r'"([a-z]+)"', re.search(var + r'\[[A-Z]*\] = \{(.*?)\};', c, re.S)[1])
WAYS, SPOTS = names('WAYS'), names('SPOTS'); FX = re.findall(r'\{"([a-z]+)", (?:NULL|"_[a-z]+"), \{', c); FOLK = re.findall(r'^\s*\{"([a-z]+)", "[A-Z]|, \{"([a-z]+)", "[A-Z]', c, re.M); FOLK = [a or b for a, b in FOLK]
WHEN = set(re.findall(r'!strcmp\(w, "([a-z-]+)"\)', c)); EVENTS = set(re.findall(r'resident_event\("([a-z]+)"\)', c + open(R + '/src/ui/pages.c', encoding='utf8').read())) | {'pad', 'nopad', 'back', 'hello'}; GAMES = {'aces', 'jwj', 'vesperwrithe', 'velscour', 'orphaxon'}
clips, things, who = {}, {}, None; size = {w: Image.open(S + w + '.png').size for w in FOLK + ['props']}
for l in open(S + 'cast.txt'):
    w = l.split()
    if not w or w[0] == '/': continue
    if w[0] == 'who': who = w[1]; clips[who] = {}
    elif w[0] == 'clip': cur = w[1]; clips[who][cur] = 0
    else:
        q = w[2:] if w[0] == 'prop' else w; x, y, a, b = map(int, q[:4]); W, H = size['props' if w[0] == 'prop' else who]
        if x + a > W or y + b > H: no('outside its sheet:', l.strip())
        if w[0] == 'prop': things[w[1]] = 1
        else: clips[who][cur] += 1
if len(FOLK) != 5 or set(clips) != set(FOLK): no('who are they?', FOLK, list(clips))
MOVES = 'go run sneak tiptoe moonwalk swim'.split(); PLACES = 'left right mid far near tile'.split(); seen = set(); n = {w: 0 for w in FOLK}; used = set(); happen = set()
for i, l in enumerate(open(S + 'doings.txt', encoding='utf8'), 1):
    l = l.rstrip('\n')
    if not l or l[0] == '/': continue
    m = re.match(r'(\S+) (\S+) (\S+) : (.*)$', l)
    if not m: no(i, 'cannot be read:', l[:60]); continue
    w, name, when, steps = m.groups(); at = f'line {i}, {name}:'
    if w != '*' and w not in FOLK: no(at, 'who is', w)
    if (w, name) in seen or ('*', name) in seen: no(at, 'is there twice')
    seen.add((w, name)); on = [q[3:] for q in when.split(',') if q.startswith('on=')]
    if len(steps) > 390 or len(name) > 22: no(at, 'too long')
    for q in when.split(','):
        if q.startswith('on='):
            happen.add(q[3:])
            if q[3:] not in EVENTS: no(at, 'never happens:', q)
        elif q.startswith('game='):
            if q[5:] not in GAMES: no(at, 'no such game:', q)
        elif q not in WHEN: no(at, 'when is', q)
    if not on:
        for f in FOLK: n[f] += w in ('*', f)
    held = set()
    for s in (q.strip() for q in steps.split(';')):
        v, *a = s.split()
        if v == 'say':
            if len(s) > 44: no(at, 'says too much:', s)
            if re.search(r'[^ -~]', s): no(at, 'letters it may not have:', s)
        elif v == 'fx': a[0] in FX or no(at, 'speck', s)
        elif v == 'with':
            if a[0] not in things or a[1] not in SPOTS or (len(a) > 2 and a[2] not in WAYS): no(at, s)
            held.add(a[0]); used.add(a[0])
        elif v in ('send', 'off'):
            if a[0] not in held or (v == 'send' and a[1] not in WAYS): no(at, 'it has none:', s)
        elif v in MOVES: a and (a[0] in PLACES or re.fullmatch(r'[+-]\d+', a[0])) or no(at, 'where to?', s)
        elif v == 'face': a and a[0] in ('left', 'right', 'turn', 'tile', 'you') or no(at, s)
        elif v in ('clear', 'thump', 'vanish', 'appear', 'swap'): a and no(at, s)
        elif v in ('jump', 'flip', 'wait', 'size'): (not a or re.fullmatch(r'\d*\.?\d+', a[0])) or no(at, s)
        else:
            for f in FOLK if w == '*' else [w]:
                if f in clips and v not in clips[f]: no(at, f, 'cannot', s); break
            if a and not re.fullmatch(r'\d*\.?\d+', a[0]): no(at, s)
for e in EVENTS - happen: no('nobody answers to', e)
for w, k in n.items():
    if k < 200: no(w, 'has only', k, 'things to do')
print(len(seen), 'doings;', ', '.join(f'{w} {k}' for w, k in n.items()), 'by chance;', len(things) - 9, 'things,', len({k for f in clips.values() for k in f}), 'movements; never used:', ' '.join(sorted(t for t in things if t not in used and t[0] != '_')) or 'none')
print(bad, 'faults'); sys.exit(bad > 0)
