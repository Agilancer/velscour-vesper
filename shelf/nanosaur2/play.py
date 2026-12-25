# the first mission: through the wormhole, a flight, a shot, START halts, its settings; then two on one screen: a battle
SIZE = '960x540'; PADS = 2; KEEPS = ['.config/Nanosaur2/*']
def play(g, ok):
    g.wait(60); g.shot('maker'); g.tap('a', w=60); g.tap('a', w=60); g.shot('title'); g.tap('a', w=60); g.shot('menu')
    g.tap('a', w=150); g.shot('hole'); g.tap('a', w=150); g.tap('a', w=150); a = g.shot('forest'); g.hold('lx', 40, v=20000); b = g.shot('flight'); ok('it flies', differ(a, b) > 4, f'{differ(a, b):.1f}'); g.hold('rt', 20, v=32000); g.shot('shot')
    g.tap('start', w=40); a = g.shot('halt'); g.wait(60); b = g.shot('halt2'); ok('START halts it', differ(a, b) < 2, f'{differ(a, b):.2f}'); g.tap('dpdown', w=20); g.tap('a', w=60); g.shot('settings'); g.tap('dpright', w=30); g.shot('settings2'); g.tap('b', w=60); g.tap('dpdown', w=20); g.shot('over'); g.tap('a', w=300); g.shot('back')
    g.tap('a', w=80); g.shot('again'); g.tap('dpdown', w=30); g.tap('a', w=60); [g.tap('dpdown', w=20) for i in range(3)]; g.shot('games'); g.tap('a', w=100); g.tap('a', w=200); a = g.shot('two'); g.hold('lx', 40, p=1, v=24000); g.hold('lx', 40, v=-24000); b = g.shot('two2'); h = a.width // 2; ok('both fly', all(differ(a.crop(q), b.crop(q)) > 4 for q in ((0, 0, h, a.height), (h, 0, 2 * h, a.height))))
