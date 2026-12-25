"""The hand that plays Sopwith."""
PADS = 2; SIZE = '960x540'


def up(g, p=0): g.hold('rt', 30, v=32000, p=p); g.hold('ly', 45, v=-32000, p=p); g.wait(15); g.hold('lx', 20, v=32000 if not p else -32000, p=p)


def play(g, ok):
    g.wait(30); a = g.shot('title'); g.tap('a', w=10); g.shot('alone'); g.tap('a', w=20); b = g.shot('runway'); ok('a flight begins', a != b)
    up(g); g.wait(40); c = g.shot('level'); ok('it flies', b != c); g.hold('a', 30); g.shot('guns'); g.tap('b', w=30); g.shot('bomb')
    g.tap('start', w=20); d = g.shot('halt'); g.wait(60); ok('START halts it', g.shot('halt2') == d); g.tap('start', w=20); ok('and on it goes', g.shot('on') != d)
    g.tap('x', w=20); g.shot('over'); g.tap('y', w=60); g.shot('home'); g.tap('start', w=10); g.tap('back', w=20); g.shot('given up')
    g.tap('dpdown', 'dpdown', 'dpdown', 'a', w=8); a = g.shot('options'); g.tap('dpdown', 'a', w=8); ok('the options change', g.shot('colours') != a); [g.tap('a', w=4) for _ in range(13)]; g.tap('b', w=8)
    g.tap('dpup', 'a', w=20); a = g.shot('two'); up(g); up(g, 1); g.hold('a', 30, p=1); b = g.shot('two up'); ok('two fly', a != b); g.wait(200); g.shot('two on'); g.tap('start', w=10, p=1); g.shot('two halt'); g.tap('back', w=20)
    g.tap('a', w=8); g.tap('dpdown', 'dpdown', 'a', w=20); g.shot('tanks'); up(g); g.wait(100); g.shot('tanks up'); g.tap('start', w=10); g.tap('back', w=20)
    g.tap('dpdown', 'a', w=20); g.shot('computer')
    up(g); g.hold('a', 200); g.shot('fight'); g.wait(200); g.shot('fight2'); g.wait(200); g.shot('fight3')
    for i in range(7): g.hold('rt', 20, v=32000); g.hold('ly', 14, v=-32000); g.hold('ly', 60, v=32000); g.wait(70); g.shot(f'crash{i}')
