#!/usr/bin/env python3
"""Lane bms-r13-zeropop: frame-time statistics from mtl_test_frametimes_dump files.

Each line of frametimes.txt is "<label> <ms> <ms> ...", one block of the route. Labels are <pose>_<setting>_<n>;
blocks of the same pose and setting are pooled. Blocks alternate on/off in ABBA order, so each pair n is back to back:
the per-pair ratio (mean fps off / on) cancels slow changes in machine load. For each: frames, mean fps (frames / summed time), median and
99th-percentile frame time, "1% low" fps (frames per second over the slowest 1% of frames) and the slowest frame.
usage: ft.py <frametimes.txt> [...]"""
import sys
from collections import defaultdict


def pct(v, q):
    v = sorted(v)
    return v[min(len(v) - 1, int(len(v) * q))]


def stats(ms):
    s = sorted(ms)
    worst = s[-max(1, len(s) // 100):]
    return dict(n=len(ms), fps=1000.0 * len(ms) / sum(ms), med=pct(ms, 0.5), p99=pct(ms, 0.99),
                low1=1000.0 * len(worst) / sum(worst), max=s[-1])


def main():
    for path in sys.argv[1:]:
        pooled, blocks, pairs = defaultdict(list), defaultdict(list), defaultdict(dict)
        for line in open(path):
            p = line.split()
            if len(p) < 2:
                continue
            label, ms = p[0], [float(x) for x in p[1:]]
            pose, setting = label.rsplit('_', 2)[0], label.rsplit('_', 2)[1]
            pooled[(pose, setting)] += ms
            blocks[(pose, setting)].append(stats(ms)['fps'])
            pairs[pose].setdefault(int(label.rsplit('_', 1)[1]), {})[setting] = stats(ms)['fps']
        print('== %s' % path)
        print('%-12s %-6s %6s %8s %8s %8s %8s %8s  %s' % ('pose', 'set', 'frames', 'fps', 'med ms', 'p99 ms', '1%low', 'max ms',
                                                    'fps per block'))
        for (pose, setting), ms in sorted(pooled.items()):
            s = stats(ms)
            print('%-12s %-6s %6d %8.1f %8.2f %8.2f %8.1f %8.1f  %s' % (pose, setting, s['n'], s['fps'], s['med'], s['p99'],
                  s['low1'], s['max'], ' '.join('%.1f' % f for f in blocks[(pose, setting)])))
        for pose, per in sorted(pairs.items()):
            r = sorted(v['off'] / v['on'] for v in per.values() if 'on' in v and 'off' in v)
            if r:
                print('%-12s off/on fps per pair: median %.3f (min %.3f, max %.3f, %d pairs): %s' % (
                    pose, r[len(r) // 2], r[0], r[-1], len(r), ' '.join('%.2f' % x for x in r)))


if __name__ == '__main__':
    main()
