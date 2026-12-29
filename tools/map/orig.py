#!/usr/bin/env python3
"""Memory as the original game has it when it runs, read from the TAP.

MEM is 64K as the loader leaves it. SRC has the file offset of each byte of
MEM, or -1 for a byte that the file does not have. Run as a program, it writes
the game's block and the loading screen to build/map/.
"""
import os
import struct
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', 'map')
with open(os.path.join(ROOT, 'original', 'SCOS_DOO.TAP'), 'rb') as _f:
    TAPE = _f.read()

# file offset, length, address
SCREEN = (110, 6912, 0x4000)
GAME = (7022, 40845, 0x5B00)
START = 0xF045

MEM = bytearray(65536)
SRC = [-1] * 65536


def load(block):
    offset, length, address = block
    MEM[address:address + length] = TAPE[offset:offset + length]
    SRC[address:address + length] = range(offset, offset + length)


def png(path, rows, scale=1):
    """Writes rows of (r, g, b) pixels."""
    raw = b''
    for row in rows:
        raw += (b'\0' + b''.join(bytes(p) * scale for p in row)) * scale

    def chunk(kind, body):
        return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body))
    head = struct.pack('>IIBBBBB', len(rows[0]) * scale, len(rows) * scale, 8, 2, 0, 0, 0)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', head) + chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))


def colour(attr, ink):
    c = attr & 7 if ink else attr >> 3 & 7
    level = 255 if attr & 64 else 205
    return tuple(level if c & bit else 0 for bit in (2, 4, 1))


def screen_rows(screen):
    return [[colour(screen[6144 + (y >> 3) * 32 + (x >> 3)],
                    screen[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | x >> 3] >> (7 - (x & 7)) & 1)
             for x in range(256)] for y in range(192)]


load(SCREEN)
load(GAME)

if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, 'game_5b00.bin'), 'wb') as f:
        f.write(TAPE[GAME[0]:GAME[0] + GAME[1]])
    png(os.path.join(OUT, 'loading.png'), screen_rows(MEM[0x4000:0x5B00]), 2)
