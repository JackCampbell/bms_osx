#!/usr/bin/env python3
"""One cold- or warm-cache map run for lane bms-r12-coldhitch: stutterwalk.py's map mode plus an I/O poll.

usage: run.py <stage> <out> <map|ROUTE> [--gl|--metal] [--bshift] [--walk SECS=40] [--sample SECS] [--watchdog] [-- extra game args]

- ROUTE: stutterwalk.py's own route (the user's autosave on bm_c2a1a, walks from its spawn points, the level
  change, a walk on bm_c2a1b). Otherwise `+map <map>` with cheats, a walk from the spawn point (forward, turns, jumps), quit
  (stutterwalk.py, STUT_MAP). --bshift runs the stage's Blue Shift folder.
- fs_report_sync_opens 2: every file the main thread opens is printed ("Open( name )"), so hitches.py can list the
  files opened in each long frame.
- iopoll.py polls the game's disk reads and page-ins every 20 ms into io.tsv.
- --sample SECS: `sample` (1 ms) of the game for SECS from the first world frame into sample.txt.
- vm_stat and memory_pressure before and after, and the load average, into machine.txt.
Whether the content is cold is up to the caller (coldcontent.py clone gives fresh, uncached clones).
"""
import os
import subprocess
import sys
import threading
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
STUTTER = HERE.parent / "metal" / "stutterwalk.py"

argv = sys.argv[1:]
extra = []
if "--" in argv:
    extra, argv = argv[argv.index("--") + 1:], argv[:argv.index("--")]


def opt(name, default=None):
    if name in argv:
        v = argv[argv.index(name) + 1]
        del argv[argv.index(name):argv.index(name) + 2]
        return v
    return default


walk = opt("--walk", "40")
sample_secs = opt("--sample")
renderer = "-gl" if "--gl" in argv else "-metal"
bshift = "--bshift" in argv
pos = [a for a in argv if not a.startswith("--")]
stage, out, mapname = Path(pos[0]).resolve(), Path(pos[1]).resolve(), pos[2]
out.mkdir(parents=True, exist_ok=True)
gamedir = "bshift" if bshift else "bms"


def machine(tag):
    vm = subprocess.run(["vm_stat"], capture_output=True, text=True).stdout
    mp = subprocess.run(["memory_pressure", "-Q"], capture_output=True, text=True).stdout.strip()
    games = subprocess.run(["pgrep", "-x", "bms_osx"], capture_output=True, text=True).stdout
    games = subprocess.run(["ps", "-o", "args=", "-p", ",".join(games.split())], capture_output=True,
                           text=True).stdout if games.strip() else ""
    with open(out / "machine.txt", "a") as f:
        f.write(f"== {tag} {time.strftime('%H:%M:%S')} load {' '.join(f'{x:.1f}' for x in os.getloadavg())}\n"
                f"{mp}\nother bms_osx: {len([g for g in games.splitlines() if 'bms_osx' in g and str(stage) not in g])}\n{vm}\n")


env = dict(os.environ, STUT_MAP="" if mapname == "ROUTE" else mapname, STUT_MAPWALK=walk, STUT_GAMEDIR=gamedir,
           STUT_LOADWAIT=os.environ.get("STUT_LOADWAIT", "400"), STUT_BLOCK_TIMEOUT=os.environ.get("STUT_BLOCK_TIMEOUT", "60"))
machine("before")
cmd = [sys.executable, "-I", str(STUTTER), str(stage), str(out), "--", renderer, "+fs_report_sync_opens", "2"] + extra
driver = subprocess.Popen(cmd, env=env, stdout=open(out / "driver.log", "w"), stderr=subprocess.STDOUT)
pid = None
for _ in range(600):
    r = subprocess.run(["pgrep", "-f", f"^{stage}/bms_osx"], capture_output=True, text=True).stdout.split()
    if r:
        pid = int(r[0])
        break
    if driver.poll() is not None:
        break
    time.sleep(0.05)
poll = subprocess.Popen([sys.executable, "-I", str(HERE / "iopoll.py"), str(pid), str(out / "io.tsv"), "20"]) if pid else None


