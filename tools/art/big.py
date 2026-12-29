#!/usr/bin/env python3
"""Paints the panel, the runners before a level, the end and the loading screen.

The ramp of a pixel is that of the original's colour in its cell. Single dots become even tones."""
import os

from canvas import CLEAR, ROOT, index as I, inside, save
from orig import MEM
from palette import rgb8
from PIL import Image
from shapes import plain

#        black   blue    red    magenta green   cyan     yellow  white
BY = ['grey', 'blue', 'red', 'pink', 'leaf', 'panel', 'gold', 'grey']


def screen_bits():
    return [[MEM[0x4000 | (y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | x >> 3] >> (7 - (x & 7)) & 1 for x in range(256)] for y in range(192)]


def cells(at, wide, rows, colours):
    """For each pixel its colour, those of its cell, and if the cell is bright."""
    bits = plain(at, wide, rows) if at != 0x4000 else screen_bits()
    out = []
    for y in range(rows):
        row = []
        for x in range(8 * wide):
            a = MEM[colours + (y >> 3) * wide + (x >> 3)]
            ink, paper = a & 7, a >> 3 & 7
            here = ink if bits[y][x] else paper
            row.append((here, ink, paper, a >> 6 & 1))
        out.append(row)
    return out


def tone(grid, x, y, zones):
    h, w = len(grid), len(grid[0])
    here, ink, paper, bright = grid[y][x]
    other = paper if here == ink else ink
    ramp = BY[here or other]
    for place, name in zones:
        if inside(place, x, y):
            ramp = name if not isinstance(name, dict) else name.get(here or other, ramp)
    if ramp == 'sky':                                   # even, and lighter to the bottom
        return I('night', 2 + (y >= 26) + (y >= 52) + (y >= 78)) if here else 0
    light = got = 0
    for j in (-1, 0, 1):
        for i in (-1, 0, 1):
            if 0 <= x + i < w and 0 <= y + j < h:
                weight = 3 if not (i or j) else 1
                got += weight
                light += weight * (grid[y + j][x + i][0] != 0)
    share = light / got
    if here and other and other != here:                # two colours in the cell, none is black
        share = 1
    if not here and share < 0.5:
        return I(ramp, 1) if share > 0.36 and ramp != 'grey' else 0
    s = 2 + 4 * share + (0 if bright else -1.2)
    up = grid[y - 1][x][0] if y else 0
    if here and not up:
        s += 1
    return I(ramp, round(min(7, s)))


def coloured(at, wide, rows, colours, zones=(), sharp=()):
    """`sharp` places keep each dot: letters."""
    g = cells(at, wide, rows, colours)

    def f(x, y):
        if any(inside(place, x, y) for place in sharp):
            here = g[y][x][0]
            return I(BY[here], (6 if here == 7 else 5) + (1 if y and not g[y - 1][x][0] else 0)) if here else 0
        return tone(g, x, y, zones)
    return [[f(x, y) for x in range(8 * wide)] for y in range(rows)]


def line_art(at, wide, rows, look, back=CLEAR):
    """The runners: lines on black. An area that lines close in is filled, with the ramp of the part
    that its middle is in. The areas that reach the left, the top or the right edge are outside."""
    bits = plain(at, wide, rows)
    w = 8 * wide
    area, fills = [[None] * w for _ in range(rows)], []
    stop = look.get('stop', ())
    for y0 in range(rows):
        for x0 in range(w):
            if bits[y0][x0] or area[y0][x0] is not None:
                continue
            todo, got, out = [(x0, y0)], [], False
            while todo:
                x, y = todo.pop()
                if not (0 <= x < w and y >= 0):
                    out = True
                    continue
                if y == rows or bits[y][x] or area[y][x] is not None or (x, y) in stop:
                    continue
                area[y][x] = len(fills)
                got.append((x, y))
                todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
            middle = (sum(x for x, _ in got) / max(1, len(got)), sum(y for _, y in got) / max(1, len(got)))
            ramp = look['all']
            for place, r, high in look['parts']:
                if inside(place, *middle):
                    ramp = (r, high)
            fills.append(None if out or (got and max(y for _, y in got) == rows - 1 and look.get('ground')) else ramp)

    def f(x, y):
        if bits[y][x] or (x, y) in stop:
            return I(look['line'], 0)
        ramp = fills[area[y][x]] if area[y][x] is not None else look['all']
        if ramp is None:
            return back
        over = bits[y - 1][x] if y else 0
        under = bits[y + 1][x] if y + 1 < rows else 0
        return I(ramp[0], ramp[1] + (1 if over else 0) - (1 if under and not over else 0))
    return [[f(x, y) for x in range(w)] for y in range(rows)]


SCRAPPY = [((32, 0, 71, 55), {6: 'fur'}), ((96, 32, 119, 55), {6: 'fur'})]


# The loading screen: Scooby is red there, his friends are yellow, and the sky is blue.
LOADING = [((0, 0, 255, 191), {1: 'sky'}), ((0, 16, 70, 100), {2: 'castle'}), ((0, 90, 70, 119), {2: 'purple'}), ((70, 64, 170, 191), {6: 'fur', 2: 'red'}),
           ((172, 40, 230, 141), {2: 'wood', 6: 'skin'}), ((184, 58, 202, 68), {6: 'wood'}), ((190, 112, 240, 144), {5: 'leaf'}),
           ((0, 116, 78, 191), {5: 'panel'})]


def main():
    out = os.path.join(ROOT, 'build', 'art')
    panel = coloured(0xF2AD, 32, 56, 0xF9AD, SCRAPPY, [(104, 0, 184, 12), (216, 1, 231, 53)])
    save('big/panel', panel)
    end = coloured(0xBDD1, 13, 88, 0xC249, [((0, 24, 31, 87), {2: 'fur', 6: 'fur'}), ((40, 0, 70, 34), {6: 'skin'}), ((60, 36, 72, 72), {6: 'skin'}),
                                            ((80, 32, 98, 62), {6: 'fur'}), ((42, 2, 62, 11), {6: 'fur'})])
    save('big/end1', end[:48])
    save('big/end2', end[48:])
    save('loading/screen', coloured(0x4000, 32, 192, 0x5800, LOADING, [(72, 0, 191, 38), (96, 38, 167, 71), (18, 130, 66, 176), (172, 150, 255, 191)]))
    done = [('panel', panel), ('end', end)]
    legs = [(27, 0, 52, 14), (27, 0, 47, 13), (24, 0, 44, 20), (27, 0, 48, 14)]     # Shaggy's, on the dog
    for n, at in enumerate((0xB7A9, 0xB8D9, 0xBA09, 0xBB39)):
        p = line_art(at, 8, 38, {'all': ('wood', 4), 'line': 'wood', 'ground': True, 'parts': [(legs[n], 'red', 3)]})
        save('chase/scooby%d' % (n + 1), p)
        done.append(('scooby%d' % (n + 1), p))
    for n, at in enumerate((0xBC69, 0xBD1D)):
        p = line_art(at, 5, 36, {'all': ('leaf', 4), 'line': 'wood', 'stop': [(17, 31), (17, 32)] if not n else (),
                                 'parts': [((6, 0, 27, 17), 'skin', 5), ((8, 0, 25, 7), 'wood', 4), ((18, 20, 39, 27), 'skin', 5)]})
        save('chase/shaggy%d' % (n + 1), p)
        done.append(('shaggy%d' % (n + 1), p))
    im = Image.new('RGB', (340 * 4, 150 * 4), (0, 60, 90))
    flat, x, y = rgb8(), 0, 0
    for name, p in done:
        if name == 'end':
            x, y = 0, 60
        if name == 'scooby1':
            x, y = 110, 60
        if name == 'scooby3':
            x, y = 110, 102
        if name == 'shaggy1':
            x, y = 250, 60
        for j, r in enumerate(p):
            for i, c in enumerate(r):
                if c != CLEAR:
                    im.paste(tuple(flat[3 * c:3 * c + 3]), ((x + i) * 4, (y + j) * 4, (x + i) * 4 + 4, (y + j) * 4 + 4))
        x += len(p[0]) + 4
    im.save(os.path.join(out, 'big.png'))


if __name__ == '__main__':
    main()
