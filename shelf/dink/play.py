SIZE = '1280x720'
def play(g, ok):
    g.pads(1, 200); a = g.shot('title'); ok('the title is there', drawn(a))
    g.tap('dpright', w=30); b = g.shot('continue'); ok('the cross goes from Start to Continue', differ(a, b) > .5, f'{differ(a, b):.2f}'); g.tap('dpdown', w=30); c = g.shot('quit'); ok('and to Quit', differ(b, c) > .5, f'{differ(b, c):.2f}'); g.tap('dpleft', w=30); d = g.shot('start'); ok('and back', differ(a, d) < .3, f'{differ(a, d):.2f}')
    g.tap('a', w=900); e = g.shot('begins'); ok('a new game begins', differ(d, e) > 8, f'{differ(d, e):.1f}')
    g.hold('dpdown', 60); g.shot('walks'); g.hold('dpleft', 20); g.tap('y', w=60); f = g.shot('carries'); ok('Y shows what he carries', differ(e, f) > 8, f'{differ(e, f):.1f}'); g.tap('y', w=60)
    h = g.shot('stands'); g.tap('start', w=60); i = g.shot('menu'); ok('START opens the menu', differ(h, i) > 5, f'{differ(h, i):.1f}'); g.tap('b', w=60); j = g.shot('menu-out'); ok('B leaves it', differ(h, j) < 2, f'{differ(h, j):.1f}')
    g.tap('start', w=40); [g.tap('dpdown', w=30) for _ in range(3)]; g.tap('a', w=40); g.tap('a', w=40); g.shot('buttons'); [g.tap('b', w=40) for _ in range(3)]
    g.hold('dpdown', 70); g.hold('dpright', 14); g.hold('dpdown', 160); g.wait(90); k = g.shot('outside'); ok('he goes out of the house', differ(j, k) > 15, f'{differ(j, k):.1f}'); g.hold('dpright', 200); g.wait(60); l = g.shot('neighbour'); ok('and on to the next one', differ(k, l) > 5, f'{differ(k, l):.1f}'); g.tap('b', w=30); g.tap('a', w=30); g.shot('hits')
