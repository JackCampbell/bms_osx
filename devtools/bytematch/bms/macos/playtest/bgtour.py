#!/usr/bin/env python3
"""Background level tour for the native Mac Black Mesa.

Sends no keyboard, mouse or screen-capture events and never activates the game:
each map runs in its own process, started with the SDL background-app hints, muted,
driven by a generated cfg, and the screenshots come from the engine's `jpeg` command.
The user can keep working while it runs.

usage: bgtour.py <staged-game-dir> <out-dir> [--map M ...] [--timeout S]
"""
import argparse, json, os, re, shutil, signal, subprocess, sys, time
from pathlib import Path

VIEWPOINTS = Path("/Volumes/Expansion/mac-ports/blackmesa-work/playtest/retail-26768221/viewpoints.json")
ENV = {
    "SDL_MAC_BACKGROUND_APP": "1",
    "SDL_WINDOW_ACTIVATE_WHEN_RAISED": "0",
    "SDL_WINDOW_ACTIVATE_WHEN_SHOWN": "0",
    "SDL_HINT_WINDOW_ACTIVATE_WHEN_RAISED": "0",
    "SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN": "0",
}
ERR_RE = re.compile(r"error|failed|can't|cannot|unable|missing|warning|assert|bad ", re.I)


def frontmost():
    try:
        return subprocess.run(["osascript", "-e", 'tell application "System Events" to get name of first process whose frontmost is true'],
                              capture_output=True, text=True, timeout=10).stdout.strip()
    except Exception:
        return "?"


def make_stage(src: Path, stage: Path):
    if not stage.exists():
        subprocess.run(["cp", "-c", "-R", str(src), str(stage)], check=True)
    cfg = stage / "bms" / "cfg"
    cfg.mkdir(exist_ok=True)
    sm = cfg / "skill_manifest.cfg"
    if sm.is_symlink():
        text = sm.read_text(errors="replace")
        sm.unlink()
        # BMS executes skill_manifest.cfg on every map load: chain the tour script after it.
        sm.write_text(text.rstrip() + "\nexec bgtour_post\n")


def write_cfg(stage: Path, m: dict, nviews: int):
    """BMS execs skill_manifest.cfg on every map load; the stage chains bgtour_post.cfg after it.
    exec runs a cfg line by line, so `wait` only delays the rest of its own line: the tour is one alias."""
    name = m["map"]
    steps = [["wait 250", f"echo BGTOUR_READY {name}", f"jpeg bg_{name}_0 90", "wait 40"]]
    i = 1
    for v in m.get("views", [])[: nviews]:
        if "origin" not in v:
            continue
        x, y, z = v["origin"]
        p, yw, r = v.get("angles", [0, 0, 0])
        z += 64 if v["kind"] in ("info_player_start", "info_landmark", "info_target", "info_teleport_destination") else 0
        steps.append([f"setpos {x:.1f} {y:.1f} {z:.1f}", f"setang {p:.1f} {yw:.1f} 0", "wait 120", f"jpeg bg_{name}_{i} 90",
                      f"echo BGTOUR_VIEW {name} {i} {v['kind']}", "wait 40"])
        i += 1
    steps.append([f"echo BGTOUR_DONE {name}", "wait 20", "quit"])
    pre = ["con_timestamp 1", "fps_max 90", "sv_cheats 1", "cl_showfps 0", "notarget", "god"]
    # Short chained aliases: a long single alias line is dropped by the parser.
    al = []
    for k, st in enumerate(steps):
        nxt = [f"bgt{k+1}"] if k + 1 < len(steps) else []
        al.append(f'alias bgt{k} "' + "; ".join(st + nxt) + '"')
    text = "\n".join(pre + al + ["bgt0"]) + "\n"
    (stage / "bms" / "cfg" / "bgtour_post.cfg").write_text(text)
    return i


def run_map(stage: Path, out: Path, m: dict, timeout: int, nviews: int):
    name = m["map"]
    nshots = write_cfg(stage, m, nviews)
    shots = stage / "bms" / "screenshots"
    for f in shots.glob(f"bg_{name}_*.jpg"):
        f.unlink()
    log = stage / "bms" / "console.log"
    if log.exists():
        log.unlink()
    env = dict(os.environ, **ENV)
    # launch.sh runs bms_osx directly with the no-focus shim (DYLD_INSERT_LIBRARIES does not survive /bin/bash in run.sh).
    args = ["/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/launch.sh", str(stage), "+map", name]
    t0 = time.time()
    p = subprocess.Popen(args, cwd=stage, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=True)
    status = None
    try:
        status = p.wait(timeout=timeout)
    except subprocess.TimeoutExpired:
        os.killpg(p.pid, signal.SIGKILL)
        p.wait()
        status = "timeout"
    dt = time.time() - t0
    mo = out / name
    mo.mkdir(parents=True, exist_ok=True)
    got = sorted(shots.glob(f"bg_{name}_*.jpg"))
    for f in got:
        shutil.copy2(f, mo / f.name)
    text = log.read_text(errors="replace") if log.exists() else ""
    (mo / "console.log").write_text(text)
    errs = {}
    for ln in text.splitlines():
        if ERR_RE.search(ln):
            k = re.sub(r"\d+(\.\d+)?", "#", ln.strip())[:160]
            errs[k] = errs.get(k, 0) + 1
    done = "BGTOUR_DONE" in text
    ok = done and len(got) == nshots
    if done and len(got) == nshots and status not in (0, None):
        res_note = f"crashed on quit (exit {status})"
    else:
        res_note = ""
    res = {"map": name, "status": "ok" if ok else "fail", "exit": status, "secs": round(dt, 1), "shots": len(got),
           "expected_shots": nshots, "done_marker": done,
           "errors": sorted(errs.items(), key=lambda kv: -kv[1])[:25], "note": res_note}
    return res


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("game")
    ap.add_argument("out")
    ap.add_argument("--map", action="append")
    ap.add_argument("--timeout", type=int, default=300)
    ap.add_argument("--views", type=int, default=4)
    a = ap.parse_args()
    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    stage = out / "stage"
    make_stage(Path(a.game), stage)
    maps = json.loads(VIEWPOINTS.read_text())["maps"]
    if a.map:
        maps = [m for m in maps if m["map"] in a.map]
    results = []
    rpath = out / "results.json"
    if rpath.exists():
        results = json.loads(rpath.read_text())
    done = {r["map"] for r in results}
    for m in maps:
        if m["map"] in done:
            continue
        before = frontmost()
        r = run_map(stage, out, m, a.timeout, a.views)
        r["frontmost_before"] = before
        r["frontmost_after"] = frontmost()
        results.append(r)
        rpath.write_text(json.dumps(results, indent=1))
        print(f"{r['status']:5} {r['map']:22} exit={r['exit']} {r['secs']}s shots={r['shots']}/{r['expected_shots']} front={r['frontmost_after']}", flush=True)
    print("done", sum(r["status"] == "ok" for r in results), "/", len(results))


if __name__ == "__main__":
    main()
