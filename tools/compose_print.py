#!/usr/bin/env python3
"""The box, the cartridge's labels, and the web page's copies of the paintings.

    python3 tools/compose_print.py site/print

  box-front.png, box-back.png                  the box, 1500 by 2000 each
  points-and-crossings-box.pdf                 both, 5 by 6 2/3 inches a page
  label-front.png, label-end.png               2 3/4 by 3 3/8, and 2 3/4 by 9/16 inches
  points-and-crossings-labels-letter.pdf, -a4  both labels, twice, with crop marks
  box-front-small.jpg, box-back-small.jpg, label-front-small.jpg    for the web page
and site/assets/: hero.jpg, card.jpg (shown when somebody shares the link), name.svg and icon.svg.

All at 300 dots an inch. The labels have 1/8 inch of bleed round them, as cartridge makers ask for. The layout is the
studio's, from Mawkin's tool. The painting comes from an image model and has no lettering; the type is set here. The
name and the row of things to dodge are the cartridge's own, from tools/tables.py. The type is Barlow Condensed.
"""
import json
import os
import sys

from PIL import Image, ImageDraw, ImageFont

import posters as P
import tables as T

ROOT = P.ROOT
ART, SHOTS, ASSETS = (os.path.join(ROOT, *p) for p in (('art',), ('site', 'img'), ('site', 'assets')))
DPI, W, H = 300, 1500, 2000
BLACK, INK, SOFT, YELLOW, RED = (0, 0, 0), (236, 236, 236), (176, 176, 176), (252, 252, 84), (184, 50, 50)
ADDRESS = P.SITE
TAG = 'Three tracks. Which one?'
KIND = 'A running game for one player'


def font(size, w='Medium'):
    return ImageFont.truetype(os.path.join(ROOT, 'tools', 'fonts', f'BarlowCondensed-{w}.ttf'), size)


def middle(d, y, text, f, fill, w=W):
    d.text(((w - d.textlength(text, font=f)) / 2, y), text, font=f, fill=fill)


def wrap(d, text, f, width):
    lines, cur = [], ''
    for word in text.split():
        if cur and d.textlength(cur + ' ' + word, font=f) > width:
            lines.append(cur)
            cur = word
        else:
            cur = (cur + ' ' + word).strip()
    return lines + [cur]


def painting(name, w, h, focus=.5):
    """The painting cut to w by h, without its rough edges."""
    art = Image.open(os.path.join(ART, name)).convert('RGB')
    art = art.crop((26, 26, art.width - 26, art.height - 26))
    s = max(w / art.width, h / art.height)
    art = art.resize((round(art.width * s), round(art.height * s)), Image.LANCZOS)
    x, y = (art.width - w) // 2, round((art.height - h) * focus)
    return art.crop((x, y, x + w, y + h))


