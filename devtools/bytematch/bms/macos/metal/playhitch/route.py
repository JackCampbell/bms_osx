#!/usr/bin/env python3
"""Gameplay hitch run on one of the user's saves (lane bms-r12-playhitch).

usage: route.py <stage> <out-dir> <save> [--secs N] [--menu] [-- extra launch args, e.g. -gl or -metal]

The stage carries copies of the user's saves (bms/save). The save loads from the command line; once the map is up
the driver turns on sv_cheats and god (not notarget: the enemies fight) and plays for --secs seconds (default 90):
walking forward with turns, jumps, fire bursts (+attack) and quick 180-degree looks, the kind of input a player
gives. --menu then opens the pause menu (gameui_activate) for 8 s and closes it. Then a normal quit.

Settings as the user plays (their int35 config.cfg): 1920x1200 window (invisible), mat_antialias 8,
mat_queue_mode 2, vsync off, engine_no_focus_sleep 0 (a test window never has focus). Sound cannot be on:
launch.sh always passes -nosound (and the Mac engine's only audio device is an AudioQueue on the real output).

The game runs with -gl_trace_frames (GL_PRESENT per frame on stdout). The hitch lines come from host_hitch_ms
([frame], main thread, both renderers) and mtl_hitch_ms ([tometal], render thread, Metal), both 50 ms.
hitches.py summarises console.log into hitches.txt.

Control channel as stutterwalk.py: BMS execs skill_manifest.cfg on each map load; a console tick loop execs
cfg/rtctl.cfg every few frames; each command block ends by echoing its marker into console.log.
"""
import os
import random
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

LAUNCH = "/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/launch.sh"
FRONTWATCH = "/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/frontwatch"
HERE = Path(__file__).resolve().parent
BLOCK_TIMEOUT = 60.0
LOADWAIT = 300.0

argv = sys.argv[1:]
extra = []
if "--" in argv:
    extra = argv[argv.index("--") + 1:]
    argv = argv[:argv.index("--")]
secs = 90.0
if "--secs" in argv:
    secs = float(argv[argv.index("--secs") + 1])
menu = "--menu" in argv
pos = [a for i, a in enumerate(argv) if not a.startswith("--") and (i == 0 or argv[i - 1] != "--secs")]
stage, out, save = Path(pos[0]).resolve(), Path(pos[1]).resolve(), pos[2]
out.mkdir(parents=True, exist_ok=True)
seed = int(os.environ.get("RT_SEED", "7"))	# the same input sequence for the Metal and GL run of a pair
rng = random.Random(seed)

exe = (stage / "bms_osx").read_bytes()
m = re.search(rb"<string>(com\.crowbarcollective\.[a-z0-9]+)</string>", exe)
bundle = m.group(1).decode() if m else ""
if not bundle or bundle == "com.crowbarcollective.blackmesa":
    sys.exit(f"stage {stage} has bundle id {bundle!r}: give it a private one first (private_bundle_id.sh)")
for _ in range(120):
    if not subprocess.run(["pgrep", "-f", f"{stage}/bms_osx"], capture_output=True).stdout.strip():
        break
    time.sleep(1)
else:
    sys.exit(f"a game of {stage} is still running")
notes = [f"bundle id {bundle}", f"save {save}, {secs:.0f} s, menu {menu}, seed {seed}"]
# Autosaves along the route write into bms/save: every run starts from the saves the stage had first.
saves, orig = stage / "bms" / "save", stage / "bms" / "save.rt-orig"
if not orig.exists():
    shutil.copytree(saves, orig)
shutil.rmtree(saves, ignore_errors=True)
shutil.copytree(orig, saves)

cfg = stage / "bms" / "cfg"
ctl = cfg / "rtctl.cfg"
ctl.write_text("\n")
(cfg / "rtwalk.cfg").write_text("\n".join([
    "con_timestamp 1", "engine_no_focus_sleep 0", "mat_vsync 0", "mtl_hitch_ms 50", "host_hitch_ms 50",
    "mat_queue_mode 2", "mat_antialias 8", "mat_setvideomode 1920 1200 1 0",
    'alias rt_tick "wait 5; exec rtctl; rt_tick"', "alias rt_gate_1 rt_body_1",
    'alias rt_kick "alias rt_kick; wait 300; rt_tick"',
]) + "\n")
hook = cfg / "skill_manifest.cfg"
if hook.is_symlink():
    text = hook.read_text(errors="replace")
    hook.unlink()
    hook.write_text(text)
base = "\n".join(l for l in hook.read_text(errors="replace").splitlines() if "rt_" not in l and "RT_" not in l)
hook.write_text(base.rstrip() + "\necho RT_MAPLOADED\nrt_kick\n")
log = stage / "bms" / "console.log"
log.unlink(missing_ok=True)
stdout_path = out / "stdout.log"
watch = subprocess.Popen([FRONTWATCH, "1800"], stdout=open(out / "frontmost.txt", "w"), stderr=subprocess.STDOUT)
cmd = [LAUNCH, str(stage), "-gl_trace_frames"] + extra + ["+exec", "rtwalk", "+load", save]
load0 = os.getloadavg()
others0 = subprocess.run(["pgrep", "-fl", "bms_osx"], capture_output=True, text=True).stdout.strip().splitlines()
t0 = time.time()
p = subprocess.Popen(cmd, stdout=open(stdout_path, "w"), stderr=open(out / "stderr.log", "w"), start_new_session=True)
seq = 0
timeline = []


