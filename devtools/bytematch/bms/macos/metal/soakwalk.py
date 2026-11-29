#!/usr/bin/env python3
"""A walking soak or A/B run on bm_c2a5a in the background, with frames rendered and frames shown.

usage: soakwalk.py <stage> <out-dir> <minutes> [-- extra launch args, e.g. -metal or -gl]

From lane bms-metal-rv2's soak.py: god + notarget, +forward with a turn and a jump every few seconds, from the
same outdoor spot. mat_vsync and mtl_present_thread come from SOAK_VSYNC (default 0) and SOAK_PT (default 1); SOAK_VIDEOMODE
("2560 1440") renders larger so the GPU limits the frame rate (frames shown can never exceed the display's refresh).
Every loop the game execs cfg/soakctl.cfg, which this driver rewrites to `quit` at the end, so the game leaves
through a normal quit. Every 60 s: footprint (phys_footprint, MALLOC_*, IOAccelerator) and the load average.

The run uses -gl_trace_frames, so stdout.log has GL_PRESENT per rendered frame and, under Metal, GL_SHOWN per
drawable presented; walkstats.py (run at the end into walkstats.txt) reads them between WALK_START and
WALK_END. mtl_stats 1 prints "frames: N rendered/s, M shown/s" every second under Metal.
"""
import os
import subprocess
import sys
import time
from pathlib import Path

LAUNCH = "/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/launch.sh"
FRONTWATCH = "/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/frontwatch"
HERE = Path(__file__).resolve().parent

argv = sys.argv[1:]
extra = []
if "--" in argv:
    extra = argv[argv.index("--") + 1:]
    argv = argv[:argv.index("--")]
stage, out, minutes = Path(argv[0]), Path(argv[1]), float(argv[2])
out.mkdir(parents=True, exist_ok=True)
cfg = stage / "bms" / "cfg"
ctl = cfg / "soakctl.cfg"
ctl.write_text("\n")
(cfg / "soakwalk.cfg").write_text("\n".join([
    # engine_no_focus_sleep: a test window never has focus; at its default (50) the engine sleeps every frame.
    "con_timestamp 1", "sv_cheats 1", "engine_no_focus_sleep 0", "mat_vsync " + os.environ.get("SOAK_VSYNC", "0"), "fps_max 0", "mtl_stats 1",
    "mtl_present_thread " + os.environ.get("SOAK_PT", "1"),
    'alias soakloop "+forward; wait 240; +right; wait 45; -right; +jump; wait 4; -jump; getpos; exec soakctl; soakloop"',
    # SOAK_VIDEOMODE "2560 1440": render at that size (windowed) so the GPU, not the display, limits the frame rate.
    # Set once the map is in: run from this cfg during the map load, mat_setvideomode crashed the game (SIGSEGV,
    # Metal before and after lane bms-metal-fix2).
    'alias soakmode "' + (f"mat_setvideomode {os.environ['SOAK_VIDEOMODE']} 1; wait 120" if os.environ.get("SOAK_VIDEOMODE") else "") + '"',
    'alias soakstart "alias soakstart; wait 300; soakmode; gameui_hide; god; notarget; ent_fire env_fade Kill; wait 30; '
    'setpos_exact 1810.78 -3582.26 3056; setang_exact 0 90 0; wait 60; getpos; echo WALK_START; soakloop"',
    "soakstart",
]) + "\n")
hook = cfg / "skill_manifest.cfg"
if hook.is_symlink():
    text = hook.read_text(errors="replace")
    hook.unlink()
    hook.write_text(text)
base = "\n".join(l for l in hook.read_text(errors="replace").splitlines() if "soakwalk" not in l and "rv2soak" not in l)
hook.write_text(base.rstrip() + "\nexec soakwalk\n")
log = stage / "bms" / "console.log"
log.unlink(missing_ok=True)

watch = subprocess.Popen([FRONTWATCH, str(int(minutes * 60) + 600)], stdout=open(out / "frontmost.txt", "w"),
                         stderr=subprocess.STDOUT)
cmd = [LAUNCH, str(stage), "-gl_trace_frames"] + extra + ["+map", "bm_c2a5a"]
(out / "cmd.txt").write_text(" ".join(cmd) + f"\nSOAK_VSYNC={os.environ.get('SOAK_VSYNC', '0')} SOAK_PT={os.environ.get('SOAK_PT', '1')} SOAK_VIDEOMODE={os.environ.get('SOAK_VIDEOMODE', '')}\n")
t0 = time.time()
p = subprocess.Popen(cmd, stdout=open(out / "stdout.log", "w"), stderr=open(out / "stderr.log", "w"), start_new_session=True)
mem = open(out / "mem.txt", "w")
mem.write(f"# start load: {os.getloadavg()}\n")
started = None
end_sent = False
end_at = 0.0
last_min = -1
while p.poll() is None:
    time.sleep(5)
    now = time.time()
    if started is None and log.exists() and "WALK_START" in log.read_text(errors="replace"):
        started = now
        mem.write(f"# walk started at {now - t0:.0f}s after launch\n")
        mem.flush()
    if started is not None and int(now - started) // 60 != last_min:
        last_min = int(now - started) // 60
        fp = subprocess.run(["footprint", "-p", str(p.pid)], capture_output=True, text=True).stdout
        keep = [l.strip() for l in fp.splitlines() if any(k in l for k in (
            "phys_footprint:", "MALLOC_SMALL", "MALLOC_LARGE", "MALLOC_MEDIUM", "MALLOC_TINY", "MALLOC_NANO", "IOAccelerator"))]
        load = subprocess.run(["uptime"], capture_output=True, text=True).stdout.strip().split("load averages:")[-1]
        mem.write(f"t={now - started:.0f}s load={load} | " + " | ".join(keep) + "\n")
        mem.flush()
    if started is not None and not end_sent and now - started > minutes * 60:
        ctl.write_text("echo WALK_END\nmtl_mem\nquit\n")
        end_sent = True
        end_at = now
    if end_sent and now - end_at > 120:
        mem.write("# no quit within 120 s: killed\n")
        p.kill()
    if now - t0 > minutes * 60 + 900:
        mem.write("# overall timeout: killed\n")
        p.kill()
rc = p.wait()
watch.terminate()
mem.write(f"# exit {rc} after {time.time() - t0:.0f}s; end load: {os.getloadavg()}\n")
mem.close()
hook.write_text(base.rstrip() + "\n")
ctl.unlink(missing_ok=True)
(cfg / "soakwalk.cfg").unlink(missing_ok=True)
if log.exists():
    log.replace(out / "console.log")
ws = subprocess.run([sys.executable, "-I", str(HERE / "walkstats.py"), str(out / "stdout.log")], capture_output=True, text=True).stdout
(out / "walkstats.txt").write_text(ws)
print(f"exit {rc}\n{ws}", end="")
