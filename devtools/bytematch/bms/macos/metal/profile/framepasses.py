#!/usr/bin/env python3
"""framepasses.py <console.log>: the render passes of the frame mtl_log_frame logged, from its draw list: consecutive
draws into the same targets, the pixel shaders used, and the render targets each pass samples."""
import re
import sys
from collections import Counter

text = open(sys.argv[1], errors='replace').read()
frames = [f.split('---- end of logged frame')[0] for f in text.split('---- logging the draws of the next frame')[1:]]
brief = '--brief' in sys.argv
if brief:
    for n, frame in enumerate(frames):
        blocks = re.split(r'\[tometal\] draw (?=\d+ \()', frame)[1:]
        runs = []
        for block in blocks:
            rt0 = re.search(r'rt0 (.*?)(?: mip|\s*\|)', block)[1]
            ps = re.search(r'\| ps (\S+) \[', block)[1]
            if runs and runs[-1][0] == rt0:
                runs[-1][1][ps] += 1
            else:
                runs.append((rt0, Counter({ps: 1})))
        print('frame %d: %d draws, %d runs; %s' % (n, len(blocks), len(runs), ' | '.join(
            '%s[%s]' % (r.replace('_rt_', ''), ','.join('%s x%d' % x for x in c.most_common(2) if 'gblight' in x[0] or c.total() < 3) or c.total())
            for r, c in runs if 'small' not in r)))
    sys.exit(0)
frame = frames[int(sys.argv[2]) if len(sys.argv) > 2 else -1]
draws = []
for block in re.split(r'\[tometal\] draw (?=\d+ \()', frame)[1:]:
    ps = re.search(r'\| ps (\S+) \[', block)
    rts = re.search(r'rt0 (.*?) \| rt1 (.*?) \| rt2 (.*?) \| rt3 (.*?)\n', block)
    viewport = re.search(r'viewport (\d+) (\d+) (\d+) (\d+)', block)
    blend = re.search(r'z (\d+)/(\d+) func', block)
    sampled = re.findall(r'\n.*?   s(\d+) (_rt_\S+|backbuffer\S*)', block)
    draws.append(dict(ps=ps[1] if ps else '?', rts=tuple(r.split(' mip')[0] for r in rts.groups() if r != '-') if rts else (),
                      viewport=viewport.groups()[2:] if viewport else None, zwrite=blend and blend[2],
                      sampled=sorted({n for _, n in sampled})))
passes = []
for d in draws:
    if passes and passes[-1]['rts'] == d['rts']:
        passes[-1]['draws'].append(d)
    else:
        passes.append(dict(rts=d['rts'], draws=[d]))
print('%d draws, %d runs of the same targets' % (len(draws), len(passes)))
for k, p in enumerate(passes):
    shaders = Counter(d['ps'] for d in p['draws'])
    sampled = sorted({s for d in p['draws'] for s in d['sampled']})
    sizes = Counter(d['viewport'] for d in p['draws'])
    print('%2d %-34s %3d draws  vp %s  zw %s  ps %s\n      samples %s' % (
        k, '+'.join(p['rts'])[:34], len(p['draws']), 'x'.join(sizes.most_common(1)[0][0] or ('?',)),
        ','.join(sorted({d['zwrite'] or '?' for d in p['draws']})),
        ', '.join('%s x%d' % s for s in shaders.most_common(4)), ', '.join(sampled) or '-'))
