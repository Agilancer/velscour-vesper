# its pages; a friendly match alone: runs, passes, shoots, halts, a second pad comes in and goes; the cup's table; what was chosen, kept
import os
SIZE = '854x480'; KEEPS = ['.tuxfootball/kept']; PADS = 2
def play(g, ok):
    kept = lambda: open(os.path.join(g.home, '.tuxfootball', 'kept')).read()
    g.wait(60); t = g.shot('title'); ok('the title', drawn(t)); g.wait(60); a = g.shot('behind'); ok('a match is played behind it', differ(a, t) > .3, f'{differ(a, t):.2f}')
    for _ in range(2): g.tap('dpdown', w=8)
    g.tap('a', w=30); a = g.shot('options'); ok('the options', differ(a, t) > 4, f'{differ(a, t):.1f}'); g.tap('dpleft', w=8); g.tap('b', w=30); g.shot('back'); ok('shorter matches, kept', 'length 0' in kept(), kept())
    g.tap('dpdown', w=8); g.tap('a', w=30); b = g.shot('help'); ok('how to play', differ(a, b) > 3, f'{differ(a, b):.1f}'); g.tap('b', w=30)
    for _ in range(3): g.tap('dpup', w=8)
    g.tap('a', w=30); a = g.shot('who'); ok('who plays for whom', differ(a, b) > 3, f'{differ(a, b):.1f}'); g.tap('a', w=30); a = g.shot('team'); g.tap('dpright', w=20); b = g.shot('another'); ok('another team', differ(a, b) > .3, f'{differ(a, b):.2f}'); g.tap('dpleft', w=20)
    g.tap('a', w=30); g.tap('a', w=30); a = g.shot('lines'); g.wait(320); b = g.shot('kickoff'); ok('they line up', differ(a, b) > 3, f'{differ(a, b):.1f}'); g.tap('a', w=60)
    g.say('pad 0 lx 30000'); g.say('pad 0 rt 30000'); g.wait(120); g.say('pad 0 lx 0'); g.say('pad 0 rt 0'); a = g.shot('runs'); ok('the match goes on', differ(a, b) > 1, f'{differ(a, b):.1f}')
    g.tap('lb', w=10); g.hold('b', 20); g.wait(40); g.hold('x', 30); g.wait(40); g.tap('y', w=40); b = g.shot('kicks'); ok('and on', differ(a, b) > .3, f'{differ(a, b):.1f}')
    g.tap('start', w=40); a = g.shot('halt'); g.wait(60); b = g.shot('still'); ok('START halts it', differ(a, b) < .1, f'{differ(a, b):.2f}'); g.tap('dpdown', w=8); g.tap('a', w=30); a = g.shot('whom'); g.tap('dpright', p=1, w=20); b = g.shot('comes'); ok('a second pad takes a side', differ(a, b) > .1, f'{differ(a, b):.2f}'); g.tap('a', w=60)
    g.shot('two'); g.say('gone 1'); g.wait(40); a = g.shot('gone'); g.wait(60); b = g.shot('halted'); ok('a pad that goes halts the match', differ(a, b) < .1, f'{differ(a, b):.2f}')
    g.tap('start', w=30); g.tap('start', w=30); g.tap('dpup', w=8); g.tap('a', w=60); a = g.shot('given up'); ok('and back to the title', drawn(a)); g.tap('dpdown', w=8); g.tap('a', w=30); g.tap('a', w=30); g.tap('a', w=30); a = g.shot('cup'); ok('the cup', differ(a, t) > 4, f'{differ(a, t):.1f}'); g.tap('a', w=200); b = g.shot('cup match'); ok('its first match', differ(a, b) > 5, f'{differ(a, b):.1f}'); ok('the cup is kept', 'cup' in kept())
