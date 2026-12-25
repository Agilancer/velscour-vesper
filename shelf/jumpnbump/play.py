# from the menu, where the rabbits hop over the log, into a round for four
PADS = 4
def play(g, ok):
    g.wait(150); t = g.shot('menu'); ok('its menu is there', drawn(t)); [g.say(f'pad {p} dpright 1') for p in range(4)]
    for i in range(14): [g.say(f'pad {p} a {1 - i % 2}') for p in range(4)]; g.wait(26)
    [g.say(f'pad {p} dpright 0', f'pad {p} a 0') for p in range(4)]; g.wait(260); a = g.shot('round'); ok('they are all off to the round', differ(t, a) > 20, f'{differ(t, a):.1f}'); g.hold('dpleft', 60); g.tap('a', p=1); g.hold('dpright', 60, p=2); g.tap('a', p=3); b = g.shot('bump'); ok('and hop about in it', differ(a, b) > .2, f'{differ(a, b):.2f}')
