# Neverputt first: its first course, one player, a stroke; and back to Neverball: easy, level 1; it rolls; START halts
KEEPS = []; SIZE = '960x540'
def play(g, ok):
    g.wait(130); g.shot('title'); g.tap('dpdown', w=12); g.tap('dpdown', w=12); g.tap('a', w=60); g.shot('putt')
    for i in range(3): g.tap('a', w=60); g.shot(f'putt{i + 1}')
    g.tap('a', w=140); c = g.shot('tee'); g.hold('ly', 25, v=-32000); g.shot('aim'); g.tap('a', w=80); d = g.shot('stroke'); ok('a stroke in Neverputt', differ(c, d) > .5, f'{differ(c, d):.2f}')
    g.tap('start', w=40); g.shot('phalt'); g.tap('dpright', w=12); g.tap('a', w=60); g.shot('pout'); g.tap('b', w=60); g.tap('b', w=100); g.shot('back')
    for i in range(3): g.tap('a', w=50)
    g.shot('level'); g.tap('a', w=200); a = g.shot('stand'); g.hold('ly', 70, v=-32000); b = g.shot('roll'); ok('it rolls', differ(a, b) > 3, f'{differ(a, b):.2f}'); g.hold('lx', 40, v=32000); g.shot('turn'); g.tap('start', w=40); g.shot('halt')
