"""Makes the tables and pictures for the cartridge.

The track is 65 rows of two lines. Row 64 is at the horizon and row 0 is at
the bottom of the screen. Everything about distance is worked out here, and
the program only looks it up. The tests import this file as their model.

    python3 tools/tables.py build/gen
"""
import json
import sys
from pathlib import Path

import how

import report

ROWS = 65
CENTRE = 84                # the middle of what shows: the left 8 dots are black
BENDS = 10                 # bends go from -10 to 10
FEET = 9                   # the row the runner's feet are on
RUNNER_Z = 16              # the runner's place, in the same units as things
FAR_Z = 144                # nothing is drawn further away than this
FLIGHT = 140               # how far a ramp throws the runner
FLY_TOP = 17               # and how high, in rows
LEAD = 28                  # blank rows under the runner's pictures

# Where things are in the banks that draw the track. The same in all of them.
ROW_AT1, ROW_AT2, ROW_AT3 = 0xF200, 0xF400, 0xF200     # the drawing code: these have to start a page
# The nudges for a bend have nothing at both ends, so where one ends the next begins.
TURN_A, TURN_B, TURN_C = 0xF100, 0xF360, 0xF560         # two bends, one, and eighteen
TURNS = [TURN_A + 64 * i for i in range(2)] + [TURN_B] + [TURN_C + 64 * i for i in range(18)]
RUNNER_AT = TURN_C + 64 * 18 + 1
PICS_AT = 0xFB00           # four pages. The first 64 bytes of two of them have the spread of the rails
BOLT_AT = 0xF1A1           # the bolt has a gap to itself, and its colours
BOLT_COLOURS_AT = 0xF3A1   # the same place two pages on, as for all the pictures
COLOURS_AT = 0xFF00
DIGITS_AT = 0xF100         # in the bank that draws the sky


def below(z):
    """Lines below the horizon for something z away."""
    return 2762 / (z + 9)


def spread(row):
    """Dots between one track and the next."""
    return round(4 + 36 * (64 - row) * 2 / 130)


def bend(b, row):
    """How far a bend moves the tracks sideways on a row."""
    n = int(abs(b) * 4 * (row / 64) ** 2 + 0.5)
    return n if b >= 0 else -n


def nudge(delta):
    """A sideways move as the console wants it: left is positive."""
    assert -7 <= delta <= 7, delta
    return ((-delta) & 15) << 4


def row_of(z):
    """The row a thing z away stands on. It can be below the screen."""
    return max(-90, 64 - round(below(z) / 2))


# --- pictures ------------------------------------------------------------
# Seven sizes. Each has a typical distance below the horizon.
SIZES = [19, 26, 36, 50, 68, 92, 118]
LIMITS = [22, 30, 42, 58, 80, 104, 999]


def size_of(row):
    y = (64 - row) * 2
    return next(i for i, lim in enumerate(LIMITS) if y < lim)


def bits(s):
    s = (s + '........')[:8]
    return sum(128 >> i for i, c in enumerate(s) if c == 'X')


# columns, dots a column, rows: for each size
BIG = [(6, 1, 5), (8, 1, 6), (6, 2, 9), (8, 2, 12), (8, 2, 16), (6, 4, 21), (8, 4, 26)]
COIN = [(2, 1, 2), (3, 1, 3), (4, 1, 4), (6, 1, 5), (8, 1, 7), (5, 2, 8), (7, 2, 10)]
FENCE = [(7, 1, 2), (7, 1, 2), (5, 2, 3), (7, 2, 4), (8, 2, 5), (6, 4, 6), (7, 4, 8)]
RAMP = [(6, 1, 2), (8, 1, 3), (6, 2, 4), (8, 2, 5), (8, 2, 7), (6, 4, 8), (8, 4, 10)]
BOLT = [(3, 1, 3), (4, 1, 4), (5, 1, 5), (6, 1, 7), (7, 1, 8), (8, 1, 10), (8, 1, 13)]
LIFT = [2, 3, 4, 6, 8, 11, 14]              # rows from the track up to a coin in the air
SHADOW = 0x00
RAIL = 0x0C


def train(cols, rows):
    full, inner = 'X' * cols, '.' + 'X' * (cols - 2)
    lamps = 'X' + '.' * (cols - 2) + 'X'
    if cols >= 7:
        lamps = 'XX' + '.' * (cols - 4) + 'XX'
    out = []
    for r in range(rows):
        t = (r + 0.5) / rows
        if t < 0.10:
            out.append((inner, 0x06))
        elif t < 0.20:
            out.append((full, 0x44))
        elif t < 0.44:
            out.append((inner, 0x9C))
        elif t < 0.60:
            out.append((full, 0x44))
        elif t < 0.70:
            out.append((full, 0x1C))
        elif t < 0.84:
            out.append((lamps, 0x0E))
        else:
            out.append((full, 0x42))
    return out


def coin(cols, rows):
    out = []
    for r in range(rows):
        t = (r + 0.5) / rows * 2 - 1
        w = max(1, round(cols * (1 - t * t) ** 0.5))
        if (cols - w) % 2:
            w = min(cols, w + 1)
        pad = (cols - w) // 2
        s = list('.' * pad + 'X' * w)
        out.append((''.join(s), 0x1E if t < 0 else 0x1A))
    return out


def fence(light, dark):
    """Something low across the track, in two colours."""
    def draw(cols, rows):
        out = []
        for r in range(rows):
            t = (r + 0.5) / rows
            posts = t >= 0.6 and rows > 2
            out.append(('X' + '.' * (cols - 2) + 'X' if posts else 'X' * cols, light if t < 0.3 or posts else dark))
        return out
    return draw


