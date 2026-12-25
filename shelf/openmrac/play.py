# its menu; a race for one, steered by the stick, halted, ended and looked at; then one for four, each with a pad of their own
SIZE = '960x540'; KEEPS = ['.local/share/Franticware/openmrac/settings-sdl2.dat']; PADS = 4
def play(g, ok):
    g.wait(120); g.shot('title'); g.tap('dpdown', w=15); g.tap('a', w=20); g.shot('options'); g.tap('b', w=15); g.tap('dpdown', w=15); g.tap('a', w=20); g.shot('laps'); g.tap('b', w=15); g.tap('dpup', w=15); g.tap('dpup', w=15); g.tap('a', w=30); g.shot('race'); g.tap('dpdown', w=15); g.tap('a', w=30); g.shot('cars'); g.tap('dpdown', w=15); g.shot('cars2'); g.tap('a', w=15)
    g.tap('dpdown', w=15); g.tap('a', w=20); g.tap('dpright', w=15); g.shot('track'); g.tap('a', w=15); g.tap('dpup', w=15); g.tap('dpup', w=15); g.tap('dpup', w=15); g.shot('go'); g.tap('a', w=260); a = g.shot('grid'); g.wait(200); g.hold('rt', 150, v=32000); b = g.shot('road'); ok('gas makes it go', differ(a, b) > 6, f'{differ(a, b):.1f}')
    g.say('pad 0 rt 32000'); g.hold('lx', 40, v=16000); b = g.shot('bend'); g.say('pad 0 rt 0'); g.tap('start', w=30); a = g.shot('halt'); g.wait(60); b = g.shot('halt2'); ok('START halts it', differ(a, b) < 1, f'{differ(a, b):.2f}'); g.tap('start', w=60); b = g.shot('on'); ok('and goes on', differ(a, b) > 3, f'{differ(a, b):.1f}')
    g.tap('start', w=20); g.tap('dpdown', w=15); g.tap('dpdown', w=15); g.tap('a', w=60); g.shot('results'); g.tap('a', w=20); g.shot('results2'); g.tap('dpup', w=15); g.tap('a', w=60); g.shot('again')
    g.tap('a', w=30); [g.tap('dpright', w=15) for _ in range(3)]; g.shot('four'); g.tap('dpup', w=15); g.tap('a', w=500); a = g.shot('grid4')
    for p in range(4): g.say(f'pad {p} rt 32000')
    g.wait(60); g.say('pad 1 lx -20000'); g.say('pad 2 lx 20000'); g.wait(90); b = g.shot('road4'); W, H = b.size
    for p, box in enumerate(((0, 0, W // 2, H // 2), (W // 2, 0, W, H // 2), (0, H // 2, W // 2, H), (W // 2, H // 2, W, H))): d = differ(a.crop(box), b.crop(box)); ok(f'player {p + 1} drives', d > 5, f'{d:.1f}')
