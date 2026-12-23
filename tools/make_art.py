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

# A clear day by the bay: flat bands of blue, clouds, a red bridge.
bands = ['#0a4fc4', '#1160d6', '#1b72e6', '#2f87f0', '#4b9df6', '#6db3fa', '#93c9fc', '#bcdffd']
edges = [0, 120, 235, 340, 435, 520, 600, 680, 830]
for c, a, b in zip(bands, edges, edges[1:]): rect(0, a, W, b - a + 1, c)
def cloud(x, y, k, op):
    o.append(f'<g transform="translate({x} {y}) scale({k})" fill="#fff" opacity="{op}"><rect x="0" y="40" width="330" height="44" rx="22"/>'
             '<circle cx="95" cy="44" r="42"/><circle cx="165" cy="26" r="56"/><circle cx="240" cy="46" r="38"/></g>')
cloud(90, 150, 1.0, .9); cloud(1330, 110, 1.25, .92); cloud(1640, 330, .7, .8); cloud(330, 400, .6, .75)
o.append('<path d="M-20 760 Q170 640 400 700 T860 720 T1300 700 T1700 660 T1960 720 V830 H-20 Z" fill="#3f9b57"/>')
def bridge(c):
    rect(-20, 712, 860, 14, c)
    for x in (150, 520):
        for dx in (0, 34): rect(x + dx, 480, 13, 290, c)
        for y in (500, 560, 622): rect(x, y, 47, 10, c)
    for a, b in ((173, 543),): o.append(f'<path d="M{a} 486 Q{(a + b) / 2} 860 {b} 486" fill="none" stroke="{c}" stroke-width="7"/>')
    o.append(f'<path d="M-40 640 Q90 610 173 486 M543 486 Q640 690 840 712" fill="none" stroke="{c}" stroke-width="7"/>')
    for x in range(200, 540, 26):
        t = (x - 173) / 370; y = 486 * (1 - t) ** 2 + 2 * t * (1 - t) * 860 + 486 * t * t
        if y < 706: rect(x, y, 3, 712 - y, c)
bridge('#d8341f')

# Houses up the street, in the town's colours.
walls = ['#fff1cf', '#ffd27a', '#f7a072', '#9fd8d2', '#f3c6d3', '#e9e4d8', '#c7d9f2']
def houses(base, lo, hi, x, end):
    while x < end:
        w = rnd.randint(78, 132); h = rnd.randint(lo, hi); c = rnd.choice(walls)
        rect(x, base - h, w, h + 40, c)
        if rnd.random() < .5: o.append(f'<path d="M{x - 6} {base - h} L{x + w / 2} {base - h - 40} L{x + w + 6} {base - h} Z" fill="{rnd.choice(["#b5402c", "#5a5f73", "#8a4a2e"])}"/>')
        else: rect(x - 5, base - h - 10, w + 10, 14, '#ffffff')
        for wy in range(int(base - h + 18), base - 26, 36):
            for wx in range(int(x + 12), int(x + w - 22), 30): rect(wx, wy, 17, 22, '#2b4a78'); 
        x += w + rnd.choice([0, 0, 8])
houses(812, 80, 170, -10, 560); houses(812, 90, 210, 1330, W)
def palm(x, base, h, k):
    o.append(f'<path d="M{x - 9 * k} {base} Q{x - 2 * k} {base - h / 2} {x + 8 * k} {base - h} L{x + 18 * k} {base - h} Q{x + 10 * k} {base - h / 2} {x + 11 * k} {base} Z" fill="#8a5a2b"/>')
    for dx, dy, bend in ((-150, 40, -60), (-120, -40, -90), (-60, -90, -110), (40, -100, -120), (110, -50, -95), (150, 30, -62), (-110, 95, -20), (120, 90, -20)):
        cx, cy = x + 13 * k, base - h
        o.append(f'<path d="M{cx} {cy} Q{cx + dx * k * .55} {cy + bend * k} {cx + dx * k} {cy + dy * k} Q{cx + dx * k * .5} {cy + (bend + 46) * k} {cx} {cy + 10} Z" fill="{"#1f8a45" if dy < 0 else "#167038"}"/>')
palm(70, 830, 420, 1.15); palm(480, 822, 270, .75); palm(1385, 822, 300, .8); palm(1865, 830, 450, 1.2)

# The road, with a chequered kerb.
rect(0, 812, W, 268, '#c9c4b6')
o.append('<path d="M800 812 H1120 L2160 1080 H-240 Z" fill="#55585f"/>')
for t0, t1 in ((.03, .1), (.17, .29), (.4, .58), (.74, 1.0)):
    y0, y1 = 812 + 268 * t0, 812 + 268 * t1
    w0, w1 = 3 + 22 * t0, 3 + 22 * t1
    o.append(f'<path d="M{960 - w0} {y0} H{960 + w0} L{960 + w1} {y1} H{960 - w1} Z" fill="#ffffff"/>')
rect(0, 800, W, 24, '#ffffff')
for i in range(81):
    rect(i * 24 + 12, 800, 12, 12, '#111111'); rect(i * 24, 812, 12, 12, '#111111')

# The taxi: the icon's, without its frame.
icon = (R / 'res/icon.svg').read_text()
defs = re.search(r'<defs>.*?</defs>', icon, re.S)[0]
taxi = icon[icon.index('<g stroke='):icon.index('<rect x="28" y="28" width="456" height="456" rx="92" fill="none"')]
o.append('<ellipse cx="1620" cy="1008" rx="300" ry="30" fill="#1c1d22" opacity=".55"/>')
o.append(f'<g transform="translate(1270 450) rotate(-3 380 500) scale(1.32)">{taxi}</g>')
# Darker towards the corners, so the text along the edges reads.
o.append('<rect width="1920" height="1080" fill="url(#v)"/>')
defs = defs.replace('</defs>', '<radialGradient id="v" cx=".5" cy=".5" r=".75"><stop offset=".55" stop-color="#04163c" stop-opacity="0"/><stop offset="1" stop-color="#04163c" stop-opacity=".5"/></radialGradient></defs>')

svg = R / 'local/backdrop.svg'; svg.parent.mkdir(exist_ok=True)
svg.write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}">{defs}{"".join(o)}</svg>')
run = lambda *a: subprocess.run([str(x) for x in a], check=True)
run('rsvg-convert', '-w', W, svg, '-o', R / 'launcher/backdrop.png')
for n in (256, 512): run('rsvg-convert', '-w', n, R / 'res/icon.svg', '-o', R / f'res/icon_{n}.png')
run('magick', R / 'res/icon_512.png', '-define', 'icon:auto-resize=256,64,48,32,16', R / 'res/icon.ico')