def fin(cols, rows):
    """A shark, as much of it as anybody sees."""
    out = []
    for r in range(rows):
        t = (r + 1) / rows
        n = max(1, round((cols - 2) * t))
        out.append(('.' * (cols - 1 - n) + 'X' * n, 0x04))
    if rows > 2:
        out[-1] = ('X' * cols, 0x0E)                    # the water it cuts
    return out


def log(cols, rows):
    """A tree across the track, with its rings at one end."""
    out = []
    for r in range(rows):
        t = (r + 0.5) / rows
        end = 'X' if t < 0.3 or t > 0.7 or cols < 6 or rows < 4 else '.'
        out.append(('X' + end + 'X' * (cols - 2), 0x26 if t < 0.35 else 0x24 if t < 0.7 else 0x20))
    return out


# Lightning, drawn by hand at every size. Always in the narrowest dots, so that
# it is tall and thin.
BOLTS = [
    ".XX XXX X..",
    "..XX .XXX XXX. X...",
    "...XX .XXX. XXXXX .XX.. X....",
    "...XXX ..XXX. .XXX.. XXXXXX ..XXX. .XX... X.....",
    "....XXX ...XXX. ..XXX.. .XXXXXX XXXXXX. ..XXX.. .XX.... X......",
    "....XXXX ...XXXX. ..XXXX.. .XXXX... XXXXXXXX XXXXXXXX ...XXXX. ..XXX... .XX..... X.......",
    ".....XXX ....XXX. ....XXX. ...XXX.. ..XXXX.. .XXXXXXX XXXXXXXX XXXXXXX. ..XXXX.. ..XXX... .XXX.... .XX..... X.......",
]


def bolt(cols, rows):
    shape = next(b.split() for b, (c, _, n) in zip(BOLTS, BOLT) if (c, n) == (cols, rows))
    return [(t, 0xAE) for t in shape]


def ramp(cols, rows):
    """Steps up from the left."""
    out = []
    for r in range(rows):
        t = (r + 0.5) / rows
        n = max(2, round(cols * (0.25 + 0.75 * min(1, t / 0.75))))
        out.append(('.' * (cols - n) + 'X' * n, [0x0E, 0x38, 0x36, 0x34][min(3, int(t * 4))]))
    return out


