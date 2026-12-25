# its first page, what the pads do; two pads fly two ships; one alone in the arcade: fires, dies, and writes its name among the best; saved: the highscore
import os
SIZE = '1280x720'; KEEPS = ['highscore.dat']; PADS = 2
def play(g, ok):
    g.wait(60); t = g.shot('title'); ok('its first page is there', drawn(t)); g.tap('dpup', w=12); g.tap('dpup', w=12); g.tap('a', w=20); a = g.shot('pads'); g.tap('dpdown', w=12); b = g.shot('light'); ok('what the pads do, and the ships', min(differ(t, a), differ(a, b)) > 3, f'{differ(t, a):.1f} {differ(a, b):.1f}'); g.tap('b', w=12)
    for _ in range(3): g.tap('dpup', w=12)
    g.tap('dpdown', w=12); g.tap('a', w=20); a = g.shot('two'); g.tap('dpright', p=1, w=12); b = g.shot('ship'); ok('the second pad changes its own ship', differ(a, b) > .3, f'{differ(a, b):.2f}'); g.tap('a', w=60); a = g.shot('flight'); ok('a flight for two', differ(b, a) > 20, f'{differ(b, a):.1f}')
    g.say('pad 1 lx -25000'); g.say('pad 0 rt 30000'); g.wait(70); b = g.shot('fly'); g.say('pad 1 lx 0'); g.say('pad 0 rt 0'); ok('they fly and fire', differ(a, b) > 1, f'{differ(a, b):.2f}')
    g.tap('start', w=20); a = g.shot('halt'); g.wait(60); b = g.shot('halt2'); ok('START halts it', differ(a, b) < .01, f'{differ(a, b):.3f}'); g.tap('a', w=60); c = g.shot('on'); ok('A lets it go on', differ(b, c) > 1, f'{differ(b, c):.2f}'); g.tap('start', w=20); g.tap('back', w=30); a = g.shot('left'); ok('START, then BACK, ends it', differ(c, a) > 20, f'{differ(c, a):.1f}')
    g.tap('dpdown', w=12); g.tap('a', w=20); g.tap('dpright', w=12); a = g.shot('best'); g.tap('a', w=60); g.say('pad 0 rt 30000'); g.wait(300); b = g.shot('arcade'); ok('the arcade', differ(a, b) > 20, f'{differ(a, b):.1f}'); g.wait(1800); g.say('pad 0 rt 0'); a = b
    for _ in range(24):
        g.wait(300); b = g.shot('over')
        if differ(a, b) < .01: break
        a = b
    ok('who does not move is shot down', differ(a, b) < .01, f'{differ(a, b):.3f}')
    g.tap('a', w=20); a = g.shot('name')
    for b in ('dpdown', 'dpright', 'dpdown'): g.tap(b, w=12)
    b = g.shot('letters'); ok('a name, letter by letter', .01 < differ(a, b) < 5, f'{differ(a, b):.2f}'); g.tap('a', w=20); g.shot('kept'); f = open(os.path.join(g.home, 'highscore.dat')).read(); ok('it is kept', '=Bb\n' in f, f.split('\n', 1)[0]); g.tap('b', w=20)
