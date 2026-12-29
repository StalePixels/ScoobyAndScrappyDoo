#!/usr/bin/env python3
"""Writes tools/map/map.json and gfx/pictures.json: what is where in the original.

The addresses come from the code that uses a thing (docs/map.md). map.json has the place in the
file of each item, from orig.py, and gfx/pictures.json has the pictures for the build.
"""
import json
import os

from orig import ROOT, SRC

FIRST = 0x4000          # the region has all the memory from here on
END = 0xFA8D

# The 24-pixel pictures: name, address, rows. The copy of each, moved 4 pixels to the right, is an
# item too, with "_moved" after its name.
SPRITES = [
    ('hero/run1', 0x9049, 24, 0), ('hero/run2', 0x90D9, 24, 0), ('hero/run3', 0x9169, 24, 0), ('hero/run4', 0x91F9, 24, 0),
    ('hero/punch', 0x9289, 24, 0), ('hero/big_punch', 0x9319, 24, 0), ('hero/carpet', 0x93A9, 24, 0),
    ('hero/carpet_hit', 0x9439, 24, 0), ('hero/caught', 0x94C9, 24, 0),
    ('things/plank', 0x9559, 6, 0x957D), ('things/snack', 0x95A1, 16, 0x9601), ('things/sack', 0x9661, 16, 0x96C1),
    ('things/burger', 0x9721, 12, 0x9769), ('things/reaper1', 0x97B1, 32, 0x9931), ('things/reaper2', 0x99F1, 32, 0x9871),
    ('things/zombie1', 0x9AB1, 32, 0x9C31), ('things/zombie2', 0x9CF1, 32, 0x9B71), ('things/spook1', 0x9DB1, 16, 0x9E71),
    ('things/spook2', 0x9ED1, 16, 0x9E11), ('things/bat1', 0x9F31, 16, 0x9FF1), ('things/bat2', 0xA051, 16, 0x9F91),
    ('things/pumpkin1', 0xA0B1, 16, 0xA171), ('things/pumpkin2', 0xA1D1, 16, 0xA111), ('things/spider1', 0xA231, 8, 0xA291),
    ('things/spider2', 0xA2C1, 8, 0xA261), ('things/snail', 0xA2F1, 16, 0xA351), ('things/fish_up1', 0xA3B1, 16, 0xA471),
    ('things/fish_up2', 0xA4D1, 16, 0xA411), ('things/fish_down1', 0xA531, 16, 0xA5F1), ('things/fish_down2', 0xA651, 16, 0xA591),
    ('things/blade', 0xA6B1, 16, 0xA711), ('things/mushroom1', 0xA771, 16, 0xA831), ('things/mushroom2', 0xA891, 16, 0xA7D1),
    ('things/cat1', 0xA8F1, 16, 0xA9B1), ('things/cat2', 0xAA11, 16, 0xA951), ('things/plant1', 0xAA71, 14, 0xAB19),
    ('things/plant2', 0xAB6D, 14, 0xAAC5), ('things/head1', 0xABC1, 16, 0xAC81), ('things/head2', 0xACE1, 16, 0xAC21),
    ('things/beetle1', 0xAD41, 16, 0xAE01), ('things/beetle2', 0xAE61, 16, 0xADA1), ('things/points250', 0xAEC1, 12, 0xAF09),
    ('things/points500', 0xAF51, 12, 0xAF99), ('things/ledge', 0xAFE1, 6, 0xB005), ('things/trunk', 0xB029, 32, 0xB0E9),
    ('things/barrel1', 0xB1A9, 16, 0xB269), ('things/barrel2', 0xB2C9, 16, 0xB209), ('things/drip1', 0xB329, 16, 0xB3E9),
    ('things/drip2', 0xB449, 16, 0xB389), ('things/drop', 0xB4A9, 16, 0xB509), ('things/splash', 0xB569, 16, 0xB5C9),
    ('things/pillar', 0xB629, 32, 0xB6E9),
]
# Plain pictures: name, address, bytes in a row, rows, and the attributes after them.
PLAIN = [
    ('big/panel', 0xF2AD, 32, 56, 0xF9AD), ('big/end', 0xBDD1, 13, 88, 0xC249),
    ('chase/scooby1', 0xB7A9, 8, 38, 0), ('chase/scooby2', 0xB8D9, 8, 38, 0), ('chase/scooby3', 0xBA09, 8, 38, 0),
    ('chase/scooby4', 0xBB39, 8, 38, 0), ('chase/shaggy1', 0xBC69, 5, 36, 0), ('chase/shaggy2', 0xBD1D, 5, 36, 0),
]
TABLES = [      # id, address, length, what it is
    ('table/tile_bits', 0x5B00, 0x80, 'one byte for each tile'), ('table/plotters', 0x5B80, 16, 'pointers to the plotters'),
    ('table/state', 0x5B90, 0x24, 'score, level, keys: the game writes here'), ('table/unused1', 0x5BB4, 2, 'no code reads it'),
    ('table/bar', 0x5BB6, 16, 'attribute address and colour of each part of the strength bar'),
    ('table/levels', 0x5BC6, 20, 'things, map and attribute of each level'), ('table/noises', 0x5BDA, 8, 'pointers to the four sounds'),
    ('table/unused2', 0x5BE2, 0x12, 'no code reads it'), ('table/hero_jump', 0x5BF4, 12, 'lines of a jump, pass by pass'),
    ('table/store', 0x5C00, 0x380, 'the store of moved tiles, and the things: the game writes here'),
    ('table/glove', 0x5F80, 13, 'the glove'), ('table/hero_start', 0x5F8D, 12, 'the first bytes of the hero'),
    ('table/chase_start', 0x5F99, 24, 'the first bytes of the ghost before a level'), ('table/scripts', 0x5FB1, 34, 'pointers to the scripts'),
    ('table/unused3', 0x5FD3, 0x24, 'zeros'), ('table/walker_jump', 0x5FF7, 9, 'lines of a jump of a walker'),
    ('table/moved_tiles', 0x7000, 0xC00, 'room for moved tiles'), ('table/map_room', 0x7C00, 0x800, 'room for the map of a level'),
    ('table/mirror', 0x8400, 0x100, 'each byte with its bits from right to left'),
    ('table/looks', 0x8540, 0xF0, 'pointers to pictures, four for each look'), ('table/chase_looks', 0x8630, 16, 'pointers for the scene before a level'),
    ('table/script_code', 0x8640, 0x125, 'the scripts'), ('table/types', 0x8F89, 0xC0, 'eight bytes for each kind of thing'),
    ('table/key_names', 0xF000, 0x2D, 'the characters of the keys'), ('table/controls', 0xF02D, 24, 'three sets of keys'),
    ('table/zeros1', 0xED6E, 0x92, 'the stack'), ('table/vector', 0xEE00, 0x101, 'the interrupt vector'),
    ('table/zeros2', 0xEF01, 0xEE, 'zeros'), ('table/zeros3', 0xEFF2, 0x0E, 'zeros'),
]
TEXTS = [('text/over', 0xD86B), ('text/complete', 0xD87D), ('text/won', 0xD894), ('text/frame', 0xD8CA),
         ('text/menu', 0xF162), ('text/keys', 0xF267)]