# Drawn by hand, 8 columns wide and again 6 wide: how tall it is beside a
# train, then the rows from the top, as dots, colour and share of the height.
# A list of colours is used in turn, row by row.
ZEBRA = [0x0E, 0x0E, 0x00, 0x00]
ART = {
    'person': (1.0, {
        8: [('...XX...', 0x22, 2), ('...XX...', 0x3C, 3), ('..XXXX..', 0x56, 2), ('.XXXXXX.', 0x56, 4), ('.X.XX.X.', 0x56, 3),
            ('.X.XX.XX', 0x04, 1), ('...XX.XX', 0x04, 3), ('..XXX...', 0x02, 2), ('..X.X...', 0x02, 2), ('.XX.XX..', 0x02, 2)],
        6: [('..XX..', 0x22, 2), ('..XX..', 0x3C, 3), ('.XXXX.', 0x56, 2), ('XXXXXX', 0x56, 4), ('X.XX.X', 0x56, 3),
            ('..XX.X', 0x04, 4), ('..XX..', 0x02, 2), ('.X..X.', 0x02, 2), ('XX.XX.', 0x02, 2)]}),
    'elephant': (0.9, {
        8: [('...XXXX.', 0x08, 2), ('.XXXXXXX', 0x08, 3), ('X.XXXXXX', 0x08, 2), ('XXXXXXXX', 0x08, 4), ('X.XXXXXX', 0x06, 5),
            ('X..XX.XX', 0x06, 5), ('XX.XX.XX', 0x04, 1)],
        6: [('..XXX.', 0x08, 2), ('.XXXXX', 0x08, 3), ('XXXXXX', 0x08, 6), ('X.XXXX', 0x06, 5), ('X.X..X', 0x06, 5), ('X.X..X', 0x04, 1)]}),
    'zebra': (0.9, {
        8: [('.X......', ZEBRA, 1), ('XXX.....', ZEBRA, 4), ('XXXX....', ZEBRA, 1), ('..XX....', ZEBRA, 2), ('..XXXXXX', ZEBRA, 7),
            ('..X.X..X', ZEBRA, 1), ('..X..X.X', ZEBRA, 5), ('..X..X.X', 0x00, 1)],
        6: [('.X....', ZEBRA, 1), ('XX....', ZEBRA, 5), ('.XX...', ZEBRA, 2), ('.XXXXX', ZEBRA, 7), ('.X.X.X', ZEBRA, 6), ('.X.X.X', 0x00, 1)]}),
    'octopus': (0.95, {
        8: [('..XXXX..', 0x46, 2), ('.XXXXXX.', 0x46, 3), ('.X.XX.X.', 0x46, 3), ('.XXXXXX.', 0x46, 3), ('..XXXX..', 0x44, 2),
            ('XXXXXXXX', 0x44, 3), ('X.X..X.X', 0x44, 4), ('.X.XX.X.', 0x44, 2)],
        6: [('.XXXX.', 0x46, 3), ('XXXXXX', 0x46, 2), ('X.XX.X', 0x46, 3), ('XXXXXX', 0x46, 3), ('.XXXX.', 0x44, 2),
            ('XXXXXX', 0x44, 3), ('X.XX.X', 0x44, 4), ('.X..X.', 0x44, 2)]}),
    'speedboat': (0.6, {
        8: [('..XXXX..', 0x82, 3), ('.XXXXXX.', 0x0E, 1), ('XXXXXXXX', 0x0E, 2), ('XXXXXXXX', 0x34, 2), ('.XXXXXX.', 0x0E, 2),
            ('..XXXX..', 0x0E, 2), ('XX.XX.XX', 0x9E, 2)],
        6: [('.XXXX.', 0x82, 3), ('XXXXXX', 0x0E, 3), ('XXXXXX', 0x34, 2), ('.XXXX.', 0x0E, 3), ('X.XX.X', 0x9E, 2)]}),
    'flying saucer': (0.6, {
        8: [('...XX...', 0x9E, 1), ('..XXXX..', 0x9C, 3), ('.XXXXXX.', 0x0A, 2), ('XXXXXXXX', 0x0E, 2), ('X.X..X.X', 0x1E, 2),
            ('XXXXXXXX', 0x08, 1), ('..XXXX..', 0x06, 1)],
        6: [('..XX..', 0x9E, 3), ('.XXXX.', 0x0A, 3), ('XXXXXX', 0x0E, 2), ('X.XX.X', 0x1E, 2), ('.XXXX.', 0x08, 2)]}),
    'alien': (0.85, {
        8: [('X......X', 0xCA, 1), ('.X....X.', 0xCA, 1), ('..XXXX..', 0xCA, 2), ('.XXXXXX.', 0xCA, 2), ('XX.XX.XX', 0xCA, 3),
            ('XXXXXXXX', 0xCA, 3), ('..X..X..', 0xC8, 2), ('.X.XX.X.', 0xC8, 2), ('X......X', 0xC8, 2)],
        6: [('X....X', 0xCA, 2), ('.XXXX.', 0xCA, 3), ('X.XX.X', 0xCA, 4), ('XXXXXX', 0xCA, 4), ('.X..X.', 0xC8, 2), ('X.XX.X', 0xC8, 3)]}),
    'skier': (0.9, {
        8: [('...XX...', 0x44, 2), ('...XX...', 0x3C, 3), ('..XXXX..', 0x56, 2), ('.XXXXXX.', 0x56, 3), ('X.XXXX.X', 0x56, 4), ('X..XX..X', 0x82, 3),
            ('X.XXXX.X', 0x82, 2), ('X.X..X.X', 0x82, 3), ('..X..X..', 0x46, 2), ('.XX..XX.', 0x46, 2)],
        6: [('..XX..', 0x44, 2), ('..XX..', 0x3C, 3), ('.XXXX.', 0x56, 3), ('XXXXXX', 0x56, 4), ('X.XX.X', 0x82, 5), ('X.XX.X', 0x82, 3),
            ('.X..X.', 0x46, 2), ('XX..XX', 0x46, 2)]}),
    'snowman': (0.9, {
        8: [('..XXXX..', 0x00, 4), ('.XXXXXX.', 0x00, 1), ('..XXXX..', 0x0E, 1), ('..X.X...', 0x0E, 2), ('..XXXX..', 0x0E, 2), ('.XXXXXX.', 0x46, 2),
            ('.XXXXXX.', 0x0E, 2), ('XXXXXXXX', 0x0E, 2), ('XXX.XXXX', 0x0E, 2), ('XXXXXXXX', 0x0E, 3), ('.XXXXXX.', 0x0C, 2)],
        6: [('.XXXX.', 0x00, 4), ('XXXXXX', 0x00, 1), ('.XXXX.', 0x0E, 1), ('.X.X..', 0x0E, 2), ('.XXXX.', 0x0E, 2), ('.XXXX.', 0x46, 2),
            ('XXXXXX', 0x0E, 4), ('XX.XXX', 0x0E, 2), ('XXXXXX', 0x0E, 3), ('.XXXX.', 0x0C, 2)]}),
}


def art(name):
    tall, masters = ART[name]

    def draw(cols, rows):
        full = []
        for dots, colour, n in masters[cols]:
            for k in range(n):
                full.append((dots, colour[len(full) % len(colour)] if isinstance(colour, list) else colour))
        n = max(3, round(rows * tall))
        # Nothing on the rows above it, in the colour of the rail.
        return [('', RAIL)] * (rows - n) + [full[int((i + 0.5) * len(full) / n)] for i in range(n)]
    return draw


SCALE = {1: 0x10, 2: 0x15, 4: 0x17}        # with a rail two dots wide

# The runner from behind, top row first, with a colour for each row.
RUN1 = """
..XXXX..
..XXXX..
..XXXX..
...XX...
.XXXXXX.
XXXXXXXX
X.XXXX.X
X.XXXX..
..XXXX..
..XXXX..
..XXXX..
..XX.XX.
..XX.XX.
..XX....
..XX....
.XXX....
"""
RUN2 = """
........
..XXXX..
..XXXX..
..XXXX..
...XX...
.XXXXXX.
XXXXXXXX
X.XXXX.X
..XXXX..
..XXXX..
..XXXX..
..XXXX..
..XX.X..
..XX.X..
..X..X..
.XX..XX.
"""
JUMP = """
..XXXX..
..XXXX..
X.XXXX.X
X..XX..X
XXXXXXXX
.XXXXXX.
..XXXX..
..XXXX..
..XXXX..
..XXXX..
.XXXXXX.
.XX..XX.
.XX..XX.
..XX.XX.
........
........
"""
FALL = """
........
........
........
........
........
........
........
........
........
X......X
.X.XX.X.
..XXXX..
.XXXXXX.
XXXXXXXX
XX.XX.XX
X......X
"""

