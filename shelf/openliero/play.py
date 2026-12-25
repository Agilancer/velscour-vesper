# from its menu through the choice of weapons into the earth, against the machine
KEEPS = ['openliero/liero.cfg']
def play(g, ok):
    g.wait(120); t = g.shot('menu'); ok('its menu is there', drawn(t)); g.tap('a', w=80); a = g.shot('weapons'); ok('A begins', differ(t, a) > 1, f'{differ(t, a):.1f}'); g.tap('dpdown', 'dpdown', 'dpdown', 'dpdown', 'dpdown', 'dpdown', 'a', w=16); g.wait(200); b = g.shot('earth'); ok('and the weapons are chosen, the machine\'s too', differ(a, b) > 1, f'{differ(a, b):.1f}')
    for i in range(6): g.say('pad 0 dpright 1', 'pad 0 y 1', 'pad 0 x 1', 'wait 40', 'pad 0 y 0', 'pad 0 x 0', 'wait 10')
    g.say('pad 0 dpright 0'); c = g.shot('dug'); ok('the worm digs and shoots', differ(b, c) > .5, f'{differ(b, c):.1f}')
