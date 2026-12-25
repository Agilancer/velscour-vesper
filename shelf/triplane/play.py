# Triplane Classic: its board, a battle of two pads against two of the machine's, a mission alone from the hangar into the air and back, a pilot's name written with the cross
PADS = 2
def play(g, ok):
    g.wait(60); g.shot('splash'); g.tap('a', w=100); a = g.shot('board'); ok('the board is there', drawn(a))
    g.tap('start', p=1, w=20); b = g.shot('joined'); ok('a second pad joins', differ(a, b))
    for x in ('dpup', 'dpleft', 'dpleft', 'dpleft'): g.tap(x, w=14)
    g.tap('a', w=100); c = g.shot('controls'); ok('it says what the buttons do', differ(b, c)); g.tap('b', w=60); g.tap('b', w=30)
    g.tap('a', w=200); h = g.shot('hangar'); g.say('pad 0 a 1', 'pad 1 a 1'); g.wait(20); g.say('pad 0 a 0', 'pad 1 a 0', 'pad 0 rt 32000', 'pad 1 rt 32000'); g.wait(110); f = g.shot('off'); ok('off they go', differ(h, f))
    g.say('pad 0 lx 32000', 'pad 0 ly -14000', 'pad 1 lx -32000', 'pad 1 ly -14000')
    for i in range(6):
        g.wait(50); g.shot(f'air{i}')
        if i == 1: g.say('pad 0 ly 0', 'pad 1 ly 0')
        if i == 3: g.say('pad 0 a 1', 'pad 1 a 1'); g.tap('b', w=2)
    g.say('pad 0 a 0', 'pad 1 a 0', 'pad 1 rt 0', 'pad 1 lx 0'); g.tap('start', w=20); p = g.shot('halt'); g.wait(30); ok('START: it stands still', not differ(p, g.shot('halt2'))); g.tap('start', w=60); ok('and goes on', differ(p, g.shot('on')))
    g.say('pad 0 rt 0', 'pad 0 lx 0'); g.tap('start', w=20); g.tap('back', w=250); s = g.shot('score'); g.tap('a', w=150); g.tap('b', w=30)
    g.tap('x', w=30); d = g.shot('alone'); ok('X: alone', differ(b, d)); g.tap('a', w=200); g.shot('missions'); g.tap('a', w=100); m = g.shot('mission'); ok('a mission is told', drawn(m) and differ(d, m)); g.tap('a', w=150); g.tap('a', w=60); g.say('pad 0 rt 32000'); g.wait(120); n = g.shot('fly'); g.say('pad 0 lx 32000', 'pad 0 ly -14000'); g.wait(60); g.say('pad 0 ly 0')
    for i in range(5): g.wait(45); g.shot(f'solo{i}')
    ok('alone over the sea', differ(n, g.shot('sea'))); g.say('pad 0 lx 0', 'pad 0 rt 0'); g.tap('start', w=20); g.tap('back', w=250); g.shot('report'); g.tap('b', w=200); g.tap('b', w=20)
    g.tap('dpleft', w=14)
    g.shot('roster0'); g.tap('a', w=150); g.shot('roster'); g.tap('a', w=60)
    for x in ('dpdown', 'dpdown', 'a', 'dpup', 'a'): g.tap(x, w=10)
    g.shot('name'); g.tap('start', w=60); g.shot('named'); g.tap('b', w=150); g.shot('last')
    k = open(g.home + '/.triplane/roster.dta', 'rb').read(); ok('the pilots are kept', b'PILOT ONE' in k and b'- A' in k)