CODE = [('start', 0xF045, 0xF0DB), ('controls', 0xF0DB, 0xF162), ('new_game', 0xD974, 0xD986), ('chase_scene', 0xD986, 0xDA4B),
        ('level_start', 0xDA4B, 0xDAB1), ('main_loop', 0xDAB1, 0xDB1C), ('level_done', 0xDB1C, 0xDB6B), ('game_over', 0xDB6B, 0xDB84),
        ('draw_tiles', 0xDB84, 0xDC6C), ('store_tile', 0xDC6C, 0xDD1D), ('free_tiles', 0xDD1D, 0xDD50), ('store_all', 0xDD50, 0xDD9F),
        ('scroll', 0xDD9F, 0xDE05), ('show', 0xDE05, 0xDF4A), ('hero', 0xDF4A, 0xE1A4), ('hero_hurt', 0xE1A4, 0xE1B5),
        ('hero_carpet', 0xE1B5, 0xE1E6), ('hero_punch', 0xE1E6, 0xE2B4), ('things_come', 0xE2B4, 0xE393), ('things', 0xE393, 0xE5EF),
        ('hero_caught', 0xE5EF, 0xE61D), ('things_end', 0xE61D, 0xE65E), ('script', 0xE65E, 0xE709), ('tile_tests', 0xE709, 0xE827),
        ('touch', 0xE827, 0xE8B9), ('unpack_map', 0xE8B9, 0xE8EA), ('draw_thing', 0xE8EA, 0xE94C), ('plot', 0xE94C, 0xE9A4),
        ('plot_screen', 0xE9A4, 0xE9E1), ('plot_mirrored', 0xE9E1, 0xEA4D), ('read_controls', 0xEA4D, 0xEA8D), ('places', 0xEA8D, 0xEABB),
        ('dissolve', 0xEABB, 0xEB12), ('menu_colour', 0xEB12, 0xEB17), ('print', 0xEB17, 0xEC01), ('next_line', 0xEC01, 0xEC10),
        ('key_scan', 0xEC10, 0xEC4B), ('fill', 0xEC4B, 0xEC5B), ('copy_picture', 0xEC5B, 0xEC94), ('cycle', 0xEC94, 0xECB0),
        ('helpers', 0xECB0, 0xECCE), ('add_score', 0xECCE, 0xECE1), ('roll_ground', 0xECE1, 0xECFC), ('sounds', 0xECFC, 0xED6E),
        ('interrupt', 0xEFEF, 0xEFF2)]


