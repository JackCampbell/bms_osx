#!/usr/bin/env python3
"""run.py <name> <stage> <game dir> <cfg> <timeout> [-- extra args]: one background Blue Shift run via launch.sh (lane r17).
--cold-mtl: clear the stage's private Metal cache first; --cold-bs: delete the game dir's mtlpipelines*, mtlshadercache*."""
import os, shutil, signal, subprocess, sys, time
from pathlib import Path
L = Path("/Volumes/Expansion/mac-ports/blackmesa-work/bms-r17-coldhitch")
args = sys.argv[1:]; extra = []
if "--" in args:
    i = args.index("--"); extra = args[i + 1:]; args = args[:i]
flags = {a for a in args if a.startswith("--")}; args = [a for a in args if not a.startswith("--")]
name, stage, game, cfg, timeout = args[0], Path(args[1]), Path(args[2]), Path(args[3]), float(args[4])
stop = "R17_DONE"
out = L / "evidence" / name
if out.exists(): shutil.rmtree(out)
out.mkdir(parents=True)
bid = subprocess.run(["sh", "-c", f"strings '{stage}/bms_osx' | grep -o 'com.crowbarcollective.[a-z0-9]*' | head -1"], capture_output=True, text=True).stdout.strip()
assert bid and bid != "com.crowbarcollective.blackmesa", bid
cache = Path(subprocess.run(["getconf", "DARWIN_USER_CACHE_DIR"], capture_output=True, text=True).stdout.strip()) / bid
assert "SteamLibrary" not in str(game) and "SteamLibrary" not in str(stage)
if "--cold-mtl" in flags and cache.exists():
    shutil.rmtree(cache)
if "--cold-bs" in flags:
    for p in list(game.glob("mtlpipelines*")) + list(game.glob("mtlshadercache*")):
        shutil.rmtree(p) if p.is_dir() else p.unlink()
(game / "cfg").mkdir(exist_ok=True)
shutil.copy(cfg, game / "cfg" / "r17.cfg")
shutil.copy(L / "cfgs" / "r17post.cfg", game / "cfg" / "r17post.cfg")
# console.log -> /dev/null: -condebug's per-frame flushes to the USB disk stalled the main thread (up to 0.4 s, a test
# artifact); the console reaches us through stdout, a pipe, stamped on arrival.
cl = game / "console.log"
if cl.is_symlink() or cl.exists(): cl.unlink()
cl.symlink_to("/dev/null")
ft = L / "ft-current.txt"
if ft.exists(): ft.unlink()
env = dict(os.environ, BMS_STEAMSTUB="1", BMS_GAME=str(game))
cmd = ["/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/launch.sh", str(stage), "-metal", "+engine_no_focus_sleep", "0", "+exec", "r17"] + extra
(out / "cmd.txt").write_text(" ".join(cmd) + f"\nflags {sorted(flags)} bundle {bid}\n")
t0 = time.time()
import threading
lines = []
proc = subprocess.Popen(cmd, env=env, stdout=subprocess.PIPE, stderr=open(out / "stderr.log", "w"), start_new_session=True)
def reader():
    for raw in proc.stdout:
        lines.append(f"{time.time():.3f} " + raw.decode(errors="replace").rstrip("\n"))
th = threading.Thread(target=reader, daemon=True); th.start()
result = "timeout"; seen = None
while time.time() - t0 < timeout:
    if proc.poll() is not None:
        result = f"exit {proc.returncode}"; break
    if any(stop in l for l in lines[-50:]):
        seen = seen or time.time()
        if time.time() - seen > 30: result = "marker"; break
    time.sleep(2)
if proc.poll() is None:
    os.killpg(proc.pid, signal.SIGTERM)
    try: proc.wait(15)
    except subprocess.TimeoutExpired: os.killpg(proc.pid, signal.SIGKILL); proc.wait()
th.join(5)
(out / "stdout.log").write_text("\n".join(lines) + "\n")
if cl.is_symlink(): cl.unlink()
if ft.exists(): shutil.move(ft, out / "frametimes.txt")
(out / "summary.txt").write_text(f"result: {result}\nelapsed: {round(time.time()-t0,1)}s\n")
print(result)
