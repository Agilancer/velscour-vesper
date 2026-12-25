# its menu; the first level: the arrow by the stick, a shot that bursts three, a halt; training with chain reaction; two pads and two machines on four boards, a pad that goes; what was chosen, kept
import os
SIZE = '854x480'; KEEPS = ['.frozenbubble/kept']; PADS = 2
def play(g, ok):
    kept = lambda: open(os.path.join(g.home, '.frozenbubble', 'kept')).read()
    g.wait(60); t = g.shot('title'); ok('the title', drawn(t))
    for _ in range(3): g.tap('dpdown', w=8)
    g.tap('a', w=50); a = g.shot('options'); ok('the options', differ(a, t) > 5, f'{differ(a, t):.1f}'); g.tap('dpright', w=8); g.tap('b', w=50); g.shot('back'); ok('five victories to win, kept', 'wins 5' in kept())
    for _ in range(3): g.tap('dpup', w=8)
    g.tap('a', w=50); g.tap('a', w=60); a = g.shot('level'); ok('the first level', differ(a, t) > 5, f'{differ(a, t):.1f}')
    g.say('pad 0 lx -32000'); g.wait(24); g.say('pad 0 lx 0'); g.wait(5); b = g.shot('turns'); ok('the stick turns the arrow', differ(a, b) > .2, f'{differ(a, b):.2f}'); g.tap('a', w=8); c = g.shot('flies'); ok('A shoots', differ(b, c) > .1, f'{differ(b, c):.2f}'); g.wait(110); b = g.shot('lands'); ok('and it lands', differ(b, c) > .1, f'{differ(b, c):.2f}')
    g.tap('start', w=70); a = g.shot('halt'); ok('START halts it', differ(a, b) > 5, f'{differ(a, b):.1f}'); g.tap('a', w=20); a = g.shot('on'); ok('and nothing went by', differ(a, b) < 1.5, f'{differ(a, b):.2f}'); g.tap('start', w=40); g.tap('back', w=50)
    a = g.shot('alone'); g.tap('x', w=8); g.tap('dpup', w=8); g.tap('a', w=100); b = g.shot('training'); ok('the training', differ(a, b) > 5 and 'chain 1' in kept(), f'{differ(a, b):.1f}'); g.tap('start', w=40); g.tap('back', w=50); g.tap('b', w=50)
    g.tap('dpdown', w=8); g.tap('a', w=50); a = g.shot('seats'); g.tap('a', p=1, w=8); g.tap('y', w=8); g.tap('y', w=8); b = g.shot('four'); ok('a second pad and two machines sit down', differ(a, b) > 2, f'{differ(a, b):.1f}')
    g.tap('a', w=60); a = g.shot('versus'); g.tap('a', w=4); g.tap('a', p=1, w=240); b = g.shot('fight'); ok('four boards', differ(a, b) > 1, f'{differ(a, b):.1f}'); g.say('gone 1'); g.wait(60); a = g.shot('gone'); ok('a pad that goes halts the game', differ(a, b) > 5, f'{differ(a, b):.1f}')
