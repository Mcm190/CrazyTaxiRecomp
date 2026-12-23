#!/usr/bin/env python3
"""Coverage bot: windowed runs with scripted menu entry and random driving, in parallel.

    tools/monkey.py [--runs 8] [--frames 16000] [--seed 0] [--exe FILE] [--gamecode DIR] [--out DIR]

Run i plays Arcade, Original or Crazy Box (i % 3). Feed the logs to tools/seeds.py.
With --exe on a DREAM_DEV_INTERPRETER=OFF build any gap in the translation is a fault (exit 1).
"""
import argparse, json, pathlib, random, subprocess, tempfile, re, sys
from concurrent.futures import ThreadPoolExecutor
R = pathlib.Path(__file__).resolve().parent.parent
a = argparse.ArgumentParser(); a.add_argument('--runs', type=int, default=8); a.add_argument('--frames', type=int, default=16000)
a.add_argument('--seed', type=int, default=0); a.add_argument('--exe', default=str(R / 'build/game/CrazyTaxiRecomp'))
a.add_argument('--out', default=str(R / 'local/monkey')); a.add_argument('--jobs', type=int, default=3); a.add_argument('--print-press', type=int)
a.add_argument('--gamecode', help='gamecode folder of a finished setup, for the player build (its --prepare --data DIR)')
o = a.parse_args(); disc = json.load(open(R / '.dreamcomp/local.json'))['disc']

def press(i):
    r = random.Random(o.seed * 1000 + i)
    ev = ['a@450', 'a@600', 'a@750', 'start@900', 'start@1050', 'start@1200', 'start@1350']
    mode = i % 3   # MODE SELECTION: Arcade, Original, Crazy Box
    ev += [f'down@{1580 + 80 * k}' for k in range(mode)]
    f = 1760
    if mode == 2:   # past the name and the cabbie, then a few steps over the stage grid
        ev += ['a@1760', 'a@1880', 'a@2000', 'a@2120', 'down@2330', 'down@2410']
        ev += [f'{r.choice(["right", "down"])}@{2480 + 60 * k}' for k in range(r.randint(0, 4))]
        f = 2800
    while f < o.frames:
        ev.append(f'a@{f}'); f += r.randint(60, 200)   # A walks the menus and is the reverse gear
        if r.random() < .75:   # drive: gear, throttle, steering
            n = r.randint(200, 900); t = f
            ev += [f'b@{f}', f'rt@{f}-{f + n}']
            while t < f + n:
                d = r.randint(5, 60); ev.append(f'{r.choice(["sl", "sr"])}@{t}-{t + d}'); t += d + r.randint(10, 120)
            if r.random() < .5: ev.append(f'lt@{f + n}-{f + n + 60}')
            f += n + r.randint(0, 80)
        if r.random() < .12:   # the pause menu
            ev += [f'start@{f}', f'{r.choice(["a", "b", "down", "start"])}@{f + 100}']; f += 160
        if r.random() < .3:
            ev.append(f'{r.choice(["up", "down", "left", "right"])}@{f}'); f += 40
    return ','.join(ev)

if o.print_press is not None:
    print(press(o.print_press)); sys.exit()
o.exe = str(pathlib.Path(o.exe).resolve())
out = pathlib.Path(o.out).resolve(); out.mkdir(parents=True, exist_ok=True)

def run(i):
    log = out / f'seed{o.seed}_run{i}.log'
    with tempfile.TemporaryDirectory() as t, open(log, 'w') as l:
        if o.gamecode: pathlib.Path(t, 'gamecode').symlink_to(pathlib.Path(o.gamecode).resolve())
        rc = subprocess.run([o.exe, '--config', str(R / 'game/crazytaxi.toml'), '--disc', disc, '--rtc-seed', '1000000', '--window', '--present-mode', 'immediate', '--unthrottled',
                             '--vmu', t + '/vmu.bin', '--settings', t + '/settings.ini', '--max-frames', str(o.frames), '--press', press(i)], cwd=t, stdout=l, stderr=l).returncode
    t = open(log, errors='replace').read()
    g = lambda p: (re.search(p, t) or [None, '?'])[1]
    return f'run {i}: rc {rc} stop {g(r"stop: (.*)")} | fault {g(r"fault: (.*)")[:90]} | untranslated {g(r"untranslated call targets: (.*)")} unmapped {g(r"unmapped memory accesses: (.*)")} | {g(r"host: (.*)")}', rc

with ThreadPoolExecutor(o.jobs) as ex:
    res = list(ex.map(run, range(o.runs)))
print('\n'.join(r[0] for r in res)); sys.exit(any(r[1] for r in res))
