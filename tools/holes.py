#!/usr/bin/env python3
"""Lists code that discovery left untranslated: gaps between translated functions that start right after an
rts and read as SH-4 code. Such code is reached only through registers. Needs the development build.

    tools/holes.py [--all]     (--all: also gaps that do not follow an rts)
"""
import json, pathlib, re, struct, subprocess, sys
R = pathlib.Path(__file__).resolve().parent.parent
B = 0x0C010000
d = (R / 'game/extracted/fs/1ST_READ.BIN').read_bytes()
f = json.load(open(R / 'build/game/gen/crazytaxi.functions.json')); f = f if isinstance(f, list) else f['functions']
cov = bytearray(len(d) // 2 + 1)
for x in f:
    a, b = int(x['entry'], 16), int(x['end'], 16)
    if b - a > 8192: continue   # spans scattered over other functions prove nothing
    for i in range((a - B) // 2, (b - B) // 2): cov[i] = 1
w = lambda i: struct.unpack_from('<H', d, i * 2)[0]
pool = set()
for i in range(len(d) // 2):
    if cov[i]:
        v = w(i); pc = B + i * 2
        if v >> 12 == 0xD or v >> 8 == 0xC7:
            a = ((pc & ~3) + 4 + (v & 255) * 4 - B) // 2; pool |= {a, a + 1}
        if v >> 12 == 9: pool.add((pc + 4 + (v & 255) * 2 - B) // 2)
exe = R / 'build/dreamcomp/engine/translator/dream-translate'
last = max(i for i in range(len(cov)) if cov[i])
i = 0; n = 0
while i < last:
    if cov[i]: i += 1; continue
    j = i
    while j < last and not cov[j]: j += 1
    s = i
    while s < j and (w(s) in (0, 9, 0xFFFF) or s in pool): s += 1
    if j - s >= 4 and (s < 2 or w(s - 2) == 0x000B or w(i - 2) == 0x000B or '--all' in sys.argv):
        out = subprocess.run([exe, 'disasm', '--image', R / 'game/extracted/fs/1ST_READ.BIN', '--base', hex(B),
                              '--start', hex(B + s * 2), '--count', str(min(j - s, 200))], capture_output=True, text=True).stdout.splitlines()
        bad = 0; ok = False
        for l in out:
            if '.word' in l: bad += 1
            if re.search(r'\brts\b|jmp @|\bbra\b', l): ok = True; break
        if ok and not bad:
            n += 1; print(f'0x{B + s * 2:08X} gap to 0x{B + j * 2:08X}:', ' / '.join(l.split('  ')[-1] for l in out[:4]))
    i = j
print(n, 'candidates')
