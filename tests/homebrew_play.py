#!/usr/bin/env python3
"""tests/homebrew_play.py [player] [cores] [games]: the free games that come with the consoles of old (tools/homebrew.sh), each in the console's player: it opens, is heard, answers the pad, goes on for some minutes of its own time,
and a kept moment comes back. Each has its .about and its licence, and the console's own table says whose it is.   SEEN=<folder> keeps a sheet of pictures of each."""
import array, concurrent.futures, os, pathlib, random, subprocess, sys, tempfile
a = sys.argv[1:]; player, cores, games = (os.path.abspath(x) for x in (a + ['build/retro-game', 'build/cores', 'build/homebrew'][len(a):])); SEEN = os.environ.get('SEEN'); G = pathlib.Path(games)
def play(rom):
    out, bad = [], 0; name = f'{rom.parent.name}: {rom.stem}'
    def ok(what, cond, extra=''): nonlocal bad; out.append(('ok    ' if cond else 'FAULT ') + f'{name}: {what}' + (f'   {extra}' if not cond else '')); bad += not cond
    with tempfile.TemporaryDirectory() as d:
        log = open(d + '/log', 'w+'); p = subprocess.Popen([player, rom.parent.name, str(rom)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=log, text=True, env={**os.environ, 'RT_DRIVE': '1', 'RT_CORES': cores, 'XDG_DATA_HOME': d}); hello = p.stdout.readline().strip()
        def do(*l):
            for x in l: p.stdin.write(x + '\n'); p.stdin.flush(); r = p.stdout.readline().strip()
            return r
        def see(): do(f'shot {d}/now.ppm'); return open(d + '/now.ppm', 'rb').read()
        if not hello.startswith('ready'): return [f'FAULT {name}: {hello}'], 1
        about = dict(l.split('=', 1) for l in rom.with_suffix('.about').read_text().split('\n') if '=' in l); text = (G / 'licences' / (rom.stem + '.txt')).read_text(errors='replace')
        ok('it says who made it, on what terms and where its source is', about['by'] and about['licence'] and about['from'].startswith('github.com/') and about['at'] in text and len(text) > 600, about); r = random.Random(5); film = []; do(f'wav {d}/w.raw')
        for i in range(8): do('frames 100', 'pad 0 7 1', 'frames 6', 'pad 0 7 0', 'frames 40', 'pad 0 0 1', 'frames 6', 'pad 0 0 0'); film.append(see())      # (past its titles)
        for i in range(120):                                              # (four minutes of its time)
            for _ in range(4): k = r.choice((12, 13, 14, 15, 15, 0, 0, 1, 2)); do(f'pad 0 {k} 1', f'frames {r.randint(4, 40)}', f'pad 0 {k} 0', 'frames 8')
            if i % 30 == 29: do('pad 0 7 1', 'frames 6', 'pad 0 7 0', 'frames 20')
            film.append(see())
        do('wav'); v = array.array('h', open(d + '/w.raw', 'rb').read()); n = len(set(map(hash, film))); loud = max(map(abs, v[::5]), default=0); mute = rom.stem == 'Castle Platformer'; ok('it has no sound of its own' if mute else f'it is heard (up to {loud})', mute == (loud < 400), loud); ok(f'it answers the pad: {n} of {len(film)} pictures differ ({do("time")})', n > 25)
        look = lambda: [(do('frames 10'), see())[1] for _ in range(6)]; kept = do('keep'); one = look(); do('frames 200', 'back'); ok('a kept moment comes back', kept == 'ok' and look() == one)
        if SEEN:
            from PIL import Image; import io; I = [Image.open(io.BytesIO(b)).convert('RGB').resize((256, 224)) for b in film[::4][:30]]; s = Image.new('RGB', (6 * 256, 5 * 224)); [s.paste(x, (j % 6 * 256, j // 6 * 224)) for j, x in enumerate(I)]; s.save(f'{SEEN}/{rom.stem}.png')
        p.stdin.write('quit\n'); p.stdin.flush(); ok('it ends when it is asked to', p.wait(20) == 0)
    return out, bad
if __name__ == '__main__':
    have = sorted(p for p in G.glob('*/*') if p.suffix not in ('.about', '.txt')); want = [l for l in open('games/homebrew/LIST') if l[:1].isalpha()]; bad = len(have) != len(want); print(f'{len(have)} of {len(want)} games are there')
    with concurrent.futures.ThreadPoolExecutor(min(4, os.cpu_count() or 1)) as ex:
        for out, b in ex.map(play, have): print('\n'.join(out), flush=True); bad += b
    print(f'{bad} faults'); sys.exit(bad > 0)
