# its menu; a game alone: she walks, shoots, throws a grenade, jumps, halts; a second pad comes in, looks at its talents, goes; waves; what was chosen, kept
import os
SIZE = '854x480'; KEEPS = ['.violetland/kept']; PADS = 2
def play(g, ok):
    kept = lambda: open(os.path.join(g.home, '.violetland', 'kept')).read()
    g.wait(40); t = g.shot('title'); ok('the title', drawn(t))
    for _ in range(3): g.tap('dpdown', w=8)
    g.tap('a', w=30); a = g.shot('options'); ok('the options', differ(a, t) > 5, f'{differ(a, t):.1f}'); g.tap('dpright', w=8); g.tap('b', w=30); g.shot('back'); ok('the music louder, kept', 'music 6' in kept())
    for _ in range(3): g.tap('dpup', w=8)
    g.tap('a', w=60); a = g.shot('land'); ok('the land', differ(a, t) > 5, f'{differ(a, t):.1f}')
    g.say('pad 0 lx 30000'); g.say('pad 0 rx 30000'); g.wait(80); g.say('pad 0 lx 0'); b = g.shot('walks'); ok('the left stick walks', differ(a, b) > 2, f'{differ(a, b):.1f}')
    g.say('pad 0 rt 30000'); g.wait(3); a = g.shot('shoots'); ok('RT shoots', differ(a, b) > .05, f'{differ(a, b):.2f}'); g.wait(40); g.say('pad 0 rt 0'); g.say('pad 0 lt 30000'); g.wait(30); g.say('pad 0 lt 0'); g.wait(12); a = g.shot('grenade'); ok('LT throws', differ(a, b) > .3, f'{differ(a, b):.2f}')
    g.hold('y', 30); g.wait(20); b = g.shot('jumps'); ok('Y leaps', differ(a, b) > 2, f'{differ(a, b):.1f}'); g.say('pad 0 rx 0')
    a = g.shot('before'); g.tap('start', w=40); b = g.shot('halt'); g.wait(60); c = g.shot('still'); ok('START halts it', differ(a, b) > 5 and differ(b, c) < .1, f'{differ(a, b):.1f}, {differ(b, c):.2f}'); g.tap('a', w=20)
    a = g.shot('alone'); g.tap('start', p=1, w=30); b = g.shot('two'); ok('a second pad plays along', differ(a, b) > .8, f'{differ(a, b):.2f}'); g.tap('back', p=1, w=30); a = g.shot('talents'); ok('its talents', differ(a, b) > 5, f'{differ(a, b):.1f}'); g.tap('b', p=1, w=20)
    g.say('gone 1'); g.wait(40); b = g.shot('gone'); ok('a pad that goes halts the game', differ(a, b) > 3, f'{differ(a, b):.1f}'); g.tap('a', w=30); g.tap('start', w=30); g.tap('back', w=40)
    a = g.shot('left'); ok('and BACK leaves', differ(a, t) < 1, f'{differ(a, t):.2f}'); g.tap('dpdown', w=8); g.tap('a', w=60); a = g.shot('waves'); ok('the waves', differ(a, t) > 5, f'{differ(a, t):.1f}')
