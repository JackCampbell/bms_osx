"""vort_times.py <run-dir>...: per frame of a vortslam run, the console time it was written, the
pixels of the slam's white flash (bright, near white-green) and of the ring's cyan (blue far above
red), HUD rows cut off."""
import re
import sys
import time
from pathlib import Path

import numpy as np
from PIL import Image

for run in map(Path, sys.argv[1:]):
    console = (run / 'console.log').read_text(errors='replace')
    stamps = {m[2]: time.mktime(time.strptime(m[1], '%m/%d/%Y - %H:%M:%S')) for m in re.finditer(
        r"^(\d\d/\d\d/\d{4} - \d\d:\d\d:\d\d): Wrote 'screenshots/(\S+)\.jpg'", console, re.M)}
    zero = min(stamps.values())
    print('== %s' % run.name)
    for name in sorted(stamps, key=lambda n: (stamps[n], n)):
        a = np.asarray(Image.open(run / (name + '.jpg')).convert('RGB'), int)[:1000]
        flash = ((a[..., 0] > 200) & (a[..., 1] > 230) & (a[..., 2] > 180)).sum()
        cyan = ((a[..., 2] > 150) & (a[..., 2] - a[..., 0] > 40)).sum()
        print('%-18s t+%3.0fs flash %6d cyan %6d' % (name, stamps[name] - zero, flash, cyan))
