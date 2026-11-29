#!/usr/bin/env python3
"""Run the game once in the background for a renderer check and collect what it produced.

usage: mtlrun.py <stage> <out-dir> [--map MAP] [--cmds "c1; c2; ..."] [--frames N] [--timeout S] [-- extra launch args]

Never activates the game: it goes through playtest/nofocus/launch.sh (no-focus shim, windowed, app 480 or
the offline Steam stand-in). Without --map the commands run from autoexec.cfg at the main menu; with --map
they run after every map load (BMS execs cfg/skill_manifest.cfg then). At the menu `wait` also ticks while
the background map loads, so a shot can come before it is in: use the parity harness's menu_main scene
(capture.py --scenes menu_main) for menu images. The commands run after N frames
(default 300), then the game takes `jpeg mtl_<n>` shots where the commands say `SHOT`, and quits.
Console log, stderr and screenshots land in <out-dir>.
"""
import argparse, shutil, subprocess, sys, time
from pathlib import Path

LAUNCH = "/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/launch.sh"


def replace_link(path: Path):
    """Content files in a stage may be symlinks into the read-only retail depot: copy before editing."""
    if path.is_symlink():
        text = path.read_text(errors="replace")
        path.unlink()
        path.write_text(text)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("stage", type=Path)
    ap.add_argument("out", type=Path)
    ap.add_argument("--map")
    ap.add_argument("--cmds", default="")
    ap.add_argument("--frames", type=int, default=300)
    ap.add_argument("--timeout", type=int, default=240)
    argv = sys.argv[1:]
    extra = []
    if "--" in argv:
        extra = argv[argv.index("--") + 1:]
        argv = argv[:argv.index("--")]
    a = ap.parse_args(argv)
    a.out.mkdir(parents=True, exist_ok=True)
    cfg = a.stage / "bms" / "cfg"
    shots = a.stage / "bms" / "screenshots"
    if shots.exists():
        for f in shots.glob("mtl_*.jpg"):
            f.unlink()
    # Steps: wait, then the user's commands split at SHOT into jpeg captures, then quit.
    parts = [p.strip() for p in a.cmds.split("SHOT")] if a.cmds else [""]
    steps = [[f"wait {a.frames}", "echo MTLRUN_READY"]]
    for k, p in enumerate(parts):
        st = [c.strip() for c in p.split(";") if c.strip()]
        if k < len(parts) - 1 or not a.cmds:
            st += ["wait 60", f"jpeg mtl_{k} 100", f"echo MTLRUN_SHOT {k}", "wait 30"]
        steps.append(st)
    steps.append(["echo MTLRUN_DONE", "wait 10", "quit"])
    # An alias line over 512 characters is dropped ("Unknown command"): chain short aliases instead.
    chunks = []
    for st in steps:
        cur = []
        for c in st:
            if cur and len("; ".join(cur + [c])) > 400:
                chunks.append(cur)
                cur = []
            cur.append(c)
        chunks.append(cur)
    al = []
    for k, st in enumerate(chunks):
        nxt = [f"mtlr{k+1}"] if k + 1 < len(chunks) else []
        al.append(f'alias mtlr{k} "' + "; ".join(st + nxt) + '"')
    script = "\n".join(["con_timestamp 1", "sv_cheats 1"] + al + ["mtlr0"]) + "\n"
    (cfg / "mtlrun_post.cfg").write_text(script)
    hook = cfg / ("skill_manifest.cfg" if a.map else "autoexec.cfg")
    replace_link(hook)
    base = hook.read_text(errors="replace")
    base = "\n".join(l for l in base.splitlines() if "mtlrun_post" not in l)
    hook.write_text(base.rstrip() + "\nexec mtlrun_post\n")

    log = a.stage / "bms" / "console.log"
    if log.exists():
        log.unlink()
    args = [LAUNCH, str(a.stage)] + extra + (["+map", a.map] if a.map else [])
    t0 = time.time()
    with open(a.out / "stdout.log", "wb") as so:
        p = subprocess.Popen(args, stdout=so, stderr=subprocess.STDOUT)
        try:
            rc = p.wait(timeout=a.timeout)
        except subprocess.TimeoutExpired:
            p.kill()
            rc = "timeout"
        # A debugger attached to the game (mtldebug.sh) takes over the wait: poll the process instead.
        exe = str(a.stage / "bms_osx")
        while time.time() - t0 < a.timeout and subprocess.run(["pgrep", "-f", "^" + exe], capture_output=True).returncode == 0:
            time.sleep(1)
    dt = time.time() - t0
    # Leave the stage as it was (other tools clone it): drop the hook and the script.
    hook.write_text(base.rstrip() + "\n")
    (cfg / "mtlrun_post.cfg").unlink(missing_ok=True)
    if log.exists():
        shutil.copy(log, a.out / "console.log")
    n = 0
    if shots.exists():
        for f in sorted(shots.glob("mtl_*.jpg")):
            shutil.copy(f, a.out / f.name)
            n += 1
    print(f"exit {rc} after {dt:.1f}s, {n} shots -> {a.out}")


if __name__ == "__main__":
    main()
