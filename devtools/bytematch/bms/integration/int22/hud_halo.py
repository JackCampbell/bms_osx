"""halo.py img... : radial profile of the glow around the health read-out (crop box at the bottom left)."""
import sys
import numpy as np
from PIL import Image
from scipy.ndimage import distance_transform_edt
BOX = (0, 1060, 320, 1200)
bands = [(2,5),(5,9),(9,13),(13,19),(19,27),(27,37),(37,50)]
print('%-34s %5s ' % ('image', 'core') + ' '.join('R/G@%d-%d' % b for b in bands) + '  sumRGB(k) px>16 px>48 px>96')
for p in sys.argv[1:]:
    im = Image.open(p).convert("RGB"); k = im.height / 1200
    a = np.asarray(im.crop(tuple(int(round(v*k)) for v in BOX)), float)
    core = (a[...,0] > 200) & (a[...,1] > 130)
    d = distance_transform_edt(~core)
    cols = []
    for lo, hi in bands:
        m = (d >= lo) & (d < hi)
        cols.append('%3.0f/%3.0f' % (a[...,0][m].mean(), a[...,1][m].mean()))
    out = d >= 2
    r = a[...,0]
    print('%-34s %5d ' % (p.replace('shots/',''), core.sum()) + '  '.join(cols) + '  %8.0f %5d %5d %5d' % (a[out].sum()/1000, (r[out]>16).sum(), (r[out]>48).sum(), (r[out]>96).sum()))
