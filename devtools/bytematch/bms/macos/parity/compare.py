#!/usr/bin/env python3
"""Judge parity captures against the noise floor of reference captures.

usage: compare.py <refdir> <testdir> [--out DIR] [--scenes a,b]
       compare.py <refdir>                  (print the reference noise floor only)

<refdir> holds one capture per sub-folder (run1, run2, run3, as written by capture.sh), or is a single capture.
<testdir> is a capture (or a folder of runs; then every run must pass). The floor of a scene is the worst
value of each metric over all pairs of reference runs. A test image is measured against every reference run
and keeps its best value of each metric. A scene also fails when, in any test run, its late shot differs from its
main shot in more than DRIFT_LIMIT % of pixels (capture.py's drift_pct_over_2): a frozen scene must render the
same frame twice. Exit status: 0 all scenes pass, 1 a scene fails, 2 usage error.
"""
import os
import sys
from pathlib import Path

_VENV = Path(os.environ.get("PARITY_VENV", "/Volumes/Expansion/mac-ports/blackmesa-work/bms-metal-parity/venv"))
if (_VENV / "bin/python").exists() and Path(sys.prefix).resolve() != _VENV.resolve() and not os.environ.get("PARITY_NO_VENV"):
    os.environ["PARITY_NO_VENV"] = "1"
    os.execv(str(_VENV / "bin/python"), [str(_VENV / "bin/python"), *sys.argv])

import argparse
import itertools
import json
import math

import numpy as np
from PIL import Image, ImageDraw

BLOCK = 16
DRIFT_LIMIT = 1.0       # % of pixels over 2/255 between a scene's main and late shot (GL references: at most 0.25)
# name -> (limit from the floor value, True if larger is worse, format). These are the stated margins.
GATES = {
    "mean_abs":    (lambda f: max(f * 1.25, f + 0.5), True, "{:.3f}"),
    "pct_over_2":  (lambda f: max(f * 1.25, f + 0.25), True, "{:.3f}"),
    "pct_over_8":  (lambda f: max(f * 1.25, f + 0.02), True, "{:.4f}"),
    "worst_block": (lambda f: max(f * 1.25, f + 3.0), True, "{:.2f}"),
    "psnr":        (lambda f: min(f - 2.0, 45.0), False, "{:.2f}"),
    "ssim":        (lambda f: min(f - 0.002, 0.995), False, "{:.5f}"),
}
MARGINS = ("A scene passes when, against the reference noise floor f: mean abs <= max(1.25f, f+0.5); "
           "% pixels over 2/255 <= max(1.25f, f+0.25 points); % over 8/255 <= max(1.25f, f+0.02 points); "
           f"worst {BLOCK}x{BLOCK} block mean abs <= max(1.25f, f+3); PSNR >= min(f-2 dB, 45 dB); "
           "SSIM >= min(f-0.002, 0.995). Max abs is reported, not gated. "
           f"The late shot may differ from the main shot in at most {DRIFT_LIMIT:g} % of pixels (over 2/255).")


def load(path: Path):
    return np.asarray(Image.open(path).convert("RGB"), dtype=np.float32)


def gaussian_blur(plane, kernel):
    size = len(kernel)
    rows = sum(w * plane[i:plane.shape[0] - size + 1 + i, :] for i, w in enumerate(kernel))
    return sum(w * rows[:, i:rows.shape[1] - size + 1 + i] for i, w in enumerate(kernel))


def ssim(a, b):
    x = np.arange(11) - 5
    kernel = np.exp(-(x ** 2) / (2 * 1.5 ** 2))
    kernel = (kernel / kernel.sum()).astype(np.float32)
    c1, c2 = (0.01 * 255) ** 2, (0.03 * 255) ** 2
    total = 0.0
    for channel in range(3):
        p, q = a[:, :, channel], b[:, :, channel]
        if np.array_equal(p, q):
            total += 1.0
            continue
        mp, mq = gaussian_blur(p, kernel), gaussian_blur(q, kernel)
        vp = gaussian_blur(p * p, kernel) - mp * mp
        vq = gaussian_blur(q * q, kernel) - mq * mq
        cov = gaussian_blur(p * q, kernel) - mp * mq
        value = ((2 * mp * mq + c1) * (2 * cov + c2)) / ((mp * mp + mq * mq + c1) * (vp + vq + c2))
        total += float(value.mean(dtype=np.float64))
    return total / 3


