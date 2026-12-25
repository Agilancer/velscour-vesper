# past its film to the menu, a name, the first island, its map (where the stick goes from level to level), the first level: a run, a jump, an egg
KEEPS = ['.local/share/Pekka Kana 2/settings.ini']
def play(g, ok):
    g.wait(200); g.shot('film'); g.tap('start', w=160); m = g.shot('menu'); ok('its menu is there', drawn(m)); g.tap('a', 'a', w=130); g.shot('islands'); g.tap('a', w=200); a = g.shot('map'); ok('A goes on to the map', differ(m, a) > 5, f'{differ(m, a):.1f}')
    g.tap('dpright', w=30); b = g.shot('map2'); g.tap('dpleft', w=30); c = g.shot('map3'); n = lambda im: im.crop((1500, 760, 1900, 1040)); ok('the cross goes from level to level', differ(n(a), n(b)) > .3, f'{differ(n(a), n(b)):.2f}'); g.tap('a', w=260); d = g.shot('level'); ok('and A into one', differ(c, d) > 10, f'{differ(c, d):.1f}')
    g.hold('lx', 60, v=32000); g.tap('a', w=10); e = g.shot('jump'); ok('he runs and jumps', differ(d, e) > 3, f'{differ(d, e):.1f}'); g.tap('x', w=12); g.shot('egg')
