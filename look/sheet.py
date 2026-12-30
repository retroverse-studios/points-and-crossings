"""Draws the look sheet: things to dodge, under the console's real limits.

Every picture is 8 dots wide with one colour on each row. The console can
draw a dot 1, 2 or 4 units wide, so each is shown far, nearer and close.

    node look/palette.mjs && python3 look/sheet.py look/sheet-2.png
"""
import json
import sys
from PIL import Image, ImageDraw, ImageFont

PALETTE = json.load(open('build/palette.json'))


def rgb(c):
    return tuple(PALETTE[(c >> 1) % 128] if len(PALETTE) == 128 else PALETTE[c])


# Each picture, top row first: the dots, the colour, and how many rows of 24
# it stands for. A colour can be a list, which is used in turn, row by row.
ZEBRA = [0x0E, 0x0E, 0x00, 0x00]
ART = {
    'Elephant': [('...XXXX.', 0x08, 2), ('.XXXXXXX', 0x08, 3), ('X.XXXXXX', 0x08, 2), ('XXXXXXXX', 0x08, 4),
                 ('X.XXXXXX', 0x06, 5), ('X..XX.XX', 0x06, 5), ('XX.XX.XX', 0x04, 1)],
    'Lion': [('.XXX...X', 0x24, 2), ('XXXXX..X', 0x24, 2), ('X.XXX..X', 0x24, 2), ('XXXXX.X.', 0x24, 2),
             ('XXXXXXXX', 0x28, 3), ('.XXXXXXX', 0x28, 3), ('..XXXXXX', 0x28, 1), ('..XX..XX', 0x26, 4)],
    'Zebra': [('.X......', ZEBRA, 1), ('XXX.....', ZEBRA, 4), ('XXXX....', ZEBRA, 1), ('..XX....', ZEBRA, 2),
              ('..XXXXXX', ZEBRA, 7), ('..X.X..X', ZEBRA, 1), ('..X..X.X', ZEBRA, 5), ('..X..X.X', 0x00, 1)],
    'Giraffe': [('.X......', 0x22, 1), ('XXX.....', 0x2A, 2), ('..X.....', [0x2A, 0x2A, 0x22], 9), ('..XXXXX.', [0x2A, 0x2A, 0x22], 5),
                ('..X...X.', 0x2A, 8), ('..X...X.', 0x22, 1)],
    'Bicycle': [('...XX...', 0x44, 2), ('...XX...', 0x3C, 2), ('..XXX...', 0x86, 2), ('..XXXXX.', 0x86, 2), ('..XX..X.', 0x86, 2),
                ('...XXXX.', 0x04, 2), ('.XX.XXX.', 0x00, 1), ('X..X...X', 0x00, 5), ('.XX.XXX.', 0x00, 1)],
    'Train': [('.XXXXXX.', 0x06, 2), ('XXXXXXXX', 0x44, 2), ('.XX..XX.', 0x9C, 6), ('XXXXXXXX', 0x44, 4), ('XXXXXXXX', 0x1C, 3),
              ('XX....XX', 0x0E, 3), ('XXXXXXXX', 0x42, 3)],
    'Car': [('..XXXX..', 0x84, 2), ('.XX..XX.', 0x84, 4), ('XXXXXXXX', 0x86, 3), ('X.XXXX.X', 0x86, 2), ('XXXXXXXX', 0x86, 2), ('XX....XX', 0x00, 3)],
    'Person': [('...XX...', 0x22, 2), ('...XX...', 0x3C, 3), ('..XXXX..', 0x56, 2), ('.XXXXXX.', 0x56, 4), ('.X.XX.X.', 0x56, 3),
               ('.X.XX.XX', 0x04, 1), ('...XX.XX', 0x04, 3), ('..XXX...', 0x02, 2), ('..X.X...', 0x02, 2), ('.XX.XX..', 0x02, 2)],
    'Flying saucer': [('...XX...', 0x9E, 1), ('..XXXX..', 0x9C, 3), ('.XXXXXX.', 0x0A, 2), ('XXXXXXXX', 0x0E, 2), ('X.X..X.X', 0x1E, 2),
                      ('XXXXXXXX', 0x08, 1), ('..XXXX..', 0x06, 1)],
    'Alien': [('X......X', 0xCA, 1), ('.X....X.', 0xCA, 1), ('..XXXX..', 0xCA, 2), ('.XXXXXX.', 0xCA, 2), ('XX.XX.XX', 0xCA, 3), ('XXXXXXXX', 0xCA, 3),
              ('..X..X..', 0xC8, 2), ('.X.XX.X.', 0xC8, 2), ('X......X', 0xC8, 2)],
    'Rocket': [('...XX...', 0x46, 3), ('..XXXX..', 0x46, 1), ('..XXXX..', 0x0E, 3), ('..X..X..', 0x0E, 3), ('..XXXX..', 0x0E, 4), ('.XXXXXX.', 0x46, 2),
               ('XXXXXXXX', 0x46, 2), ('...XX...', 0x1E, 3), ('....X...', 0x2A, 2)],
    'Space rock': [('..XXXX..', 0x26, 1), ('.XXXXXX.', 0x26, 2), ('XXX.XXXX', 0x24, 3), ('XXXXXX.X', 0x24, 3), ('X.XXXXXX', 0x22, 3), ('.XXXX.X.', 0x22, 2),
                   ('..XXX...', 0x20, 1)],
    'Sailing boat': [('...X....', 0x0E, 2), ('...XX...', 0x0E, 3), ('...XXX..', 0x0E, 4), ('...XXXX.', 0x0E, 4), ('...XXXXX', 0x0E, 3), ('...X....', 0x22, 1),
                     ('XXXXXXXX', 0x44, 2), ('.XXXXXX.', 0x44, 2)],
    'Speedboat': [('..XXXX..', 0x9C, 2), ('.XXXXXX.', 0x0E, 1), ('XXXXXXXX', 0x0E, 2), ('XXXXXXXX', 0x46, 2), ('.XXXXXX.', 0x0E, 2), ('..XXXX..', 0x0E, 2),
                  ('XX.XX.XX', 0x9E, 2)],
    'Shark': [('....X...', 0x06, 2), ('...XX...', 0x06, 2), ('..XXX...', 0x06, 3), ('.XXXX...', 0x06, 3), ('XXXXXXX.', 0x9E, 1)],
    'Octopus': [('..XXXX..', 0x46, 2), ('.XXXXXX.', 0x46, 3), ('.X.XX.X.', 0x46, 3), ('.XXXXXX.', 0x46, 3), ('..XXXX..', 0x44, 2),
                ('XXXXXXXX', 0x44, 3), ('X.X..X.X', 0x44, 3), ('X.X..X.X', 0x44, 1), ('.X.XX.X.', 0x44, 2)],
    'ramp': [('......XX', 0x2E, 3), ('....XXXX', 0x2C, 3), ('..XXXXXX', 0x2A, 3), ('XXXXXXXX', 0x28, 3)],
    'coin': [('..XXXX..', 0x1E, 2), ('.XXXXXX.', 0x1E, 2), ('.XX..XX.', 0x1C, 3), ('.XXXXXX.', 0x1A, 2), ('..XXXX..', 0x1A, 2)],
    'Skier': [('...XX...', 0x44, 2), ('...XX...', 0x3C, 2), ('..XXXX..', 0x56, 2), ('.XXXXXX.', 0x56, 2), ('X.XXXX.X', 0x56, 3), ('X..XX..X', 0x02, 3),
              ('X.X..X.X', 0x02, 4), ('..X..X..', 0x46, 4)],
    'Snowman': [('..XXXX..', 0x00, 1), ('..XXXX..', 0x00, 2), ('.XXXXXX.', 0x00, 1), ('..X.X...', 0x0E, 2), ('..XXXX..', 0x0E, 2), ('.XXXXX..', 0x46, 2),
                ('.XX.XXX.', 0x0C, 2), ('XXXXXXXX', 0x0C, 3), ('XXX.XXXX', 0x0C, 3), ('XXXXXXXX', 0x0C, 2), ('.XXXXXX.', 0x0A, 1)],
    'Pine tree': [('...XX...', 0xD4, 3), ('..XXXX..', 0xD4, 3), ('...XX...', 0xD2, 1), ('..XXXX..', 0xD2, 3), ('.XXXXXX.', 0xD2, 3), ('..XXXX..', 0xD2, 1),
                  ('.XXXXXX.', 0xD0, 3), ('XXXXXXXX', 0xD0, 3), ('...XX...', 0x22, 3)],
    'Fallen log': [('.X......', 0x24, 1), ('.XXXXXXX', 0x24, 2), ('X.XXXXXX', 0x22, 3), ('.XXXXXXX', 0x20, 2)],
}
PLACES = [
    ('SAFARI', (0x2E, 0x18, 0x1A), ['Elephant', 'Lion', 'Zebra', 'Giraffe']),
    ('CITY AND COUNTRY', (0x9C, 0xD6, 0xDA), ['Train', 'Car', 'Bicycle', 'Person']),
    ('SPACE', (0x00, 0x50, 0x52), ['Flying saucer', 'Alien', 'Rocket', 'Space rock']),
    ('WATER', (0x9E, 0x94, 0x96), ['Sailing boat', 'Speedboat', 'Shark', 'Octopus']),
    ('MOUNTAINS', (0x9A, 0x9E, 0xAE), ['Skier', 'Snowman', 'Pine tree', 'Fallen log']),
]


