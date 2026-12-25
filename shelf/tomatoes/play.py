# its first page, a second player without a pad, its page of settings; two on one field: bombs, the powers, a halt; one alone, until a tomato bursts, and a name among the best; saved: the best list and the settings
import os
SIZE = '640x360'; KEEPS = ['tomatoes-best', 'tomatoes-config']; PADS = 1
def play(g, ok):
    g.wait(420); t = g.shot('title'); ok('its first page is there', drawn(t)); g.tap('a', w=20); g.tap('dpright', w=20); a = g.shot('two'); g.tap('a', w=100); b = g.shot('two2'); ok('a second player needs a pad', differ(a, b) < 12, f'{differ(a, b):.1f}'); g.tap('b', w=20)
    g.tap('dpright', w=20); g.tap('a', w=20); a = g.shot('settings'); ok('a page of settings', differ(b, a) > 1, f'{differ(b, a):.1f}'); g.tap('dpdown', w=12); g.tap('dpdown', w=12); g.tap('dpright', w=12); g.tap('dpup', w=12); g.tap('dpup', w=12); g.tap('dpup', w=12); g.tap('dpup', w=12); g.tap('a', w=30); g.shot('kept')
    f = open(os.path.join(g.home, 'tomatoes-config')).read(); ok('they are kept', 'sound_volume = 102' in f, f.split('\n')[0]); g.pads(2); g.tap('dpleft', w=20); g.tap('a', w=20); g.tap('dpright', w=20); g.tap('a', w=220); a = g.shot('field'); ok('a field for two', differ(t, a) > 5, f'{differ(t, a):.1f}')
    g.tap('a', w=20); g.tap('a', p=1, w=10); g.hold('dpdown', 60, p=1); g.say('pad 0 lx 25000'); g.wait(60); g.say('pad 0 lx 0'); b = g.shot('walk'); ok('they walk', differ(a, b) > 1, f'{differ(a, b):.1f}'); g.wait(150); g.tap('b', w=60); a = g.shot('powers'); g.wait(40); b = g.shot('powers2'); ok('the powers hold the game', differ(a, b) < .4, f'{differ(a, b):.2f}'); g.tap('b', w=60)
    g.tap('start', w=60); a = g.shot('halt'); g.wait(60); b = g.shot('halt2'); ok('START halts it', differ(a, b) < .1, f'{differ(a, b):.3f}'); g.tap('start', w=60); c = g.shot('on'); ok('START lets it go on', differ(b, c) > 3, f'{differ(b, c):.1f}'); g.tap('start', w=20); g.tap('back', w=200); a = g.shot('left'); ok('BACK leaves it', differ(c, a) > 5, f'{differ(c, a):.1f}'); g.tap('start', w=160)
    for _ in range(4):
        g.wait(60); g.tap('a', w=20); g.tap('a', w=240); g.tap('a', w=20)
        for _ in range(6):
            for b in ('dpright', 'dpdown', 'dpleft', 'dpup'): g.tap('a', w=4); g.hold(b, 40)
            g.wait(60)
        g.shot('alone'); g.tap('start', w=20); g.tap('back', w=220); g.shot('name'); g.tap('dpup', w=12); g.tap('a', w=12); g.tap('dpdown', w=12); a = g.shot('letters'); g.tap('start', w=200); g.shot('best')
        if os.path.exists(os.path.join(g.home, 'tomatoes-best')): break
    f = open(os.path.join(g.home, 'tomatoes-best'), 'rb').read(); ok('a tomato burst, and who did it is written down', f[0] > 0 and f[32:39] == b'TOMATP\0', f'{f[0]} {f[32:42]}')
