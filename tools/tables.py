"""Makes the tables and pictures for the cartridge.

The track is 65 rows of two lines. Row 64 is at the horizon and row 0 is at
the bottom of the screen. Everything about distance is worked out here, and
the program only looks it up. The tests import this file as their model.

    python3 tools/tables.py build/gen
"""
import json
import sys
from pathlib import Path

ROWS = 65
CENTRE = 84                # the middle of what shows: the left 8 dots are black
BENDS = 10                 # bends go from -10 to 10
FEET = 9                   # the row the runner's feet are on
RUNNER_Z = 16              # the runner's place, in the same units as things
FAR_Z = 144                # nothing is drawn further away than this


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
TRAIN = [(7, 1, 5), (7, 1, 6), (5, 2, 9), (7, 2, 12), (8, 2, 16), (6, 4, 21), (7, 4, 27)]
COIN = [(2, 1, 2), (3, 1, 3), (4, 1, 4), (6, 1, 5), (8, 1, 7), (5, 2, 8), (7, 2, 10)]
FENCE = [(7, 1, 2), (7, 1, 2), (5, 2, 3), (7, 2, 4), (8, 2, 5), (6, 4, 6), (7, 4, 8)]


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
        if rows >= 7 and abs(t) < 0.45 and w >= 5:
            for i in range(pad + 2, pad + w - 2):
                s[i] = '.'
        out.append((''.join(s), 0x1E if t < 0 else 0x1A))
    return out


def fence(cols, rows):
    out = []
    for r in range(rows):
        t = (r + 0.5) / rows
        if t < 0.3:
            out.append(('X' * cols, 0x0E))
        elif t < 0.6:
            out.append(('X' * cols, 0x36))
        elif rows > 2:
            out.append(('X' + '.' * (cols - 2) + 'X', 0x0E))
        else:
            out.append(('X' * cols, 0x36))
    return out


# A horse from the front between two wheels, for each width: ears, brow, nose,
# chest, legs. The wheels are the outside columns.
HORSE = {
    5: ('.X.X.', '.XXX.', 'X.X.X', 'XXXXX', 'X.X.X'),
    6: ('.X..X.', '.XXXX.', 'X.XX.X', 'X.XX.X', 'X.XX.X'),
    7: ('..X.X..', '..XXX..', 'X..X..X', 'X.XXX.X', 'X.X.X.X'),
    8: ('..X..X..', '..XXXX..', 'X..XX..X', 'X.XXXX.X', 'X.X..X.X'),
}


