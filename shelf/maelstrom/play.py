"""Maelstrom: a crew of two is offered, a wave is played to its end, a name goes on the board and its game is watched again. X is the engine, A fires, B is the shield"""
PADS = 2
def play(g, ok):
    g.wait(150); title = g.shot('title')
    g.tap('dpdown'); g.wait(8); g.tap('a'); g.wait(60); crew = g.shot('crew'); ok('a page for several players', differ(title, crew) > 2); g.tap('dpup'); g.wait(8); g.tap('dpright'); g.wait(8); lives = g.shot('lives'); ok('the cross goes about on it', differ(crew, lives) > 0.02)
    g.tap('b'); g.wait(60); ok('B leaves it', differ(g.shot('back'), title) < 1.5); g.tap('dpup'); g.wait(8); g.tap('a'); g.wait(150); a = g.shot('wave'); g.hold('dpleft', 14); g.say('pad 0 a 1'); g.hold('x', 30); b = g.shot('fly'); ok('a wave of rocks', drawn(a) and differ(title, a) > 2); ok('the ship flies', differ(a, b) > 0.05)
    g.say('pad 0 a 0'); g.tap('start'); g.wait(20); p = g.shot('pause'); g.wait(60); ok('START stops the clock', differ(p, g.shot('still')) < 0.05); g.tap('start'); g.say('pad 0 a 1')
    for i in range(60):      # (how long the ship lasts, and what it hits, hangs on the machine: arms of different makers round differently. Lost without a single point, no name is asked for: once more, then)
        g.hold('x', 60); g.hold('dpright', 3 + i % 9); g.wait(80); o = g.shot('over')
        if differ(o, title) < 2: g.say('pad 0 a 0'); g.wait(8); g.tap('a'); g.wait(60); g.say('pad 0 a 1')
        elif max(hi for lo, hi in o.crop((0, o.height * 97 // 100, o.width, o.height)).getextrema()) < 60:      # (the line with the score is gone)
            g.say('pad 0 a 0'); g.wait(40); o = g.shot('over'); g.tap('dpup'); g.wait(6)
            if differ(o, title) > 2 and differ(o, g.shot('asked')) > 0.003: break
            g.wait(120)
    g.tap('a'); g.hold('dpup', 50); n = g.shot('name'); g.tap('a'); g.wait(6); ok('a name by the cross', differ(n, g.shot('letter')) > 0.005); g.tap('start'); g.wait(200); t = g.shot('board'); ok('it stands on the board', 0.02 < differ(title, t) < 2)
    g.tap('dpleft'); g.wait(8); g.tap('a'); g.wait(300); ok('its game can be watched', differ(t, g.shot('replay')) > 2)
