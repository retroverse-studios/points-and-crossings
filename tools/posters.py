#!/usr/bin/env python3
"""The two posters, A3, and small ones for the web page.

    make && node tools/shots.mjs && python3 tools/posters.py site/print

  points-and-crossings-places-a3.pdf    the five places, by day and by night
  points-and-crossings-things-a3.pdf    everything there is on the track, place by place
  poster-places-small.jpg, poster-things-small.jpg

Every picture is the cartridge's own: the places are screens taken from it, and
the things are drawn dot by dot from the tables it is built from. Chrome makes
the PDFs, so every dot stays sharp at any size. Needs Chrome and pdftoppm.
"""
import base64
import json
import os
import subprocess
import sys
import tempfile
import time

import tables as T

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CHROME = os.environ.get('CHROME', '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome')
SITE = 'points-and-crossings.retroverse.studio'
HEX = json.load(open(os.path.join(ROOT, 'tools', 'palette.json')))
MODEL = json.load(open(os.path.join(ROOT, 'build', 'gen', 'model.json')))
FADE = [0x0E, 0x1E, 0x1E, 0x1C, 0x1A, 0x1A, 0x2A, 0x28, 0x38, 0x36, 0x46, 0x44]
NAMES = {
    'city': ('The city', 'Train', 'Person', 'Barrier'),
    'safari': ('Safari', 'Elephant', 'Zebra', 'Log'),
    'water': ('The water', 'Speedboat', 'Octopus', 'Shark'),
    'mountain': ('The mountain', 'Skier', 'Snowman', 'Log'),
    'space': ('Space', 'Flying saucer', 'Alien', 'Barrier'),
}


def rgb(v):
    return HEX[v >> 1]


def data(path, kind):
    return f'data:{kind};base64,' + base64.b64encode(open(path, 'rb').read()).decode()


def dots(cells, w, h, wide, extra=''):
    """Cells of (x, y, w, h, colour) as an SVG that is `wide` mm across."""
    body = ''.join(f'<rect x="{x}" y="{y}" width="{a}" height="{b}" fill="{c}"/>' for x, y, a, b, c in cells)
    return f'<svg {extra} style="width:{wide:.2f}mm;height:{wide * h / w:.2f}mm" viewBox="0 0 {w} {h}" shape-rendering="crispEdges">{body}</svg>'


def sprite(pic, dot, mm):
    """A picture from the tables: rows from the bottom up, `dot` console dots to a cell. mm: millimetres to a TV line.
    A dot on a television is about 1.6 times as wide as a line is high."""
    rows = pic[::-1]
    wide = max(len(t.rstrip('.')) for t, _ in rows)
    cells = [(x * dot * 1.6, y * 2, dot * 1.6 + .05, 2.05, rgb(c)) for y, (t, c) in enumerate(rows) for x, on in enumerate(t) if on == 'X']
    return dots(cells, wide * dot * 1.6, len(rows) * 2, wide * dot * 1.6 * mm)


def runner(place, mm, pose=0):
    p = T.PLACES[place]
    rows = p.get('frames', (T.RUN1, T.RUN2, T.JUMP, T.FALL))[pose].split()
    return sprite(list(zip(rows, p['clothes']))[::-1], 2, mm)


