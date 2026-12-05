#!/usr/bin/env python3
"""Lane bms-r13-loadtime: per-load numbers of a run.py run (with --trace).

usage: summary.py <run dir> [...]

For each load step n: the marker cfgs' opens in io.trace give
  load   lt_t0_n (the command) -> lt_t2_n (ten frames after the map-load hook): what the player waits;
  disk   main-thread time in VPK line reads and loose-file reads, bytes, lines read again;
  pf     prefetch reads (bytes, time) and the engine's prefetch summary line;
and console.log gives the [frame] hitch lines (>= 50 ms) in the 30 s after lt_t2_n (second resolution), with
how many of them read files. Writes <run>/summary.txt too.
"""
import re
import sys
from datetime import datetime
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.dont_write_bytecode = True


def stamp(line):
    m = re.match(r'(\d\d/\d\d/\d{4} - \d\d:\d\d:\d\d): ', line)
    return datetime.strptime(m.group(1), '%m/%d/%Y - %H:%M:%S').timestamp() if m else None


def one(run):
    run = Path(run)
    trace = run / 'io.trace'
    marks = {}
    events = []
    handles = {}
    for raw in open(trace, errors='replace'):
        f = raw.rstrip('\n').split('\t')
        if len(f) < 3:
            continue
        tag, t, th = f[0], float(f[1]), f[2]
        if tag == 'O':
            handles[f[3]] = f[4]
            m = re.search(r'/lt_t(\d)_(\d)\.cfg$', f[4])
            if m and f[3] not in ('0x0', '(nil)'):
                marks.setdefault((int(m.group(2)), int(m.group(1))), t)
        elif tag == 'L':
            events.append(('L', t, th, f[3], int(f[4]), int(f[5]), int(f[6]), float(f[7])))
        elif tag == 'R':
            path = handles.get(f[3], '?')
            if not re.search(r'_\d{3}\.vpk$', path):
                events.append(('R', t, th, path, float(f[7]), int(f[6])))
        elif tag == 'P':
            events.append(('P', t, th, f[3], int(f[4]), int(f[5]), float(f[6])))
        elif tag == 'Q':
            events.append(('Q', t, th, '\t'.join(f[3:])))
    con = (run / 'console.log').read_text(errors='replace').splitlines() if (run / 'console.log').exists() else []
    out = []
    names = {1: 'save load (bms-091, bm_c2a5c)', 2: 'level change bm_c2a5c -> bm_c2a5d'}
    for n in (1, 2):
        if (n, 0) not in marks or (n, 2) not in marks:
            out.append('step %d: not reached' % n)
            continue
        t0, t1, t2 = marks[(n, 0)], marks.get((n, 1), 0), marks[(n, 2)]
        win = [e for e in events if t0 <= e[1] <= t2]
        L = [e for e in win if e[0] == 'L' and e[2] == 'M']
        Lw = [e for e in win if e[0] == 'L' and e[2] != 'M']
        R = [e for e in win if e[0] == 'R' and e[2] == 'M']
        P = [e for e in events if e[0] == 'P' and t0 <= e[1] <= min(t2 + 120000, marks.get((n + 1, 0), float('inf')))]
        nxt = marks.get((n + 1, 0), float('inf'))
        Q = [e[3] for e in events if e[0] == 'Q' and t0 <= e[1] <= min(t2 + 600000, nxt)]
        keys = [(e[3], e[4], e[5]) for e in L + Lw]
        again = len(keys) - len(set(keys))
        lms = sum(e[7] for e in L) / 1000
        rms = sum(e[4] for e in R) / 1000
        out.append('step %d %s: load %.1f s (map spawned at %.1f s); main-thread disk waits %.1f s (VPK lines %d, %.1f s, '
                   '%.0f MB; loose reads %d, %.1f s, %.0f MB); lines read again %d; prefetch %d reads %.0f MB %.1f s thread time'
                   % (n, names[n], (t2 - t0) / 1000, (t1 - t0) / 1000 if t1 else -1, lms + rms, len(L), lms,
                      sum(e[6] for e in L) / 1e6, len(R), rms, sum(e[5] for e in R) / 1e6, again, len(P),
                      sum(e[5] for e in P) / 1e6, sum(e[6] for e in P) / 1000))
        for q in Q[:2]:
            out.append('    ' + q.strip())
        # hitches in the 30 s after the load (console, second resolution): the step's LT_T2_n line onward
        idx = next((i for i, l in enumerate(con) if 'LT_T2_%d' % n in l), None)
        if idx is not None:
            s0 = stamp(con[idx])
            hitches = []
            for l in con[idx + 1:]:
                s = stamp(l)
                if s is not None and s - s0 > 30:
                    break
                m = re.search(r'\[frame\] hitch ([\d.]+) ms.*file I/O ([\d.]+) \((\d+) opens [\d.]+, (\d+) reads [\d.]+, (\d+) KB\)', l)
                if m and float(m.group(1)) >= 50:
                    hitches.append((float(m.group(1)), float(m.group(2)), int(m.group(4)), int(m.group(5))))
            big = [h for h in hitches if h[0] >= 100]
            io = [h for h in hitches if h[1] >= 20]
            out.append('    first 30 s after: %d hitches >= 50 ms (%d >= 100 ms, worst %.0f ms, total %.1f s); %d with >= 20 ms '
                       'of file I/O (%.1f s, %d reads, %.0f MB)' % (
                           len(hitches), len(big), max([h[0] for h in hitches] or [0]), sum(h[0] for h in hitches) / 1000,
                           len(io), sum(h[1] for h in io) / 1000, sum(h[2] for h in io), sum(h[3] for h in io) / 1024))
    text = '%s\n%s\n' % (run.name, '\n'.join(out))
    (run / 'summary.txt').write_text(text)
    return text


if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    for r in sys.argv[1:]:
        print(one(r))