def name(width):
    """The name as the title page has it, as a picture with a clear ground."""
    im = Image.new('RGBA', (36 * 16, 105), (0, 0, 0, 0))
    d, y = ImageDraw.Draw(im), 0
    for text in T.TITLE:
        for r in range(5):
            t = '.'.join(T.BLOCKS[ch].split()[r] for ch in text)
            left = (36 - len(t)) / 2
            for x, on in enumerate(t):
                if on == 'X':
                    d.rectangle([(left + x) * 16, y * 2.5, (left + x + 1) * 16 - 1, (y + 4) * 2.5 - 1], fill=P.rgb(P.FADE[min(11, y * 12 // 42)]))
            y += 4
        y += 2
    im = im.crop(im.getbbox())
    return im.resize((width, round(im.height * width / im.width)), Image.NEAREST)


def sprite(place, kind, line):
    """A thing from the cartridge, `line` pixels to a TV line."""
    dims, i = {'fast': (T.BIG, 6), 'slow': (T.BIG, 6), 'fence': (T.FENCE, 6), 'ramp': (T.RAMP, 6), 'coin': (T.COIN, 6), 'bolt': (T.BOLT, 6)}[kind]
    rows = P.MODEL['pictures'][place][kind][i]['rows'][::-1]
    dot = dims[i][1] * 1.6 * line
    wide = max(len(t.rstrip('.')) for t, _ in rows)
    im = Image.new('RGBA', (round(wide * dot), round(len(rows) * 2 * line)), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    for y, (t, c) in enumerate(rows):
        for x, on in enumerate(t):
            if on == 'X':
                d.rectangle([round(x * dot), round(y * 2 * line), round((x + 1) * dot) - 1, round((y + 1) * 2 * line) - 1], fill=P.rgb(c))
    return im


ROW = [(0, 'fast'), (1, 'slow'), (2, 'slow'), (3, 'slow'), (0, 'coin'), (1, 'fast'), (2, 'fast'), (3, 'fast'), (0, 'bolt')]


def things(img, x0, x1, base, line, which=ROW):
    """Things to dodge and pick up, in a row, standing on `base`."""
    pics = [sprite(p, k, line) for p, k in which]
    gap = (x1 - x0 - sum(p.width for p in pics)) / (len(pics) - 1)
    x = x0
    for p in pics:
        img.paste(p, (round(x), base - p.height), p)
        x += p.width + gap


def box_front():
    img = Image.new('RGB', (W, H), BLACK)
    d = ImageDraw.Draw(img)
    pad = 70
    d.text((pad, 52), 'RetroVerse Studios', font=font(46, 'Bold'), fill=INK)
    d.text((W - pad, 52), KIND, font=font(46), fill=SOFT, anchor='ra')
    n = name(W - 2 * pad)
    img.paste(n, (pad, 130), n)
    y = 130 + n.height + 34
    d.text((pad, y - 14), TAG, font=font(76, 'Bold'), fill=INK)
    top, bottom = y + 98, H - 170
    img.paste(painting('box.png', W - 2 * pad, bottom - top, .72), (pad, top))
    middle(d, H - 138, 'Video game cartridge  ·  64K  ·  Joystick', font(42), INK)
    middle(d, H - 84, 'For the Atari 2600  ·  Not made or endorsed by Atari', font(42), SOFT)
    return img


BLURB = ('You are running along a railway, and you cannot stop. There are three tracks. Something is coming on one of them, '
         'there is a coin on another, and the next bend hides the rest. Change tracks, jump, or trust the ramp?')
POINTS = ['Five places by day and by night, and faster every lap',
          'A red rail means a train, before you can see it',
          'Ramps: look for the shadows before you leap',
          'The lightning bolt: double coins, if you can handle the speed',
          'A high-contrast picture for anyone who finds colours hard to tell apart',
          'Scan a code to see your whole run on your phone']
VIEWS = [('city.png', 'Get off the red rail'), ('safari.png', 'Coins in the air'),
         ('water-night.png', 'Jump the shark'), ('space.png', 'It comes in saucers, too')]


def box_back():
    img = Image.new('RGB', (W, H), BLACK)
    d = ImageDraw.Draw(img)
    pad = 70
    n = name(780)
    img.paste(n, (pad, 62), n)
    y = 62 + n.height + 30
    f = font(52)
    for t in wrap(d, BLURB, f, W - 2 * pad):
        d.text((pad, y), t, font=f, fill=INK)
        y += 60
    y += 18
    f = font(47)
    for p in POINTS:
        d.rectangle([pad, y + 20, pad + 22, y + 42], fill=YELLOW)
        d.text((pad + 46, y), p, font=f, fill=INK)
        y += 56
    y += 26
    gap, foot = 40, 330
    vw = (W - 2 * pad - gap) // 2
    vh = min(round(vw * .62), (H - foot - y) // 2 - 62)
    for k, (file, cap) in enumerate(VIEWS):
        shot = Image.open(os.path.join(SHOTS, file)).convert('RGB').crop((32, 18, 640, 392))
        w = min(vw, round(vh * 1.62))
        x0, y0 = pad + (k % 2) * (vw + gap) + (vw - w) // 2, y + (k // 2) * (vh + 62)
        img.paste(shot.resize((w, vh), Image.NEAREST), (x0, y0))
        d.text((x0, y0 + vh + 2), cap, font=font(40), fill=SOFT)
    things(img, pad, W - pad, H - 172, 2.3)
    middle(d, H - 148, f'Manual, guide and posters at {ADDRESS}', font(40, 'Bold'), YELLOW)
    middle(d, H - 98, 'Made with the help of generative AI models: the page says how', font(36), SOFT)
    middle(d, H - 54, 'For the Atari 2600  ·  Not made or endorsed by Atari', font(36), SOFT)
    return img


BLEED = DPI // 8


def label_front():
    w, h = round(2.75 * DPI) + 2 * BLEED, round(3.375 * DPI) + 2 * BLEED
    img = Image.new('RGB', (w, h), BLACK)
    d = ImageDraw.Draw(img)
    safe = BLEED + DPI // 8                     # keep the type an 1/8 inch inside the trim
    n = name(w - 2 * safe)
    img.paste(n, (safe, safe), n)
    top, bottom = safe + n.height + 26, h - safe - 58
    img.paste(painting('box.png', w, bottom - top, .86), (0, top))
    d.text((safe, h - safe - 40), 'RetroVerse Studios', font=font(36, 'Bold'), fill=INK)
    d.text((w - safe, h - safe - 40), 'For the Atari 2600', font=font(36), fill=INK, anchor='ra')
    return img


def label_end():
    w, h = round(2.75 * DPI) + 2 * BLEED, round(.5625 * DPI) + 2 * BLEED
    img = Image.new('RGB', (w, h), BLACK)
    d = ImageDraw.Draw(img)
    n = name(430)
    img.paste(n, (BLEED + 40, (h - n.height) // 2), n)
    things(img, BLEED + 520, w - BLEED - 45, (h + 74) // 2, 1.45, [(0, 'fast'), (0, 'coin'), (3, 'slow')])
    return img


def crops(d, x, y, w, h):
    for cx in (x + BLEED, x + w - BLEED):
        for cy in (y + BLEED, y + h - BLEED):
            sx, sy = (-1 if cx < x + w / 2 else 1), (-1 if cy < y + h / 2 else 1)
            d.line([(cx + sx * (BLEED + 12), cy), (cx + sx * (BLEED + 72), cy)], fill=BLACK, width=2)
            d.line([(cx, cy + sy * (BLEED + 12)), (cx, cy + sy * (BLEED + 72))], fill=BLACK, width=2)


def sheet(size, front, end):
    page = Image.new('RGB', size, (255, 255, 255))
    d = ImageDraw.Draw(page)
    d.text((150, 140), 'Points & Crossings: cartridge labels', font=font(52, 'Bold'), fill=BLACK)
    d.text((150, 210), 'Print at 100% (actual size). Cut on the crop marks. Front 2 3/4 x 3 3/8 in, end 2 3/4 x 9/16 in.', font=font(40), fill=(60, 60, 60))
    for k in range(2):
        x, y = 150 + k * (front.width + 200), 420
        for one in (front, end):
            page.paste(one, (x, y))
            crops(d, x, y, one.width, one.height)
            y += one.height + 200
    return page


def web():
    """The paintings at the size the page wants, the picture for shared links, the name and the icon."""
    painting('wide.png', 1292, 716).save(os.path.join(ASSETS, 'hero.jpg'), quality=84, optimize=True)
    card = painting('wide.png', 1200, 630, 1)
    dark = Image.new('RGB', card.size, BLACK)
    card.paste(dark.crop((0, 0, 1200, 214)), (0, 0))
    n = name(660)
    card.paste(n, (270, (214 - n.height) // 2), n)
    card.save(os.path.join(ASSETS, 'card.jpg'), quality=86, optimize=True)
    svg = P.name(100).replace('style="width:100.00mm;height:18.23mm"', 'xmlns="http://www.w3.org/2000/svg"').replace('role="img" aria-label="Points &amp; Crossings" ', '')
    assert 'xmlns' in svg, svg[:200]
    open(os.path.join(ASSETS, 'name.svg'), 'w').write(svg)
    rows = P.MODEL['pictures'][0]['coin'][6]['rows'][::-1]
    dots = ''.join(f'<rect x="{x * 1.6 * T.COIN[6][1]:.1f}" y="{y * 2}" width="{1.6 * T.COIN[6][1] + .1:.1f}" height="2.1" fill="{P.rgb(c)}"/>' for y, (t, c) in enumerate(rows) for x, on in enumerate(t) if on == 'X')
    wide = max(len(t.rstrip('.')) for t, _ in rows) * 1.6 * T.COIN[6][1]
    open(os.path.join(ASSETS, 'icon.svg'), 'w').write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 {-(wide - len(rows) * 2) / 2:.1f} {wide:.1f} {wide:.1f}" shape-rendering="crispEdges">{dots}</svg>')


def main(out):
    front, back, lf, le = box_front(), box_back(), label_front(), label_end()
    at = lambda f: os.path.join(out, f)
    front.save(at('box-front.png'))
    back.save(at('box-back.png'))
    front.save(at('points-and-crossings-box.pdf'), resolution=DPI, save_all=True, append_images=[back])
    lf.save(at('label-front.png'), dpi=(DPI, DPI))
    le.save(at('label-end.png'), dpi=(DPI, DPI))
    for paper, size in (('letter', (2550, 3300)), ('a4', (2480, 3508))):
        sheet(size, lf, le).save(at(f'points-and-crossings-labels-{paper}.pdf'), resolution=DPI)
    for file, im in (('box-front', front), ('box-back', back), ('label-front', lf)):
        im.resize((600, round(600 * im.height / im.width)), Image.LANCZOS).save(at(f'{file}-small.jpg'), quality=86)
    web()


if __name__ == '__main__':
    main(sys.argv[1])
