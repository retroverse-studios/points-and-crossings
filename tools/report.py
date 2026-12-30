"""The report of a run: what its link holds after the #, and what src/report.inc needs to show it.

    python3 tools/report.py LINK         read one back

The report page (site/points-and-crossings in the reports repo) reads the same letters.

The first letter is the game: T, for tracks. Then a string of bits, high bit first, five to a
letter, 175 in all. The letters are 0 to 9 and A to V, for 0 to 31.

  10 x 6   the coins picked up in each of the first ten places, 63 at most
  8, 8, 8  the coins picked up in the whole run, and the coins that came along: the last two figures
           of each, and then the hundreds of both, a figure in four bits each
  4        bolts taken, 15 at most
  4        ramps taken with coins in the air behind them, 15 at most
  3        ramps taken with the coins on the track, 7 at most
  8        jumps, two figures, 99 at most
  2        what ended the run: 1 something low, 2 something fast, 3 something that stands there
  4        crashes, 15 at most. All but the last one used up a star
  4 x 11   the first four crashes: 5 bits the hundreds of the distance, 31 at most, 2 what it was,
           as above, 4 the tens of the distance. Noughts if there were fewer
  2        the edition of the rules (EDITION)
  4        where the run started: the place, times two, and 1 more at night
  16       how far, four figures
  5        a check, a letter of its own: from 0, for every letter, five times what it was and the
           letter, the low 5 bits. One wrong letter always shows

A place is a hundred steps long and the places follow each other, so the start and a distance say
where a thing happened. A coin counts once here, also with a bolt.
"""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path[:0] = [os.path.join(ROOT, 'tools')]
import qr                                   # noqa: E402

EDITION = 1
GAME = 'T'
SITE = 'HTTPS://REPORTS.RETROVERSE.STUDIO/'      # every cartridge has this in it, so it must not change
LETTERS = '0123456789ABCDEFGHIJKLMNOPQRSTUV'
KIND = '3L'
FIELDS = [6] * 10 + [8, 8, 8, 4, 4, 3, 8, 6] + [5, 6] * 4 + [6, 8, 8]       # in the order the cartridge keeps them
STATS = 26                                  # of those, the ones it counts during a run
assert sum(FIELDS) == 175 and len(FIELDS) == STATS + 3
LOW, FAST, STILL = 1, 2, 3
CRASHES = 4


def bcd(v):
    return int(str(v), 16)


