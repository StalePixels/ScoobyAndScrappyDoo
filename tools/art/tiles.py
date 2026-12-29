#!/usr/bin/env python3
"""Paints the 128 tiles of the levels: art/tiles. Views of the levels go to build/art/.

What is open sky or a dark hall behind a tile is transparent: the backdrop shows there.
Level 3 has the walls of level 1 in other colours: the game gives the ramp `castle` the colours of
the ramp `hall`.
"""
import os
import sys

from canvas import CLEAR, ROOT, index, save
from PIL import Image
from palette import NAMES, rgb8
from shapes import level_map, tile

I = index
N = range(16)


def grid(f):
    return [[f(x, y) for x in N] for y in N]


def outside(t):
    """The ink that joins the edge of the tile, side by side."""
    seen, todo = set(), [(x, y) for x in N for y in N if t[y][x] and (x in (0, 15) or y in (0, 15))]
    while todo:
        x, y = todo.pop()
        if (x, y) in seen or not (0 <= x < 16 and 0 <= y < 16) or not t[y][x]:
            continue
        seen.add((x, y))
        todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return seen


def lit(t, x, y, high, low):
    """The step of a light pixel: lighter at the top and under dark, darker over it."""
    s = high - (high - low) * y / 15
    if y == 0 or t[y - 1][x]:
        s += 1
    if y < 15 and t[y + 1][x]:
        s -= 1
    return round(s)


def solid(t, paper, high, low, ink, step, clear=()):
    return grid(lambda x, y: CLEAR if (x, y) in clear else I(ink, step) if t[y][x] else I(paper, lit(t, x, y, high, low)))


def thing(t, paper, high, low, ink=None, step=0):
    """A thing that stands free."""
    return solid(t, paper, high, low, ink or paper, step, outside(t))


def soft(t, ramp, low, high, limit=0.0, wrap=False, reach=1):
    """Areas of single dots become even tones: how many of the pixels around are light."""
    def f(x, y):
        got = all_ = 0
        for j in range(-reach, reach + 1):
            for i in range(-reach, reach + 1):
                a, b = x + i, y + j
                if wrap:
                    a, b = a & 15, b & 15
                if 0 <= a < 16 and 0 <= b < 16:
                    weight = 2 if not (i or j) else 1
                    all_ += weight
                    got += weight * (not t[b][a])
        share = got / all_
        if share <= limit:
            return CLEAR
        return I(ramp, round(low + (high - low) * share))
    return grid(f)


# --- walls behind everything ------------------------------------------------

