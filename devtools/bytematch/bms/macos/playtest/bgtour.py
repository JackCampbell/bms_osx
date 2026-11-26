#!/usr/bin/env python3
"""Run a cfg-driven map tour in a private Black Mesa stage."""
import argparse
from contextlib import suppress
import json
import os
from pathlib import Path
import shutil
import signal
import subprocess
import time


LAUNCH = Path(__file__).with_name("launch_background.sh")


def prepare(stage, name, views):
    cfg = stage / "bms/cfg"
    manifest = cfg / "skill_manifest.cfg"
    hook = "exec bgtour_post"
    text = manifest.read_text(errors="replace")
    if hook not in text.splitlines():
        if manifest.is_symlink():
            manifest.unlink()
        manifest.write_text(text.rstrip() + "\n" + hook + "\n")

    steps = [["wait 250", f"echo BGTOUR_READY_{name}", f"jpeg bg_{name}_0 90", "wait 40"]]
    shot = 1
    for view in views:
        if "origin" not in view:
            continue
        x, y, z = view["origin"]
        pitch, yaw, _ = view.get("angles", (0, 0, 0))
        if view["kind"] in ("info_player_start", "info_landmark", "info_target",
                            "info_teleport_destination"):
            z += 64
        steps.append([f"setpos {x:.1f} {y:.1f} {z:.1f}", f"setang {pitch:.1f} {yaw:.1f} 0",
                      "wait 120", "getpos", f"jpeg bg_{name}_{shot} 90", "wait 40"])
        shot += 1
    steps.append([f"echo BGTOUR_DONE_{name}", "wait 20", "quit"])

    lines = ["con_timestamp 1", "fps_max 90", "sv_cheats 1", "cl_showfps 0", "notarget", "god"]
    # wait delays its own command string. Chaining aliases also keeps each
    # string below the console's length limit.
    for i, commands in enumerate(steps):
        if i + 1 < len(steps):
            commands.append(f"bgt{i+1}")
        lines.append(f'alias bgt{i} "' + "; ".join(commands) + '"')
    path = cfg / "bgtour_post.cfg"
    if path.is_symlink():
        raise ValueError(f"expected a private file at {path}")
    path.write_text("\n".join(lines + ["bgt0", ""]))
    return shot


def run_map(args, entry):
    stage = args.stage
    name = entry["map"]
    out = args.out / name
    out.mkdir(parents=True)
    expected = prepare(stage, name, entry.get("views", [])[:args.views])
    shots = stage / "bms/screenshots"
    pattern = f"bg_{name}_*.jpg"
    for shot in shots.glob(pattern):
        shot.unlink()
    console = stage / "bms/console.log"
    console.unlink(missing_ok=True)

    start = time.monotonic()
    command = [LAUNCH, args.arch, args.shim, stage, "+map", name]
    with (out / "process.log").open("wb") as log:
        proc = subprocess.Popen(command, stdout=log, stderr=subprocess.STDOUT,
                                start_new_session=True)
        try:
            status = proc.wait(timeout=args.timeout)
        except subprocess.TimeoutExpired:
            status = "timeout"
        finally:
            if proc.poll() is None:
                with suppress(ProcessLookupError):
                    os.killpg(proc.pid, signal.SIGKILL)
                proc.wait()

    captured = sorted(shots.glob(pattern))
    for shot in captured:
        shutil.copy2(shot, out)
    text = console.read_text(errors="replace") if console.exists() else ""
    (out / "console.log").write_text(text)
    return dict(map=name, exit=status, seconds=round(time.monotonic() - start, 1),
                shots=len(captured), expected=expected, done=f"BGTOUR_DONE_{name}" in text)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stage", type=Path)
    parser.add_argument("out", type=Path)
    parser.add_argument("--arch", choices=("arm64", "x86_64"), required=True)
    parser.add_argument("--shim", type=Path, required=True)
    parser.add_argument("--viewpoints", type=Path, required=True)
    parser.add_argument("--map", action="append", required=True)
    parser.add_argument("--timeout", type=int, default=480)
    parser.add_argument("--views", type=int, default=2)
    args = parser.parse_args()
    signal.signal(signal.SIGTERM, terminate)
    args.stage = args.stage.resolve(strict=True)
    args.shim = args.shim.resolve(strict=True)
    if not args.stage.is_dir() or (args.stage / "bms/cfg").is_symlink():
        parser.error("the stage must contain a private cfg directory")
    maps = {entry["map"]: entry for entry in json.loads(args.viewpoints.read_text())["maps"]}
    for name in args.map:
        if name not in maps:
            parser.error(f"unknown map {name}")
    args.out.mkdir(parents=True, exist_ok=False)
    results = []
    for name in args.map:
        result = run_map(args, maps[name])
        results.append(result)
        (args.out / "results.json").write_text(json.dumps(results, indent=2) + "\n")
        print(json.dumps(result), flush=True)
    return int(any(not r["done"] or r["shots"] != r["expected"] or r["exit"] != 0
                   for r in results))


def terminate(signum, _frame):
    raise SystemExit(128 + signum)


if __name__ == "__main__":
    raise SystemExit(main())
