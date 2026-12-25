# its title, a new player's name, the options; a game: eight ways and the guns, a halt, given up; everything kept
import os
SIZE = '854x480'; KEEPS = ['.kobodl/kobodlrc', '.kobodl/scores/Pilot.0']
def play(g, ok):
    def fly(x, y, n): g.say(f'pad 0 lx {x * 30000}'); g.say(f'pad 0 ly {y * 30000}'); g.wait(n)
    kept = lambda f: open(os.path.join(g.home, '.kobodl', f), 'rb').read()
    g.wait(300); t = g.shot('title'); ok('the title', drawn(t)); g.tap('dpright', w=100); a = g.shot('how'); ok('how to play', differ(a, t) > 3, f'{differ(a, t):.1f}')
    g.tap('a', w=60); m = g.shot('menu'); ok('A: the menu', differ(m, a) > 3, f'{differ(m, a):.1f}')
    for i in range(3): g.tap('dpdown', w=6)
    g.tap('a', w=20); a = g.shot('name'); ok('a new player', differ(m, a) > 2, f'{differ(m, a):.1f}'); g.tap('dpup', w=6); g.tap('dpright', w=6); g.tap('dpup', w=6); g.tap('a', w=10); g.tap('a', w=30); g.shot('named'); ok('by the name of BB', os.path.exists(os.path.join(g.home, '.kobodl/scores/BB.0')))
    g.tap('dpdown', w=6); g.tap('a', w=30); a = g.shot('options'); ok('the options', differ(m, a) > 2, f'{differ(m, a):.1f}'); g.tap('dpdown', w=6); g.tap('dpleft', w=6)
    for i in range(9): g.tap('dpdown', w=6)
    g.tap('a', w=30); g.shot('chosen'); ok('a choice is kept at once', b'countdown 3' in kept('kobodlrc'))
    for i in range(4): g.tap('dpup', w=6)
    g.tap('a', w=20); g.shot('skills'); g.tap('dpdown', w=6); g.tap('a', w=60); a = g.shot('ready'); g.tap('a', w=60); b = g.shot('go'); ok('a game', differ(m, b) > 2, f'{differ(m, b):.1f}')
    g.say('pad 0 rt 30000'); g.wait(30); c = g.shot('fires'); ok('RT fires', differ(b, c) > .1, f'{differ(b, c):.2f}')
    for i, (x, y) in enumerate(((1, -1), (0, -1), (-1, 0), (0, 1), (1, 1), (1, 0))): fly(x, y, 70); g.shot(f'flies{i}')
    fly(0, 0, 4); g.say('pad 0 rt 0'); g.tap('start', w=30); a = g.shot('halt'); fly(1, 0, 60); b = g.shot('halt2'); ok('START halts it, whatever the stick says', differ(a, b) < 1.5, f'{differ(a, b):.2f}'); fly(0, 0, 4)
    g.tap('back', w=20); g.tap('dpdown', w=6); g.tap('dpdown', w=6); g.tap('a', w=20); g.shot('sure'); g.tap('dpup', w=6); g.tap('a', w=100); c = g.shot('over'); ok('BACK, and it is given up', differ(b, c) > 2, f'{differ(b, c):.1f}'); ok('with its points kept', len(kept('scores/BB.0')) > 110, len(kept('scores/BB.0')))