def name(mm):
    """The name as the title page has it: a block is 6.4 by 4."""
    cells, y = [], 0
    for text in T.TITLE:
        for r in range(5):
            t = '.'.join(T.BLOCKS[ch].split()[r] for ch in text)
            left = (36 - len(t)) / 2
            for x, on in enumerate(t):
                if on == 'X':
                    cells.append(((left + x) * 6.4, y, 6.45, 4.05, rgb(FADE[min(11, y * 12 // 42)])))
            y += 4
        y += 2
    return dots(cells, 36 * 6.4, 42, mm, 'role="img" aria-label="Points &amp; Crossings"')


CSS = '''
@font-face { font-family:B; font-weight:500; src:url(%s); }
@font-face { font-family:B; font-weight:700; src:url(%s); }
@page { size:297mm 420mm; margin:0; }
* { box-sizing:border-box; margin:0; }
html, body { width:297mm; height:420mm; }
body { background:#000; color:#ececec; font:500 5.2mm/1.3 B; -webkit-print-color-adjust:exact; print-color-adjust:exact; }
svg { display:block; }
''' % tuple(data(os.path.join(ROOT, 'tools', 'fonts', f'BarlowCondensed-{w}.ttf'), 'font/ttf') for w in ('Medium', 'Bold'))
FOOT = f'<p class="foot">For the Atari 2600 &nbsp;·&nbsp; <b>{SITE}</b> &nbsp;·&nbsp; RetroVerse Studios</p>'


def places():
    html = ''
    for p in ('city', 'safari', 'water', 'mountain', 'space'):
        title = NAMES[p][0]
        pics = ''.join(f'<div class="v"><img src="{data(os.path.join(ROOT, "site", "img", f), "image/png")}"></div>' for f in (f'{p}.png', f'{p}-night.png'))
        html += f'<section><h2>{title}</h2>{pics}</section>'
    # The picture without the score and the stars, and without the black edge.
    css = CSS + '''
    body { padding:11mm 37mm 0; }
    .name { display:flex; justify-content:center; margin-bottom:8mm; }
    section { display:grid; grid-template-columns:9mm 1fr 1fr; gap:0 4mm; margin-bottom:4mm; }
    h2 { writing-mode:vertical-rl; transform:rotate(180deg); text-align:center; font:700 8mm/9mm B; letter-spacing:.4mm; color:#fcfc54; }
    .v { position:relative; overflow:hidden; height:63mm; }
    .v img { position:absolute; width:105.3%; left:-5.3%; top:-5mm; height:74.7mm; image-rendering:pixelated; }
    .foot { text-align:center; margin-top:7mm; font-size:6mm; color:#b8b8b8; }
    .foot b { color:#ececec; }
    '''
    return f'<!doctype html><meta charset="utf-8"><style>{css}</style><div class="name">{name(176)}</div>{html}{FOOT}'


def things():
    M = MODEL['pictures']
    big = {k: {'fast': (T.BIG, 6), 'slow': (T.BIG, 6), 'fence': (T.FENCE, 6), 'ramp': (T.RAMP, 6), 'coin': (T.COIN, 6), 'bolt': (T.BOLT, 6)}[k] for k in ('fast', 'slow', 'fence', 'ramp', 'coin', 'bolt')}

    def pic(place, k, mm):
        dims, i = big[k]
        return sprite(M[place][k][i]['rows'], dims[i][1], mm)
    html = ''
    for n, p in enumerate(('city', 'safari', 'water', 'mountain', 'space')):
        title, fast, slow, low = NAMES[p]
        a, b = (rgb(x[30]) for x in T.PLACES[n]['ground'][0])
        cells = ''.join(f'<div class="c"><div class="s">{art}</div><b>{word}</b></div>' for art, word in (
            (runner(n, .84), 'You'), (pic(n, 'fast', .84), fast), (pic(n, 'slow', .84), slow), (pic(n, 'fence', .84), low)))
        html += f'<section style="--a:{a};--b:{b}"><h2>{title}</h2>{cells}</section>'
    prizes = ''.join(f'<div class="p">{pic(0, k, m)}<p><b>{w}</b><br>{t}</p></div>' for k, m, w, t in (
        ('coin', .84, 'Coin', '50 make a star, and a star is a second chance'),
        ('ramp', .84, 'Ramp', 'Throws you up. Look for shadows behind it first'),
        ('bolt', .84, 'Bolt', 'Five seconds faster, and coins count double')))
    css = CSS + '''
    body { padding:13mm 0 0; }
    .name { display:flex; justify-content:center; margin-bottom:7mm; }
    .head, section { display:grid; grid-template-columns:20mm repeat(4,1fr); padding-right:8mm; }
    .head { font-size:6.4mm; line-height:1.15; text-align:center; color:#fcfc54; margin-bottom:3mm; align-items:end; }
    section { height:57mm; background:linear-gradient(var(--a) 0 9%,var(--b) 9% 21%,var(--a) 21% 40%,var(--b) 40% 66%,var(--a) 66%); margin-bottom:2mm; color:#000; }
    h2 { writing-mode:vertical-rl; transform:rotate(180deg); text-align:center; font:700 9mm/20mm B; color:#ececec; background:#000; }
    .c { display:flex; flex-direction:column; align-items:center; justify-content:flex-end; padding-bottom:2.5mm; }
    .s { flex:1; display:flex; align-items:flex-end; padding-bottom:2mm; }
    .c b { font:700 6mm/1.35 B; background:#000; color:#ececec; padding:0 3mm; }
    .prizes { display:grid; grid-template-columns:repeat(3,1fr); gap:7mm; padding:6mm 14mm 0; }
    .p { display:flex; align-items:center; gap:5mm; }
    .p svg { flex:none; } .p b { font-size:7mm; color:#fcfc54; }
    .foot { text-align:center; margin-top:8mm; font-size:6mm; color:#b8b8b8; }
    .foot b { color:#ececec; }
    '''
    head = '<div class="head"><span></span><span></span><span>Comes at you.<br>Go round it</span><span>Stays where it is.<br>Go round it</span><span>Low enough<br>to jump</span></div>'
    return f'<!doctype html><meta charset="utf-8"><style>{css}</style><div class="name">{name(176)}</div>{head}{html}<div class="prizes">{prizes}</div>{FOOT}'


def main(out):
    for key, html in (('places', places()), ('things', things())):
        with tempfile.TemporaryDirectory() as tmp:
            page, pdf = os.path.join(tmp, 'p.html'), os.path.join(out, f'points-and-crossings-{key}-a3.pdf')
            open(page, 'w').write(html)
            began = time.time()
            subprocess.run([CHROME, '--headless', '--disable-gpu', '--no-pdf-header-footer', f'--user-data-dir={tmp}/c', f'--print-to-pdf={pdf}', 'file://' + page], capture_output=True, timeout=90)
            assert os.path.exists(pdf) and os.path.getmtime(pdf) >= began - 2, 'Chrome made no PDF'      # it can end with an error after a good one
            pages = subprocess.run(['pdfinfo', pdf], capture_output=True, text=True).stdout
            assert 'Pages:           1' in pages, pages
            subprocess.run(['pdftoppm', '-r', '73', '-jpeg', '-jpegopt', 'quality=88', '-singlefile', pdf, os.path.join(out, f'poster-{key}-small')], check=True)
        print(pdf, os.path.getsize(pdf) // 1024, 'K')


if __name__ == '__main__':
    main(sys.argv[1])
