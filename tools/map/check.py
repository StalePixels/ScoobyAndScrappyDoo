#!/usr/bin/env python3
"""Decodes every item of map.json from the player's file and writes the result to build/map/items/.

Stops when an item is not in the file or a pointer leads to something that is not an item. Then it
lists the bytes of the file that are in no item, or in two.
"""
import json
import os
import sys

import orig
from orig import MEM, OUT, TAPE, colour, png, screen_rows
from shapes import LEVELS, level_map, list_end, plain, sprite, text_parts, tile

ITEMS = json.load(open(os.path.join(orig.ROOT, 'tools', 'map', 'map.json')))
BY_ADDRESS = {}
BLACK, PAPER, BEHIND = (0, 0, 0), (255, 255, 0), (90, 90, 160)


def fail(text):
    sys.exit('check: ' + text)


def word(at):
    return MEM[at] | MEM[at + 1] << 8


def need(at, kind, who):
    if at not in BY_ADDRESS or BY_ADDRESS[at]['kind'] != kind:
        fail('%s points to %04x, which is no %s' % (who, at, kind))


def script(at, first, end):
    """Follows a script from its start and returns the addresses it uses."""
    seen, todo = set(), [at]
    while todo:
        at = todo.pop()
        while at not in seen:
            if not first <= at < end:
                fail('a script leaves its table at %04x' % at)
            seen.add(at)
            code = MEM[at]
            if code == 0x80:
                break
            if code == 0x20:
                at = at + 1 - MEM[at + 1]
            elif code == 0x30:
                todo.append(at + 2 - MEM[at + 2])
                at += 3
            elif code == 0x50:
                need(word(at + 1), 'bytes', 'the script at %04x' % at) if word(at + 1) == 0x8540 else looks(word(at + 1))
                at += 4
            else:
                at += {0x10: 3, 0x40: 2}.get(code, 1)
    return seen


def looks(at):
    if at & 7 or not 0x8540 <= at < 0x8630:
        fail('%04x is no look' % at)
    for n in range(4):
        need(word(at + 2 * n), 'sprite', 'the look %04x' % at)


def main():
    out = os.path.join(OUT, 'items')
    os.makedirs(out, exist_ok=True)
    used = bytearray(len(TAPE))
    texts = open(os.path.join(out, 'texts.txt'), 'w')
    for i in ITEMS:
        for p in i['pieces']:
            if p['offset'] + p['length'] > len(TAPE):
                fail(i['id'] + ' is not in the file')
            for n in range(p['offset'], p['offset'] + p['length']):
                used[n] += 1
        if 'address' in i:
            at = int(i['address'], 16)
            if orig.SRC[at] != i['pieces'][0]['offset']:
                fail('%s: the address and the place do not agree' % i['id'])
            BY_ADDRESS[at] = i
    pictures = {}
    for i in ITEMS:
        at, name = int(i.get('address', '0'), 16), i['id'].replace('/', '_')
        if i['kind'] == 'screen':
            png(os.path.join(out, name + '.png'), screen_rows(MEM[at:at + 6912]), 2)
        elif i['kind'] in ('bitmap', 'font', 'sprite'):
            rows = sprite(at, i['height']) if i['kind'] == 'sprite' else plain(at, i['width_bytes'], i['height'] * i.get('count', 1))
            pictures[at] = rows
            dark = i.get('ink') == 'black'
            png(os.path.join(out, name + '.png'), [[BEHIND if p is None else BLACK if bool(p) == dark else PAPER for p in r] for r in rows], 4)
        elif i['kind'] == 'text':
            for column, row, codes, text in text_parts(at):
                texts.write('%s %d,%d %s %r\n' % (i['id'], column, row, codes.hex(), text.decode('latin-1')))
    texts.close()
    # The copies that are moved by 4 pixels have the same picture.
    for i in ITEMS:
        if i['id'].endswith('_moved'):
            first = next(j for j in ITEMS if j['id'] == i['id'][:-6])
            a, b = pictures[int(first['address'], 16)], pictures[int(i['address'], 16)]
            if [[None] * 4 + r[:20] for r in a] != b:
                fail(i['id'] + ' is another picture')
    # Pointers.
    types = {MEM[t + 5] << 8 | MEM[t + 4] for t in range(0x8F89, 0x9049, 8)}
    for look in sorted(types):
        looks(look)
    seen, starts = set(), [word(0x5FB1 + 2 * n) for n in range(17)] + [0x8679]
    for s in starts:
        seen |= script(s, 0x8640, 0x8765)
    for n in range(4):
        need(LEVELS[n][0], 'things', 'level %d' % n)
        need(LEVELS[n][1], 'map', 'level %d' % n)
        rows, end, size = level_map(n)
        if size != 2048:
            fail('the map of level %d has %d tiles' % (n, size))
        at, last = LEVELS[n][0], 0
        while MEM[at] != 255:
            if MEM[at] < last or MEM[at + 3] & 7 or MEM[at + 3] > 0xB8 or MEM[at + 4] & 1 or MEM[at + 4] > 0x20:
                fail('a thing at %04x' % at)
            last, at = MEM[at], at + 5
        ink = {t: tile(t) for t in {t for r in rows for t in r}}
        for part in range(4):
            png(os.path.join(out, 'level%d_%d.png' % (n + 1, part + 1)),
                [[colour(LEVELS[n][2], ink[rows[y >> 4][64 * part + (x >> 4)]][y & 15][x & 15]) for x in range(1024)] for y in range(128)])
    at, spare = 0, 0
    while at < len(used):
        if used[at] == 1:
            at += 1
            continue
        end = at
        while end < len(used) and used[end] == used[at]:
            end += 1
        print('%s: %d to %d, address %04x' % ('in no item' if not used[at] else 'in two items', at, end - 1, at - 110 + 0x4000))
        spare += 1
        at = end
    print('%d items, %d ranges to look at' % (len(ITEMS), spare))
    return 1 if spare else 0


if __name__ == '__main__':
    sys.exit(main())
