#!/usr/bin/env python3
# belt.py <folder>: a conveyor belt for SuperTux, 13 pictures of 32 x 32: rubber on two rollers, and arrows that run along it. (The one it comes with may not be used for money, which is not free enough to be handed on here)
import sys
from PIL import Image
INK, DARK, IRON, LIGHT, RUBBER, WARN, HOT = (24, 26, 36), (52, 57, 74), (98, 106, 128), (166, 176, 196), (38, 40, 52), (214, 150, 32), (255, 216, 92)
def tile(step, way):
    im = Image.new('RGBA', (32, 32), (0, 0, 0, 0)); p = im.load()
    def box(x, y, w, h, c):
        for j in range(y, y + h):
            for i in range(x, x + w): p[i, j] = c + (255,)
    box(0, 0, 32, 32, INK); box(0, 1, 32, 5, RUBBER); box(0, 1, 32, 1, IRON); box(0, 26, 32, 5, RUBBER)      # the belt, over and under
    for x in range(-8, 40, 8):                                                                                 # its ribs, that run with it
        a = x + (step * 8 // 6) * way; b = x - (step * 8 // 6) * way
        if 0 <= a < 32: box(a, 2, 1, 4, INK)
        if 0 <= b < 32: box(b, 26, 1, 4, INK)
    box(0, 7, 32, 18, DARK); box(0, 7, 32, 1, LIGHT); box(0, 8, 32, 1, IRON); box(0, 24, 32, 1, INK)          # the iron between
    for x in range(-16, 48, 16):                                                                               # arrows
        for k in range(6):
            for j in (15 - k, 16 + k):
                for t in range(4):
                    i = x + 8 + (step * 16 // 6) * way + (-way * k) + t
                    if way and 0 <= i < 32: p[i, j] = (HOT if j < 16 else WARN) + (255,)
    if not way: box(4, 14, 24, 3, INK); box(4, 16, 24, 1, IRON)
    for x in (2, 29): box(x - 1, 10, 2, 2, LIGHT); box(x - 1, 21, 2, 2, IRON)                                  # bolts
    return im
d = sys.argv[1]
for name, way in (('left', -1), ('right', 1)):
    for s in range(6): tile(s, way).save(f'{d}/conveyor_{name}{s}.png')
tile(0, 0).save(f'{d}/conveyor_stopped.png')
