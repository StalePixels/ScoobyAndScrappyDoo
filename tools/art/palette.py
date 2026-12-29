"""The colours of the whole game: ramps of 8 from dark to light, in the 512 colours of the Next.

Index = ramp * 8 + step. Layer 2 and the sprites have the same palette. Index 227 is transparent.
"""
CLEAR = 227

RAMPS = [
    ('grey',    '000 111 222 333 444 555 666 777'),
    ('night',   '001 002 012 113 124 235 346 457'),
    ('steel',   '011 112 223 334 445 556 667 777'),
    ('stone',   '100 211 321 432 543 654 765 776'),
    ('wood',    '100 210 310 420 531 642 753 764'),
    ('fur',     '100 210 320 431 531 642 753 764'),
    ('orange',  '100 300 410 520 630 740 751 763'),
    ('red',     '100 200 300 410 510 621 733 755'),
    ('leaf',    '010 020 030 130 141 252 363 575'),
    ('teal',    '011 021 032 043 154 265 376 577'),
    ('gold',    '100 210 320 430 540 650 761 774'),
    ('purple',  '101 102 203 304 315 426 537 657'),
    ('pink',    '101 201 302 403 514 625 736 757'),
    ('ghoul',   '010 120 230 341 452 563 674 776'),
    ('ice',     '012 023 034 145 256 367 477 677'),
    ('skin',    '100 310 421 532 643 754 765 776'),
    ('castle',  '001 101 112 212 223 324 435 546'),      # walls of level 1, behind everything
    ('bark',    '000 100 110 210 221 321 432 543'),
    ('hall',    '000 100 101 211 212 322 433 544'),      # walls of level 3
    ('cave',    '000 001 011 012 112 122 233 344'),      # walls of level 4
    ('panel',   '001 012 013 024 035 146 256 467'),
    ('moss',    '000 010 011 021 121 131 242 353'),
    ('blue',    '001 002 003 014 025 036 247 467'),
    ('cloth',   '101 111 212 323 434 545 656 767'),
    ('sky',     '000 001 002 012 013 103 113 124'),
    ('lava',    '100 200 300 500 620 740 760 775'),
]
NAMES = {name: n for n, (name, _) in enumerate(RAMPS)}


def index(name, step):
    return NAMES[name] * 8 + max(0, min(7, int(step)))


def rgb9():
    """256 colours of three digits 0 to 7."""
    out = [(0, 0, 0)] * 256
    for n, (_, ramp) in enumerate(RAMPS):
        for s, c in enumerate(ramp.split()):
            out[n * 8 + s] = tuple(int(d) for d in c)
    for n in range(228, 256):                       # greys and the colours of texts
        v = (n - 228) * 7 // 27
        out[n] = (v, v, v)
    out[CLEAR] = (7, 0, 7)
    for n, c in enumerate(out):                     # Layer 2 hides the colour of index 227
        if n != CLEAR and c[0] == 7 and c[1] == 0 and c[2] >= 6:
            raise SystemExit('colour %d is the transparent one' % n)
    return out


def rgb8():
    out = []
    for c in rgb9():
        out += [round(v * 255 / 7) for v in c]
    return out
