#!/usr/bin/env python3
"""Draws the launcher's backdrop (launcher/backdrop.png) and the icons (res/) with rsvg-convert and magick.

    tools/make_art.py

All of it is original vector art made here; nothing comes from the game."""
import pathlib, subprocess
R = pathlib.Path(__file__).resolve().parent.parent
W, H = 1920, 1080
o = []
SLANT = 300  # how far right the top of every diagonal is from its bottom
def band(x, w, c):  # a diagonal stripe; x is its left edge at the bottom
    o.append(f'<path d="M{x} {H} L{x + SLANT} 0 H{x + SLANT + w} L{x + w} {H} Z" fill="{c}"/>')

# Cab yellow, in broad flat diagonals that deepen to the left.
o.append(f'<rect width="{W}" height="{H}" fill="#ffd400"/>')
for x, w, c in ((-700, 440, '#ffbe00'), (-260, 330, '#ffc800'), (70, 260, '#ffce00'), (760, 300, '#ffda1f'), (1060, 520, '#ffe03a')): band(x, w, c)

# The taxi's chequered trim down the right side, between black and red lines.
X, CELL, N = 1400, 72, 3
band(X - 58, 20, '#d4121a'); band(X - 26, 26, '#111111')
band(X - 2, CELL * N + 4, '#111111')
rows = H / CELL
for r in range(int(rows)):
    for c in range(N):
        if (r + c) % 2 == 0: continue
        y0, y1 = r * CELL, (r + 1) * CELL
        x0, x1 = X + c * CELL + SLANT * (1 - y0 / H), X + c * CELL + SLANT * (1 - y1 / H)
        o.append(f'<path d="M{x0:.1f} {y0} H{x0 + CELL:.1f} L{x1 + CELL:.1f} {y1} H{x1:.1f} Z" fill="#ffffff"/>')
band(X + CELL * N, 26, '#111111'); band(X + CELL * N + 38, 20, '#d4121a')
band(X + CELL * N + 58, 900, '#ffc400')
defs = ''

svg = R / 'local/backdrop.svg'; svg.parent.mkdir(exist_ok=True)
svg.write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}">{defs}{"".join(o)}</svg>')
run = lambda *a: subprocess.run([str(x) for x in a], check=True)
run('rsvg-convert', '-w', W, svg, '-o', R / 'launcher/backdrop.png')
for n in (256, 512): run('rsvg-convert', '-w', n, R / 'res/icon.svg', '-o', R / f'res/icon_{n}.png')
run('magick', R / 'res/icon_512.png', '-define', 'icon:auto-resize=256,64,48,32,16', R / 'res/icon.ico')
