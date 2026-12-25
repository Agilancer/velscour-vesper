#!/usr/bin/env python3
"""tests/cdogs_play.py [program] [its files]: C-Dogs SDL as the console has it, played by pads of its own making, with no screen. By a clock of its own (as fast as the machine goes, the same way every time; SEED=<n> another way): every mission
of every campaign by one to four who know no better, every arena until somebody has won. By the real clock: how fast it turns, a pad that goes away and comes back, what it keeps, and how soon it ends.
ONLY=<pattern> some of them, JOBS=<n> at once, TELL=1 every step, LOG=<n> more of the log of one that fails, LONG=<s> how long one may take. What it plays is made up of chance, so with the program built by SANE=1 it is a search for faults as well."""
import json, os, random, re, shutil, subprocess, sys, tempfile, time
from concurrent.futures import ThreadPoolExecutor, as_completed
from threading import Timer
PROG = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else 'build/cdogs/cdogs'); FILES = os.path.abspath(sys.argv[2] if len(sys.argv) > 2 else 'build/cdogs/share'); SEED = os.environ.get('SEED', '1'); LONG = float(os.environ.get('LONG', 100)); DIRS = ['dpup', 'dpdown', 'dpleft', 'dpright']
class Game:
    def __init__(g, real=False, home=None, **options):
        g.d = home or tempfile.mkdtemp(prefix='cdogs-'); g.keeps = g.d + '/.local/share/cdogs'; os.makedirs(g.d + '/share', exist_ok=True); os.path.lexists(g.d + '/share/cdogs') or os.symlink(FILES, g.d + '/share/cdogs')
        if options: os.makedirs(g.keeps); json.dump({'Version': 8, **options}, open(g.keeps + '/options.cnf', 'w'))
        g.err = open(g.d + '/log', 'w'); g.held = {}; env = {**os.environ, 'CDOGS_DRIVE': '1' if real else '2', 'CDOGS_SEED': SEED, 'HOME': g.d, 'VV_SHARE': g.d + '/share', 'VV_RUN': g.d, 'VV_LIB': g.d, 'ASAN_OPTIONS': 'detect_leaks=0', 'XDG_CONFIG_HOME': '/nowhere'}
        g.p = subprocess.Popen([PROG], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=g.err, text=True, bufsize=1, env=env, cwd=g.d)
    def say(g, *l): g.p.stdin.write('\n'.join(l) + '\n'); g.p.stdin.flush()
    def state(g):
        g.say('state')
        while l := g.p.stdout.readline():
            if l.startswith('state '): l, _, g.title = l.rstrip('\n').partition(' title='); s = {k: int(v) for k, v in re.findall(r'(\w+)=(-?\d+)', l)}; os.environ.get('TELL') and print(s, file=sys.stderr); return s
        raise EOFError(f'it ended ({g.p.wait()})')
    def tap(g, b, p=0, w=8): g.say(f'pad {p} {b} 1', 'wait 3', f'pad {p} {b} 0', f'wait {w}')
    def hold(g, b, p, v):
        if g.held.get((p, b), 0) != v: g.held[p, b] = v; g.say(f'pad {p} {b} {v}')
    def end(g): t = time.time(); g.say('quit'); r = g.p.wait(20); return r, time.time() - t
    def log(g): return open(g.d + '/log').read()
    def begin(g, menu, players):
        """from the title into a mission: `menu` is how many times down on each page; then everybody joins and is content with everything"""
        g.say(f'pads {players}', 'wait 60')
        for n in menu:
            for _ in range(n): g.tap('dpdown')
            g.tap('a', w=25)
        g.say('wait 60'); menu[1] or g.tap('a', w=60)      # (each curtain takes a second and hears nothing; a campaign has its own words before the next page)
        for _ in range(players - 1): g.tap('dpdown')
        g.tap('a', w=25); s = g.on(players, 0)
        if s['players'] != players: raise ValueError(f'{players} should play: {s}')
        return s
    def on(g, players, mission=None):
        """content with every page, until the clock of a mission runs (of this one), or the game is over"""
        r = random.Random(1); was = g.state()
        for i in range(400):
            s = g.state(); going = s['alive'] and s['time'] > was['time'] and s['time'] < 400
            if (not s['campaign'] and i > 4) or (going and mission in (None, s['mission'])): return s
            was = s; r.random() < .2 and i > 30 and g.tap('dpdown')      # (the last page wants: down, Finish)
            for p in range(players): g.tap('a', p, 6)
        raise TimeoutError(f'it does not go on: {s}')
    def fight(g, r, players, steps):
        """run about and shoot; ends early when nobody is left, or time stands still. How far its clock went"""
        s = g.state(); first = s['time']
        for _ in range(steps):
            for p in range(players):
                g.hold('a', p, int(r.random() < .7)); d = r.choice(DIRS)
                for k in DIRS: g.hold(k, p, int(k == d))
                if r.random() < .1: g.tap('rightshoulder', p, 1)
                if r.random() < .08: g.tap('b', p, 1)
            g.say(f'wait {r.randint(10, 30)}'); was = s; s = g.state()
            if not s['alive'] or s['time'] <= was['time']: break
        for p in range(players):
            for k in ['a', *DIRS]: g.hold(k, p, 0)
        return s, max(0, s['time'] - first)
