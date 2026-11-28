#!/usr/bin/env python3
"""Frame times of several capture sets side by side (capture.py stats.json), as a Markdown table.

usage: perfcols.py LABEL=cap1,cap2,... [LABEL=...] [--ratio A/B ...]

Each column is the median over the set's runs of each scene's per-run median frame time (and p99), with
the mean 1-minute load average at the scenes' start. --ratio adds a column A/B of the medians.
"""
import argparse
import json
import statistics
from pathlib import Path


def load(paths):
    out = {}
    for p in paths:
        for name, s in json.loads((Path(p) / "stats.json").read_text())["scenes"].items():
            ft = s.get("frametimes") or {}
            if s.get("status") == "ok" and "median_ms" in ft:
                out.setdefault(name, []).append((ft["median_ms"], ft["p99_ms"], (s.get("load_avg_start") or [0])[0]))
    return {k: (statistics.median(x[0] for x in v), statistics.median(x[1] for x in v), statistics.mean(x[2] for x in v), len(v))
            for k, v in out.items()}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("sets", nargs="+")
    ap.add_argument("--ratio", action="append", default=[])
    a = ap.parse_args()
    labels, data, order = [], {}, []
    for spec in a.sets:
        label, paths = spec.split("=", 1)
        paths = paths.split(",")
        labels.append(label)
        data[label] = load(paths)
        for name in json.loads((Path(paths[0]) / "stats.json").read_text())["scenes"]:
            if name not in order:
                order.append(name)
    head = ["scene"] + [f"{l} median" for l in labels] + [r for r in a.ratio] + [f"{l} p99" for l in labels] + ["runs", "load " + " / ".join(labels)]
    print("| " + " | ".join(head) + " |")
    print("|---|" + "---:|" * (len(head) - 3) + "---|---|")
    for name in order:
        row = [name]
        row += [f"{data[l][name][0]:.2f}" if name in data[l] else "-" for l in labels]
        for r in a.ratio:
            x, y = r.split("/")
            row.append(f"{data[x][name][0] / data[y][name][0]:.2f}" if name in data[x] and name in data[y] else "-")
        row += [f"{data[l][name][1]:.2f}" if name in data[l] else "-" for l in labels]
        row.append("/".join(str(data[l][name][3]) if name in data[l] else "0" for l in labels))
        row.append(" / ".join(f"{data[l][name][2]:.1f}" if name in data[l] else "-" for l in labels))
        print("| " + " | ".join(row) + " |")


if __name__ == "__main__":
    main()