def metrics(a, b):
    diff = np.abs(a - b)
    worst = diff.max(axis=2)
    mse = float((diff.astype(np.float64) ** 2).mean())
    h, w = (worst.shape[0] // BLOCK) * BLOCK, (worst.shape[1] // BLOCK) * BLOCK
    blocks = diff[:h, :w].mean(axis=2).reshape(h // BLOCK, BLOCK, w // BLOCK, BLOCK).mean(axis=(1, 3))
    return {"max_abs": int(worst.max()), "mean_abs": float(diff.mean(dtype=np.float64)),
            "psnr": math.inf if mse == 0 else 10 * math.log10(255 ** 2 / mse), "ssim": ssim(a, b),
            "pct_over_2": float((worst > 2).mean() * 100), "pct_over_8": float((worst > 8).mean() * 100),
            "worst_block": float(blocks.max())}


def combine(values, pick_worst):
    """Worst (for the floor) or best (for a test image) value of every metric."""
    result = {}
    for key in values[0]:
        larger_is_worse = key not in ("psnr", "ssim")
        take_max = larger_is_worse == pick_worst
        result[key] = (max if take_max else min)(v[key] for v in values)
    return result


def unstable_mask(images):
    """Pixels the reference runs themselves disagree on by more than 2/255, grown by one pixel."""
    mask = np.zeros(images[0].shape[:2], bool)
    for a, b in itertools.combinations(images, 2):
        mask |= np.abs(a - b).max(axis=2) > 2
    grown = mask.copy()
    grown[1:, :] |= mask[:-1, :]
    grown[:-1, :] |= mask[1:, :]
    side = grown.copy()
    grown[:, 1:] |= side[:, :-1]
    grown[:, :-1] |= side[:, 1:]
    return grown


def heat_map(ref, test):
    diff = np.abs(ref - test).max(axis=2)
    grey = (ref @ np.array([0.299, 0.587, 0.114], np.float32)) * 0.35
    out = np.repeat(grey[:, :, None], 3, axis=2)
    for low, colour in ((1, (30, 60, 200)), (3, (0, 220, 220)), (5, (255, 220, 0)), (9, (255, 60, 0)),
                        (33, (255, 0, 255))):
        out[diff >= low] = colour
    image = Image.fromarray(out.astype(np.uint8))
    draw = ImageDraw.Draw(image)
    x = 8
    for text, colour in (("diff 1-2", (30, 60, 200)), ("3-4", (0, 220, 220)), ("5-8", (255, 220, 0)),
                         ("9-32", (255, 60, 0)), (">32", (255, 0, 255))):
        draw.rectangle([x, 8, x + 62, 24], fill=(0, 0, 0))
        draw.text((x + 4, 10), text, fill=colour)
        x += 68
    return image


def side_by_side(ref, test, heat, scene):
    width, height = heat.size
    sheet = Image.new("RGB", (width * 3 + 8, height + 20), (40, 40, 40))
    draw = ImageDraw.Draw(sheet)
    for index, (label, image) in enumerate((("reference", ref), ("test", test), ("difference", heat))):
        picture = image if isinstance(image, Image.Image) else Image.fromarray(image.astype(np.uint8))
        sheet.paste(picture, (index * (width + 4), 20))
        draw.text((index * (width + 4) + 6, 4), f"{scene}: {label}", fill=(255, 255, 255))
    return sheet


def runs_of(folder: Path):
    runs = sorted(p for p in folder.glob("run*") if p.is_dir() and any(p.glob("*.png")))
    return runs or [folder]


def scene_order(folders):
    names = []
    for folder in folders:
        stats = folder / "stats.json"
        if stats.exists():
            names += [n for n, r in json.loads(stats.read_text())["scenes"].items() if r.get("status") != "skipped"]
        names += sorted(p.stem for p in folder.glob("*.png"))
    return list(dict.fromkeys(names))


def drift(run, scene):
    stats = run / "stats.json"
    if not stats.exists():
        return None
    return json.loads(stats.read_text())["scenes"].get(scene, {}).get("drift_pct_over_2")


def frame_times(runs, scene):
    values = []
    for run in runs:
        stats = run / "stats.json"
        if stats.exists():
            record = json.loads(stats.read_text())["scenes"].get(scene, {})
            if record.get("frametimes"):
                values.append(record["frametimes"])
    if not values:
        return None
    middle = lambda key: sorted(v[key] for v in values)[len(values) // 2]
    return {k: middle(k) for k in ("median_ms", "p99_ms", "max_ms")}


def show(key, value):
    if value is None:
        return "-"
    if key == "max_abs":
        return str(value)
    if math.isinf(value):
        return "inf"
    return GATES[key][2].format(value)


COLUMNS = ("max_abs", "mean_abs", "psnr", "ssim", "pct_over_2", "pct_over_8", "worst_block")
HEADERS = ("max abs", "mean abs", "PSNR dB", "SSIM", "% > 2", "% > 8", "worst block")


def main():
    ap = argparse.ArgumentParser(prog="compare.py", description=__doc__.split("\n")[0])
    ap.add_argument("refdir", type=Path)
    ap.add_argument("testdir", type=Path, nargs="?")
    ap.add_argument("--out", type=Path, help="report folder (default <testdir>/compare)")
    ap.add_argument("--scenes", help="comma separated scene names")
    args = ap.parse_args()
    for folder in filter(None, (args.refdir, args.testdir)):
        if not folder.is_dir():
            ap.error(f"{folder} is not a folder")
    refs = runs_of(args.refdir)
    scenes = scene_order(refs)
    if args.scenes:
        scenes = [s for s in args.scenes.split(",")]
    elif args.testdir:
        # A partial test capture is judged on the scenes it ran.
        tried = scene_order(runs_of(args.testdir))
        partial = [s for s in scenes if s in tried]
        if partial and len(partial) < len(scenes):
            print(f"note: the test capture covers {len(partial)} of {len(scenes)} reference scenes", file=sys.stderr)
            scenes = partial
    if not scenes:
        ap.error("no scenes found in the reference folder")
    if len(refs) < 2:
        print("warning: only one reference run, so the noise floor is zero", file=sys.stderr)

    floors, images = {}, {}
    for scene in scenes:
        loaded = [load(r / f"{scene}.png") for r in refs if (r / f"{scene}.png").exists()]
        if not loaded:
            continue
        images[scene] = loaded
        pairs = [metrics(a, b) for a, b in itertools.combinations(loaded, 2) if a.shape == b.shape]
        floors[scene] = combine(pairs, True) if pairs else metrics(loaded[0], loaded[0])

    if not args.testdir:
        out = ["| scene | runs | " + " | ".join(HEADERS) + " | unstable pixels % | median ms | p99 ms | max ms |",
               "|---|---:|" + "---:|" * (len(HEADERS) + 4)]
        for scene in scenes:
            if scene not in floors:
                out.append(f"| {scene} | 0 |" + " - |" * (len(HEADERS) + 4))
                continue
            t = frame_times(refs, scene) or {}
            unstable = unstable_mask(images[scene]).mean() * 100 if len(images[scene]) > 1 else 0.0
            out.append(f"| {scene} | {len(images[scene])} | " +
                       " | ".join(show(k, floors[scene][k]) for k in COLUMNS) +
                       f" | {unstable:.3f} | {t.get('median_ms', '-')} | {t.get('p99_ms', '-')} | {t.get('max_ms', '-')} |")
        print("\n".join(out))
        if args.out:
            args.out.mkdir(parents=True, exist_ok=True)
            (args.out / "floor.md").write_text("\n".join(out) + "\n")
            (args.out / "floor.json").write_text(json.dumps(floors, indent=1) + "\n")
        return 0

    tests = runs_of(args.testdir)
    out_dir = args.out or args.testdir / "compare"
    out_dir.mkdir(parents=True, exist_ok=True)
    report = {"reference": str(args.refdir), "test": str(args.testdir), "margins": MARGINS, "scenes": {}}
    rows = ["| scene | verdict | " + " | ".join(h + " (floor)" for h in HEADERS) + " | stable pixels % > 8 |",
            "|---|---|" + "---:|" * (len(HEADERS) + 1)]
    times = ["| scene | ref median | test median | ref p99 | test p99 | ref max | test max |",
             "|---|---:|---:|---:|---:|---:|---:|"]
    failed = 0
    for scene in scenes:
        entry = {"verdict": "FAIL", "reasons": []}
        report["scenes"][scene] = entry
        worst = None
        if scene not in floors:
            entry["reasons"].append("no reference image")
        for run in tests:
            path = run / f"{scene}.png"
            if scene not in floors:
                break
            moved = drift(run, scene)
            if moved is not None and moved > DRIFT_LIMIT:
                entry["reasons"].append(f"{run.name}: late shot differs from the main shot in {moved:g} % of pixels "
                                        f"> {DRIFT_LIMIT:g} %")
            if not path.exists():
                entry["reasons"].append(f"{run.name}: no test image")
                continue
            test = load(path)
            matched = [r for r in images[scene] if r.shape == test.shape]
            if not matched:
                entry["reasons"].append(f"{run.name}: size {test.shape[1]}x{test.shape[0]} differs from the reference")
                continue
            values = [metrics(r, test) for r in matched]
            best = combine(values, False)
            if worst is None or best["mean_abs"] >= worst[0]["mean_abs"]:
                nearest = min(range(len(matched)), key=lambda i: values[i]["mean_abs"])
                worst = (best, test, matched[nearest])
            for key, (limit, larger_is_worse, _) in GATES.items():
                bound = limit(floors[scene][key])
                if (best[key] > bound) if larger_is_worse else (best[key] < bound):
                    entry["reasons"].append(f"{run.name}: {key} {show(key, best[key])} "
                                            f"{'>' if larger_is_worse else '<'} limit {show(key, bound)}")
        stable = None
        if worst:
            best, test, ref = worst
            entry.update(test=best, floor=floors[scene])
            keep = ~unstable_mask(matched) if len(matched) > 1 else np.ones(test.shape[:2], bool)
            if keep.any():
                stable = float((np.abs(ref - test).max(axis=2)[keep] > 8).mean() * 100)
            entry["stable_pct_over_8"] = stable
            heat = heat_map(ref, test)
            heat.save(out_dir / f"{scene}_heat.png")
            side_by_side(ref, test, heat, scene).save(out_dir / f"{scene}_side.png")
        if not entry["reasons"]:
            entry["verdict"] = "pass"
        failed += entry["verdict"] != "pass"
        cells = [f"{show(k, worst[0][k])} ({show(k, floors[scene][k])})" if worst else "-" for k in COLUMNS]
        rows.append(f"| {scene} | {entry['verdict']} | " + " | ".join(cells) +
                    f" | {'-' if stable is None else f'{stable:.4f}'} |")
        a, b = frame_times(refs, scene) or {}, frame_times(tests, scene) or {}
        entry["frametimes"] = {"reference": a, "test": b}
        times.append(f"| {scene} | " + " | ".join(f"{a.get(k, '-')} | {b.get(k, '-')}"
                                                 for k in ("median_ms", "p99_ms", "max_ms")) + " |")

    summary = f"{len(scenes) - failed} of {len(scenes)} scenes pass."
    text = [f"# Parity: `{args.testdir}` against `{args.refdir}`", "", summary, "", MARGINS, "", *rows, ""]
    reasons = [f"- **{s}**: " + "; ".join(e["reasons"]) for s, e in report["scenes"].items() if e["reasons"]]
    if reasons:
        text += ["## Failures", "", *reasons, ""]
    text += ["## Frame times (ms, not gated)", "", *times, "",
             "Images: `<scene>_heat.png` and `<scene>_side.png` in this folder."]
    (out_dir / "report.md").write_text("\n".join(text) + "\n")
    (out_dir / "report.json").write_text(json.dumps(report, indent=1) + "\n")
    print("\n".join(rows))
    for line in reasons:
        print(line)
    print(f"{summary} Report: {out_dir / 'report.md'}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
