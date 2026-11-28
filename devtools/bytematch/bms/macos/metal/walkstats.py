#!/usr/bin/env python3
"""Frame times of a walk.sh run: the GL_PRESENT times (-gl_trace_frames) between WALK_START and WALK_END.

usage: walkstats.py <stdout.log> [...]     prints frames, median, p99, max and frames over 50 ms per log,
                                           and under -metal the tometal hitch lines inside the walk.
"""
import statistics
import sys


def stats(path):
    presents, hitches, inside = [], [], False
    for line in open(path, errors="replace"):
        if "WALK_START" in line and not line.startswith("alias"):
            inside, presents = True, []
            continue
        if "WALK_END" in line and inside:
            break
        if not inside:
            continue
        if line.startswith("GL_PRESENT "):
            presents.append(float(line.split()[1]))
        elif "[tometal] hitch" in line:
            hitches.append(line.strip())
    gaps = sorted((b - a) * 1000.0 for a, b in zip(presents, presents[1:]))
    if not gaps:
        return None
    p99 = gaps[min(len(gaps) - 1, int(round(0.99 * (len(gaps) - 1))))]
    return {"frames": len(gaps), "median": statistics.median(gaps), "p99": p99, "max": gaps[-1],
            "over50": sum(g > 50.0 for g in gaps), "hitches": hitches}


def main():
    for path in sys.argv[1:]:
        s = stats(path)
        if not s:
            print(f"{path}: no walk frames")
            continue
        print(f"{path}: {s['frames']} frames, median {s['median']:.2f} ms, p99 {s['p99']:.2f} ms, "
              f"max {s['max']:.1f} ms, {s['over50']} over 50 ms")
        for h in s["hitches"]:
            print("   ", h)


if __name__ == "__main__":
    main()
