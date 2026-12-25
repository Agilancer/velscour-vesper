# maps.py: the five arenas, in the game's own XML (it brings but one that may be named): each 500 across, twelve places to start from
import sys
out = sys.argv[1]
S = [(255, 50, 0, 1), (245, 450, 0, -1), (50, 245, 1, 0), (450, 255, -1, 0), (305, 100, 0, 1), (195, 400, 0, -1), (100, 195, 1, 0), (400, 305, -1, 0), (205, 100, 0, 1), (295, 400, 0, -1), (100, 295, 1, 0), (400, 205, -1, 0)]
square = [(0, 0), (0, 500), (500, 500), (500, 0)]
box = lambda x, y, w: [(x, y), (x + w, y), (x + w, y + w), (x, y + w)]
MAPS = {
  'square': [square],
  'diamond': [[(0, 250), (250, 500), (500, 250), (250, 0)]],
  'octagon': [[(0, 146), (0, 354), (146, 500), (354, 500), (500, 354), (500, 146), (354, 0), (146, 0)]],
  'cross': [[(0, 150), (0, 350), (150, 350), (150, 500), (350, 500), (350, 350), (500, 350), (500, 150), (350, 150), (350, 0), (150, 0), (150, 150)]],
  'pillars': [square] + [box(x, y, 60) for x in (125, 315) for y in (125, 315)],
}
for name, walls in MAPS.items():
  t = '<?xml version="1.0" encoding="UTF-8" standalone="no"?>\n<!DOCTYPE Resource SYSTEM "AATeam/map-0.2.8.0_rc4.dtd">\n<Resource type="aamap" name="%s" version="1" author="vesper" category="arena">\n<Map version="2"><World><Field>\n' % name
  t += ''.join('<Spawn x="%d" y="%d" xdir="%d" ydir="%d"/>\n' % s for s in S) + ''.join('<Wall>' + ''.join('<Point x="%d" y="%d"/>' % p for p in w + w[:1]) + '</Wall>\n' for w in walls)
  open('%s/%s-1.aamap.xml' % (out, name), 'w').write(t + '</Field></World></Map>\n</Resource>\n')
