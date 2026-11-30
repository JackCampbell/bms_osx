#!/usr/bin/env python3
"""pairdiff.py <capture A> <capture B>: per scene of two parity captures (parity/capture.py), A's lossless shot against
B's: max and mean absolute difference, share of pixels over 2/255 and 8/255; and each shot against its own late shot.
Run with the parity venv's python."""
import sys, numpy as np
from pathlib import Path
from PIL import Image
a, b = Path(sys.argv[1]), Path(sys.argv[2])
def load(p): return np.asarray(Image.open(p).convert('RGB'), dtype=np.int16)
print('%-22s %8s %8s %8s %8s | %s' % ('scene', 'max', 'mean', '%>2', '%>8', 'A late %>2 / B late %>2'))
for f in sorted(a.glob('*.png')):
    g = b / f.name
    if not g.exists(): continue
    x, y = load(f), load(g)
    if x.shape != y.shape: print(f.stem, 'size differs'); continue
    d = np.abs(x - y).max(axis=2)
    lates = []
    for cap, img in ((a, x), (b, y)):
        late = cap / f.stem / ('parity_%s_late.png' % f.stem)
        lates.append('%.3f' % (100 * (np.abs(load(late) - img).max(axis=2) > 2).mean()) if late.exists() and load(late).shape == img.shape else '-')
    print('%-22s %8d %8.4f %8.3f %8.4f | %s' % (f.stem, d.max(), d.mean(), 100 * (d > 2).mean(), 100 * (d > 8).mean(), ' / '.join(lates)))
