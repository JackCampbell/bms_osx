#!/usr/bin/env python3
"""Black flicker in a -mtl_test_record recording (480x300 PPMs, one per frame).
A frame flickers when a block of the 3D view is black (<8) in it but lit (>24) in both the frame before and the frame
after it (or in the frames 2 before and 2 after: a flicker of two frames). Reports per frame the share of such pixels
(in 16x16 blocks, at least 30% of a block, to ignore edges in motion).
usage: recstats.py <rec dir> [--sheet out.png] [--top N]"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw
d = Path(sys.argv[1])
fs = sorted(d.glob('f*.ppm'))
if not fs:
    sys.exit('no frames')
num = [int(f.stem[1:]) for f in fs]
A = [np.asarray(Image.open(f).convert('L'), dtype=np.int16)[8:262] for f in fs]	# cut the HUD rows
def blocks(mask):
    h, w = mask.shape
    m = mask[:h - h % 16, :w - w % 16].reshape(h // 16, 16, w // 16, 16).mean(axis=(1, 3))
    return float((m >= 0.3).mean() * 100)
rows = []
for i in range(len(A)):
    best = 0.0
    for k in (1, 2):
        if i - k < 0 or i + k >= len(A) or num[i + k] - num[i - k] != 2 * k:
            continue
        mask = (A[i] < 8) & (A[i - k] > 24) & (A[i + k] > 24)
        best = max(best, blocks(mask))
    glitch = 0.0
    if 0 < i < len(A) - 1 and num[i + 1] - num[i - 1] == 2:
        g = (np.abs(A[i] - (A[i - 1] + A[i + 1]) // 2) > 30) & (np.abs(A[i - 1] - A[i + 1]) < 12)
        glitch = blocks(g)
    rows.append((num[i], max(best, glitch), best, glitch))
gaps = sum(1 for a, b in zip(num, num[1:]) if b != a + 1)
flick = [r for r in rows if r[1] >= 1.0]
print('%d frames (%d..%d, %d gaps); frames with black-flicker blocks >= 1%%: %d (worst %.1f%%); single-frame glitch blocks >= 1%%: %d (worst %.1f%%)' %
      (len(fs), num[0], num[-1], gaps, sum(r[2] >= 1.0 for r in rows), max(r[2] for r in rows), sum(r[3] >= 1.0 for r in rows), max(r[3] for r in rows)))
top = int(sys.argv[sys.argv.index('--top') + 1]) if '--top' in sys.argv else 10
for n, v, b, g in sorted(rows, key=lambda r: -r[1])[:top]:
    if v > 0:
        print('  frame %d: black %.1f%%, glitch %.1f%%' % (n, b, g))
if '--sheet' in sys.argv and flick:
    worst = [r[:2] for r in sorted(flick, key=lambda r: -r[1])[:4]]
    w, h = 480, 300
    S = Image.new('RGB', (w * 3, h * len(worst)))
    idx = {n: i for i, n in enumerate(num)}
    for r, (n, v) in enumerate(worst):
        for c, j in enumerate((idx[n] - 1, idx[n], idx[n] + 1)):
            im = Image.open(fs[j]).convert('RGB')
            ImageDraw.Draw(im).text((5, 5), '%s %.1f%%' % (fs[j].stem, v if c == 1 else 0), fill=(255, 255, 0))
            S.paste(im, (c * w, r * h))
    S.save(sys.argv[sys.argv.index('--sheet') + 1])
