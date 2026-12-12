#!/usr/bin/env python3
"""Frame times and frames shown of a walk.sh run, between WALK_START and WALK_END.

usage: walkstats.py <stdout.log> [...]     prints frames, median, p99, max and frames over 50 ms per log,
                                           the frames shown, and under -metal the tometal hitch lines inside
                                           the walk.

Frame times are the GL_PRESENT times (-gl_trace_frames): one per Present call, shown or not. Frames shown are
the GL_SHOWN lines tometal prints from each drawable's presented handler: a frame Metal renders but drops has
none, so "shown" below 1.00 of rendered means frames that never reached the display. GL hands every swap to
the window server, so a GL log (no GL_SHOWN lines) counts every frame as shown. GL_SHOWN's second number is
the drawable's presentedTime, 0 when the display did not show it (an invisible test window).
"""
import statistics
import sys


def stats(path):
    presents, shown, on_screen, hitches, inside = [], 0, 0, [], False
    for line in open(path, errors="replace"):
        if "WALK_START" in line and not line.startswith("alias"):
            inside, presents, shown, on_screen = True, [], 0, 0
            continue
        if "WALK_END" in line and inside:
            break
        if not inside:
            continue
        if line.startswith("GL_PRESENT "):
            presents.append(float(line.split()[1]))
        elif line.startswith("GL_SHOWN "):
            shown += 1
            parts = line.split()
            on_screen += len(parts) > 2 and float(parts[2]) > 0
        elif "[tometal] hitch" in line:
            hitches.append(line.strip())
    gaps = sorted((b - a) * 1000.0 for a, b in zip(presents, presents[1:]))
    if not gaps:
        return None
    p99 = gaps[min(len(gaps) - 1, int(round(0.99 * (len(gaps) - 1))))]
    span = presents[-1] - presents[0]
    metal = shown > 0 or any("[tometal]" in h for h in hitches)
    if not shown:
        shown = len(gaps)       # GL: every swap (or a Metal log without GL_SHOWN lines: an older build)
    return {"frames": len(gaps), "median": statistics.median(gaps), "p99": p99, "max": gaps[-1],
            "over50": sum(g > 50.0 for g in gaps), "hitches": hitches, "seconds": span,
            "rendered_fps": len(gaps) / span if span > 0 else 0.0, "shown": shown,
            "shown_fps": shown / span if span > 0 else 0.0, "shown_ratio": shown / len(gaps),
            "on_screen": on_screen, "metal": metal}


def main():
    for path in sys.argv[1:]:
        s = stats(path)
        if not s:
            print(f"{path}: no walk frames")
            continue
        print(f"{path}: {s['frames']} frames, median {s['median']:.2f} ms, p99 {s['p99']:.2f} ms, "
              f"max {s['max']:.1f} ms, {s['over50']} over 50 ms; {s['rendered_fps']:.1f} fps rendered, "
              f"{s['shown_fps']:.1f} shown ({s['shown_ratio']:.3f} of rendered"
              + (f", {s['on_screen']} on screen)" if s["metal"] else ", every GL swap)"))
        for h in s["hitches"][:10]:
            print("   ", h)
        if len(s["hitches"]) > 10:
            print(f"    ... {len(s['hitches']) - 10} more hitch lines")


if __name__ == "__main__":
    main()
