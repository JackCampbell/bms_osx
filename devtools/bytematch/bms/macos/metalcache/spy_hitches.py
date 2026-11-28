#!/usr/bin/env python3
"""Long frames of a menu_probe.py run and the Metal pipeline builds inside them (lane bms-r11-metalcache).

usage: spy_hitches.py <evidence/label/stdout.log> [...] [--over MS] [--json OUT]
Reads GL_PRESENT (-gl_trace_frames) and the libmtlspy lines (MTLSPY rps ... t=<Plat_FloatTime> ms=<call>).
For every present interval over --over ms (default 50) in the menu window and on the walk it prints the
interval, the number of render pipeline builds that finished in it, their summed driver time, the largest
one, and the distinct GL stages (AIR hashes) involved. Also totals per phase (menu, load, walk).
"""
import argparse
import json
import re
from pathlib import Path

wall = re.compile(r'^\s*(\d+\.\d+)\s+(.*)')
present = re.compile(r'GL_PRESENT (\d+\.\d+)')
rps = re.compile(r'MTLSPY rps t=(\d+\.\d+) ms=([\d.]+) tid=(\d+).*? vs=(\S+) fs=(\S+)')


def analyse(log, over):
    rows = [(float(m[1]), m[2]) for line in log.read_text(errors='replace').splitlines() if (m := wall.match(line))]
    marks = {}
    for t, event in rows:
        for name in ('R9_MENU_BEGIN', 'R9_MAP_REQUEST', 'R9_WALK_START', 'R9_WALK_END', 'R9_STEADY_START'):
            if name in event and name not in marks:
                marks[name] = t
    presents, builds = [], []
    marker_clock = {}
    for t, event in rows:
        for m in present.finditer(event):
            presents.append((t, float(m[1])))
        if (m := rps.search(event)):
            builds.append(dict(t=float(m[1]), ms=float(m[2]), tid=int(m[3]), vs=m[4], fs=m[5]))
    # Engine clock at each marker: the first present printed after the marker line.
    for name, t in marks.items():
        marker_clock[name] = next((c for w, c in presents if w >= t), None)

    def phase(clock):
        if marker_clock.get('R9_WALK_START') and clock >= marker_clock['R9_WALK_START'] and \
                (not marker_clock.get('R9_WALK_END') or clock <= marker_clock['R9_WALK_END']):
            return 'walk'
        if marker_clock.get('R9_MAP_REQUEST') and clock >= marker_clock['R9_MAP_REQUEST']:
            return 'map'
        if marker_clock.get('R9_MENU_BEGIN') and clock >= marker_clock['R9_MENU_BEGIN']:
            return 'menu'
        return 'startup'

    clocks = [c for _, c in presents]
    long_frames = []
    for a, b in zip(clocks, clocks[1:]):
        gap = (b - a) * 1000
        if gap <= over or phase(b) not in ('menu', 'walk'):
            continue
        inside = [x for x in builds if a < x['t'] <= b]
        long_frames.append(dict(phase=phase(b), start=round(a, 3), ms=round(gap, 1), builds=len(inside),
                                build_ms=round(sum(x['ms'] for x in inside), 1),
                                largest_ms=round(max((x['ms'] for x in inside), default=0), 1),
                                stages=len({x['vs'] for x in inside} | {x['fs'] for x in inside})))
    totals = {}
    for x in builds:
        p = phase(x['t'])
        s = totals.setdefault(p, dict(builds=0, ms=0.0, over5=0))
        s['builds'] += 1
        s['ms'] = round(s['ms'] + x['ms'], 1)
        s['over5'] += x['ms'] > 5
    return dict(log=str(log), long_frames=long_frames, build_totals=totals)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('logs', nargs='+', type=Path)
    parser.add_argument('--over', type=float, default=50)
    parser.add_argument('--json', type=Path)
    args = parser.parse_args()
    results = [analyse(log, args.over) for log in args.logs]
    for r in results:
        print(r['log'])
        for f in r['long_frames']:
            print('  %-4s %10.3f %7.1f ms: %3d pipeline builds, %7.1f ms in them (largest %5.1f), %d stages' % (
                f['phase'], f['start'], f['ms'], f['builds'], f['build_ms'], f['largest_ms'], f['stages']))
        for p, s in sorted(r['build_totals'].items()):
            print('  builds in %-7s %4d, %8.1f ms, %d over 5 ms' % (p, s['builds'], s['ms'], s['over5']))
    if args.json:
        args.json.write_text(json.dumps(results, indent=1))


if __name__ == '__main__':
    main()