# On water skis.
SKI1 = """
..XXXX..
..XXXX..
..XXXX..
...XX...
.XXXXXX.
XXXXXXXX
XXXXXXXX
X.XXXX.X
..XXXX..
..XXXX..
..XXXX..
..X..X..
..X..X..
..X..X..
.XX..XX.
.XX..XX.
"""
SKI2 = """
........
..XXXX..
..XXXX..
..XXXX..
...XX...
XXXXXXXX
XXXXXXXX
X.XXXX.X
..XXXX..
..XXXX..
.XXXXXX.
.XX..XX.
.X....X.
.X....X.
XX....XX
XX....XX
"""
SKIJUMP = """
..XXXX..
..XXXX..
X.XXXX.X
X..XX..X
XXXXXXXX
.XXXXXX.
..XXXX..
..XXXX..
..XXXX..
.XXXXXX.
.XX..XX.
.X....X.
XX....XX
XX....XX
X......X
........
"""

FONT = {
    '0': '.XXXX. XX..XX XX..XX XX..XX XX..XX XX..XX XX..XX .XXXX.',
    '1': '..XX.. .XXX.. ..XX.. ..XX.. ..XX.. ..XX.. ..XX.. .XXXX.',
    '2': '.XXXX. XX..XX ....XX ...XX. ..XX.. .XX... XX.... XXXXXX',
    '3': '.XXXX. XX..XX ....XX ..XXX. ....XX ....XX XX..XX .XXXX.',
    '4': '...XX. ..XXX. .X.XX. XX.XX. XXXXXX ...XX. ...XX. ...XX.',
    '5': 'XXXXXX XX.... XX.... XXXXX. ....XX ....XX XX..XX .XXXX.',
    '6': '.XXXX. XX.... XX.... XXXXX. XX..XX XX..XX XX..XX .XXXX.',
    '7': 'XXXXXX ....XX ....XX ...XX. ...XX. ..XX.. ..XX.. ..XX..',
    '8': '.XXXX. XX..XX XX..XX .XXXX. XX..XX XX..XX XX..XX .XXXX.',
    '9': '.XXXX. XX..XX XX..XX XX..XX .XXXXX ....XX ....XX .XXXX.',
    'coin': '...... ...... .XX... XXXX.. XXXX.. .XX... ...... ......',
}

# --- colours, from the horizon (row 64) down -------------------------------


def shades(far, near):
    """Two bands that start alike in the distance and part as they get closer."""
    out = []
    for row in range(ROWS):
        y = (64 - row) * 2
        i = min(len(near) - 1, max(0, int((y - 8) / 122 * len(near))))
        out.append(far if y < 8 else near[i])
    return out


SKY_LINES = 35             # the sky and the town


def sky(*steps):
    """Colours down the sky: each from a line number on, the top first. The
    numbers are for a sky of 47 lines, and the part above the town is squeezed."""
    tall = SKY_LINES - 18
    steps = [(at * tall / 29 if at < 29 else at - 29 + tall, c) for at, c in steps]
    return [[c for at, c in steps if at <= i][-1] for i in range(SKY_LINES)]


# --- the strip at the bottom: stars, or words -------------------------------
STAR = '...XX... ...XX... XXXXXXXX .XXXXXX. ..XXXX.. .XXXXXX. .XX..XX. X......X'
LETTERS = {
    'A': '.XX. X..X X..X XXXX X..X X..X X..X', 'C': '.XXX X... X... X... X... X... .XXX',
    'B': 'XXX. X..X X..X XXX. X..X X..X XXX.', 'D': 'XXX. X..X X..X X..X X..X X..X XXX.',
    'L': 'X... X... X... X... X... X... XXXX', 'U': 'X..X X..X X..X X..X X..X X..X .XX.',
    'E': 'XXXX X... X... XXX. X... X... XXXX', 'F': 'XXXX X... X... XXX. X... X... X...',
    'G': '.XXX X... X... X.XX X..X X..X .XXX', 'I': 'XXX .X. .X. .X. .X. .X. XXX',
    'M': 'X...X XX.XX X.X.X X.X.X X...X X...X X...X', 'O': '.XX. X..X X..X X..X X..X X..X .XX.',
    'P': 'XXX. X..X X..X XXX. X... X... X...', 'R': 'XXX. X..X X..X XXX. XX.. X.X. X..X',
    'S': '.XXX X... X... .XX. ...X ...X XXX.', 'T': 'XXX .X. .X. .X. .X. .X. .X.',
    'V': 'X...X X...X X...X X...X .X.X. .X.X. ..X..', 'W': 'X...X X...X X...X X.X.X X.X.X XX.XX X...X',
    'H': 'X..X X..X X..X XXXX X..X X..X X..X', 'N': 'X...X XX..X X.X.X X..XX X...X X...X X...X',
    '2': '.XX. X..X ...X ..X. .X.. X... XXXX', '3': 'XXX. ...X ...X .XX. ...X ...X XXX.',
    '4': 'X..X X..X X..X XXXX ...X ...X ...X', '5': 'XXXX X... X... XXX. ...X ...X XXX.',
    '6': '.XX. X... X... XXX. X..X X..X .XX.', '7': 'XXXX ...X ...X ..X. ..X. .X.. .X..',
    '8': '.XX. X..X X..X .XX. X..X X..X .XX.', '9': '.XX. X..X X..X .XXX ...X ...X .XX.',
    # The stick: left, right, and up or down.
    '<': '... ..X .XX XXX .XX ..X ...', '>': '... X.. XX. XXX XX. X.. ...',
    '|': '..X.. .XXX. XXXXX ..... XXXXX .XXX. ..X..', '}': '..... ..... XXXXX .XXX. ..X.. ..... .....',
    'Y': 'X...X X...X .X.X. ..X.. ..X.. ..X.. ..X..', ' ': '.. .. .. .. .. .. ..',
}