def campaign(g, r, i, n, players, called):
    s = g.begin([0, 0, i], players); assert g.title == called, f'this is {g.title}'; ran = lost = low = 0
    for m in range(n):
        s, t = g.fight(r, players, 12); ran += t
        while not s['alive']: lost += 1; s = g.on(players, m); assert lost < 40, f'mission {m + 1} is lost again and again'
        kept = g.keeps + '/autosave.json'; g.say('win', 'wait 5'); s = g.on(players, m + 1)
        if m + 1 < n and s['mission'] != m + 1: raise ValueError(f'after mission {m + 1} of {n}: {s}')
        if m == 0 and '"NextMission"' not in open(kept).read() and '"MissionsCompleted"' not in open(kept).read(): raise ValueError('the first victory is not kept: ' + open(kept).read()[:300])
    if s['campaign']: raise ValueError(f'after the last mission: {s}')
    return f'{n} missions, {players} playing, {ran / 70:.0f} s of fighting, lost {lost}'
def arena(g, r, mode, i, players, called):
    s = g.begin([0, mode, i], players); assert g.title == called, f'this is {g.title}'; ran = rounds = 0; long = 0
    for _ in range(120):
        s, t = g.fight(r, players, 40); ran += t; long += 1
        if s['alive'] == players and long > 1: g.say(f'fall {r.randrange(players)}', 'wait 30'); s = g.state()      # (a wide place, and they walk past each other)
        if long > 2 and s['alive'] > 1: g.say(*[f'fall {p}' for p in range(1, players)], 'wait 30'); s = g.state()
        if not s['alive'] or t < 60 or long > 2: rounds += 1; long = 0; s = g.on(players)
        if not s['campaign']: return f'{players} playing, {rounds} rounds, won after {ran / 70:.0f} s'
    raise TimeoutError(f'nobody has won after {ran / 70:.0f} s: {s}')
def real(g, r):
    s = g.begin([0, 0, 0], 4); a = g.state(); g.fight(r, 4, 12); b = g.state(); hz = (b['turns'] - a['turns']) * 1000 / (b['ms'] - a['ms']); assert 60 < hz < 80 or 'san' in PROG, f'{hz:.0f} turns a second'
    g.say('gone 0', 'wait 40'); x = g.state()['pads']; g.say('pads 1', 'wait 40'); y = g.state()['pads']; assert (x, y) == (3, 4), f'pads: {x}, then {y}'
    code, t = g.end(); assert not code and t < 1.5, f'it ended with {code} after {t:.1f} s'; h = Game(True, g.d); h.say('pads 1', 'wait 60'); s = h.state(); code, t2 = h.end(); log = h.log()
    assert not code and s['pads'] == 1 and os.path.exists(g.keeps + '/options.cnf') and 'Error loading config' not in log, f'the second time: {code} {s} {log[-400:]}'; return f'{hz:.0f} turns a second, ends in {t:.1f} s, its settings are there the second time'
def play(job):
    name, f, options, *a = job; g = None; t0 = time.time()
    try:
        g = Game(f is real, **options); late = Timer(LONG, g.p.kill); late.daemon = True; late.start(); said = f(g, random.Random(name + SEED), *a); code = g.p.poll()
        if code is None: code, _ = g.end()
        if code: raise ValueError(f'it ended with {code}')
        if m := re.search(r'.*(AddressSanitizer|SIGSEGV|ssertion).*', g.log()): raise ValueError(m[0])
        if left := [x for x in os.listdir(g.keeps) if x.endswith('.new')]: raise ValueError(f'half written: {left}')
        late.cancel(); shutil.rmtree(g.d); return True, f'ok    {name:<34} {said}  ({time.time() - t0:.0f} s)'
    except Exception as e:
        if g and g.p.poll() is None: g.p.kill()
        return False, f'FAULT {name:<34} {e!r}' + (f'\n      {g.d}\n' + g.log()[-int(os.environ.get('LOG', 600)):] if g else '')
def those(d, end): return sorted((n for n in os.listdir(f'{FILES}/{d}') if n.endswith(end)))      # (as the game lists them)
def title(f): return json.load(open(f + '/campaign.json'))['Title']
if __name__ == '__main__':
    C = those('missions', '.cdogscpn'); A = those('dogfights', '.cdogscpn'); short = {'Dogfight': {'PlayerHP': 25, 'FirstTo': 2}, 'Deathmatch': {'Lives': 1}}
    jobs = [('by the real clock', real, {})] + [(f'campaign: {title(f"{FILES}/missions/{n}")[:22]}', campaign, {}, i, len(json.load(open(f'{FILES}/missions/{n}/missions.json'))['Missions']), i % 4 + 1, title(f'{FILES}/missions/{n}')) for i, n in enumerate(C)]
    jobs += [(f'{w}: {title(f"{FILES}/dogfights/{n}")[:22]}', arena, short, m, i, k, title(f'{FILES}/dogfights/{n}')) for w, m, k in (('dogfight', 1, 2), ('deathmatch', 2, 4)) for i, n in enumerate(A)]
    jobs = [j for j in jobs if re.search(os.environ.get('ONLY', ''), j[0])]; bad = 0
    with ThreadPoolExecutor(int(os.environ.get('JOBS', os.cpu_count() or 2))) as ex:
        for j in as_completed([ex.submit(play, j) for j in jobs]): ok, l = j.result(); print(l, flush=True); bad += not ok
    print(f'{len(jobs)} games, {bad} faults'); sys.exit(bad > 0)
