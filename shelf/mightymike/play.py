# his settings; how hard; the first shop: a walk, a shot, START halts
SIZE = '960x540'; KEEPS = ['.config/MightyMike/*']
def play(g, ok):
    g.wait(100); g.shot('maker'); g.tap('a', w=80); g.tap('a', w=80); a = g.shot('title'); g.tap('dpright', w=60); g.tap('a', w=60); g.shot('settings'); g.tap('a', w=60); g.shot('buttons'); g.tap('b', w=60); g.tap('b', w=60); g.tap('dpright', w=60); g.tap('a', w=60); g.shot('hard'); g.tap('a', w=80); g.tap('dpleft', w=60); g.tap('dpleft', w=60); g.shot('back')
    g.tap('a', w=120); g.shot('who'); g.tap('a', w=100); g.shot('shop'); g.tap('a', w=120); g.shot('shop2'); g.tap('a', w=60); g.shot('plaza'); g.tap('a', w=300); a = g.shot('level'); g.hold('lx', 50, v=30000); g.hold('ly', 40, v=30000); b = g.shot('walk'); ok('he walks', differ(a, b) > 4, f'{differ(a, b):.1f}'); g.hold('a', 20); g.shot('shot'); g.hold('lx', 30, v=-30000); g.tap('x', w=12); g.shot('next')
    g.tap('start', w=60); a = g.shot('halt'); g.wait(60); b = g.shot('halt2'); ok('START halts it', differ(a, b) < 2, f'{differ(a, b):.2f}'); g.tap('dpdown', w=20); g.shot('halt3'); g.tap('b', w=60); g.shot('after')
