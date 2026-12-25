# past the birth of a planet to its page, where the stick goes from button to button; a new game, its film skipped (START twice), then flying, turning, firing; the map
KEEPS = []
def play(g, ok):
    g.wait(200); g.tap('start', w=200); g.shot('title'); g.tap('a', w=60); m = g.shot('page'); ok('its page is there', drawn(m)); g.tap('dpright', w=30); n = g.shot('page2'); ok('the cross goes to the next button', differ(m, n) > .3, f'{differ(m, n):.2f}'); g.tap('dpleft', w=30); g.tap('a', w=100)
    for i in range(4): g.tap('start', w=20); g.tap('start', w=150); g.shot(f'on{i}')
    a = g.shot('begin'); g.hold('lx', 20, v=32000); g.shot('turn'); g.hold('a', 60); b = g.shot('fly'); ok('A flies', differ(a, b) > 1, f'{differ(a, b):.2f}'); g.say('pad 0 x 1', 'wait 6'); g.shot('fire'); g.say('pad 0 x 0', 'wait 30'); g.tap('start', w=90); g.shot('map')
