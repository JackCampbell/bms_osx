#!/usr/bin/env python3
"""Each shot of run A against its closest shot of run B (same deterministic motion): mean difference and the share of
pixels black in A (<10) but lit in B (>40), on the 3D view (HUD rows cut). usage: bestmatch.py <dirA> <dirB> [--sheet out]"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw
def load(d):
    fs = sorted(Path(d).glob('*.jpg'))
    return fs, [np.asarray(Image.open(f).convert('L').resize((480, 300)), dtype=np.int16)[10:270] for f in fs]
fa, A = load(sys.argv[1]); fb, B = load(sys.argv[2])
rows = []
for i, a in enumerate(A):
    d = [float(np.abs(a - b).mean()) for b in B]
    j = int(np.argmin(d))
    black = float(((a < 10) & (B[j] > 40)).mean() * 100)
    rows.append((i, j, round(d[j], 2), round(black, 2)))
for r in rows:
    print('%2d ~ %2d  diff %5.2f  black-in-A %5.2f%s' % (r + ('  <<<' if r[3] > 1.0 else '',)))
print('worst black-in-A %.2f%%, mean best diff %.2f' % (max(r[3] for r in rows), sum(r[2] for r in rows) / len(rows)))
if '--sheet' in sys.argv:
    worst = sorted(rows, key=lambda r: -r[3])[:4]
    w, h = 640, 400
    S = Image.new('RGB', (w * 2, h * len(worst)))
    for k, (i, j, dd, bl) in enumerate(worst):
        for c, f in enumerate((fa[i], fb[j])):
            im = Image.open(f).convert('RGB').resize((w, h))
            ImageDraw.Draw(im).text((5, 5), '%s %s black %.2f%%' % ('A' if c == 0 else 'B', f.name, bl), fill=(255, 255, 0))
            S.paste(im, (c * w, k * h))
    S.save(sys.argv[sys.argv.index('--sheet') + 1])
