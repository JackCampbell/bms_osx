#!/usr/bin/env python3
"""Per-shot dark share of the 3D view and the change against neighbours (black-flicker detector).
usage: shotstats.py <run dir> [--sheet out.png]"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw
run = Path(sys.argv[1])
shots = sorted((run / 'shots').glob('*.jpg'))
vals = []
for f in shots:
    a = np.asarray(Image.open(f).convert('L').resize((480, 300)), dtype=np.float32)[20:260]
    vals.append(((a < 6).mean() * 100, a.mean()))
out = []
for i, (d, m) in enumerate(vals):
    nb = [vals[j][0] for j in (i - 1, i + 1) if 0 <= j < len(vals)]
    jump = d - max(nb) if nb else 0
    out.append((i, shots[i].name, round(d, 1), round(m, 1), round(jump, 1)))
for o in out:
    print(*o, '<<<' if o[4] > 5 else '')
if '--sheet' in sys.argv:
    sel = [o[0] for o in out if o[4] > 5]
    sel = sorted(set(sum([[i - 1, i, i + 1] for i in sel], [])))
    sel = [i for i in sel if 0 <= i < len(shots)][:30]
    if sel:
        w, h, cols = 480, 300, 3
        S = Image.new('RGB', (w * cols, h * ((len(sel) + cols - 1) // cols)))
        for k, i in enumerate(sel):
            im = Image.open(shots[i]).convert('RGB').resize((w, h))
            ImageDraw.Draw(im).text((5, 5), '%d %s' % (i, shots[i].name), fill=(255, 255, 0))
            S.paste(im, ((k % cols) * w, (k // cols) * h))
        S.save(sys.argv[sys.argv.index('--sheet') + 1])
