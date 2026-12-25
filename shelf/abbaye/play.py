# from the title through the story into the church, a walk and a jump, and out again
def play(g, ok):
    g.wait(60); t = g.shot('title'); ok('its title is there', drawn(t)); g.tap('a', w=60); g.wait(120); s = g.shot('story'); ok('A begins it', differ(t, s) > 3); g.tap('a', w=120); a = g.shot('church'); ok('and goes on into the church', differ(s, a) > 3)
    g.hold('dpright', 60); g.tap('a', w=6); b = g.shot('walk'); ok('he walks and jumps', differ(a, b) > .02, f'{differ(a, b):.3f}'); g.hold('dpright', 700); g.shot('further')
