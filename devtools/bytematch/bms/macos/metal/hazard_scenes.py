#!/usr/bin/env python3
"""Scenes for the encoder-ordering hazard check (stale or foreign tiles in screenshots).

Writes a scene file for parity/capture.py --scene-file: the given scenes of parity/scenes.json, each frozen
as usual, then N `jpeg` shots (the engine's own jpeg path: ReadPixels, GetRenderTargetData and a lock of the
backbuffer copy) a few frames apart, then the usual lossless screenshot, frame-time window and late shot.
A frozen scene renders the same image every frame, so every one of those shots should agree: a pass or copy
that ran before the one it depends on shows up as a region that differs (hazard_check.py).

usage: hazard_scenes.py <out.json> [--scenes a,b,c] [--jpegs N]
"""
import argparse
import json
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT = "water_expensive,xen_fog,sky_csm_desert,monitor_rtt,loading_screen"
FREEZE = {"pause": ["setpause nomsg"], "clock": ["host_framerate 0.000001"], "none": []}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out", type=Path)
    ap.add_argument("--scenes", default=DEFAULT)
    ap.add_argument("--jpegs", type=int, default=8)
    args = ap.parse_args()
    data = json.loads((HERE.parent / "parity" / "scenes.json").read_text())
    by_name = {s["name"]: s for s in data["scenes"]}
    scenes = []
    for name in args.scenes.split(","):
        scene = json.loads(json.dumps(by_name[name]))
        steps = scene.setdefault("steps", [])
        freeze = FREEZE[scene.get("freeze", "pause")]
        if freeze:
            steps.append({"do": freeze, "wait": scene.get("converge", 800)})
        for _ in range(args.jpegs):
            steps.append({"do": ["jpeg"], "wait": 24})
        scene["freeze"] = "none"
        scene["covers"] = "hazard check: " + scene.get("covers", "")
        scenes.append(scene)
    data["scenes"] = scenes
    args.out.write_text(json.dumps(data, indent=1) + "\n")
    print(f"{args.out}: {len(scenes)} scenes, {args.jpegs} jpeg shots each")


if __name__ == "__main__":
    main()
