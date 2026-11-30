#!/usr/bin/env python3
"""Frame-time summary of a run's walk (GL_PRESENT gaps between FLK_WALK_START and FLK_WALK_END in stdout).
usage: hitches.py <run dir>..."""
import re, sys, statistics
from pathlib import Path
for run in sys.argv[1:]:
    pres, on = [], False
    for line in (Path(run) / 'stdout.log').read_text(errors='replace').splitlines():
        if 'FLK_WALK_START' in line: on = True
        if 'FLK_WALK_END' in line: on = False
        m = re.match(r'GL_PRESENT (\d+\.\d+)', line)
        if m and on:
            pres.append(float(m[1]))
    g = [(b - a) * 1000 for a, b in zip(pres, pres[1:])]
    if not g:
        print(run, 'no frames'); continue
    print('%-40s %4d frames, median %5.1f ms, p99 %6.1f, >50 ms: %3d, >100 ms: %3d, max %6.1f' % (
        Path(run).name, len(g), statistics.median(g), sorted(g)[int(.99 * len(g))], sum(x > 50 for x in g), sum(x > 100 for x in g), max(g)))