def rows_of(name, size):
    """The picture's rows at one of the three sizes. Close up is 24 rows."""
    full = []
    for dots, colour, n in ART[name]:
        for k in range(n):
            c = colour[len(full) % len(colour)] if isinstance(colour, list) else colour
            full.append((dots, c))
    n = max(3, round(len(full) * size))
    return [full[int((i + 0.5) * len(full) / n)] for i in range(n)]


SX, SY, W, H = 5, 3, 80, 66                             # a unit on the sheet, a panel
HEAD, LABEL = 40, 34


def main(out):
    def font(n):
        return ImageFont.truetype('/System/Library/Fonts/Helvetica.ttc', n)
    tall = H * SY + LABEL
    sheet = Image.new('RGB', (4 * W * SX + 60 + W * SX, len(PLACES) * (tall + HEAD) + 10), (16, 16, 18))
    d = ImageDraw.Draw(sheet)
    number = 0
    for p, (place, (sky, dark, light), names) in enumerate(PLACES):
        y0 = p * (tall + HEAD) + 8
        d.text((10, y0 + 4), place, font=font(24), fill=(255, 255, 255))
        for k, name in enumerate(names + ['Ramp, and coins in the air']):
            number += name in names
            px = Image.new('RGB', (W, H))
            q = px.load()
            for y in range(H):                          # sky, then bands that widen
                c = sky if y < 8 else dark if (y < 11 or 14 <= y < 19 or 27 <= y < 42) else light
                for x in range(W):
                    q[x, y] = rgb(c)

            def draw(name, size, wide, left, foot):
                art = rows_of(name, size)
                for r, (dots, c) in enumerate(art):
                    for col, ch in enumerate(dots):
                        if ch == 'X':
                            for dx in range(wide):
                                for dy in range(2):
                                    q[left + col * wide + dx, foot - (len(art) - r) * 2 + dy] = rgb(c)
            if name in names:
                for size, wide, left, foot in ((0.25, 1, 5, 20), (0.5, 2, 18, 36), (1, 4, 42, 62)):
                    draw(name, size, wide, left, foot)
            else:                                       # the ramp, then coins, each over its own shadow
                draw('ramp', 1, 4, 4, 62)
                for size, wide, left, foot, lift in ((0.8, 4, 42, 61, 26), (0.3, 1, 16, 24, 6)):
                    draw('coin', size, wide, left, foot - lift)
                    for x in range(2 * wide, 6 * wide):
                        q[left + x, foot - 1] = q[left + x, foot] = rgb(0x00)
            x0 = 10 + k * (W * SX + 10)
            sheet.paste(px.resize((W * SX, H * SY), Image.NEAREST), (x0, y0 + HEAD - 4))
            d.text((x0 + 4, y0 + HEAD + H * SY), f'{number}  {name}' if name in names else name, font=font(21), fill=(225, 225, 225))
    sheet.save(out)
    print(sheet.size)


if __name__ == '__main__':
    main(sys.argv[1])
