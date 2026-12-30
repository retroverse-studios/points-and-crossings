"""The page called HOW TO PLAY, as a picture for src/how.inc, and the QR code behind it.

    python3 tools/how.py OUT.inc       the picture, its colours and the code, for the cartridge
    python3 tools/how.py OUT.png       how the page will look

96 dots by 80 rows, each row two lines of the screen, with a colour for every row. Five parts, each a small
picture and two lines of words, and a line at the bottom that says what the button and the stick do.
"""
import json, os, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path[:0] = [os.path.join(ROOT, 'tools')]
import qr                                   # noqa: E402

WIDE, HIGH = 96, 80
WORDS_AT = 17
# Short, so its squares are big, and only a signpost, so the manual can move without a new cartridge: site/M.html.
ADDRESS = 'HTTPS://POINTS-AND-CROSSINGS.RETROVERSE.STUDIO/M'

SMALL = {
    'A': '.X. X.X XXX X.X X.X', 'B': 'XX. X.X XX. X.X XX.', 'C': '.XX X.. X.. X.. .XX', 'D': 'XX. X.X X.X X.X XX.',
    'E': 'XXX X.. XX. X.. XXX', 'F': 'XXX X.. XX. X.. X..', 'G': '.XX X.. X.X X.X .XX', 'H': 'X.X X.X XXX X.X X.X',
    'I': 'X X X X X', 'J': '..X ..X ..X X.X .X.', 'K': 'X.X X.X XX. X.X X.X', 'L': 'X.. X.. X.. X.. XXX',
    'M': 'X...X XX.XX X.X.X X...X X...X', 'N': 'X..X XX.X X.XX X..X X..X', 'O': '.X. X.X X.X X.X .X.', 'P': 'XX. X.X XX. X.. X..',
    'R': 'XX. X.X XX. X.X X.X', 'S': '.XX X.. .X. ..X XX.', 'T': 'XXX .X. .X. .X. .X.', 'U': 'X.X X.X X.X X.X XXX',
    'V': 'X.X X.X X.X X.X .X.', 'W': 'X...X X...X X.X.X X.X.X .X.X.', 'Y': 'X.X X.X .X. .X. .X.', ' ': '. . . . .',
    '0': 'XXX X.X X.X X.X XXX', '5': 'XXX X.. XXX ..X XXX', ':': '. X . X .', ',': '.. .. .. .X X.', '.': '. . . . X',
}

STICK = '''
......X......
.....XXX.....
....XXXXX....
......X......
..X.......X..
.XX.......XX.
XXXXX...XXXXX
.XX.......XX.
..X.......X..
'''
TRAIN = '''
..XXXXXXXXX..
.XXXXXXXXXXX.
.X....X....X.
.X....X....X.
.XXXXXXXXXXX.
.XX.XXXXX.XX.
.XXXXXXXXXXX.
..XXXXXXXXX..
.XX.......XX.
'''
FLY = '''
.........XX..
........XXXX.
........XXXX.
.........XX..
.............
.............
......X......
...XXXX......
XXXXXXX..XXXX
'''
BOLT = '''
......XXXX...
.....XXXX....
....XXXX.....
...XXXXXXX...
.....XXXX....
....XXXX.....
...XXX.......
..XX.........
..X..........
'''
STAR = '''
......X......
.....XXX.....
.....XXX.....
XXXXXXXXXXXXX
..XXXXXXXXX..
...XXXXXXX...
...XXXXXXX...
..XXX...XXX..
.XX.......XX.
'''
# White is what is so, yellow what to do or to get, as on the strip. The red rail is red and the bolt is blue, as on the track.
PARTS = [
    (0x0E, STICK, 'STICK: CHANGE TRACK', 'UP OR FIRE: JUMP'),
    (0x4A, TRAIN, 'A RED RAIL: GET OFF,', 'SOMETHING IS COMING'),
    (0x2C, FLY, 'A RAMP: GOOD IF THE', 'COINS HAVE SHADOWS'),
    (0x9C, BOLT, 'A BOLT: FASTER, AND', 'COINS COUNT DOUBLE'),
    (0x1E, STAR, '50 COINS: A STAR.', 'IT SAVES YOU ONCE'),
]
FOOT, LEFT, RIGHT = 0x1C, 'FIRE: BACK', 'DOWN: MANUAL'


def line(text):
    out = ['.'.join(r) for r in zip(*(SMALL[ch].split() for ch in text))]
    return out


def page():
    """-> 80 rows of 96 dots, and each row's colour"""
    dots, ink = [['.'] * WIDE for _ in range(HIGH)], [FOOT] * HIGH

    def put(rows, y, x, colour):
        for k, r in enumerate(rows):
            assert x + len(r) <= WIDE, (r, x + len(r))
            dots[y + k][x:x + len(r)] = r
            ink[y + k] = colour
    for n, (colour, icon, one, two) in enumerate(PARTS):
        y = 14 * n
        put(icon.split(), y + 1, 0, colour)
        put(line(one), y, WORDS_AT, colour)
        put(line(two), y + 6, WORDS_AT, colour)
    put(line(LEFT), HIGH - 6, 0, FOOT)
    put(line(RIGHT), HIGH - 6, WIDE - len(line(RIGHT)[0]), FOOT)
    for r in range(HIGH - 2, -1, -1):       # the colour comes halfway down its row, so the blank row above has it already
        if 'X' not in dots[r]:
            ink[r] = ink[r + 1]
    return [''.join(r) for r in dots], ink


def code():
    """The squares, from the top row."""
    return qr.code(3, qr.alnum(ADDRESS))


def table(name, vals):
    return name + '\n' + ''.join('    .byte ' + ','.join(f'${v:02X}' for v in vals[i:i + 16]) + '\n' for i in range(0, len(vals), 16))


def main(out):
    dots, ink = page()
    if out.endswith('.png'):
        from PIL import Image
        hexes = json.load(open(os.path.join(ROOT, 'tools', 'palette.json')))
        im = Image.new('RGB', (WIDE + 8, HIGH + 8))
        for y, r in enumerate(dots):
            for x, d in enumerate(r):
                if d == 'X':
                    h = hexes[ink[y] >> 1]
                    im.putpixel((x + 4, y + 4), tuple(int(h[i:i + 2], 16) for i in (1, 3, 5)))
        im.resize((im.width * 7, im.height * 8), 0).save(out)
        return
    g = '; Made by tools/how.py. Do not edit. Twelve strips of 8 dots, the bottom row first, three to a page.\n'
    for s in range(12):
        if s % 3 == 0:
            g += '    ALIGN 256\n'
        g += table(f'How{s}', [int(r[s * 8:s * 8 + 8].replace('.', '0').replace('X', '1'), 2) for r in reversed(dots)])
    squares = code()
    g += '    ALIGN 256\n' + table('HowInk', ink[::-1])
    g += f'; {ADDRESS} as a QR code: six strips of playfield, each from the bottom row up.\nCODE_N = {len(squares)}\n'
    g += table('HowCode', qr.picture(3, squares))
    open(out, 'w').write(g)
    json.dump({'dots': dots, 'ink': ink, 'code': squares, 'address': ADDRESS}, open(out.replace('.inc', '.json'), 'w'))


if __name__ == '__main__':
    main(sys.argv[1])