# HOW TO PLAY only just fits, with a narrower L and Y.
THIN = {'l': 'X.. X.. X.. X.. X.. X.. XXX', 'y': 'X.X X.X X.X .X. .X. .X. .X.'}


def words(text):
    rows = ['.'.join((LETTERS | THIN)[ch].split()[r] for ch in text) for r in range(7)] + ['']
    left = (48 - len(rows[0])) // 2
    assert left >= 0, (text, len(rows[0]))
    return [('.' * left + t).ljust(48, '.') for t in rows]


def stars(n):
    row = [('....'.join([t] * n)) for t in STAR.split()]
    left = (48 - len(row[0])) // 2
    return [('.' * left + t).ljust(48, '.') for t in row]


MENU = ['DAY', 'NIGHT', 'SOUND', 'NO SOUND', 'COLOUR', 'CONTRAST']


def strips():
    """Each one's rows and its colour, in the order the game numbers them."""
    names = [p['name'].upper() for p in PLACES]
    said = ['GAME OVER'] + names + ['DOUBLE'] + [f'LAP {n}' for n in range(2, 8)]
    # The menu is yellow: something to do. Up and down go on, left and right change.
    menu = ['| PLAY |'] + [f'< {n} >' if n not in ('NO SOUND', 'CONTRAST', 'MOUNTAIN') else f'<{n}>' for n in names + MENU] + ['HOW TO PlAy']
    return [(stars(n), 0x1E) for n in range(4)] + [(words(t), 0x0E) for t in said] + [(words(t), 0x1E) for t in menu + ['} REPORT }']]


# --- the places -------------------------------------------------------------
# Everything that changes from one to the next. The sizes of things do not, so
# the rules and the timing are the same in all of them. `fast` comes at you, with
# a warning. `slow` stands on the track.
PLACES = [
    {
        'name': 'city',
        'fence': fence(0x0E, 0x36), 'fast': train, 'slow': art('person'),
        'clothes': [0x46, 0x46, 0x46, 0x3C, 0x98, 0x98, 0x98, 0x98,
                    0x96, 0x96, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E],
        'ground': [(shades(0xD8, [0xD6] * 4), shades(0xD8, [0xD8, 0xDA, 0xDA, 0xDA])),
                   (shades(0x82, [0x80] * 4), shades(0x82, [0x82, 0x84, 0x84, 0x84]))],
        'sky': [sky((0, 0x96), (11, 0x98), (23, 0x9A), (33, 0x9C), (41, 0x9E)),
                sky((0, 0x00), (17, 0x80), (29, 0x60), (37, 0x62), (43, 0x64))],
        'ink': [0x90, 0x02],
        'skyline': [
            '.......XX..............X.........XX.....',
            '..XX...XX...XXX...X....X...XXX...XX...X.',
            'XXXX..XXXXX.XXXX.XXX.XXXXX.XXXX.XXXXX.XX',
        ],
    },
    {
        'name': 'safari',
        'fence': fence(0x2C, 0x20), 'fast': art('elephant'), 'slow': art('zebra'),
        # Sun hat, green shirt and shorts, legs, boots.
        'clothes': [0x0E, 0x0E, 0x0E, 0x3A, 0xC8, 0xC8, 0xC8, 0xC8,
                    0xC6, 0xC6, 0xC2, 0xC2, 0x3A, 0x3A, 0x3A, 0x20],
        'ground': [(shades(0xF8, [0xF6] * 4), shades(0xF8, [0xF8, 0xF8, 0xFA, 0xFA])),
                   (shades(0xE2, [0xE0] * 4), shades(0xE2, [0xE2, 0xE2, 0xE4, 0xE4]))],
        'sky': [sky((0, 0x3A), (12, 0x3C), (22, 0x2C), (32, 0x2E), (41, 0x1E)),
                sky((0, 0x00), (16, 0x50), (26, 0x42), (34, 0x34), (41, 0x26))],
        'ink': [0xE2, 0x00],
        'skyline': [
            '..XXXXX..............XXXXXXX............',
            '....X...........XXX.....X.........XXX...',
            '....X....XXX.....X......X....XX....X....',
        ],
    },
    {
        'name': 'water',
        'fence': fin, 'fast': art('speedboat'), 'slow': art('octopus'),
        'frames': (SKI1, SKI2, SKIJUMP, FALL),
        # Hair, a lime life jacket, shorts, legs, and yellow skis.
        'clothes': [0x20, 0x20, 0x20, 0x3C, 0xDA, 0xDA, 0xDA, 0xDA,
                    0xD8, 0xD8, 0x64, 0x64, 0x3C, 0x3C, 0x1C, 0x1C],
        'ground': [(shades(0xA6, [0xA4] * 4), shades(0xA6, [0xA6, 0xA6, 0xA8, 0xA8])),
                   (shades(0x92, [0x90] * 4), shades(0x92, [0x92, 0x92, 0x94, 0x94]))],
        'sky': [sky((0, 0x98), (12, 0x9A), (22, 0x9C), (31, 0x9E), (40, 0x0E)),
                sky((0, 0x00), (15, 0x60), (25, 0x52), (33, 0x44), (39, 0x36), (43, 0x28))],
        'ink': [0xD4, 0x00],
        # An island with a palm tree, and sails.
        'skyline': [
            '...XX.XX..............X.................',
            '.....X......X.........XX...........X....',
            '..XXXXXXX...XX.......XXXX.....XX...XX...',
        ],
    },
    {
        'name': 'mountain',
        'fence': log, 'fast': art('skier'), 'slow': art('snowman'),
        # A blue hat with a white bobble, a red coat, blue trousers and brown boots.
        'clothes': [0x0E, 0x94, 0x94, 0x3C, 0x46, 0x46, 0x46, 0x46,
                    0x44, 0x44, 0x82, 0x82, 0x82, 0x82, 0x82, 0x20],
        # Rock and snow by day. At night the northern lights are out, and the snow is green with them.
        'ground': [(shades(0x06, [0x04] * 4), shades(0x06, [0x06, 0x08, 0x08, 0x08])),
                   (shades(0xB2, [0xB0] * 4), shades(0xB2, [0xB2, 0xB4, 0xB4, 0xB4]))],
        'sky': [sky((0, 0x94), (12, 0x96), (22, 0x98), (32, 0x9A), (41, 0x9C)),
                sky((0, 0x00), (8, 0x60), (12, 0xC2), (18, 0xC4), (25, 0xB2), (31, 0x00), (42, 0xB0))],
        'ink': [0x0E, 0x08],
        'skyline': [
            '.....X.................X.........X......',
            '.X..XXX....X..X......XXXXX......XXX..X..',
            'XXXXXXXXXXXXXXXXX.XXXXXXXXXX..XXXXXXXXXX',
        ],
    },
    {
        'name': 'space',
        'fence': fence(0xAE, 0x9A), 'fast': art('flying saucer'), 'slow': art('alien'),
        # A white suit with a blue visor.
        'clothes': [0x0E, 0x0E, 0x9C, 0x0E, 0x0E, 0x0E, 0x0C, 0x0C,
                    0x0C, 0x46, 0x0E, 0x0E, 0x0E, 0x0C, 0x0C, 0x06],
        'ground': [(shades(0x52, [0x50] * 4), shades(0x52, [0x52] * 4)),
                   (shades(0x42, [0x40] * 4), shades(0x42, [0x42, 0x42, 0x32, 0x32]))],
        'sky': [sky((0, 0x00), (30, 0x50), (38, 0x52), (43, 0x54)),
                sky((0, 0x00), (32, 0x40), (39, 0x42), (43, 0x34))],
        'ink': [0x64, 0x22],
        'skyline': [
            '....X..............XXX..................',
            '...XXX............XXXXX.........X.......',
            '.XXXXXXX...XX...XXXXXXXXX.....XXXXX..X..',
        ],
    },
]


