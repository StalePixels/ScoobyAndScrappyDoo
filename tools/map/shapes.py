#!/usr/bin/env python3
"""The original's pictures and maps as rows of pixels, read through orig.py."""
from orig import MEM

LEVELS = [(MEM[0x5BC6 + 5 * n] | MEM[0x5BC7 + 5 * n] << 8, MEM[0x5BC8 + 5 * n] | MEM[0x5BC9 + 5 * n] << 8,
           MEM[0x5BCA + 5 * n]) for n in range(4)]        # things, map, attribute


def tile(n):
    """16x16: 1 is a set bit, which is black in the game."""
    at = 0x6000 + 32 * n
    return [[MEM[at + 2 * y + (x >> 3)] >> (7 - (x & 7)) & 1 for x in range(16)] for y in range(16)]


def sprite(at, height):
    """24 wide: 0 is black, 1 is paper, None shows what is behind. Every second row is stored from right to left."""
    rows = []
    for y in range(height):
        row = []
        for x in range(24):
            c = x >> 3 if not y & 1 else 2 - (x >> 3)
            mask, bits = MEM[at + 6 * y + 2 * c], MEM[at + 6 * y + 2 * c + 1]
            m, b = mask >> (7 - (x & 7)) & 1, bits >> (7 - (x & 7)) & 1
            row.append(None if m and not b else b)
        rows.append(row)
    return rows


def plain(at, wide, height):
    return [[MEM[at + wide * y + (x >> 3)] >> (7 - (x & 7)) & 1 for x in range(8 * wide)] for y in range(height)]


def level_map(n):
    """8 rows of 256 tiles, and the address after the last code."""
    at, out = LEVELS[n][1], []
    while len(out) < 2048:
        code = MEM[at]
        at += 1
        if code == 0 or code & 128:
            out += [code & 127] * (MEM[at] or 256)
            at += 1
        else:
            out.append(code)
    return [out[256 * y:256 * y + 256] for y in range(8)], at, len(out)


def list_end(at):
    """After the 0xFF of a list of things."""
    while MEM[at] != 255:
        at += 5
    return at + 1


def text_end(at):
    """After the last character of a text, the one with bit 7."""
    while True:
        code = MEM[at]
        at += {0: 3, 1: 2, 2: 3, 4: 3}.get(code, 1)
        if code & 128:
            return at


def text_parts(at):
    """(column, row, codes, characters) of a text."""
    out, end, now = [], text_end(at), None
    while at < end:
        code = MEM[at]
        n = {0: 3, 1: 2, 2: 3, 4: 3}.get(code, 1)
        if code == 0:
            now = [MEM[at + 1], MEM[at + 2], b'', b'']
            out.append(now)
        elif code < 5:
            now[2] += MEM[at:at + n]
        else:
            now[3] += bytes([code & 127])
        at += n
    return out
