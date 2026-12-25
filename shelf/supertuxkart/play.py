# its first page; a race for one: the gas, the stick, a halt, and out of it by the halt's page; then four on one screen, each with a pad of their own; saved: its settings and the player. (Halted, the eye behind the kart still comes to rest: that is waited for)
SIZE = '640x360'; KEEPS = ['.config/supertuxkart/config-*/config.xml', '.config/supertuxkart/config-*/players.xml']; PADS = 4
def play(g, ok):
    g.wait(120); t = g.shot('question'); ok('it asks about its lesson', drawn(t)); g.tap('b', w=50); t = g.shot('title'); ok('its first page is there', drawn(t)); g.tap('dpright', w=12); g.tap('a', w=40); a = g.shot('kart'); ok('a kart is chosen', differ(t, a) > 5, f'{differ(t, a):.1f}'); g.tap('dpleft', w=20); b = g.shot('another'); ok('another one shows', differ(a, b) > .5, f'{differ(a, b):.2f}'); g.tap('a', w=40); g.shot('mode'); g.tap('a', w=40); g.tap('dpright', w=12); g.shot('tracks'); g.tap('a', w=40); g.shot('track')
    g.tap('a', w=330); a = g.shot('grid'); g.say('pad 0 rt 32000'); g.wait(260); b = g.shot('road'); ok('the right trigger drives', differ(a, b) > 4, f'{differ(a, b):.1f}'); g.hold('lx', 50, v=26000); c = g.shot('bend'); ok('the stick steers', differ(b, c) > 5, f'{differ(b, c):.1f}'); g.say('pad 0 rt 0'); g.tap('start', w=150); a = g.shot('halt'); g.wait(60); b = g.shot('halt2'); ok('START halts it', differ(a, b) < 1, f'{differ(a, b):.2f}')
    g.tap('dpdown', w=12); g.tap('a', w=60); b = g.shot('out'); ok('and lets one out', differ(a, b) > 5, f'{differ(a, b):.1f}')
    g.tap('dpright', w=12); g.tap('a', w=40)
    for p in range(4): g.tap('a', p=p, w=20)
    for _ in range(3): g.tap('dpright', p=3, w=14)
    g.shot('karts')
    for p in range(4): g.tap('a', p=p, w=10)
    g.wait(30); g.shot('mode4'); g.tap('a', w=40); g.shot('tracks4'); g.tap('a', w=40); g.tap('a', w=330)
    for p in range(4): g.say(f'pad {p} rt 32000')
    g.wait(100); a = g.shot('four'); g.wait(160); b = g.shot('four2'); w, h = a.width // 2, a.height // 2; Q = [(x * w, y * h, (x + 1) * w, (y + 1) * h) for y in (0, 1) for x in (0, 1)]
    ok('four drive on one screen', min(differ(a.crop(q), b.crop(q)) for q in Q) > 3 and min(differ(b.crop(p), b.crop(q)) for p in Q for q in Q if p < q) > 3, ' '.join(f'{differ(a.crop(q), b.crop(q)):.1f}' for q in Q))
