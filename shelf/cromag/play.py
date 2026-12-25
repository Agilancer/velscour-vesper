# its options; a race alone, its halt; then a race of four on one screen, each with a pad
SIZE = '960x540'; KEEPS = ['.config/CroMagRally/*']; PADS = 4
def play(g, ok):
    g.wait(100); g.tap('a', w=120); g.shot('title'); g.tap('a', w=140); g.shot('menu'); g.tap('dpdown', w=15); g.tap('a', w=70); g.tap('dpleft', w=20); g.tap('dpdown', w=15); g.tap('a', w=70); g.shot('options'); g.tap('a', w=70); g.shot('pad'); g.tap('b', w=60); g.tap('b', w=60); g.tap('b', w=60); g.tap('dpup', w=15)
    g.tap('a', w=60); g.tap('a', w=60); g.tap('a', w=140); g.shot('track'); g.tap('dpright', w=60); g.tap('a', w=140); g.shot('who'); g.tap('a', w=130); g.shot('car'); g.tap('a', w=200); g.shot('grid')
    g.say('pad 0 a 1'); g.wait(420); a = g.shot('off'); g.wait(150); g.hold('dpleft', 12); g.wait(90); g.hold('lx', 20, v=20000); g.wait(60); b = g.shot('on'); ok('it drives', differ(a, b) > 4, f'{differ(a, b):.1f}'); g.tap('y', w=20); g.shot('throw'); g.wait(200); g.shot('far'); g.say('pad 0 a 0')
    g.tap('start', w=60); a = g.shot('halt'); g.wait(60); b = g.shot('halt2'); ok('START halts it', differ(a, b) < 3, f'{differ(a, b):.2f}'); [g.tap('dpdown', w=15) for i in range(3)]; g.shot('over'); g.tap('a', w=260); g.shot('back')
    g.tap('a', w=60); g.tap('dpdown', 'dpdown', 'dpdown', w=15); g.tap('a', w=60); g.shot('games'); g.tap('a', w=140); g.tap('a', w=140)
    for i in range(4):
        g.tap('dpright' if i & 1 else 'dpleft', p=i, w=20); g.tap('a', p=i, w=130)
        if i == 3: g.tap('dpright', p=i, w=30); g.shot('fourth')
        g.tap('a', p=i, w=130)
    g.wait(80); [g.say(f'pad {i} a 1') for i in range(4)]; P = []
    for i in range(9): g.wait(60); P.append(g.shot('four' if i == 5 else f'four{i}'))
    Q = [(x * 480, y * 270, (x + 1) * 480, (y + 1) * 270) for x in (0, 1) for y in (0, 1)]; most = [max(differ(a.crop(q), b.crop(q)) for a, b in zip(P, P[1:])) for q in Q]; ok('four of them drive', min(most) > 5, ' '.join(f'{m:.1f}' for m in most))
