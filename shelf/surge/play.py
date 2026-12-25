# its title, then the first level with two players: the rabbit runs and jumps, the second pad's cat walks off by himself; START halts; the options have nothing in them that a console cannot do
KEEPS = ['.local/share/opensurge/Surge the Rabbit/surge.prefs']; SIZE = '960x540'; PADS = 2
def play(g, ok):
    g.wait(280); t = g.shot('title'); ok('its title is there', drawn(t)); g.tap('dpright', w=40); o = g.shot('title2'); ok('the cross goes to the options', differ(t, o) > 1, f'{differ(t, o):.1f}'); g.tap('a', w=230); g.shot('options'); g.tap('b', w=260)
    g.tap('a'); g.wait(395); a = g.shot('begin'); g.hold('dpright', 40, p=1); b = g.shot('second'); ok('the second pad moves the second', differ(a, b) > .1, f'{differ(a, b):.2f}'); g.say('pad 0 lx 32000'); g.wait(70); c = g.shot('run'); g.tap('a', w=6); g.shot('jump'); g.wait(90); d = g.shot('fast')
    ok('he runs', differ(b, d) > 4, f'{differ(b, d):.1f}'); g.wait(60); g.shot('further'); g.say('pad 0 lx 0'); g.tap('start', w=60); a = g.shot('halt'); g.wait(40); b = g.shot('halt2'); ok('START halts it', differ(a, b) < .3, f'{differ(a, b):.2f}'); g.tap('dpdown', 'dpdown', 'a', w=30); g.wait(200); g.shot('out')
