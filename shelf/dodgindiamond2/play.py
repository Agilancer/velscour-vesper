# its first page, what the pads do; two pads fly two ships, a halt; one alone fires, is shot down and writes a name among the best; saved: the scores
import os
SIZE = '1280x720'; KEEPS = ['dd2-hiscore']; PADS = 2
def play(g, ok):
    g.wait(60); t = g.shot('title'); ok('its first page is there', drawn(t)); g.tap('dpdown', w=12); g.tap('dpdown', w=12); g.tap('dpdown', w=12); g.tap('a', w=20); a = g.shot('pads'); ok('what the pads do', differ(t, a) > 3, f'{differ(t, a):.1f}'); g.tap('b', w=12)
    g.tap('dpup', w=12); g.tap('dpup', w=12); g.tap('a', w=60); a = g.shot('flight'); ok('a flight for two', differ(t, a) > 5, f'{differ(t, a):.1f}'); g.say('pad 1 lx -25000'); g.say('pad 0 rt 30000'); g.wait(50); b = g.shot('fly'); g.say('pad 1 lx 0'); g.say('pad 0 rt 0'); ok('they fly and fire', differ(a, b) > .5, f'{differ(a, b):.2f}')
    g.tap('start', w=20); a = g.shot('halt'); g.wait(60); b = g.shot('halt2'); ok('START halts it', differ(a, b) < .01, f'{differ(a, b):.3f}'); g.tap('a', w=60); c = g.shot('on'); ok('A lets it go on', differ(b, c) > .5, f'{differ(b, c):.2f}'); g.tap('start', w=20); g.tap('back', w=90); a = g.shot('left'); ok('START, then BACK, ends it', differ(a, t) < 3, f'{differ(a, t):.1f}')
    g.tap('a', w=60); g.say('pad 0 rt 30000'); a = g.shot('alone')
    for _ in range(40):
        g.wait(200); b = g.shot('later')
        if differ(a, b) < .01: break
        a = b
    g.say('pad 0 rt 0'); ok('who does not move is shot down', differ(a, b) < .01, f'{differ(a, b):.3f}'); g.shot('name')
    for b in ('dpdown', 'dpright', 'dpdown', 'dpdown'): g.tap(b, w=12)
    c = g.shot('letters'); ok('a name, letter by letter', .01 < differ(a, c) < 5, f'{differ(a, c):.2f}'); g.tap('a', w=100); g.shot('best'); f = open(os.path.join(g.home, 'dd2-hiscore')).read(); ok('it is kept', '\nbc:' in f, f.split('\n')[-2]); g.tap('b', w=20)
