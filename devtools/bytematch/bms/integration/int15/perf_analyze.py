"""Summarize opt-in Mac ToGL traces and turn a measured route into KeyValues."""
import argparse
from bisect import bisect_right
from collections import defaultdict
import json
from pathlib import Path
import re
from statistics import median, quantiles

ap = argparse.ArgumentParser()
ap.add_argument('logs', type=Path, nargs='+')
ap.add_argument('--make-cache', type=Path)
args = ap.parse_args()
present = re.compile(r'GL_PRESENT (\d+\.\d+)')
link = re.compile(r'GL_LINK (\d+\.\d+) ([\d.]+) ([\d.]+) (\S+) (\d+) (\d+) (\S+) (\d+) (\d+)')
status = re.compile(r'GL_LINK_STATUS (\d+\.\d+) ([\d.]+) (\d+) (\S+) (\d+) (\d+) (\S+) (\d+) (\d+)')
cache = {}
def stats(values):
    if not values:
        return {'n': 0}
    return dict(n=len(values), median=round(median(values), 3),
                p95=round(quantiles(values, n=100, method='inclusive')[94] if len(values) > 1 else values[0], 3),
                maximum=round(max(values), 3), total=round(sum(values), 3))

reports = {}
for path in args.logs:
    log = path.read_text(errors='replace')
    links = [(float(t), float(gl), float(prep), (vs, vi, vd, ps, pi, pd))
             for t, gl, prep, vs, vi, vd, ps, pi, pd in link.findall(log)]
    statuses = [(float(t), float(ms), int(ok)) for t, ms, ok, *_ in status.findall(log)]
    result = {'full_run_links': stats([p for t, g, p, k in links]),
              'full_run_link_status': stats([ms for t, ms, ok in statuses]),
              'failed_link_status': sum(ok == 0 for t, ms, ok in statuses)}
    reports[str(path)] = result
    walk_keys = set()
    for phase in ['STEADY', 'WALK', 'PROFILE']:
        start, stop = log.find(f'R9_{phase}_START'), log.find(f'R9_{phase}_END')
        if start == -1 or stop == -1:
            continue
        frames = [float(x) for x in present.findall(log[start:stop])]
        if len(frames) < 3:
            continue
        phase_links = [(t, g, p, k) for t, g, p, k in links if frames[0] < t <= frames[-1]]
        phase_status = [(t, ms) for t, ms, ok in statuses if frames[0] < t <= frames[-1]]
        link_frames = {bisect_right(frames, t)-1 for t, g, p, k in phase_links}
        times = [(b-a)*1000 for a, b in zip(frames, frames[1:])]
        result[phase.lower()] = {
            'frames_ms': stats(times),
            'frames_over_16_7_ms': sum(t > 16.7 for t in times),
            'frames_over_25_ms': sum(t > 25 for t in times),
            'frames_with_link_ms': stats([times[i] for i in sorted(link_frames)]),
            'link_prep_ms': stats([p for t, g, p, k in phase_links]),
            'gl_link_ms': stats([g for t, g, p, k in phase_links]),
            'link_status_ms': stats([ms for t, ms in phase_status]),
        }
        if phase == 'WALK':
            walk_keys.update(k for t, g, p, k in phase_links)

    for t, gl, prep, key in links:
        if all(re.fullmatch(r'[a-zA-Z][a-zA-Z0-9_]+', key[i]) for i in (0, 3)):
            cache[key] = max(cache.get(key, (False, 0)), (key in walk_keys, prep))

print(json.dumps(reports, indent=2))
if args.make_cache:
    sorted_keys = sorted(sorted(cache, key=lambda k: cache[k], reverse=True)[:256])
    out = ['// Recorded on Apple GL in bm_c2a5a and bm_c4a3a.', '"GLShaderCache-20261112-01"', '{']
    for i, (vs, vi, vd, ps, pi, pd) in enumerate(sorted_keys, 1):
        out.extend([f'\t"{i}"', '\t{', f'\t\t"vs" "{vs}"', f'\t\t"ps" "{ps}"',
                    f'\t\t"vs_static" "{vi}"', f'\t\t"ps_static" "{pi}"',
                    f'\t\t"vs_dynamic" "{vd}"', f'\t\t"ps_dynamic" "{pd}"', '\t}'])
    out.append('}')
    args.make_cache.write_text('\n'.join(out)+'\n')
