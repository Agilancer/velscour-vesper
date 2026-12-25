# from its menu onto the beach; a run, a jump; and with one pad the other blob moves by itself
KEEPS = ['.local/share/blobby/*']
def play(g, ok):
    g.wait(60); t = g.shot('menu'); ok('its menu is there', drawn(t)); g.tap('a', w=100); a = g.shot('beach'); ok('A begins', differ(t, a) > 5, f'{differ(t, a):.1f}'); g.hold('dpright', 40); g.tap('a', w=8); b = g.shot('jump'); ok('the blob runs and jumps', differ(a.crop((240, 0, 960, 1080)), b.crop((240, 0, 960, 1080))) > .5); g.wait(300); g.shot('later')