def bricks(x, y, ramp, wide, tall, shift=0, base=2, tones=True):
    """One brick is `wide` x `tall`, the next row is half a brick further."""
    row = (y + shift) // tall % 2
    bx, by = (x + row * wide // 2) % wide, (y + shift) % tall
    if by == tall - 1 or bx == wide - 1:
        return I(ramp, base - 1)
    if by == 0 or bx == 0:
        return I(ramp, base + 1)
    # some bricks are another tone, the same in each tile
    return I(ramp, base + (1 if tones and ((x + row * wide // 2) // wide * 5 + (y + shift) // tall * 3) % 7 == 1 else 0))


def wall1(x, y):
    return bricks(x, y, 'castle', 8, 4, 0)


def wall3(x, y):
    return bricks(x, y, 'castle', 16, 8, 7)


def wall_even(x, y):
    """Around windows, in levels 1 and 3."""
    return bricks(x, y, 'castle', 16, 8, 7, 2, False)


def wall4(x, y):
    return bricks(x, y, 'cave', 16, 8, 0, 3)


ARCH = [16, 13, 10, 8, 7, 7, 6, 6, 5, 5, 5, 5, 5, 5, 5, 5]      # tile 0x17: where the frame starts


def frame(x, y, light):
    return I('stone', (4 if light else 2) - (y & 3 == 3))


def arch(t, flip):
    def f(x, y):
        a = 15 - x if flip else x
        if a < ARCH[y]:
            return wall_even(x, y)
        if a < ARCH[y] + 3:
            return frame(x, y, not t[y][x])
        return CLEAR if t[y][x] else I('steel', 3)
    return grid(f)


def jamb(t, flip, sill):
    def f(x, y):
        a = 15 - x if flip else x
        if sill and y >= 10:
            return frame(x, 0, y == 10) if y < 12 and a >= 4 else wall_even(x, y)
        if a < 5:
            return wall_even(x, y)
        if a < 8:
            return frame(x, y, not t[y][x])
        return CLEAR
    return grid(f)


def edge4(t, left):
    """The end of the wall of level 4, broken."""
    def f(x, y):
        end = 8 + (y >> 3 & 1) * 2
        a = x if left else 15 - x
        if a < end:
            return CLEAR
        return I('cave', 5) if a == end else wall4(x, y)
    return grid(f)


def on_wall(picture, wall):
    return grid(lambda x, y: wall(x, y) if picture[y][x] == CLEAR else picture[y][x])


# --- the list ---------------------------------------------------------------

def stone_block(t):
    return solid(t, 'stone', 6, 4, 'stone', 1)


def grass(t):
    """Level 2: grass on earth."""
    def f(x, y):
        if y < 6:
            return I('leaf', lit(t, x, y, 6, 3)) if not t[y][x] else I('leaf', 1)
        return I('wood', lit(t, x, y, 5, 3)) if not t[y][x] else I('bark', 1)
    return grid(f)


def moss(t):
    """Level 4: moss that hangs from rock."""
    out = outside(t)

    def f(x, y):
        if (x, y) in out and y > 5:
            return CLEAR
        if y < 9:
            return I('ghoul', lit(t, x, y, 5, 3)) if not t[y][x] else I('moss', 2)
        return I('moss', lit(t, x, y, 7, 5)) if not t[y][x] else I('moss', 1)
    return grid(f)


def flame(t):
    """A fire: white in the middle, red outside."""
    return grid(lambda x, y: CLEAR if t[y][x] or y == 0 or x in (0, 15) else I('lava', 7 - abs(x - 7) * 0.6 - max(0, 9 - y) * 0.4))


def rings(t):
    return thing(t, 'wood', 6, 4, 'wood', 1)


def stairs(t, right):
    def f(x, y):
        a = x if right else 15 - x
        if a + y > 15 + 1:
            return CLEAR if t[y][x] else I('stone', 3)
        return I('stone', lit(t, x, y, 7, 5)) if not t[y][x] else I('stone', 2)
    return grid(f)


def under_stairs(t):
    return grid(lambda x, y: I('stone', 3) if not t[y][x] else I('stone', 0))


def panel_of_door(t):
    def f(x, y):
        if not t[y][x]:
            return I('wood', lit(t, x, y, 5, 5))
        return I('wood', 1)
    return grid(f)


def door_picture(t):
    """The door's window: somebody looks out."""
    return grid(lambda x, y: I('gold', lit(t, x, y, 6, 5)) if not t[y][x] else I('wood', 1))


def niche(t):
    """A round niche with a torch, 2 x 2 tiles."""
    def f(x, y):
        return I('gold', lit(t, x, y, 6, 5)) if not t[y][x] else I('orange', 1)
    return f


def paint(n):
    t = tile(n)
    if n == 0:
        return grid(lambda x, y: CLEAR)
    if n in (1, 2, 3):
        return grass(t)
    if n in (4, 5, 6):
        return soft(t, 'night', 2, 6, 0.12)
    if n in (7, 8):
        return grid(lambda x, y: I('gold', 7 - (y > 12) - (x + y * 3) % 11 // 10) if not t[y][x] else CLEAR)
    if n == 9:
        return grid(wall1)
    if n in (0x0A, 0x0B, 0x12):
        return solid(t, 'stone', 6, 5, 'stone', 1, outside(t) if n == 0x0B or n == 0x12 else ())
    if n == 0x0C:
        return grid(wall3)
    if n == 0x0D:
        return thing(t, 'leaf', 6, 4, 'leaf', 1)
    if n == 0x0E:
        return grid(lambda x, y: CLEAR if t[y][x] else I('pink', 6 - (y > 4)) if y < 7 else I('leaf', 5))
    if n in (0x0F, 0x19):
        return solid(t, 'stone', 5, 5, 'stone', 1)
    if n == 0x11:
        return thing(t, 'red', 6, 4, 'red', 1)
    if n == 0x13:
        return grid(lambda x, y: CLEAR if t[y][x] else I('ghoul', 6 - (y - 10) * 0.6))
    if n in (0x14, 0x15):
        return soft(t, 'moss', 2, 6, 0.12)
    if n == 0x17:
        return arch(t, False)
    if n == 0x1A:
        return arch(t, True)
    if n == 0x18:
        return grid(lambda x, y: I('lava', 6) if not t[y][x] else CLEAR)
    if n in (0x1B, 0x1C):
        return jamb(t, n == 0x1C, True)
    if n in (0x1D, 0x20):
        return jamb(t, n == 0x20, False)
    if n == 0x1E:
        return thing(t, 'skin', 7, 5, 'grey', 0)
    if n in (0x1F, 0x3F, 0x40):
        return rings(t)
    if n == 0x21:
        return grid(lambda x, y: frame(x, y, not t[y][x]) if y < 4 else CLEAR if t[y][x] else I('steel', 3))
    if n in (0x22, 0x23):
        return thing(t, 'wood', 7, 5, 'wood', 0)
    if n == 0x24:
        return solid(t, 'steel', 5, 3, 'steel', 1)
    if n == 0x25:
        return thing(t, 'bark', 7, 5)
    if n == 0x26:
        return thing(t, 'steel', 6, 4, 'steel', 1)
    if n in (0x27, 0x28):
        return soft(t, 'bark', 1, 5, 0.0, True) if n == 0x28 else soft(t, 'bark', 1, 5, 0.1)
    if n in (0x29, 0x2A, 0x2B, 0x2C, 0x3A, 0x3B, 0x3C, 0x5C, 0x5D):
        return soft(t, 'moss', 0, 8, 0.1, reach=2)
    if n in (0x2D, 0x2E, 0x3D, 0x31):
        return grid(lambda x, y: CLEAR if t[y][x] else I('bark', 6))
    if n in (0x2F, 0x30):
        half = 0 if n == 0x2F else 8            # a round column, two tiles wide
        round_ = [2, 3, 3, 4, 4, 5, 6, 6, 6, 5, 5, 4, 4, 3, 3, 2]
        return grid(lambda x, y: I('hall', round_[x // 2 + half] - (y & 7 == 7) - (y & 7 == 6)))
    if n in (0x36, 0x37, 0x38, 0x39):
        return door_picture(t)
    if n in (0x45, 0x46, 0x47, 0x48):
        f = niche(t)
        def g(x, y):
            X, Y = x + (n in (0x46, 0x48)) * 16 - 15.5, y + (n in (0x47, 0x48)) * 16 - 15.5
            far = (X * X + Y * Y) ** 0.5
            if far > 15.6:
                return wall4(x, y)
            if far < 9 and not t[y][x] and Y < 3:
                return I('lava', 7 - far * 0.4)
            if t[y][x]:
                return I('wood', 1)
            return I('gold', 6 - far * 0.16)
        return grid(g)
    if n == 0x49:
        return on_wall(flame(t), wall3)
    if n == 0x4B:
        return on_wall(grid(lambda x, y: CLEAR if t[y][x] or y == 0 or (y == 8 and x != 7) else I('steel', 5 - y // 3)), wall3)
    if n in (0x42, 0x43, 0x44):
        return solid(t, 'stone', 6, 5, 'stone', 1, outside(t) if n != 0x43 else ())
    if n in (0x4A, 0x4C):
        return grid(lambda x, y: CLEAR if t[y][x] and (x < 1 or x > 13) else I('ice', 6 - (x & 1)) if not t[y][x] else I('ice', 2))
    if n == 0x62:
        return grid(lambda x, y: I('ice', [1, 3, 4, 5, 5, 6, 6, 5, 4, 3, 3, 2, 2, 1, 1, 1][y]) if 1 <= y < 14 else CLEAR)
    if n in (0x4D, 0x4E, 0x4F):
        return stone_block(t)
    if n in (0x50, 0x51, 0x52):
        return solid(t, 'wood', 5, 5, 'bark', 2)
    if n in (0x53, 0x6C, 0x6D):
        return moss(t)
    if n == 0x54:
        return grid(wall4)
    if n in (0x55, 0x56, 0x57, 0x58, 0x5A):
        return panel_of_door(t)
    if n in (0x5E, 0x5F):
        return grid(lambda x, y: I('night', 5) if not t[y][x] and y < 15 else CLEAR)
    if n in (0x60, 0x61):
        return edge4(t, n == 0x60)
    if n in (0x63, 0x71):
        return thing(t, 'grey', 5, 4)
    if n in (0x64, 0x65):
        return thing(t, 'skin', 7, 5, 'wood', 0)
    if n in (0x66, 0x67, 0x68, 0x6E, 0x70, 0x72, 0x73, 0x6F):
        return grid(lambda x, y: I('cave', 6 - (x & 1)) if not t[y][x] else CLEAR)
    if n in (0x69, 0x6A, 0x6B):
        rope = grid(lambda x, y: I('steel', 6 - (y & 1)) if not t[y][x] and 5 < x < 10 else I('steel', 5 - (y > 11)) if not t[y][x] and (n == 0x69 and y < 7 or n == 0x6B and 7 < y < 15) else CLEAR)
        return on_wall(rope, wall4)
    if n in (0x74, 0x77, 0x7E, 0x7F):
        return stairs(t, n in (0x74, 0x7E))
    if n in (0x75, 0x76, 0x78):
        return under_stairs(t)
    if n == 0x79:
        return solid(t, 'orange', 6, 4, 'red', 1)
    if n == 0x34:
        return grid(lambda x, y: CLEAR if t[y][x] else I('grey', 5) if x in (7, 8) else I('night', 5))
    if n in (0x7A, 0x7B, 0x7C, 0x7D):
        return grid(lambda x, y: I('grey', 5) if not t[y][x] else CLEAR)
    return thing(t, 'stone', 6, 4)


# The tile behind a tile that stands free: that of the wall beside it. src/view/tiles.c has the same.
WALLS = {0x09: 0x09, 0x0C: 0x0C, 0x2F: 0x0C, 0x30: 0x0C, 0x49: 0x0C, 0x4B: 0x0C, 0x54: 0x54, 0x69: 0x54, 0x6A: 0x54, 0x6B: 0x54, 0x27: 0x28, 0x28: 0x28}
FREE = [0x0B, 0x0D, 0x0E, 0x11, 0x12, 0x1E, 0x1F, 0x22, 0x23, 0x25, 0x26, 0x3F, 0x40, 0x42, 0x44, 0x53, 0x5C, 0x5D, 0x63, 0x64, 0x65, 0x6C, 0x6D,
        0x74, 0x77, 0x7E, 0x7F]


def behind(rows, x, y):
    if rows[y][x] not in FREE:
        return 0
    for a, b in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
        if 0 <= a < 256 and 0 <= b < 8 and rows[b][a] in WALLS:
            return WALLS[rows[b][a]]
    return 0


def view(path, n, tiles, scale=2):
    """The level in 4 parts, on a dark blue that stands for the backdrop."""
    colours = rgb8()
    if n == 2:
        a, b = NAMES['castle'] * 24, NAMES['hall'] * 24
        colours[a:a + 24] = colours[b:b + 24]
    flat = [colours[3 * i:3 * i + 3] for i in range(256)]
    flat[CLEAR] = [0, 0, 36]
    rows = level_map(n)[0]
    im = Image.new('RGB', (1024, 4 * 136), (90, 0, 0))
    px = im.load()
    for y in range(128):
        for x in range(4096):
            c = tiles[rows[y >> 4][x >> 4]][y & 15][x & 15]
            if c == CLEAR:
                c = tiles[behind(rows, x >> 4, y >> 4)][y & 15][x & 15]
            px[x & 1023, (x >> 10) * 136 + y] = tuple(flat[c])
    im.resize((1024 * scale, 544 * scale), 0).save(path)


def main():
    tiles = [paint(n) for n in range(128)]
    for n, t in enumerate(tiles):
        save('tiles/t%02x' % n, t)
    out = os.path.join(ROOT, 'build', 'art')
    os.makedirs(out, exist_ok=True)
    for n in range(4):
        view(os.path.join(out, 'level%d.png' % (n + 1)), n, tiles)


if __name__ == '__main__':
    main()
