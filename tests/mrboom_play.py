#!/usr/bin/env python3
"""tests/mrboom_play.py [player] [cores] [C-Dogs' files]: Mr. Boom, which is a core and nothing else, in the console's player: four pads join, play for some minutes of the game's time with bombs and all, round after round;
its songs (C-Dogs SDL's: games/mrboom/console.patch) are heard, a kept moment comes back, and it ends when it is asked to. SEEN=<folder> keeps pictures."""
import array, os, random, subprocess, sys, tempfile
a = sys.argv[1:]; player, cores, songs = (os.path.abspath(x) for x in (a + ['build/retro-game', 'build/cores', 'build/cdogs/share'][len(a):])); bad = 0; SEEN = os.environ.get('SEEN')
def ok(what, cond, extra=''):
    global bad; print(('ok    ' if cond else 'FAULT ') + what + (f'   {extra}' if not cond else ''), flush=True); bad += not cond
class Play:
    def __init__(s, d, with_songs=True):
        s.d = d; os.makedirs(d + '/share', exist_ok=True); s.log = open(d + '/log', 'w+')
        if with_songs and not os.path.exists(d + '/share/cdogs'): os.symlink(songs, d + '/share/cdogs')
        s.p = subprocess.Popen([player, 'mrboom'], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=s.log, text=True, env={**os.environ, 'RT_DRIVE': '1', 'RT_CORES': cores, 'XDG_DATA_HOME': d, 'VV_SHARE': d + '/share' if with_songs else '/nowhere'}); s.hello = s.p.stdout.readline().strip()
    def do(s, *lines):
        for l in lines: s.p.stdin.write(l + '\n'); s.p.stdin.flush(); r = s.p.stdout.readline().strip()
        return r
    def picture(s, name=None): f = f'{SEEN or s.d}/{name or "now"}.ppm'; s.do('shot ' + f); return open(f, 'rb').read()
    def loud(s, frames): w = s.d + '/w.raw'; s.do('wav ' + w, f'frames {frames}', 'wav'); v = array.array('h', open(w, 'rb').read()); return (sum(x * x for x in v[::7]) / max(1, len(v[::7]))) ** .5
    def end(s): s.p.stdin.write('quit\n'); s.p.stdin.flush(); return s.p.wait(20)
def main():
  with tempfile.TemporaryDirectory() as d:
    g = Play(d); ok('it opens without a file', g.hello.startswith('ready mrboom'), g.hello); g.do('frames 120'); title = g.picture('title'); g.do('frames 700'); music = g.loud(300); q = Play(d + '/q', False); q.do('frames 820'); none = q.loud(300); q.end(); ok(f'its songs are heard ({music:.0f}; without them {none:.0f})', music > 300 and music > 3 * none + 1)
    for p in range(4): g.do(f'pad {p} 0 1', 'frames 5', f'pad {p} 0 0', 'frames 40')
    join = g.picture('join'); g.do('pad 0 7 1', 'frames 5', 'pad 0 7 0', 'frames 240'); start = g.picture('start'); g.do('frames 160'); kept = g.do('keep'); film = lambda: [(g.do('frames 15'), g.picture())[1] for _ in range(20)]; one = film(); g.do('frames 300', 'back'); two = film(); ok(f'a kept moment comes back, and all goes as it went ({len(set(one))} of 20 pictures differ)', kept == 'ok' and one == two and len(set(one)) > 9); ok('four join, and a round begins', len({title, join, start}) == 3); r = random.Random(7); seen = set(); g.do('time')
    for i in range(900):      # (five minutes of its time)
        for p in range(4):
            w = r.choice((12, 13, 14, 15)); g.do(*[f'pad {p} {k} {int(k == w)}' for k in (12, 13, 14, 15)], f'pad {p} 0 {int(r.random() < .25)}')
        if i % 40 == 39: g.do('pad 0 7 1', 'frames 4', 'pad 0 7 0')      # (past the pages between two rounds)
        g.do('frames 20'); seen.add(hash(g.picture()))
        if i % 150 == 20: g.picture(f'play-{i}')
    t = g.do('time'); ok(f'they play on, and the picture never rests ({len(seen)} of 900 differ; {t})', len(seen) > 800, len(seen))
    code = g.end(); ok('it ends when it is asked to', code == 0, code); g.log.seek(0); s = g.log.read(); ok('and nothing went wrong in it', 'rror' not in s, s[-400:])
if __name__ == '__main__': main(); print(f'{bad} faults'); sys.exit(bad > 0)
