"""Paints over the original's pixels. A picture is rows of palette indexes.

The original's pictures are light lines and areas (paper) on black (ink). A zone says which ramp a
part of a picture has; the steps come from where a pixel is and from its neighbours.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path[:0] = [HERE, os.path.join(ROOT, 'tools', 'map')]

from PIL import Image                                       # noqa: E402
from palette import CLEAR, index, rgb8                       # noqa: E402


def save(id, rows):
    im = Image.new('P', (len(rows[0]), len(rows)))
    im.putpalette(rgb8())
    im.putdata([p for r in rows for p in r])
    path = os.path.join(ROOT, 'art', id + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)


def inside(zone, x, y):
    """A zone's place: (x0, y0, x1, y1) with both ends in it, or a list of them."""
    if isinstance(zone, list):
        return any(inside(z, x, y) for z in zone)
    return zone[0] <= x <= zone[2] and zone[1] <= y <= zone[3]


class Zone:
    """paper: ramp of the light pixels, from step `low` at the bottom to `high` at the top.
    ink: ramp and step of the dark ones; fill: the step of ink with ink all around, a dark area."""

    def __init__(self, paper, high=6, low=4, ink=None, step=0, fill=None, place=None, rim=2):
        self.paper, self.high, self.low = paper, high, low
        self.ink, self.step, self.fill = ink or paper, step, fill
        self.place, self.rim = place, rim


def paint(rows, zones, clear_ink=False):
    """rows: None behind, 0 paper, 1 ink. The last zone that has a pixel paints it."""
    h, w = len(rows), len(rows[0])

    def at(x, y):
        return rows[y][x] if 0 <= x < w and 0 <= y < h else None
    out = []
    for y in range(h):
        row = []
        for x in range(w):
            p = at(x, y)
            if p is None:
                row.append(CLEAR)
                continue
            z = [z for z in zones if z.place is None or inside(z.place, x, y)][-1]
            around = [at(x + i, y + j) for j in (-1, 0, 1) for i in (-1, 0, 1) if i or j]
            if p:
                four = [at(x - 1, y), at(x + 1, y), at(x, y - 1), at(x, y + 1)]
                full = z.fill is not None and four.count(1) >= 3
                row.append(index(z.ink, z.fill if full else z.step))
            elif None in around:
                row.append(index(z.paper, z.rim))           # the light line around a picture
            else:
                step = z.high - (z.high - z.low) * y / max(1, h - 1)
                if at(x, y - 1) == 1 or at(x - 1, y) == 1:
                    step += 1
                if at(x, y + 1) == 1 or at(x + 1, y) == 1:
                    step -= 1
                row.append(index(z.paper, round(step)))
        out.append(row)
    return out


def sheet(path, pictures, columns, scale=6, back=(24, 24, 60)):
    """pictures: (name, rows of indexes, rows of the original)."""
    from PIL import ImageDraw
    w = max(len(p[1][0]) for p in pictures) * 2 + 3
    h = max(len(p[1]) for p in pictures) + 2
    im = Image.new('RGB', (columns * w * scale, (len(pictures) + columns - 1) // columns * (h * scale + 12)), back)
    draw, colours = ImageDraw.Draw(im), rgb8()
    for n, (name, rows, old) in enumerate(pictures):
        X, Y = n % columns * w * scale, n // columns * (h * scale + 12)
        draw.text((X, Y), name, fill=(255, 255, 255))
        for y, r in enumerate(rows):
            for x, p in enumerate(r):
                if p != CLEAR:
                    a, b = X + x * scale, Y + 12 + y * scale
                    draw.rectangle((a, b, a + scale - 1, b + scale - 1), fill=tuple(colours[3 * p:3 * p + 3]))
        for y, r in enumerate(old):
            for x, p in enumerate(r):
                if p is not None:
                    a, b = X + (x + len(r) + 1) * scale, Y + 12 + y * scale
                    draw.rectangle((a, b, a + scale - 1, b + scale - 1), fill=(0, 0, 0) if p else (255, 240, 120))
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)