def sampler():
    # With STUT_LOGPIPE=1 console.log is a pipe (the driver's); read its copy.
    log = stage / gamedir / ("console.drained.log" if os.environ.get("STUT_LOGPIPE") == "1" else "console.log")
    while driver.poll() is None:
        try:
            if "Redownloading all lightmaps" in log.read_text(errors="replace"):
                break
        except OSError:
            pass
        time.sleep(0.2)
    else:
        return
    subprocess.run(["sample", str(pid), sample_secs, "1", "-mayDie", "-file", str(out / "sample.txt")], capture_output=True)


def watchdog():
    """--watchdog: once play has started, a stall of the game loop (no GL_PRESENT line for 0.7 s in stdout.log, which
    the engine flushes after every host frame) starts a 2 s `sample` of the game while it is still stuck, into
    stalls/stall-<n>.txt (at most 6). stalls/index.tsv: wall time, engine clock of the last frame before it."""
    path, seen, last_wall, last_engine, n, pos, buf = out / "stdout.log", False, None, None, 0, 0, ""
    (out / "stalls").mkdir(exist_ok=True)
    index = open(out / "stalls" / "index.tsv", "w")
    while driver.poll() is None and n < 6:
        try:
            with open(path, errors="replace") as f:
                f.seek(pos)
                chunk = f.read()
                pos = f.tell()
        except OSError:
            chunk = ""
        buf += chunk
        lines = buf.split("\n")
        buf = lines.pop()
        for l in lines:
            if not seen and "Redownloading all lightmaps" in l:
                seen = True
            if l.startswith("GL_PRESENT "):
                last_wall, last_engine = time.time(), l.split()[1]
        if seen and last_wall and time.time() - last_wall > 0.7:
            n += 1
            index.write(f"{time.time():.3f}\t{last_engine}\tstall-{n}.txt\n")
            index.flush()
            subprocess.run(["sample", str(pid), "2", "1", "-mayDie", "-file", str(out / "stalls" / f"stall-{n}.txt")],
                           capture_output=True)
            last_wall = None		# the next frame re-arms it
        time.sleep(0.1)


def iostat():
    """--watchdog: the USB disk's own transfers once a second (passive: iostat reads counters, not the disk)."""
    info = subprocess.run(["diskutil", "info", "/Volumes/Expansion"], capture_output=True, text=True).stdout
    whole = next((l.split(":")[1].strip() for l in info.splitlines() if "Part of Whole" in l), None)
    if not whole:
        return
    # An APFS container (synthesized disk) has no I/O counters of its own: use its physical store's whole disk.
    store = subprocess.run(["diskutil", "info", whole], capture_output=True, text=True).stdout
    phys = next((l.split(":")[1].strip() for l in store.splitlines() if "APFS Physical Store" in l), None)
    if phys:
        whole = phys.rstrip("0123456789").rstrip("s") if "s" in phys[4:] else phys
    # Under `script` (a pty): iostat block-buffers its output into a pipe.
    p = subprocess.Popen(["script", "-q", "/dev/null", "iostat", "-d", "-w", "1", whole], stdout=subprocess.PIPE,
                         stdin=subprocess.DEVNULL, text=True)
    with open(out / "iostat.tsv", "w") as f:
        f.write(f"# {whole}: wall, KB/t, tps, MB/s\n")
        for l in p.stdout:
            if driver.poll() is not None:
                break
            parts = l.split()
            if len(parts) == 3 and parts[0].replace(".", "").isdigit():
                f.write(f"{time.time():.1f}\t" + "\t".join(parts) + "\n")
                f.flush()
    p.kill()


if pid and sample_secs:
    threading.Thread(target=sampler, daemon=True).start()
if pid and "--watchdog" in sys.argv:
    threading.Thread(target=watchdog, daemon=True).start()
    threading.Thread(target=iostat, daemon=True).start()
driver.wait()
if poll:
    poll.wait(timeout=30)
machine("after")
res = subprocess.run([sys.executable, "-I", str(HERE / "hitches.py"), str(out), "--list", "100"], capture_output=True, text=True)
(out / "hitches.txt").write_text(res.stdout + res.stderr)
print((out / "run.txt").read_text() if (out / "run.txt").exists() else "", res.stdout.splitlines()[0] if res.stdout else res.stderr)
