# past its title to a new player, story mode, easy; then it rolls, jumps, sticks to a wall; START halts
KEEPS = []
def play(g, ok):
    g.wait(200); g.shot('title')
    for i in range(6): g.tap('a', w=100); g.shot(f'on{i}')
    a = g.shot('stand'); g.hold('lx', 90, v=32000); b = g.shot('roll'); ok('it rolls', differ(a, b) > 1, f'{differ(a, b):.2f}'); g.say('pad 0 lx 32000', 'pad 0 a 1', 'wait 14'); g.shot('jump'); g.say('pad 0 a 0', 'pad 0 x 1', 'wait 40'); g.shot('stick'); g.say('pad 0 x 0', 'pad 0 lx 0', 'wait 40'); g.tap('start', w=30); g.shot('halt'); g.tap('a', w=30); g.shot('goon')
