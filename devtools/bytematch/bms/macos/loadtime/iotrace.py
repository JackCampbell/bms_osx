#!/usr/bin/env python3
"""Lane bms-r13-loadtime: summarise a BMS_IO_TRACE file (vpklib/vpkprefetch_osx.cpp).

usage: iotrace.py <trace> [--from MS] [--to MS] [--loads] [--top N] [--lines OUT.tsv]

--loads   find level loads (main-thread read bursts) and print one summary per load
default   one summary over [from, to]: main-thread disk time by file type and by archive, lines read twice, the
          files whose reads took longest, and how the reads hop between archives.
--lines   write the 1 MiB lines the window read (store, archive, line offset, ms, thread, file) for replay tests.
"""
import collections
import re
import sys


def parse(path):
    handles = {}
    vopen = collections.defaultdict(list)    # (store, arc) -> [(start, end, name)]
    events = []
    for raw in open(path, errors='replace'):
        f = raw.rstrip('\n').split('\t')
        if len(f) < 3:
            continue
        tag, t, th = f[0], float(f[1]), f[2]
        if tag == 'O':
            handles[f[3]] = f[4]
            events.append(('O', t, th, f[4], float(f[5]), f[3]))
        elif tag == 'C':
            pass
        elif tag == 'R':
            events.append(('R', t, th, handles.get(f[3], '?'), float(f[7]), int(f[4]), int(f[5]), int(f[6])))
        elif tag == 'V':
            store, name, arc, off, size = f[3], f[4], int(f[5]), int(f[6]), int(f[7])
            vopen[(store, arc)].append((off, off + size, name))
            events.append(('V', t, th, store, name, arc, off, size))
        elif tag == 'L':
            events.append(('L', t, th, f[3], int(f[4]), int(f[5]), int(f[6]), float(f[7])))
    return events, vopen


def kind(name):
    n = name.lower()
    m = re.search(r'\.([a-z0-9]+)$', n)
    ext = m.group(1) if m else '?'
    if n.endswith('.dx90.vtx'):
        ext = 'vtx'
    return ext


def attribute(events):
    """Each L line -> the VPK file whose read caused it: the latest V on the same thread in that store/archive whose
    range overlaps the line."""
    last = {}
    out = []
    recent = collections.defaultdict(list)
    for e in events:
        if e[0] == 'V':
            _, t, th, store, name, arc, off, size = e
            recent[(th, store, arc)].append((off, off + size, name))
            if len(recent[(th, store, arc)]) > 64:
                del recent[(th, store, arc)][0]
        elif e[0] == 'L':
            _, t, th, store, arc, line, got, ms = e
            who = '?'
            for lo, hi, name in reversed(recent[(th, store, arc)]):
                if lo < line + (1 << 20) and hi > line:
                    who = name
                    break
            out.append((t, th, store, arc, line, got, ms, who))
    return out


def loads(events, gap_ms=1500.0, min_ms=3000.0):
    """Main-thread windows where disk reads (L or loose R) keep coming with gaps under gap_ms."""
    ts = [e[1] for e in events if e[2] == 'M' and e[0] in ('L', 'R', 'O')]
    wins = []
    if not ts:
        return wins
    s = p = ts[0]
    for t in ts[1:]:
        if t - p > gap_ms:
            if p - s >= min_ms:
                wins.append((s, p))
            s = t
        p = t
    if p - s >= min_ms:
        wins.append((s, p))
    return wins


