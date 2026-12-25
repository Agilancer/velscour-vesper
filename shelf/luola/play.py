# its first page and what the buttons do; two pads are two players: a level, each their weapons, a round: thrust, turning, a shot, the pilot out of his ship, a halt, the round given up, the table; then four; saved: its settings
SIZE = '1280x720'; KEEPS = ['.luola/luola.cfg']; PADS = 2
def play(g, ok):
    g.wait(60); t = g.shot('title'); ok('its first page is there', drawn(t)); g.tap('dpdown', w=12); g.tap('a', w=20)
    for _ in range(3): g.tap('dpdown', w=12)
    g.tap('a', w=20); a = g.shot('buttons'); ok('it says what the buttons do', differ(t, a) > 5, f'{differ(t, a):.1f}'); g.tap('b', w=12); g.tap('b', w=12); g.tap('dpup', w=12); g.tap('a', w=40); a = g.shot('who')
    g.tap('a', w=100); b = g.shot('level'); ok('two pads are two players, and it goes to the levels', differ(a, b) > 20, f'{differ(a, b):.1f}'); g.tap('dpright', w=60); c = g.shot('next'); g.tap('dpleft', w=60); d = g.shot('before'); ok('another level comes', max(differ(b, c), differ(c, d)) > 5, f'{differ(b, c):.1f} {differ(c, d):.1f}')
    g.tap('a', w=30); a = g.shot('weapons'); g.tap('dpup', w=12); g.tap('dpright', p=1, w=12); g.tap('a', w=20); b = g.shot('ready'); ok('each chooses', .05 < differ(a, b) < 20, f'{differ(a, b):.2f}'); g.tap('a', p=1, w=100); a = g.shot('round'); w, h = a.width // 2, a.height; L, R = (0, 0, w, h), (w, 0, w * 2, h)
    ok('a round begins, each with a view', differ(b, a) > 5 and drawn(a.crop(L)) and drawn(a.crop(R)), f'{differ(b, a):.1f}'); g.say('pad 0 rt 30000'); g.wait(36); b = g.shot('up'); ok('the right trigger lifts the first ship', differ(a.crop(L), b.crop(L)) > .5, f'{differ(a.crop(L), b.crop(L)):.2f}')
    g.say('pad 1 ly -30000'); g.wait(36); c = g.shot('two'); ok('and the stick the second', differ(b.crop(R), c.crop(R)) > .5, f'{differ(b.crop(R), c.crop(R)):.2f}'); g.say('pad 1 ly 0'); g.say('pad 0 rt 0'); g.hold('lx', 20, v=-25000); g.hold('a', 12); g.shot('shot'); g.tap('y', p=1, w=30); g.shot('foot')
    g.tap('start', w=20); a = g.shot('halt'); g.wait(60); b = g.shot('halt2'); ok('START halts it', differ(a, b) < .01, f'{differ(a, b):.3f}'); g.tap('start', w=60); c = g.shot('on'); ok('and lets it go on', differ(b, c) > 5, f'{differ(b, c):.1f}'); g.tap('start', w=20); g.tap('back', w=140); a = g.shot('second'); ok('BACK ends the round', differ(c, a) > 20, f'{differ(c, a):.1f}')
    g.tap('b', w=40); b = g.shot('table'); ok('then its table', differ(a, b) > 5, f'{differ(a, b):.1f}'); g.tap('a', w=40); g.pads(4); g.wait(20); g.tap('a', w=40); g.shot('who4'); g.tap('a', w=100); g.tap('a', w=30)
    for p in range(4): g.tap('a', p=p, w=20)
    g.wait(90); a = g.shot('four')
    for p in range(4): g.say(f'pad {p} rt 30000')
    g.wait(30); b = g.shot('four2'); h //= 2; Q = [(x * w, y * h, (x + 1) * w, (y + 1) * h) for y in (0, 1) for x in (0, 1)]; ok('four fly on one screen', min(differ(a.crop(q), b.crop(q)) for q in Q) > .2, ' '.join(f'{differ(a.crop(q), b.crop(q)):.2f}' for q in Q))
    g.tap('start', w=20); g.tap('back', w=140); g.tap('b', w=40); g.tap('a', w=60)