def note(what):
    timeline.append(f"{time.time() - t0:7.1f}s {what}")


def text():
    try:
        return log.read_text(errors="replace")
    except OSError:
        return ""


def wait_for(marker, timeout, count=1):
    end = time.time() + timeout
    while time.time() < end and p.poll() is None:
        if text().count(marker) >= count:
            return True
        time.sleep(0.1)
    return False


def write_atomic(path, body):
    tmp = path.with_name(path.name + ".tmp")
    tmp.write_text(body)
    os.replace(tmp, path)


def send(*commands, timeout=BLOCK_TIMEOUT):
    """Block N runs once: gate N is defined only by block N-1's run (stutterwalk.py's scheme)."""
    global seq
    seq += 1
    mark = f"RT_CTL_{seq}"
    body = "; ".join(commands)
    defn = f'alias rt_body_{seq} "alias rt_gate_{seq}; alias rt_gate_{seq + 1} rt_body_{seq + 1}; {body}; echo {mark}"'
    write_atomic(ctl, defn + f"\nrt_gate_{seq}\n")
    ok = wait_for(mark, timeout)
    if not ok and p.poll() is None:
        note(f"block {seq} did not run: sent again")
        write_atomic(ctl, defn + f"\nalias rt_gate_{seq} rt_body_{seq}\nrt_gate_{seq}\n")
        ok = wait_for(mark, 30)
    write_atomic(ctl, "\n")
    return ok


def god_on():
    for _ in range(4):
        states = re.findall(r"godmode (ON|OFF)", text())
        if states and states[-1] == "ON":
            return True
        send("god")
        end = time.time() + 30
        while time.time() < end and p.poll() is None and len(re.findall(r"godmode (ON|OFF)", text())) <= len(states):
            time.sleep(0.5)
    return re.findall(r"godmode (ON|OFF)", text())[-1:] == ["ON"]


def play(seconds):
    """Forward walk with a turn, a jump or a fire burst every 1.5-3 s, and a quick look round now and then."""
    end = time.time() + seconds
    send("+forward")
    while time.time() < end and p.poll() is None:
        time.sleep(rng.uniform(1.5, 3.0))
        r = rng.random()
        if r < 0.3:
            send("+left" if rng.random() < 0.5 else "+right")
            time.sleep(rng.uniform(0.3, 0.9))
            send("-left", "-right")
        elif r < 0.5:
            send("+jump")
            time.sleep(0.3)
            send("-jump")
        elif r < 0.8:
            send("+attack")
            time.sleep(rng.uniform(0.5, 1.5))
            send("-attack")
        else:
            send("cl_yawspeed 900", "+right")	# about 180 degrees: what was behind comes into view
            time.sleep(0.2)
            send("-right", "cl_yawspeed 210")
    send("-forward", "-left", "-right", "-attack", "-jump")


try:
    ok = wait_for("RT_MAPLOADED", LOADWAIT)
    note(f"{save} loaded: {ok}")
    if not ok:
        raise SystemExit
    time.sleep(3)
    ok = False
    for _ in range(4):
        if send("sv_cheats 1", "gameui_hide"):
            ok = True
            break
    if not ok or not god_on():
        note("sv_cheats or god did not take: stopped")
        raise SystemExit
    send("echo RT_PLAY")
    note("play")
    # RT_SAMPLE=<secs>: `sample` the game (1 ms) for that long from the start of play (samples.txt).
    if os.environ.get("RT_SAMPLE"):
        sampler = subprocess.Popen(["sample", str(p.pid), os.environ["RT_SAMPLE"], "1", "-mayDie", "-file", str(out / "samples.txt")],
                                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        note(f"sampling {os.environ['RT_SAMPLE']} s")
    play(secs)
    send("echo RT_PLAYEND")
    if menu:
        note("pause menu")
        send("echo RT_MENU", "gameui_activate")
        time.sleep(8)
        send("gameui_hide", "echo RT_MENUEND")
        time.sleep(3)
    send("echo RT_END")
    note("quit")
    send("quit", timeout=30)
    end = time.time() + 120
    while p.poll() is None and time.time() < end:
        time.sleep(1)
finally:
    if p.poll() is None:
        note("no quit within 120 s: killed")
        p.kill()
    rc = p.wait()
    watch.terminate()
    hook.write_text(base.rstrip() + "\n")
    ctl.unlink(missing_ok=True)
    (cfg / "rtwalk.cfg").unlink(missing_ok=True)
    if log.exists():
        log.replace(out / "console.log")
    others = [l for l in others0 if str(stage) not in l]
    notes.append(f"load at start {load0[0]:.1f} {load0[1]:.1f} {load0[2]:.1f}; at end {os.getloadavg()[0]:.1f}; "
                 f"other bms_osx at start: {len(others)} ({'; '.join(o[:110] for o in others)})")
    (out / "run.txt").write_text(" ".join(cmd) + f"\nexit {rc} after {time.time() - t0:.0f}s\n" + "\n".join(notes) + "\n"
                                 + "\n".join(timeline) + "\n")
    st = subprocess.run([sys.executable, "-I", str(HERE / "hitches.py"), str(out / "console.log")], capture_output=True, text=True)
    (out / "hitches.txt").write_text(st.stdout + st.stderr)
    print((out / "run.txt").read_text() + st.stdout + st.stderr, end="")
