#!/usr/bin/env python3
"""Draws what is far behind the levels, for the tilemap: data/backdrop1.bin to 3.

All of it is drawn here from nothing. A backdrop is 320 pixels wide and goes round. Each file
has 40 x 18 tile numbers, 16 colours of 2 bytes, and TILES tiles of 32 bytes, 4 bits a pixel.
"""
import os
import random

from canvas import ROOT
from PIL import Image

W, H, TILES = 320, 144, 200


def curve(seed, low, high, waves):
    """A line of hills that joins with itself."""
    import math
    r = random.Random(seed)
    parts = [(n, r.random() * 6.28, r.random() + 0.3) for n in waves]
    total = sum(p[2] for p in parts)
    return [low + (high - low) * (0.5 + 0.5 * sum(a * math.sin(6.28318 * n * x / W + s) for n, s, a in parts) / total) for x in range(W)]


def sky(im, bands):
    for y in range(H):
        c = max(i for i, top in enumerate(bands) if y >= top)
        for x in range(W):
            im[y][x] = c


def stars(im, seed, n, low, colour):
    r = random.Random(seed)
    for _ in range(n):
        im[r.randrange(4, low)][r.randrange(W)] = colour


def fill_under(im, line, colour, edge=None):
    for x in range(W):
        top = int(line[x])
        for y in range(max(0, top), H):
            im[y][x] = edge if edge is not None and y < top + 1 else colour


def tower(im, x, top, wide, colour, light):
    for y in range(top, H):
        for a in range(wide):
            im[y][(x + a) % W] = colour
    for a in range(0, wide, 4):
        for b in (0, 1):
            for y in (top - 2, top - 1):
                im[y][(x + a + b) % W] = colour
    for y in range(top + 6, top + 30, 12):
        for b in (0, 1):
            for j in range(3):
                im[y + j][(x + wide // 2 - 1 + b) % W] = light


def night():
    """Hills and a castle far away, under the stars."""
    im = [[0] * W for _ in range(H)]
    sky(im, [0, 36, 60, 80, 98])
    stars(im, 5, 46, 74, 10)
    stars(im, 9, 12, 60, 11)
    fill_under(im, curve(3, 84, 112, (2, 3, 5)), 6, 5)
    for x, top, wide in ((196, 74, 14), (212, 62, 18), (232, 80, 24), (258, 68, 12)):
        tower(im, x, top, wide, 7, 9)
    fill_under(im, curve(8, 104, 128, (1, 4, 7)), 7)
    return im, ['001', '002', '012', '013', '113', '123', '012', '001', '000', '430', '335', '557', '000', '000', '000', '000']


def forest():
    """Trunks in mist."""
    im = [[0] * W for _ in range(H)]
    sky(im, [0, 28, 52, 76, 100])
    stars(im, 4, 20, 40, 10)
    r = random.Random(21)
    for far, colour, places, wide in ((0, 5, (0, 3, 6, 8, 13, 15, 18, 21, 25, 27, 30, 34, 37), (4, 6)),
                                      (1, 6, (1, 5, 11, 16, 23, 28, 32, 38), (8, 13))):
        for k in places:                    # on the grid of the tiles, so that a trunk repeats
            x, w = 8 * k + 1, r.randint(*wide)
            for y in range(H):
                flare = max(0, y - 116) // 8 if far else 0
                for a in range(-flare, w + flare):
                    im[y][(x + a) % W] = colour
        top = curve(31 + far, 10 + 6 * far, 22 + 8 * far, (5, 9) if far else (4, 7))
        for x in range(W):
            for y in range(int(top[x & ~1])):
                im[y][x] = colour
    fill_under(im, curve(12, 116, 128, (3, 5, 11)), 7)
    return im, ['012', '012', '012', '013', '113', '011', '001', '000', '000', '430', '234', '445', '000', '000', '000', '000']


def cave():
    """Rock, with hollows."""
    im = [[1] * W for _ in range(H)]
    r = random.Random(77)
    for k in range(9):
        cx, cy, a, b = r.randrange(W), r.randrange(H), r.randint(20, 44), r.randint(8, 16)
        for y in range(H):
            for x in range(-W, 2 * W):
                d = ((x - cx) / a) ** 2 + ((y - cy) / b) ** 2
                if d < 1:
                    im[y][x % W] = 0 if d < 0.75 else (2 if y > cy else 1)
    top, low = curve(41, 8, 24, (4, 9)), curve(43, 118, 132, (3, 8))
    for x in range(W):
        for y in range(H):
            if y < top[x]:
                im[y][x] = 3 if y < top[x] - 2 else 4
            if y >= low[x]:
                im[y][x] = 4 if y < low[x] + 1 else 3
    return im, ['000', '001', '011', '010', '012', '000', '000', '000', '000', '000', '000', '000', '000', '000', '000', '000']


def pack(im, colours):
    seen, numbers = {}, []
    for ty in range(18):
        for tx in range(40):
            t = bytes(im[ty * 8 + y][tx * 8 + x] << 4 | im[ty * 8 + y][tx * 8 + x + 1] for y in range(8) for x in range(0, 8, 2))
            numbers.append(seen.setdefault(t, len(seen)))
    if len(seen) > TILES:
        raise SystemExit('%d tiles are too many' % len(seen))
    pal = b''
    for c in colours:
        a, b, d = (int(v) for v in c)
        pal += bytes([a << 5 | b << 2 | d >> 1, d & 1])
    print(len(seen), 'tiles')
    return (bytes(numbers) + pal + b''.join(seen)).ljust(720 + 32 + 32 * TILES, b'\0')


def main():
    out = os.path.join(ROOT, 'build', 'art')
    os.makedirs(out, exist_ok=True)
    os.makedirs(os.path.join(ROOT, 'data'), exist_ok=True)
    sheet = Image.new('RGB', (W, 3 * (H + 4)))
    for n, make in enumerate((night, forest, cave)):
        im, colours = make()
        with open(os.path.join(ROOT, 'data', 'backdrop%d.bin' % (n + 1)), 'wb') as f:
            f.write(pack(im, colours))
        for y in range(H):
            for x in range(W):
                sheet.putpixel((x, n * (H + 4) + y), tuple(int(v) * 255 // 7 for v in colours[im[y][x]]))
    sheet.resize((3 * W, 9 * (H + 4)), 0).save(os.path.join(out, 'backdrops.png'))


if __name__ == '__main__':
    main()
