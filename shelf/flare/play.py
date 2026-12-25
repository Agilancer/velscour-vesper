# title, a hero (named by the game), the story, the first map and the talk that explains it; then a walk, a blow, the bag
KEEPS = ['.config/flare/settings.txt', '.local/share/flare/saves/*/*/avatar.txt']
def play(g, ok):
    g.wait(200); t = g.shot('title'); ok('its title is there', drawn(t)); g.tap('a', w=60); n = g.shot('hero'); ok('A goes on to the hero', differ(t, n) > 5, f'{differ(t, n):.1f}'); g.tap('a', w=90); g.shot('story')
    g.tap(*['a'] * 7, w=60); g.wait(60); g.shot('arrival'); g.tap(*['a'] * 9, w=20); g.tap('b', w=40); m = g.shot('map')
    g.hold('lx', 70, v=-32000); w = g.shot('walk'); ok('the hero walks', differ(m, w) > 5, f'{differ(m, w):.1f}'); g.hold('ly', 60, v=32000); g.shot('walk2'); g.say('pad 0 rt 32000', 'wait 14'); g.shot('strike'); g.say('pad 0 rt 0', 'wait 40'); g.tap('back', w=30); b = g.shot('bag'); ok('BACK opens the bag', differ(w, b) > 3)
