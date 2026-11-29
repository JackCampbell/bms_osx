#!/usr/bin/env python3
"""Frames shown against frames rendered, per second, bucketed by the rendered frame rate (Metal).

usage: shownbands.py <console.log> [...] [--refresh 120]

Reads mtl_stats' "frames: N rendered/s, M shown/s" lines between WALK_START and WALK_END (soakwalk.py). The
display shows at most its refresh rate, so with vsync off the target is shown = min(rendered, refresh): the last
column should be about 1.00 in every band (lane bms-metal-fix2: the old present thread gave 0.33 of rendered).
"""
import argparse
import re
import statistics as st

BANDS = ((0, 60), (60, 90), (90, 115), (115, 130), (130, 200), (200, 400), (400, 100000))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("logs", nargs="+")
    ap.add_argument("--refresh", type=float, default=120.0)
    a = ap.parse_args()
    for path in a.logs:
        rows, inside = [], False
        for line in open(path, errors="replace"):
            if "WALK_START" in line and not line.startswith("alias"):
                inside = True
            if "WALK_END" in line and inside:
                inside = False
            m = re.search(r"frames: ([\d.]+) rendered/s, ([\d.]+) shown/s", line)
            if m and inside and float(m.group(1)) > 0:
                rows.append((float(m.group(1)), float(m.group(2))))
        print(f"{path}: {len(rows)} s")
        print("| rendered fps | seconds | rendered | shown | shown / rendered | shown / min(rendered, refresh) |")
        print("|---|---:|---:|---:|---:|---:|")
        for lo, hi in BANDS:
            b = [r for r in rows if lo <= r[0] < hi]
            if b:
                print(f"| {lo}-{hi if hi < 100000 else ''} | {len(b)} | {st.median(r[0] for r in b):.1f} | {st.median(r[1] for r in b):.1f} | "
                      f"{st.median(r[1] / r[0] for r in b):.3f} | {st.median(r[1] / min(r[0], a.refresh) for r in b):.3f} |")


if __name__ == "__main__":
    main()
