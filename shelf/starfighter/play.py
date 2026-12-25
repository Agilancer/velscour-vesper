# past its words about itself to the menu, a new game, and past the story into the first fight
def play(g, ok):
    g.wait(120); g.tap('a', w=60); t = g.shot('menu'); ok('its menu is there', drawn(t)); g.tap('a', w=60); g.tap('a', w=200); a = g.shot('story'); ok('A begins', differ(t, a) > .5, f'{differ(t, a):.1f}'); g.tap('back', w=200); b = g.shot('fight'); g.tap('a', w=60); g.hold('dpright', 40); g.hold('a', 60); c = g.shot('fire'); ok('the fight is on', differ(b, c) > .3, f'{differ(b, c):.2f}')
