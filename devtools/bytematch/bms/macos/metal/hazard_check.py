#!/usr/bin/env python3
"""Judge hazard-check captures (hazard_scenes.py + parity/capture.py): do all shots of a frozen scene agree?

For each scene of each capture directory:
- drift: capture.py's share of pixels over 2/255 between the lossless screenshot and the late one;
- jpeg spread: each jpeg shot against the per-pixel median of that scene's jpeg shots (the shots are encoded
  from the same frame, so they should decode identically), share of pixels over 8/255;
- jpeg vs lossless: the median jpeg against the lossless screenshot, share of pixels over 48/255 (JPEG's own
  error stays far below that on these scenes; a stale or foreign region does not).
A scene fails when drift is over 1%, any jpeg differs from the median in over 0.5% of pixels, or the median
jpeg differs from the lossless shot in over 1% of pixels. Run with the parity venv's python.

usage: hazard_check.py <capture dir>... [--json out.json]
"""
import argparse
import json
from pathlib import Path

import numpy as np
from PIL import Image


def load(path):
    return np.asarray(Image.open(path).convert("RGB"), dtype=np.int16)


def share_over(a, b, level):
    return float(100.0 * (np.abs(a - b).max(axis=2) > level).mean())


def check(capture: Path):
    stats = json.loads((capture / "stats.json").read_text())
    rows = []
    for name, result in stats["scenes"].items():
        row = {"capture": capture.name, "scene": name, "status": result.get("status"),
               "drift": result.get("drift_pct_over_2"), "jpegs": 0, "jpeg_spread": None, "jpeg_vs_lossless": None}
        jpegs = sorted((capture / name).glob("*.jpg"))
        lossless = capture / f"{name}.png"
        if jpegs:
            images = [load(j) for j in jpegs]
            if len({i.shape for i in images}) == 1:
                median = np.median(np.stack(images), axis=0)
                row["jpegs"] = len(images)
                row["jpeg_spread"] = round(max(share_over(i, median, 8) for i in images), 4)
                if lossless.exists() and load(lossless).shape == images[0].shape:
                    row["jpeg_vs_lossless"] = round(share_over(median, load(lossless), 48), 4)
        bad = []
        if row["drift"] is None or row["drift"] > 1.0:
            bad.append("drift")
        if row["jpegs"] == 0:
            bad.append("no jpegs")
        elif row["jpeg_spread"] is None or row["jpeg_spread"] > 0.5:
            bad.append("jpeg spread")
        if row["jpeg_vs_lossless"] is not None and row["jpeg_vs_lossless"] > 1.0:
            bad.append("jpeg vs lossless")
        row["verdict"] = "FAIL (" + ", ".join(bad) + ")" if bad else "ok"
        rows.append(row)
    return rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("captures", type=Path, nargs="+")
    ap.add_argument("--json", type=Path)
    args = ap.parse_args()
    rows = [r for c in args.captures for r in check(c)]
    print("| capture | scene | drift % >2 | jpegs | worst jpeg vs median % >8 | median jpeg vs lossless % >48 | verdict |")
    print("|---|---|---:|---:|---:|---:|---|")
    for r in rows:
        print(f"| {r['capture']} | {r['scene']} | {r['drift']} | {r['jpegs']} | {r['jpeg_spread']} | {r['jpeg_vs_lossless']} | {r['verdict']} |")
    fails = [r for r in rows if r["verdict"] != "ok"]
    print(f"\n{len(rows) - len(fails)} of {len(rows)} scene captures ok")
    if args.json:
        args.json.write_text(json.dumps(rows, indent=1) + "\n")
    return 1 if fails else 0


if __name__ == "__main__":
    raise SystemExit(main())
