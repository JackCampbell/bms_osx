#!/usr/bin/env python3
"""Lane bms-r13-occlusion: reveal latency from occtrace.txt files (r_occlusion_tracker_trace_dump) of occl.py runs.

usage: trace.py <run dir> [<run dir> ...] [--near x,y,z,r] [--keys] [--within N]

The route teleports the camera (one setpos) from a pose where props are hidden behind a wall to one where they are in
view. Each record carries the main view's eye position, so the first frame drawn at the new pose ("jump frame") is
known exactly. For every main-view tracker key (view type 0) that was hidden on the frame before a jump and turned
visible within N frames (default 60) after it, the reveal latency is reported in frames and in milliseconds (main
thread, from the start of the jump frame's first tracker call to the start of the reveal frame's).
--to-y Y keeps only jumps that end with the eye at y = Y (the "come out" jumps). --near keeps keys whose box centre lies within r of x,y,z; --keys prints every key's latency.
"""
import math
import sys
from collections import defaultdict


def load(path):
    rows = []
    with open(path) as f:
        next(f)
        for line in f:
            p = line.split()
            if len(p) != 18:
                continue
            rows.append(dict(frame=int(p[0]), ms=float(p[1]), vt=int(p[2]), vid=int(p[3]), type=int(p[4]), id=int(p[5]),
                             c=(float(p[6]), float(p[7]), float(p[8])), r=float(p[9]), read=int(p[10]), issued=int(p[11]),
                             px=int(p[12]), hidden=int(p[13]), vis=int(p[14]), eye=(float(p[15]), float(p[16]), float(p[17]))))
    return rows


def pct(values, q):
    values = sorted(values)
    return values[min(len(values) - 1, int(len(values) * q))] if values else float('nan')


def analyse(run, near, show_keys, within, to_y):
    rows = load(run + '/occtrace.txt')
    first_ms, eye = {}, {}
    for r in rows:
        if r['vt'] == 0:
            first_ms.setdefault(r['frame'], r['ms'])
            eye.setdefault(r['frame'], r['eye'])
    frames = sorted(first_ms)
    dts = sorted(first_ms[frames[k + 1]] - first_ms[frames[k]] for k in range(len(frames) - 1))
    # A jump: the eye moves by more than 50 units over a few interpolated frames. The jump frame is the first frame
    # drawn at the new pose (eye still on the next frame); its "previous" frame is the last one at the old pose.
    jumps, starts = [], {}
    k = 1
    while k < len(frames):
        if math.dist(eye[frames[k]], eye[frames[k - 1]]) > 1:
            s0 = k - 1
            while k + 1 < len(frames) and math.dist(eye[frames[k + 1]], eye[frames[k]]) > 1:
                k += 1
            if math.dist(eye[frames[k]], eye[frames[s0]]) > 50 and (not to_y or abs(eye[frames[k]][1] - to_y) < 5):
                jumps.append(frames[k])
                starts[frames[k]] = frames[s0]
        k += 1
    state = defaultdict(dict)		# key -> frame -> visible (any main-view call of the frame said visible)
    centre = {}
    for r in rows:
        if r['vt'] != 0 or r['vid'] != 0:
            continue
        if near and math.dist(r['c'], near[:3]) > near[3]:
            continue
        k = (r['type'], r['id'])
        centre[k] = r['c']
        state[k][r['frame']] = state[k].get(r['frame'], 0) | r['vis']
    print('== %s: %d records, %d frames, frame time median %.1f ms p90 %.1f ms; jumps at frames %s' % (
        run, len(rows), len(frames), pct(dts, 0.5), pct(dts, 0.9), [j - frames[0] for j in jumps]))
    lat_f, lat_ms = [], []
    for j in jumps:
        prev = starts[j]
        for k, st in sorted(state.items(), key=lambda kv: centre[kv[0]]):
            if st.get(prev, 1) != 0:
                continue
            after = [f for f in sorted(st) if j <= f < j + within]
            seen = [f for f in after if st[f]]
            if not seen:
                continue
            f = seen[0]
            lat_f.append(frames.index(f) - frames.index(j))
            lat_ms.append(first_ms[f] - first_ms[j])
            if show_keys:
                c = centre[k]
                print('   jump %d: type %d id %8d centre %7.1f %7.1f %6.1f: visible after %d frames, %.0f ms' % (
                    j - frames[0], k[0], k[1], c[0], c[1], c[2], lat_f[-1], lat_ms[-1]))
    if lat_f:
        print('   %d reveals: frames median %d (min %d, p90 %d, max %d); ms median %.0f (p90 %.0f, max %.0f)' % (
            len(lat_f), pct(lat_f, 0.5), min(lat_f), pct(lat_f, 0.9), max(lat_f), pct(lat_ms, 0.5), pct(lat_ms, 0.9),
            max(lat_ms)))
    return lat_f, lat_ms


def main():
    args = sys.argv[1:]
    near, show, within, to_y, runs = None, False, 60, None, []
    i = 0
    while i < len(args):
        if args[i] == '--near':
            near = [float(v) for v in args[i + 1].split(',')]
            i += 1
        elif args[i] == '--within':
            within = int(args[i + 1])
            i += 1
        elif args[i] == '--to-y':
            to_y = float(args[i + 1])
            i += 1
        elif args[i] == '--keys':
            show = True
        else:
            runs.append(args[i])
        i += 1
    for run in runs:
        analyse(run, near, show, within, to_y)


if __name__ == '__main__':
    main()
