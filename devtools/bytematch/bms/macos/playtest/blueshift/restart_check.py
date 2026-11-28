#!/usr/bin/env python3
"""Plain `_restart` in Black Mesa through the QML hook: the old process reads "_ _restart"; the request is then
replaced before the re-exec'd process's hook starts, so the new process takes a jpeg and quits."""
import subprocess, sys, time
from pathlib import Path
LANE = Path("/Volumes/Expansion/mac-ports/blackmesa-work/bms-r12-blueshift"); BMS = LANE / "s1/bms"
run = subprocess.Popen([sys.executable, "-I", str(LANE / "tools/run.py"), sys.argv[1] if len(sys.argv) > 1 else "restart", "400", str(LANE / "cfgs/addons-bms.cfg"), "--bms"])
def send(t):
    (BMS / "r12-request.new").write_text(t + "\n"); (BMS / "r12-request.new").replace(BMS / "r12-request.txt"); print("request:", t, flush=True)
time.sleep(3)
for _ in range(240):
    if (BMS / "console.log").exists() and "R12BS_MENU" in (BMS / "console.log").read_text(errors="replace"): break
    time.sleep(0.5)
time.sleep(4); send("_ echo R12BS_BEFORE_RESTART; _restart"); time.sleep(2.5)
send("_ echo R12BS_AFTER_RESTART; jpeg r12_after_restart 90; wait 200; quit")
run.wait()