def pack(r):
    """r: places (ten), coins, seen, bolts, ramps, decoys, jumps, crashes [(distance, kind)], start, far."""
    c, first = r['crashes'], r['crashes'][:CRASHES]
    v = list(r['places']) + [bcd(r['coins'] % 100), bcd(r['seen'] % 100), r['coins'] // 100 << 4 | r['seen'] // 100,
                             r['bolts'], r['ramps'], r['decoys'], bcd(r['jumps']), c[-1][1] << 4 | min(15, len(c))]
    for far, kind in first:
        v += [min(31, far // 100), kind << 4 | far // 10 % 10]
    v += [0, 0] * (CRASHES - len(first)) + [EDITION << 4 | r['start'], bcd(r['far'] // 100), bcd(r['far'] % 100)]
    return v


def letters(values):
    bits = ''.join(f'{v:0{n}b}' for v, n in zip(values, FIELDS, strict=True))
    assert len(bits) == 175, values
    v = [int(bits[i:i + 5], 2) for i in range(0, 175, 5)]
    c = 0
    for x in v:
        c = 5 * c + x & 31
    return GAME + ''.join(LETTERS[x] for x in v + [c])


def link(r):
    return letters(pack(r))


def read(text):
    assert text[0] == GAME and len(text) == 37
    v = [LETTERS.index(x) for x in text[1:]]
    c = 0
    for x in v[:-1]:
        c = 5 * c + x & 31
    assert c == v[-1], 'a wrong letter'
    bits, out = ''.join(f'{x:05b}' for x in v[:-1]), []
    for n in FIELDS:
        out.append(int(bits[:n], 2))
        bits = bits[n:]
    return out


def code(text):
    return qr.code(KIND, qr.alnum(SITE) + qr.octets('#') + qr.alnum(text))


# ------------------------------------------------------------------ the cartridge's tables
EXTRA = {
    'K': 'X..X X.X. XX.. XX.. X.X. X.X. X..X', 'Z': 'XXXX ...X ..X. .X.. X... X... XXXX',
    'J': '..X ..X ..X ..X ..X X.X .X.', ':': '. . X . X . .', 'a': '.X. X.X X.X XXX X.X X.X X.X',
    '0': '.XX. X..X X..X X..X X..X X..X .XX.', '1': '.X. XX. .X. .X. .X. .X. XXX',
}
NAMES = {'city': ('BARRIER', 'TRAIN', 'PERSON'), 'safari': ('LOG', 'ELEPHANT', 'ZEBRA'), 'water': ('SHARK', 'SPEEDBOAT', 'OCTOPUS'),
         'mountain': ('LOG', 'SKIER', 'SNOWMAN'), 'space': ('BARRIER', 'SAUCER', 'ALIEN')}
# The labels are three strips wide, or two for the first, which has four figures.
LABELS = ['FAR', 'COINS', 'STARS', 'JUMPS', 'RaMPS', 'BOLTS']
# YOUR RUN, the labels, ENDED BY; and then what it was, and what to do now. White is what is so, yellow is what to do.
INKS = [0x2A] + [0x0E] * 6 + [0x0A, 0x0E, 0x1E]


def strip_of(column):
    """Where the console keeps a column of the squares, and its bit there. The first column is the fifth of the
    playfield's forty; the last one shares a byte with the four in the middle, so that four strips of 29 will do."""
    x = column + 4
    k, bit = (0, 0x80 >> (x - 4)) if x < 12 else (1, 1 << (x - 12)) if x < 20 else (3, 0x10 << (x - 20)) if x < 24 else (2, 0x80 >> (x - 24)) if x < 32 else (3, 1)
    return (0, 29, 58, 99)[k], bit


def write(out, table, font, places):
    n, _, (size,), ec = qr.SIZES[KIND]
    head = qr.alnum(SITE) + qr.octets('#') + '0010' + qr.number(37, 9)
    fixed, first = len(head) // 8, head[len(head) // 8 * 8:]
    assert len(head) + 18 * 11 + 6 + 3 == size * 8 and len(first) == 1
    start = [int(head[i * 8:i * 8 + 8], 2) for i in range(fixed)]
    path = qr.path(KIND)
    # The code of a message with nothing in it but its beginning.
    g = qr.empty(KIND)
    for byte, spots in zip(start, path):
        for i, at in enumerate(spots):
            g[at] ^= bool(byte >> (7 - i) & 1)
    base = [0] * 128
    for r in range(n):
        for c in range(n):
            if g[r, c]:
                at, bit = strip_of(c)
                base[at + n - 1 - r] |= bit
    a = f'QR_N = {n}\nQR_EC = {ec}\nQR_HEAD = {2 + int(first)}\nQR_BYTES = {size - fixed}\nQR_GAME = {qr.ALNUM.index(GAME)}\nEDITION = {EDITION}\n'
    a += table('QrBase', base[:87] + base[99:]) + table('QrStart', qr.correction(start, ec))
    a += table('QrGen', [qr.LOG[v] for v in qr.generator(ec)]) + table('QrBits', FIELDS)
    a += table('QrTimesLo', [45 * i & 255 for i in range(32)]) + table('QrTimesHi', [45 * i >> 8 for i in range(32)])
    where = []
    for spots in path[fixed:]:
        for r, c in spots:
            at, bit = strip_of(c)
            where += [at + n - 1 - r, bit]
    a += table('QrPath', where) + table('QrLog', qr.LOG)
    with open(os.path.join(out, 'report_powers.inc'), 'w') as f:            # it fills a page, in front of the program
        f.write('; made by tools/report.py. Do not edit.\n' + table('QrExp', qr.EXP))
    # The words: six strips each, seven rows, the bottom row first.
    font = font | EXTRA

    def dots(text, wide, centre=True):
        rows = ['.'.join(font[ch].split()[r] for ch in text) for r in range(7)]
        left = (wide - len(rows[0])) // 2 if centre else 0
        assert len(rows[0]) <= wide, (text, len(rows[0]))
        return [('.' * left + t).ljust(wide, '.') for t in rows]

    def strips(rows):
        return [int(rows[r][k:k + 8].replace('.', '0').replace('X', '1'), 2) for k in range(0, len(rows[0]), 8) for r in range(6, -1, -1)]
    names = sorted({w for p in places for w in NAMES[p]})
    texts = [('YOUR RUN', 48)] + [(t, 24) for t in LABELS] + [('ENDED BY', 48), ('FIRE: RUN', 48), ('DOWN: CODE', 48)] + [(w, 48) for w in names]
    shown = [dots(t, wide, wide == 48) for t, wide in texts]
    for i, rows in enumerate(shown):
        t = strips(rows)
        a += f'    KEEP {len(t)}\n' + table(f'Text{i}', t)
    order = range(len(texts))
    a += 'TextLo .byte ' + ','.join(f'<Text{i}' for i in order) + '\nTextHi .byte ' + ','.join(f'>Text{i}' for i in order) + '\n'
    at = {t: i for i, (t, _) in enumerate(texts)}
    a += f"T_RUN = {at['FIRE: RUN']}\nT_CODE = {at['DOWN: CODE']}\n"
    a += table('NameOf', [at[w] for p in places for w in NAMES[p]])
    a += table('RowText', list(range(8)) + [0x80, 0x81]) + table('RowInk', INKS)
    figures = [dots(d, 8) for d in '0123456789'] + [['.' * 8] * 7]
    a += '    KEEP 77\n' + table('Figures', [v for f in figures for v in strips(f)]) + 'FigureLo .byte ' + ','.join(f'<[Figures+{7 * i}]' for i in range(11)) + '\n'
    with open(os.path.join(out, 'report_tables.inc'), 'w') as f:
        f.write('; made by tools/report.py. Do not edit.\n' + a)
    return {'texts': {t: s for (t, _), s in zip(texts, shown)}, 'figures': figures, 'names': [list(NAMES[p]) for p in places], 'inks': INKS,
            'site': SITE, 'fields': FIELDS, 'stats': STATS, 'edition': EDITION}


if __name__ == '__main__':
    v = read(sys.argv[1].split('#')[-1])
    print(v)