def playfield(s):
    def rev(t):
        return t[::-1]
    out = []
    for half in (s[:20], s[20:]):
        out += [int(rev(half[:4]).replace('X', '1').replace('.', '0'), 2) << 4,
                int(half[4:12].replace('X', '1').replace('.', '0'), 2),
                int(rev(half[12:20]).replace('X', '1').replace('.', '0'), 2)]
    return out


# --- the title page ----------------------------------------------------------
# Its name in blocks. Under it is the game itself, playing on its own.
BLOCKS = {
    'P': 'XXX X.X XXX X.. X..', 'O': 'XXX X.X X.X X.X XXX', 'I': 'X X X X X', 'N': 'XXX X.X X.X X.X X.X',
    'T': 'XXX .X. .X. .X. .X.', 'S': 'XXX X.. XXX ..X XXX', 'C': 'XXX X.. X.. X.. XXX', 'R': 'XXX X.X XX. X.X X.X',
    'G': 'XXX X.. X.X X.X XXX', '&': '.XX.. .XX.. XX..X X..X. XXX.X', ' ': '. . . . .',
}
TITLE = ['POINTS &', 'CROSSINGS']
TITLE_GAP = 5              # the row of blocks with nothing in it


def title(table):
    """The name, in 40 lines, where a run has its score and its sky."""
    rows, lines = [], []
    for k, text in enumerate(TITLE):
        if k:
            lines += [len(rows)] * 2
            rows.append('.' * 40)
        for r in range(5):
            lines += [len(rows)] * (4 - r % 2)
            rows.append('.'.join(BLOCKS[ch].split()[r] for ch in text).center(40, '.'))
    lines += [TITLE_GAP] * 2
    fields = [playfield(t) for t in rows]
    g = '    ALIGN 256\n' + ''.join(table(f'Name{k}', [f[k] for f in fields]) for k in range(6))
    g += table('NameRow', lines[::-1])                                  # the last line first
    # White at the top, through gold, to red.
    fade = [0x0E, 0x1E, 0x1E, 0x1C, 0x1A, 0x1A, 0x2A, 0x28, 0x38, 0x36, 0x46, 0x44]
    n = len(lines)
    g += table('NameInk', [fade[y * len(fade) // n] for y in range(n)][::-1])
    return g + f'NAMELINES = {n}\n'


def main(out):
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)

    def table(name, data):
        lines = [name]
        for i in range(0, len(data), 16):
            lines.append('    .byte ' + ','.join(f'${b & 255:02X}' for b in data[i:i + 16]))
        return '\n'.join(lines) + '\n'

    # Bank 0: where things are.
    a = ''
    a += table('RowOf', [row_of(z) for z in range(FAR_Z + 1)])
    a += table('SizeOf', [size_of(r) for r in range(ROWS)])
    a += table('Spread', [spread(r) for r in range(ROWS)])
    for b in range(BENDS + 1):
        a += table(f'Bend{b}', [bend(b, r) for r in range(ROWS)])
    a += 'BendLo\n    .byte ' + ','.join(f'<Bend{b}' for b in range(BENDS + 1)) + '\n'
    a += 'BendHi\n    .byte ' + ','.join(f'>Bend{b}' for b in range(BENDS + 1)) + '\n'
    # How far away each row of ground is, in half steps, for the bands.
    ground = []
    for r in range(ROWS):
        y = (64 - r) * 2 + 1
        ground.append(round((2762 / y - 9) * 2) % 64)
    # The bank that paints the ground: two colours a row, for each place, by
    # day and by night.
    keep = f'    KEEP {ROWS}\n'                # no table goes over a page: it would cost a cycle a row
    g = keep + table('Ground', ground)
    looks = [pal for place in PLACES for pal in place['ground']] + [([0x90] * ROWS, [0x00] * ROWS)]    # the last is for more contrast
    for p, (one, two) in enumerate(looks):
        g += keep + table(f'BandA{p}', one) + keep + table(f'BandB{p}', two)
    (out / 'ground.inc').write_text(g)
    # The same bank draws the sky.
    skies = [t for place in PLACES for t in place['sky']] + [[0x00] * SKY_LINES]
    g = ''.join(table(f'Sky{k}', t[::-1]) for k, t in enumerate(skies))    # last line first
    n = range(len(skies))
    g += 'SkyLo .byte ' + ','.join(f'<Sky{k}' for k in n) + '\nSkyHi .byte ' + ','.join(f'>Sky{k}' for k in n) + '\n'
    g += table('SkyInk', [c for place in PLACES for c in place['ink']] + [0x06])
    (out / 'skies.inc').write_text(g)
    # Six columns, the bottom row first. None of them may cross a page, or
    # reading it would take longer. They follow the digits.
    g = ''
    for col in range(6):
        g += '    ALIGN 256\n'
        g += table(f'Strip{col}', [bits(t[col * 8:col * 8 + 8]) for rows, _ in strips() for t in rows[::-1]])
    g += table('StripInk', [c for _, c in strips()])
    (out / 'strips.inc').write_text(g)
    how.main(str(out / 'how_pic.inc'))
    digits = []
    for k in list('0123456789') + ['coin']:
        digits += [bits(r) for r in FONT[k].split()][::-1]
    digits += [0] * 8                       # and nothing
    (out / 'digits.inc').write_text(table('Digits', digits))

    # Where every picture goes. There are two pages of 192 rows, and the colours
    # are two pages further on. A coin in the air is a coin, then empty rows, then
    # its shadow, so a coin on the track is the top part of the same picture.
    dims = {'coin': COIN, 'fence': FENCE, 'fast': BIG, 'slow': BIG, 'ramp': RAMP}
    jobs = sorted(((d[2] + 1 + (LIFT[i] if k == 'coin' else 0), k, i) for k, ds in dims.items() for i, d in enumerate(ds)), reverse=True)
    pages, spot = [0, 0], {}
    for rows, k, i in jobs:
        n = 0 if pages[0] + rows <= 192 else 1
        assert pages[n] + rows <= 192, ('the pictures do not fit', pages, rows)
        spot[k, i] = (n, 64 + pages[n])
        pages[n] += rows
    ptr, high, size, half, page = [], [], [], [], []
    for k in ('coin', 'fence', 'fast', 'slow', 'ramp', 'air'):
        for i, (c, scale, rows) in enumerate(dims['coin' if k == 'air' else k]):
            n, at = spot['coin' if k == 'air' else k, i]
            ptr.append(at + (LIFT[i] if k == 'coin' else 0))
            high.append(rows + 1 + (LIFT[i] if k == 'air' else 0))
            size.append(SCALE[scale])
            half.append(c * scale // 2)
            page.append((PICS_AT >> 8) + n)
    at = BOLT_AT & 255
    for c, scale, rows in BOLT:
        ptr.append(at)
        high.append(rows + 1)
        size.append(SCALE[scale])
        half.append(c * scale // 2)
        page.append(BOLT_AT >> 8)
        at += rows + 1
    a += table('PicPtr', ptr) + table('PicHigh', high) + table('PicSize', size) + table('PicHalf', half) + table('PicPage', page)
    a += 'TurnLo .byte ' + ','.join(f'<${t:04X}' for t in TURNS) + '\nTurnHi .byte ' + ','.join(f'>${t:04X}' for t in TURNS) + '\n'
    a += 'Skylines\n' + table('', [v for place in PLACES for t in place['skyline'] for v in playfield(t)])
    # The flight from a ramp, by how far there is still to go.
    top = FLIGHT // 4 / 2
    a += table('FlyHeight', [round(FLY_TOP * (1 - ((i - top) / top) ** 2)) for i in range(FLIGHT // 4 + 1)])
    (out / 'bank0.inc').write_text(a)

    # What the drawing code reads. First what is the same in every place.
    turns = [[nudge(bend(b, r) - bend(b, r + 1)) if r < 64 else 0 for r in range(ROWS)] for b in range(-BENDS, BENDS + 1)]
    assert all(t[0] == t[64] == 0 for t in turns)
    for part, at, some in (('a', TURN_A, range(0, 2)), ('b', TURN_B, range(2, 3)), ('c', TURN_C, range(3, 21))):
        assert [TURNS[k] for k in some] == [at + 64 * n for n in range(len(some))]
        g = '; Each bend ends on the nothing that the next begins with.\n' + ''.join(table(f'Turn{k}', turns[k][:64]) for k in some) + '    .byte 0\n'
        (out / f'turns_{part}.inc').write_text(g)
    gap, runners = [0] * 48, []
    for place in PLACES:
        run, where = [0] * LEAD, []
        for f in place.get('frames', (RUN1, RUN2, JUMP, FALL)):
            where.append(len(run))
            run += [bits(r) for r in f.split()][::-1] + gap
            assert len(f.split()) == 16, f
        run = run[:-9]                          # the last of the nothing above the last one is never reached
        runners.append(run)
    assert RUNNER_AT + len(run) <= PICS_AT, hex(RUNNER_AT + len(run))
    spreads = [[nudge(k * (spread(r) - spread(r + 1))) if r < 64 else 0 for r in range(ROWS)] for k in (-1, 1)]

    # Then the look of each place.
    shown = []
    for n, place in enumerate(PLACES):
        pics, cols, model = [[0] * 256, [0] * 256], [[RAIL] * 256, [RAIL] * 256], {}
        for k, ds in dims.items():
            draw = {'coin': coin, 'ramp': ramp}.get(k) or place[k]
            model[k] = []
            for i, (c, scale, rows) in enumerate(ds):
                pic = draw(c, rows)[::-1]               # bottom row first
                assert len(pic) == rows and all(len(t.rstrip('.')) <= c for t, _ in pic), (n, k, c, rows)
                model[k].append({'scale': scale, 'half': c * scale // 2, 'rows': pic})
                if k == 'coin':
                    pic = [('.' * (c // 4) + 'X' * (c - 2 * (c // 4)), SHADOW)] + [('', RAIL)] * (LIFT[i] - 1) + pic
                pg, at = spot[k, i]
                # A blank row underneath, because pictures show a row late.
                for y, (t, colour) in enumerate(pic):
                    pics[pg][at + 1 + y] = bits(t)
                    cols[pg][at + y] = colour
        model['bolt'], strike, flash = [], [], []
        for c, scale, rows in BOLT:
            pic = bolt(c, rows)[::-1]
            model['bolt'].append({'scale': scale, 'half': c * scale // 2, 'rows': pic})
            strike += [0] + [bits(t) for t, _ in pic]
            flash += [k for _, k in pic] + [RAIL]
        shown.append(model)
        assert len(strike) == len(flash) == 57
        # In the order of their addresses. The spread of the rails shares its last nothing with a picture's blank row.
        assert pics[0][64] == pics[1][64] == 0
        for k in (0, 1):
            pics[k][:64] = spreads[k][:64]
        b2 = f'    ORG ${RUNNER_AT:04X}\n' + table('Runner', runners[n])
        for k, t in enumerate(pics + cols):
            b2 += f'    ORG PICS_AT+{256 * k}\n' + (table(('LeftOut', 'RightOut')[k], t[:64]) if k < 2 else '    ds 64,0\n') + table(f'Page{k}', t[64:])
        b2 += '    ORG COLOURS_AT\n' + table('RunnerColour', [RAIL] * LEAD + place['clothes'][::-1] + [RAIL] * 65)
        (out / f'place{n}.inc').write_text(b2)
    (out / 'bolt.inc').write_text(table('Bolt', strike))
    (out / 'bolt_colours.inc').write_text(table('BoltColours', flash))
    (out / 'title_tables.inc').write_text(title(table))
    # The same facts for the tests.
    (out / 'model.json').write_text(json.dumps({
        'centre': CENTRE, 'feet': FEET, 'farZ': FAR_Z, 'runnerZ': RUNNER_Z,
        'spread': [spread(r) for r in range(ROWS)],
        'bend': [[bend(b, r) for r in range(ROWS)] for b in range(-BENDS, BENDS + 1)],
        'rowOf': [row_of(z) for z in range(FAR_Z + 1)],
        'sizeOf': [size_of(r) for r in range(ROWS)],
        'lift': LIFT, 'pictures': shown,
        'places': [p['name'] for p in PLACES], 'skylines': [p['skyline'] for p in PLACES],
        'skyLines': SKY_LINES, 'strips': [rows for rows, _ in strips()],
    }))
    (out / 'report.json').write_text(json.dumps(report.write(out, table, LETTERS, [p['name'] for p in PLACES])))
    names = 'CENTRE FEET RUNNER_Z FAR_Z BENDS SKY_LINES RAIL FLIGHT ROW_AT1 ROW_AT2 ROW_AT3 TURN_A TURN_B TURN_C RUNNER_AT COLOURS_AT PICS_AT DIGITS_AT BOLT_AT BOLT_COLOURS_AT'.split()
    c = ''.join(f'{k} = {globals()[k]}\n' for k in names) + f'PLACES = {len(PLACES)}\n'
    c += ''.join(f'FRAME{i} = {w}\n' for i, w in enumerate(where)) + f'COLOUR0 = {LEAD}\n'
    (out / 'numbers.inc').write_text(c)
    print('rows of pictures used:', pages, 'of 192 each')


if __name__ == '__main__':
    main(sys.argv[1])
