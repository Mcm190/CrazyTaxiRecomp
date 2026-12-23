#!/usr/bin/env python3
"""Draws the launcher's backdrop (launcher/backdrop.png) and the icons (res/) with rsvg-convert and magick.

    tools/make_art.py

All of it is original vector art made here; nothing comes from the game."""
import pathlib, random, re, subprocess
R = pathlib.Path(__file__).resolve().parent.parent
W, H = 1920, 1080
rnd = random.Random(7)
o = []
def rect(x, y, w, h, c, extra=''): o.append(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" fill="{c}" {extra}/>')

# Sky: flat bands, as in the shared launcher theme, turned into a sunset.
bands = ['#0b1030', '#121743', '#1d1f59', '#30276d', '#4d2f7b', '#73387f', '#9f447b', '#ca566c', '#ec7257', '#fb9550', '#ffb84f']
edges = [0, 130, 245, 345, 430, 500, 560, 612, 656, 694, 726, 820]
for c, a, b in zip(bands, edges, edges[1:]): rect(0, a, W, b - a + 1, c)
for _ in range(70):
    rect(rnd.uniform(0, W), rnd.uniform(0, 330), *(2 * [rnd.choice([2, 2, 3])]), '#ffffff', f'opacity="{rnd.uniform(.25, .8):.2f}"')
o.append('<circle cx="1420" cy="640" r="150" fill="#ffe27a"/>')
for y, h, c in ((612, 5, 6), (648, 8, 7), (688, 12, 8)): rect(1268, y, 304, h, bands[c])

# Suspension bridge, far left.
def bridge(c):
    deck = 712
    rect(-20, deck, 760, 12, c)
    for x in (150, 520):
        for dx in (0, 34): rect(x + dx, 500, 12, 260, c)
        for y in (520, 575, 632): rect(x, y, 46, 9, c)
    for a, b, low in ((-160, 173, 640), (173, 543, 690), (543, 860, 690)):
        ya, yb = (505 if a > 0 else 690), (505 if b < 800 else 712)
        o.append(f'<path d="M{a} {ya} Q{(a + b) / 2} {low + 95 if a > 0 and b < 800 else low} {b} {yb}" fill="none" stroke="{c}" stroke-width="6"/>')
bridge('#5a2c66')

# Two rows of buildings with lit windows.
def skyline(base, lo, hi, c, lit, x=0, gap=None):
    while x < W:
        w = rnd.randint(58, 128); h = rnd.randint(lo, hi)
        if gap and gap[0] < x < gap[1]: h = int(h * .55)
        rect(x, base - h, w, h + 60, c)
        if rnd.random() < .35: rect(x + w / 2 - 3, base - h - 34, 6, 36, c)
        if rnd.random() < .3: rect(x + w * .2, base - h - 14, w * .6, 16, c)
        for wy in range(int(base - h + 14), base - 8, 22):
            for wx in range(int(x + 10), int(x + w - 12), 18):
                if rnd.random() < .32: rect(wx, wy, 8, 11, lit, f'opacity="{rnd.uniform(.45, 1):.2f}"')
        x += w + rnd.choice([0, 0, 6])
skyline(790, 60, 190, '#3d2358', '#ff9f5a', x=640)
skyline(820, 40, 150, '#1c1a40', '#ffd35c', gap=(560, 1360))

# The road, with a chequered kerb.
rect(0, 812, W, 268, '#191b2e')
o.append('<path d="M900 812 H1020 L1980 1080 H-60 Z" fill="#2a2d45"/>')
for t0, t1 in ((.03, .1), (.17, .29), (.4, .58), (.74, 1.0)):
    y0, y1 = 812 + 268 * t0, 812 + 268 * t1
    w0, w1 = 3 + 22 * t0, 3 + 22 * t1
    o.append(f'<path d="M{960 - w0} {y0} H{960 + w0} L{960 + w1} {y1} H{960 - w1} Z" fill="#ffc81e"/>')
rect(0, 806, W, 18, '#ffffff')
for i in range(49):
    rect(i * 40 + 20, 806, 20, 9, '#14183a'); rect(i * 40, 815, 20, 9, '#14183a')

# The taxi: the icon's, without its frame.
icon = (R / 'res/icon.svg').read_text()
defs = re.search(r'<defs>.*?</defs>', icon, re.S)[0]
taxi = icon[icon.index('<g stroke='):icon.index('<rect x="28" y="28" width="456" height="456" rx="92" fill="none"')]
o.append('<ellipse cx="1620" cy="1008" rx="300" ry="30" fill="#0b0d1c" opacity=".7"/>')
o.append(f'<g transform="translate(1270 450) rotate(-3 380 500) scale(1.32)">{taxi}</g>')
# Darker towards the corners, so the text along the edges reads.
o.append('<rect width="1920" height="1080" fill="url(#v)"/>')
defs = defs.replace('</defs>', '<radialGradient id="v" cx=".5" cy=".5" r=".75"><stop offset=".55" stop-color="#05071a" stop-opacity="0"/><stop offset="1" stop-color="#05071a" stop-opacity=".6"/></radialGradient></defs>')

svg = R / 'local/backdrop.svg'; svg.parent.mkdir(exist_ok=True)
svg.write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}">{defs}{"".join(o)}</svg>')
run = lambda *a: subprocess.run([str(x) for x in a], check=True)
run('rsvg-convert', '-w', W, svg, '-o', R / 'launcher/backdrop.png')
for n in (256, 512): run('rsvg-convert', '-w', n, R / 'res/icon.svg', '-o', R / f'res/icon_{n}.png')
run('magick', R / 'res/icon_512.png', '-define', 'icon:auto-resize=256,64,48,32,16', R / 'res/icon.ico')
