#!/usr/bin/env python3
"""Paints the hero and the things: art/hero and art/things. A sheet goes to build/art/."""
import os

from canvas import ROOT, Zone as Z, paint, save, sheet
from items import SPRITES
from shapes import sprite

FUR = Z('fur', 7, 5, step=0)
NOSE = dict(ink='grey', step=1, fill=2)


def hero(nose, muzzle, collar, *more):
    return [FUR, Z('fur', 7, 7, place=muzzle), Z('fur', 6, 5, place=nose, **NOSE),
            Z('blue', 6, 5, ink='blue', step=4, place=collar)] + list(more)


GLOVE = dict(high=6, low=4, ink='red', step=1)
CARPET = dict(high=6, low=5, ink='purple', step=2, fill=3)
LOOKS = {
    'hero/run1': hero((15, 6, 21, 12), (13, 9, 19, 12), (10, 14, 17, 15)),
    'hero/run2': hero((14, 7, 21, 13), (11, 10, 18, 13), (9, 15, 16, 15)),
    'hero/run3': hero((15, 6, 21, 12), (13, 9, 19, 12), (10, 13, 18, 14)),
    'hero/run4': hero((14, 7, 21, 13), (11, 10, 18, 13), (9, 15, 16, 15)),
    'hero/punch': hero((13, 6, 19, 11), (9, 8, 15, 12), (6, 13, 12, 14), Z('red', place=(15, 12, 23, 20), **GLOVE)),
    'hero/big_punch': hero((13, 6, 20, 11), (13, 9, 18, 12), (10, 13, 16, 15), Z('red', place=(16, 13, 23, 23), **GLOVE)),
    'hero/carpet': hero((14, 6, 19, 11), (10, 8, 17, 12), (3, 12, 14, 13), Z('red', 6, 5, ink='red', step=2, fill=3, place=(5, 0, 15, 4)),
                        Z('gold', place=(2, 19, 21, 23), **CARPET)),
    'hero/carpet_hit': hero((14, 6, 19, 11), (10, 8, 16, 11), (3, 12, 12, 13), Z('red', 6, 5, ink='red', step=2, fill=3, place=(5, 0, 15, 4)),
                            Z('red', place=(15, 12, 23, 18), **GLOVE), Z('gold', place=(2, 19, 21, 23), **CARPET)),
    'hero/caught': hero((8, 8, 14, 12), (6, 11, 17, 13), (6, 13, 17, 13)),
    'things/plank': [Z('wood', 6, 4, step=1, rim=5)],
    'things/ledge': [Z('stone', 6, 4, step=1, rim=5)],
    'things/snack': [Z('red', 6, 4, ink='red', step=1, fill=2, rim=3), Z('gold', 7, 6, ink='red', step=2, place=(4, 7, 11, 13))],
    'things/sack': [Z('gold', 7, 4, ink='wood', step=1, rim=3), Z('red', 6, 5, ink='red', step=2, place=(1, 0, 15, 3))],
    'things/burger': [Z('orange', 6, 4, ink='wood', step=1, fill=2, rim=3), Z('leaf', 6, 5, ink='leaf', step=2, place=(1, 5, 14, 5)),
                      Z('gold', 7, 7, ink='red', step=2, place=(1, 6, 14, 7)), Z('orange', 5, 4, ink='wood', step=1, place=(1, 9, 14, 11))],
    'things/spider': [Z('purple', 6, 4, step=0, fill=1, rim=3)],
    'things/snail': [Z('ghoul', 6, 4, step=0, fill=1, rim=3), Z('orange', 6, 4, ink='wood', step=1, place=(0, 0, 12, 11))],
    'things/reaper': [Z('teal', 6, 4, ink='teal', step=0, fill=1, rim=3), Z('ghoul', 7, 5, ink='ghoul', step=0, place=(0, 5, 12, 21))],
    'things/zombie': [Z('steel', 6, 4, ink='night', step=0, fill=2, rim=3), Z('ghoul', 7, 5, ink='ghoul', step=0, fill=1, place=[(0, 0, 11, 8), (9, 8, 19, 16)]),
                      Z('ice', 6, 5, ink='ice', step=1, rim=4, place=[(11, 15, 19, 27)]), Z('wood', 5, 4, place=(0, 26, 15, 31))],
    'things/spook': [Z('cloth', 7, 5, ink='night', step=1, fill=2, rim=4)],
    'things/bat': [Z('purple', 6, 4, ink='purple', step=0, fill=1, rim=3), Z('pink', 6, 5, ink='purple', step=0, place=(12, 5, 19, 11))],
    'things/pumpkin': [Z('orange', 6, 4, ink='orange', step=0, rim=2), Z('orange', 6, 5, ink='red', step=1, fill=1, place=(3, 5, 14, 13)),
                       Z('leaf', 5, 4, ink='leaf', step=2, place=(7, 0, 10, 2))],
    'things/fish': [Z('ice', 6, 4, ink='night', step=1, rim=3)],
    'things/blade': [Z('steel', 7, 5, ink='steel', step=1, rim=4), Z('wood', 6, 4, step=1, fill=2, rim=4, place=(0, 0, 19, 3))],
    'things/mushroom': [Z('skin', 7, 5, ink='wood', step=0, rim=3), Z('red', 6, 4, ink='red', step=1, fill=2, rim=2, place=(0, 0, 19, 6)),
                        Z('wood', 5, 4, step=0, fill=1, place=(0, 13, 19, 15))],
    'things/cat': [Z('grey', 6, 4, ink='grey', step=1, fill=1, rim=3)],
    'things/plant': [Z('pink', 6, 4, ink='pink', step=0, rim=2), Z('leaf', 6, 4, ink='leaf', step=0, fill=1, rim=2, place=(0, 8, 19, 13))],
    'things/head': [Z('ghoul', 6, 4, ink='moss', step=1, fill=2, rim=2), Z('purple', 5, 4, ink='purple', step=1, fill=2, place=[(7, 0, 17, 3), (12, 4, 17, 7)])],
    'things/beetle': [Z('teal', 6, 4, ink='teal', step=0, fill=1, rim=2), Z('gold', 6, 5, ink='wood', step=0, place=(12, 0, 19, 11))],
    'things/points': [Z('gold', 7, 6, ink='red', step=2, fill=2, rim=5)],
    'things/trunk': [Z('bark', 7, 6, ink='bark', step=2, fill=1, rim=6)],
    'things/pillar': [Z('stone', 6, 5, ink='stone', step=1, rim=5)],
    'things/barrel': [Z('wood', 6, 4, ink='wood', step=0, rim=3)],
    'things/drip': [Z('steel', 6, 4, ink='steel', step=1, fill=2, rim=4)],
    'things/drop': [Z('ghoul', 7, 5, ink='leaf', step=3, fill=4, rim=5)],
    'things/splash': [Z('ghoul', 7, 5, ink='leaf', step=3, fill=4, rim=5)],
}


def look_of(name):
    return LOOKS.get(name) or LOOKS.get(name.rstrip('0123456789')) or LOOKS[name.rstrip('0123456789').split('_')[0]]


def main():
    done = []
    for name, at, rows, _ in SPRITES:
        old = sprite(at, rows)
        new = paint(old, look_of(name))
        save(name, new)
        done.append((name.split('/')[1], new, old))
    out = os.path.join(ROOT, 'build', 'art')
    sheet(os.path.join(out, 'hero.png'), done[:9], 5, 5)
    sheet(os.path.join(out, 'things1.png'), [d for d in done[9:] if len(d[1]) < 20][:24], 6, 5)
    sheet(os.path.join(out, 'things2.png'), [d for d in done[9:] if len(d[1]) < 20][24:], 6, 5)
    sheet(os.path.join(out, 'things3.png'), [d for d in done[9:] if len(d[1]) >= 20], 6, 5)


if __name__ == '__main__':
    main()
