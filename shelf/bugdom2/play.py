# its menu on the flower and its settings; the first garden: a walk, a leap, a look round; START halts
SIZE = '960x540'; KEEPS = ['.config/Bugdom2/*']
def play(g, ok):
    g.wait(120); g.shot('maker'); g.tap('start', w=400); g.shot('title'); g.tap('start', w=200); g.shot('menu'); g.tap('dpright', w=30); g.shot('menu2'); g.tap('dpleft', w=30)
    g.tap('a', w=300); g.shot('intro'); g.tap('a', w=300); a = g.shot('garden'); g.hold('ly', 70, v=-32000); b = g.shot('walk'); ok('it walks', differ(a, b) > 4, f'{differ(a, b):.1f}'); g.tap('a', w=12); g.shot('leap'); g.wait(50); g.tap('x', w=10); g.shot('kick'); a = g.shot('still'); g.hold('rx', 50, v=32000); b = g.shot('round'); ok('it looks round', differ(a, b) > 4, f'{differ(a, b):.1f}')
    g.tap('start', w=60); a = g.shot('halt'); g.wait(60); b = g.shot('halt2'); ok('START halts it', differ(a, b) < 2, f'{differ(a, b):.2f}'); g.tap('dpdown', w=15); g.tap('a', w=60); g.shot('settings'); g.tap('a', w=40); g.shot('pad'); g.tap('b', w=40); g.tap('b', w=60); g.shot('after')