def summary(events, lines, lo, hi, top):
    L = [x for x in lines if lo <= x[0] <= hi]
    main = [x for x in L if x[1] == 'M']
    other = [x for x in L if x[1] != 'M']
    print('window %.1f-%.1f s (%.1f s)' % (lo / 1000, hi / 1000, (hi - lo) / 1000))
    vpk_handles = set()
    R = [e for e in events if e[0] == 'R' and lo <= e[1] <= hi]
    loose = [e for e in R if not re.search(r'_\d{3}\.vpk$', e[3])]
    vpkR = [e for e in R if re.search(r'_\d{3}\.vpk$', e[3])]
    O = [e for e in events if e[0] == 'O' and lo <= e[1] <= hi]
    print('  main thread: %d VPK lines %.1f s %.0f MB; other threads: %d lines %.1f s %.0f MB' % (
        len(main), sum(x[6] for x in main) / 1000, sum(x[5] for x in main) / 1e6,
        len(other), sum(x[6] for x in other) / 1000, sum(x[5] for x in other) / 1e6))
    lm = [e for e in loose if e[2] == 'M']
    print('  main thread loose-file reads: %d, %.1f s, %.0f MB; VPK reads via stdio %d %.1f s' % (
        len(lm), sum(e[4] for e in lm) / 1000, sum(e[7] for e in lm) / 1e6,
        len([e for e in vpkR if e[2] == 'M']), sum(e[4] for e in vpkR if e[2] == 'M') / 1000))
    om = [e for e in O if e[2] == 'M']
    print('  main thread opens: %d (%d failed), %.1f s' % (len(om), sum(1 for e in om if e[5] in ('0x0', '(nil)')),
                                                          sum(e[4] for e in om) / 1000))
    seen = collections.Counter((x[2], x[3], x[4]) for x in L)
    dup = sum(c - 1 for c in seen.values() if c > 1)
    print('  distinct lines %d, lines read again %d (%.0f MB)' % (len(seen), dup, dup * 1.048576))
    by = collections.defaultdict(lambda: [0, 0.0, 0])
    for x in main:
        k = kind(x[7])
        by[k][0] += 1
        by[k][1] += x[6]
        by[k][2] += x[5]
    print('  main-thread lines by the file type that caused them:')
    for k, v in sorted(by.items(), key=lambda kv: -kv[1][1])[:top]:
        print('    %-8s %5d lines %6.1f s %6.0f MB  %.1f ms/line' % (k, v[0], v[1] / 1000, v[2] / 1e6, v[1] / max(1, v[0])))
    bs = collections.defaultdict(lambda: [0, 0.0])
    for x in main:
        bs[x[2]][0] += 1
        bs[x[2]][1] += x[6]
    print('  by store: ' + ', '.join('%s %d/%.1fs' % (k.split('/')[-1], v[0], v[1] / 1000) for k, v in sorted(bs.items(), key=lambda kv: -kv[1][1])))
    hops = sum(1 for a, b in zip(main, main[1:]) if (a[2], a[3]) != (b[2], b[3]))
    seq = sum(1 for a, b in zip(main, main[1:]) if (a[2], a[3]) == (b[2], b[3]) and b[4] == a[4] + (1 << 20))
    print('  consecutive main-thread lines: %d archive hops, %d strictly sequential, %d archives touched' % (
        hops, seq, len(set((x[2], x[3]) for x in main))))
    ms = sorted(x[6] for x in main)
    if ms:
        print('  line read ms: median %.1f, p90 %.1f, max %.1f' % (ms[len(ms) // 2], ms[int(len(ms) * .9)], ms[-1]))
    files = collections.defaultdict(lambda: [0, 0.0])
    for x in main:
        files[x[7]][0] += 1
        files[x[7]][1] += x[6]
    print('  slowest files:')
    for k, v in sorted(files.items(), key=lambda kv: -kv[1][1])[:top]:
        print('    %6.0f ms %3d lines %s' % (v[1], v[0], k))


def main():
    a = sys.argv[1:]
    if not a:
        sys.exit(__doc__)
    path = a[0]
    opt = dict(zip(a[1::2], a[2::2])) if '--loads' not in a else {}
    events, vopen = parse(path)
    lines = attribute(events)
    top = int(opt.get('--top', 15))
    if '--loads' in a:
        for lo, hi in loads(events):
            summary(events, lines, lo, hi, 8)
            print()
        return
    lo = float(opt.get('--from', 0)) if '--from' in opt else (events[0][1] if events else 0)
    hi = float(opt.get('--to', 1e18))
    summary(events, lines, lo, hi, top)
    if '--lines' in opt:
        with open(opt['--lines'], 'w') as fo:
            for x in lines:
                if lo <= x[0] <= hi:
                    fo.write('%s\t%d\t%d\t%.3f\t%s\t%s\n' % (x[2], x[3], x[4], x[6], x[1], x[7]))


if __name__ == '__main__':
    main()
