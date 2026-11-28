#!/usr/bin/env python3
"""One background Blue Shift scenario: write a cfg, launch through playtest/nofocus/launch.sh, wait for a marker.

usage: run.py <name> <timeout s> <cfg file> [--bms] [--ugc] [-- extra launch args]
  --bms   start in the stage's Black Mesa (bms) instead of the Blue Shift folder (the Add-ons flow)
  --ugc   the offline Steam stand-in reports Workshop item 2424633574 as installed in the stage
  --bmscfg F   a different cfg for the bms side (the Add-ons flow starts in bms, then switches to Blue Shift)
The cfg is copied to <game>/cfg/r12bs.cfg and run with +exec r12bs. It should `echo R12BS_DONE` then `quit`.
Evidence: evidence/<name>/ (console.log, stdout/stderr, jpegs, frontmost-app log, timings).
"""
import os, shutil, signal, subprocess, sys, time
from pathlib import Path

LANE = Path("/Volumes/Expansion/mac-ports/blackmesa-work/bms-r12-blueshift")
STAGE = LANE / "s1"
MOD = STAGE / "ws/2424633574/bshift"
LAUNCH = "/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/launch.sh"
FRONTWATCH = "/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/frontwatch"

args = sys.argv[1:]
extra = []
if "--" in args:
    i = args.index("--"); extra = args[i + 1:]; args = args[:i]
name, timeout, cfg = args[0], float(args[1]), Path(args[2])
use_bms = "--bms" in args
use_ugc = "--ugc" in args
bms_cfg = Path(args[args.index("--bmscfg") + 1]) if "--bmscfg" in args else cfg

game = STAGE / "bms" if use_bms else MOD
out = LANE / "evidence" / name
if out.exists():
    shutil.rmtree(out)
out.mkdir(parents=True)
for g in (STAGE / "bms", MOD):
    (g / "cfg").mkdir(exist_ok=True)
    shutil.copy(bms_cfg if g == STAGE / "bms" else cfg, g / "cfg" / "r12bs.cfg")   # both: the Add-ons flow switches games
    req = g / "r12-request.txt"
    if req.exists():
        req.unlink()
    for f in list((g / "screenshots").glob("r12_*.jpg")) if (g / "screenshots").exists() else []:
        f.unlink()
    log = g / "console.log"
    if log.exists():
        log.unlink()

env = dict(os.environ)
env.update(BMS_STEAMSTUB="1", BMS_STEAMSTUB_DIR=str(LANE / "stub"))
if not use_bms:
    env["BMS_GAME"] = str(MOD)
if use_ugc:
    env["BMS_STEAMSTUB_UGC"] = f"2424633574|Black Mesa: Blue Shift|{STAGE / 'ws/2424633574'}"
else:
    env.pop("BMS_STEAMSTUB_UGC", None)

watch = subprocess.Popen([FRONTWATCH, str(int(timeout) + 30)], stdout=open(out / "frontmost.txt", "w"), stderr=subprocess.STDOUT)
cmd = [LAUNCH, str(STAGE), "+engine_no_focus_sleep", "0", "+exec", "r12bs"] + extra
(out / "cmd.txt").write_text(" ".join(cmd) + "\n" + "\n".join(f"{k}={env[k]}" for k in sorted(env) if k.startswith("BMS_")) + "\n")
t0 = time.time()
proc = subprocess.Popen(cmd, env=env, stdout=open(out / "stdout.log", "w"), stderr=open(out / "stderr.log", "w"),
                        start_new_session=True)
marks = {}
result = "timeout"
while time.time() - t0 < timeout:
    if proc.poll() is not None:
        try:
            os.kill(proc.pid, 0)   # a debugger attach can make poll() report an exit: is it really gone?
        except ProcessLookupError:
            result = f"exit {proc.returncode}"
            break
    for g in (MOD, STAGE / "bms"):
        log = g / "console.log"
        if log.exists():
            text = log.read_text(errors="replace")
            for line in text.splitlines():
                if "R12BS_" in line and (m := line[line.index("R12BS_"):].split()[0]) not in marks:
                    marks[m] = round(time.time() - t0, 1)
    time.sleep(0.5)
else:
    # Hung or still running at the deadline: sample it, then stop it.
    try:
        subprocess.run(["sample", str(proc.pid), "5", "-file", str(out / "sample-at-timeout.txt")], capture_output=True, timeout=90)
    except subprocess.TimeoutExpired:
        pass
    os.killpg(proc.pid, signal.SIGTERM)
    try:
        proc.wait(15)
    except subprocess.TimeoutExpired:
        os.killpg(proc.pid, signal.SIGKILL); proc.wait()
elapsed = round(time.time() - t0, 1)
watch.terminate()
for g, tag in ((MOD, "bshift"), (STAGE / "bms", "bms")):
    if (g / "console.log").exists():
        shutil.copy(g / "console.log", out / f"console-{tag}.log")
    for f in sorted((g / "screenshots").glob("r12_*.jpg")) if (g / "screenshots").exists() else []:
        shutil.copy(f, out / f.name)
summary = [f"result: {result}", f"elapsed: {elapsed}s"] + [f"{t:>7}s {m}" for m, t in sorted(marks.items(), key=lambda kv: kv[1])]
(out / "summary.txt").write_text("\n".join(summary) + "\n")
print("\n".join(summary))
