# a slope of the second list, down it: steering, a jump; START halts; given up; a new player by another name
KEEPS = ['.etr/players']; SIZE = '960x540'
def play(g, ok):
    g.wait(120); g.shot('who'); g.tap('a', w=60); g.shot('title'); g.tap('a', w=60); a = g.shot('race'); g.tap('dpup', w=10); g.tap('dpright', w=20); b = g.shot('more'); ok('there is a second list of slopes', differ(a, b) > .5, f'{differ(a, b):.2f}'); g.tap('dpright', w=10); g.tap('dpdown', w=10); g.tap('a', w=90); g.shot('intro')
    g.tap('a', w=80); a = g.shot('go'); g.hold('lx', 40, v=22000); g.shot('right'); g.hold('lx', 70, v=-26000); b = g.shot('left'); ok('down it goes', differ(a, b) > 8, f'{differ(a, b):.1f}'); g.hold('rt', 90, v=32000); g.shot('fast'); g.hold('a', 60); g.wait(14); g.shot('jump'); g.wait(120); g.shot('on')
    g.tap('start', w=30); a = g.shot('halt'); g.wait(60); b = g.shot('halt2'); ok('START halts it', differ(a, b) < 1.5, f'{differ(a, b):.2f}'); g.tap('b', w=60); g.shot('over'); g.tap('a', w=60); g.tap('b', w=60); g.tap('b', w=60)
    for i in range(3): g.tap('dpdown', w=10)
    g.tap('a', w=60); g.shot('new'); g.tap('dpup', w=10); g.tap('a', w=10)
    for i in range(3): g.tap('dpup', w=6)
    g.tap('dpright', w=6); g.tap('dpdown', w=6); g.tap('a', w=20); g.shot('name'); g.tap('dpdown', w=10); g.tap('dpdown', w=10); g.tap('dpright', w=10); g.tap('a', w=60); g.shot('named')