def file_pieces(address, length):
    at = SRC[address]
    if at < 0 or SRC[address + length - 1] != at + length - 1:
        raise SystemExit('%04x is not in one piece in the file' % address)
    return [{'file': 1, 'offset': at, 'length': length}]


def items():
    from shapes import LEVELS, level_map, list_end, text_end
    out = [{'id': 'tape/header', 'kind': 'bytes', 'pieces': [{'file': 1, 'offset': 0, 'length': 21}]},
           {'id': 'tape/loader', 'kind': 'bytes', 'pieces': [{'file': 1, 'offset': 21, 'length': 86}]},
           {'id': 'tape/block_start', 'kind': 'bytes', 'pieces': [{'file': 1, 'offset': 107, 'length': 3}]},
           {'id': 'tape/checksum', 'kind': 'bytes', 'pieces': [{'file': 1, 'offset': 47867, 'length': 1}]}]

    def add(id, kind, address, length, **more):
        out.append(dict({'id': id, 'kind': kind, 'pieces': file_pieces(address, length), 'address': '0x%04X' % address}, **more))

    add('loading/screen', 'screen', 0x4000, 6912)
    for n in range(128):
        add('tiles/t%02x' % n, 'bitmap', 0x6000 + 32 * n, 32, width_bytes=2, height=16, ink='black')
    for name, at, rows, moved in SPRITES:
        for id, a in ((name, at), (name + '_moved', moved)):
            if a:
                add(id, 'sprite', a, 6 * rows, width_bytes=3, height=rows, masked=True, ink='black', rows='left and right in turn')
    for name, at, wide, rows, colours in PLAIN:
        add(name, 'bitmap', at, wide * rows, width_bytes=wide, height=rows)
        if colours:
            add(name + '_colours', 'bytes', colours, wide * rows // 8)
    add('frame/parts', 'font', 0x8500, 64, width_bytes=1, height=8, count=8, note='characters 0x23 to 0x2A of the frame')
    for n in range(4):
        add('level/things%d' % (n + 1), 'things', LEVELS[n][0], list_end(LEVELS[n][0]) - LEVELS[n][0])
        add('level/map%d' % (n + 1), 'map', LEVELS[n][1], level_map(n)[1] - LEVELS[n][1])
    for id, at, length, note in TABLES:
        add(id, 'bytes', at, length, note=note)
    for id, at in TEXTS:
        add(id, 'text', at, text_end(at) - at)
    for name, at, end in CODE:
        add('code/' + name, 'code', at, end - at)
    return out


def pictures():
    def pic(id, at, wide, rows, **more):
        return dict({'id': id, 'region': 'memory', 'address': '0x%04X' % at, 'kind': 'bitmap', 'width_bytes': wide, 'height': rows,
                     'sets': ['play']}, **more)
    out = [pic('tiles/t%02x' % n, 0x6000 + 32 * n, 2, 16, ink='black') for n in range(128)]
    out += [pic(name, at, 3, rows, masked=True, ink='black') for name, at, rows, _ in SPRITES]
    for name, at, wide, rows, _ in PLAIN:
        if name == 'big/end':           # more than 8192 pixels: in two parts
            out += [pic('big/end1', at, wide, 48), pic('big/end2', at + 48 * wide, wide, 40)]
        else:
            out.append(pic(name, at, wide, rows))
    return {
        'regions': [{'name': 'memory', 'page': 48, 'first': '0x4000', 'pieces': file_pieces(FIRST, END - FIRST)}],
        'groups': [{'name': 'tiles', 'region': 'memory', 'page': 54, 'pages': 4, 'pictures': ['tiles']},
                   {'name': 'rest', 'region': 'memory', 'page': 58, 'pages': 9, 'pictures': ['hero', 'things', 'big', 'chase']}],
        'sets': [{'name': 'play', 'first': 0, 'count': 256}],
        'pictures': out,
        'data': [],
    }


if __name__ == '__main__':
    with open(os.path.join(ROOT, 'tools', 'map', 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(json.dumps(i) for i in items()) + '\n]\n')
    p = pictures()
    with open(os.path.join(ROOT, 'gfx', 'pictures.json'), 'w') as f:
        f.write('{\n' + ',\n'.join(' "%s": [%s]' % (k, ''.join(',' * (n > 0) + '\n  ' + json.dumps(v) for n, v in enumerate(p[k])) + ('\n ' if p[k] else '')) for k in p) + '\n}\n')
