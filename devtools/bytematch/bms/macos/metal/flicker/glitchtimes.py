#!/usr/bin/env python3
"""Frame times around the glitch frames of a recording: GL_PRESENT gaps (ms) for frames f-3..f+1, the recorder's frame
number aligned by its start line. usage: glitchtimes.py <run dir> <frame>..."""
import re, sys
from pathlib import Path
run = Path(sys.argv[1])
pres, start_n, start_f = [], None, None
for line in (run / 'stdout.log').read_text(errors='replace').splitlines():
    m = re.match(r'GL_PRESENT (\d+\.\d+)', line)
    if m:
        pres.append(float(m[1])); continue
    m = re.search(r'recording \d+ frames from frame (\d+)', line)
    if m:
        start_n, start_f = len(pres), int(m[1])
off = start_f - start_n		# recorder frame = GL_PRESENT index + off
gaps = [(b - a) * 1000 for a, b in zip(pres, pres[1:])]
import statistics
walk = gaps[start_n:start_n + 500]
print('median frame %.1f ms, p90 %.1f, max %.1f' % (statistics.median(walk), sorted(walk)[int(.9 * len(walk))], max(walk)))
for f in map(int, sys.argv[2:]):
    i = f - off
    print('frame %d:' % f, ' '.join('%.1f' % gaps[k - 1] for k in range(i - 3, i + 2) if 0 < k <= len(gaps)))
