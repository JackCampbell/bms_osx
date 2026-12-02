#!/usr/bin/env python3
"""Lane bms-r13-occlusion: frame rate per setting from an occl.py run whose route echoes "PERF_MARK <label>" before
each block (one token: PERFMARK_<label>; the console interleaves lines) and runs mtl_stats 1. The first per-second line after each mark is dropped (it straddles the switch).
usage: perf.py <run dir> [...]"""
import re
import sys
from collections import defaultdict

for run in sys.argv[1:]:
    label, skip, per = None, 0, defaultdict(lambda: ([], []))
    for line in open(run + '/console.log', errors='replace'):
        m = re.search(r'PERFMARK_(\w+)', line)
        if m:
            label, skip = m.group(1), 1
            continue
        m = re.search(r'\[tometal\] (\d+) fps: .*GPU ([\d.]+) ms per frame', line)
        if m and label and label != 'end':
            if skip:
                skip -= 1
                continue
            per[label][0].append(int(m.group(1)))
            per[label][1].append(float(m.group(2)))
    for label, (fps, gpu) in sorted(per.items()):
        print('%s %s: %d seconds, %.1f fps mean (min %d, max %d), GPU %.2f ms per frame' % (
            run, label, len(fps), sum(fps) / len(fps), min(fps), max(fps), sum(gpu) / len(gpu)))
