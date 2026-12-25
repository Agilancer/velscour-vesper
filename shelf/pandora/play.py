"""The Pandoran War: its pages by the cross, a challenge flown and fought, then the map of the stars and a mission from it. The left stick turns the ship, A drives it, RT fires"""
def play(g, ok):
    g.wait(150); title = g.shot('title'); g.tap('dpdown'); g.wait(10); g.tap('a'); g.wait(90); c = g.shot('challenges'); ok('the page of challenges', differ(title, c) > 3); g.tap('b'); g.wait(30); m = g.shot('menu'); ok('B opens the menu', differ(c, m) > 2)
    for i in range(4): g.tap('dpdown'); g.wait(6)
    g.tap('a'); g.wait(30); o = g.shot('options'); g.tap('dpdown'); g.wait(4); g.tap('dpleft'); g.wait(8); ok('a row of the settings changes', differ(o, g.shot('volume')) > 0.2); g.tap('dpdown'); g.wait(8); g.tap('a'); g.wait(30); ok('a page says what the buttons do', differ(o, g.shot('controls')) > 1); g.tap('b'); g.wait(40)
    g.tap('b'); g.wait(30); g.tap('a'); g.wait(100); s = g.shot('start'); g.tap('a'); g.wait(30); f = g.shot('fight'); ok('a challenge begins', drawn(f) and differ(s, f) > 0.5); g.say('pad 0 a 1'); g.hold('lx', 30, v=-32000); g.say('pad 0 rt 32000'); g.wait(90); ok('the ship turns, drives and fires', differ(f, g.shot('fly')) > 0.3)
    g.say('pad 0 a 0'); g.say('pad 0 rt 0'); g.tap('start'); g.wait(20); p = g.shot('paused'); g.wait(60); ok('START stops the fight', differ(p, g.shot('still')) < 0.1)
    for i in range(3): g.tap('dpdown'); g.wait(6)
    g.tap('a'); g.wait(60); g.tap('a'); g.wait(120); g.shot('quit'); g.tap('b'); g.wait(30)
    for i in range(5): g.tap('dpdown'); g.wait(6)
    g.tap('a'); g.wait(120); g.tap('a'); g.wait(90); a = g.shot('stars'); ok('the map of the stars', differ(a, title) > 1); g.tap('a'); g.wait(30); l = g.shot('missions'); ok('a star has its missions', differ(a, l) > 2); g.tap('dpdown'); g.wait(8); g.tap('a'); g.wait(150); g.shot('brief'); g.tap('a'); g.wait(120); ok('a mission is flown', differ(l, g.shot('mission')) > 2)