def coach(cols, rows):
    """A coach behind a chestnut horse, with the driver on top."""
    inner = '.' + 'X' * (cols - 2) + '.'
    one = 'X' if cols % 2 else 'XX'
    driver = '.' * ((cols - len(one)) // 2) + one
    coat = '.' * ((cols - len(one)) // 2 - 1) + 'X' + one + 'X'
    side = (cols - 1) // 2 - 1                          # columns in a window
    panes = '.' + 'X' * side + '.' * (cols - 2 - 2 * side) + 'X' * side + '.'
    ears, brow, nose, chest, legs = HORSE[cols]
    parts = [                                           # where each one ends
        (0.04, driver, 0x02), (0.08, driver, 0x3C), (0.15, coat, 0x84),
        (0.19, inner, 0x02), (0.24, 'X' * cols, 0x44), (0.33, panes, 0x0E),
        (0.41, 'X' * cols, 0x44), (0.46, ears, 0x22), (0.56, brow, 0x24),
        (0.67, nose, 0x24), (0.71, nose, 0x02), (0.86, chest, 0x22),
        (0.97, legs, 0x22), (1.01, legs, 0x02),
    ]
    out = []
    for r in range(rows):
        t = (r + 0.5) / rows
        out.append(next((shape, colour) for upto, shape, colour in parts if t < upto))
    return out


def gate(cols, rows):
    """A wooden fence: boards on posts."""
    posts = 'X' + '.' * (cols - 2) + 'X'
    if cols % 2:
        posts = 'X' + '.' * (cols // 2 - 1) + 'X' + '.' * (cols // 2 - 1) + 'X'
    out = []
    for r in range(rows):
        board = rows < 4 or r % 3 != 2
        out.append(('X' * cols if board and r < rows - 1 else posts, 0x2C if r % 3 == 0 else 0x24))
    return out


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


SKY_LINES = 47


def sky(*steps):
    """Colours down the sky: each from a line number on, the top first."""
    return [[c for at, c in steps if at <= i][-1] for i in range(SKY_LINES)]


# --- the eras ---------------------------------------------------------------
# Everything that changes from one to the next. The sizes of things do not, so
# the rules and the timing are the same in all of them.
ERAS = [
    {
        'name': 'horses and coaches',
        'kinds': [(coin, COIN), (gate, FENCE), (coach, TRAIN)],
        'rail': 0x0C,
        # Flat cap, shirt, waistcoat, brown trousers, boots.
        'clothes': [0x22, 0x22, 0x22, 0x3C, 0x0E, 0x0E, 0x0E, 0x0E,
                    0x0C, 0x42, 0xF2, 0xF2, 0xF2, 0xF2, 0xF2, 0x02],
        'ground': [(shades(0xE8, [0xE6] * 4), shades(0xE8, [0xE8, 0xEA, 0xEA, 0xEA])),
                   (shades(0xC2, [0xC0] * 4), shades(0xC2, [0xC2, 0xC2, 0xC4, 0xC4]))],
        'sky': [sky((0, 0x98), (10, 0x9A), (20, 0x9C), (29, 0x2C), (36, 0x2E), (42, 0x1E)),
                sky((0, 0x00), (16, 0x90), (28, 0x92), (36, 0x94), (42, 0x96))],
        'ink': [0xD2, 0x00],
        'skyline': [
            '.........X..............................',
            '..XX.....X....XXX..........XXX......X...',
            'XXXXXX.XXXX.XXXXXXX..XX..XXXXXXX..XXXXX.',
        ],
    },
    {
        'name': 'today',
        'kinds': [(coin, COIN), (fence, FENCE), (train, TRAIN)],
        'rail': 0x0C,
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
    # The bank that paints the ground: two colours a row, for each era and for
    # day and night.
    g = table('Ground', ground)
    looks = [pal for era in ERAS for pal in era['ground']]
    for p, (one, two) in enumerate(looks):
        g += table(f'BandA{p}', one) + table(f'BandB{p}', two)
    (out / 'ground.inc').write_text(g)
    # The same facts for the tests.
    (out / 'model.json').write_text(json.dumps({
        'centre': CENTRE, 'feet': FEET, 'farZ': FAR_Z, 'runnerZ': RUNNER_Z,
        'spread': [spread(r) for r in range(ROWS)],
        'bend': [[bend(b, r) for r in range(ROWS)] for b in range(-BENDS, BENDS + 1)],
        'rowOf': [row_of(z) for z in range(FAR_Z + 1)],
        'sizeOf': [size_of(r) for r in range(ROWS)],
        'high': [[rows for _, _, rows in dims] for _, dims in ERAS[0]['kinds']],
        'eras': [e['name'] for e in ERAS],
    }))
    ptr, high, size, half, used = [], [], [], [], 0
    for _, dims in ERAS[0]['kinds']:
        for c, scale, rows in dims:
            ptr.append(64 + used)
            high.append(rows + 1)
            size.append(SCALE[scale])
            half.append(c * scale // 2)
            used += rows + 1
    a += table('PicPtr', ptr) + table('PicHigh', high) + table('PicSize', size) + table('PicHalf', half)
    for n, era in enumerate(ERAS):
        a += f'Skyline{n}\n' + table('', [v for t in era['skyline'] for v in playfield(t)])
    a += table('RailOf', [e['rail'] for e in ERAS])
    (out / 'bank0.inc').write_text(a)

    # What the drawing code reads. First what is the same in every era.
    b1 = ''
    for b in range(-BENDS, BENDS + 1):
        b1 += table(f'Turn{b + BENDS}', [nudge(bend(b, r) - bend(b, r + 1)) if r < 64 else 0 for r in range(ROWS)])
    b1 += table('LeftOut', [nudge(-(spread(r) - spread(r + 1))) if r < 64 else 0 for r in range(ROWS)])
    b1 += table('RightOut', [nudge(spread(r) - spread(r + 1)) if r < 64 else 0 for r in range(ROWS)])
    (out / 'bends.inc').write_text(b1)
    digits = []
    for k in list('0123456789') + ['coin']:
        digits += [bits(r) for r in FONT[k].split()][::-1]
    (out / 'digits.inc').write_text(table('Digits', digits))
    run, gap, where = [0] * 22, [0] * 48, []
    for f in (RUN1, RUN2, JUMP, FALL):
        where.append(len(run))
        run += [bits(r) for r in f.split()][::-1] + gap

    # Then the look of each era.
    for n, era in enumerate(ERAS):
        pics, cols, rail = [], [], era['rail']
        for draw, dims in era['kinds']:
            for c, scale, rows in dims:
                pic = draw(c, rows)[::-1]               # bottom row first
                assert len(pic) == rows and all(len(t.rstrip('.')) <= c for t, _ in pic), (n, draw, c, rows)
                # A blank row underneath, because pictures show a row late.
                pics += [0] + [bits(t) for t, _ in pic]
                cols += [k for _, k in pic] + [rail]
        assert len(pics) == used <= 192, len(pics)
        skies = [table(f'Sky{k}', t[::-1]) for k, t in enumerate(era['sky'])]    # last line first
        b2 = table('SkyInk', era['ink']) + table('Runner', run)
        b2 += 'RunnerColour\n' + table('', [rail] * 22 + era['clothes'][::-1] + [rail] * 65)
        # The pictures start 64 into a page. The skies fill the space before them.
        for sk, name, data in ((skies[0], 'Pics', pics), (skies[1], 'PicColours', cols)):
            b2 += '    ALIGN 256\n' + sk + f'    ds {64 - SKY_LINES},0\n' + table(name, data)
        (out / f'era{n}.inc').write_text(f'RAIL = ${rail:02X}\n' + b2)
    c = f'CENTRE = {CENTRE}\nFEET = {FEET}\nRUNNER_Z = {RUNNER_Z}\nFAR_Z = {FAR_Z}\nBENDS = {BENDS}\nSKY_LINES = {SKY_LINES}\n'
    c += ''.join(f'FRAME{i} = {w}\n' for i, w in enumerate(where)) + 'COLOUR0 = 22\nTABLES = $F590\n'
    (out / 'numbers.inc').write_text(c)


if __name__ == '__main__':
    main(sys.argv[1])
