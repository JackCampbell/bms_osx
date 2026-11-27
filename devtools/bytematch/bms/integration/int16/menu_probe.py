"""bms-r9-shader-idle's menu and direct-launch probe, adapted for integration 16.

usage: menu_probe.py <label> menu|direct [--menu-smoke] [--backdrop] [--blocking] [--seeded]
Clones <int16>/mac-game/game into <int16>/menu/<label>/game; results in <int16>/evidence/<label>/.
"""
import argparse
from pathlib import Path
import os
import pty
import re
import selectors
import shutil
import subprocess
import time
import tty

lane = Path('/Volumes/Expansion/mac-ports/blackmesa-work/int16')
parser = argparse.ArgumentParser()
parser.add_argument("label")
parser.add_argument("scenario", choices=["menu", "direct"])
parser.add_argument("--blocking", action="store_true")
parser.add_argument("--backdrop", action="store_true")
parser.add_argument("--menu-smoke", action="store_true")
parser.add_argument("--seeded", action="store_true")
args = parser.parse_args()
stage = lane / "menu" / args.label / "game"
stage.parent.mkdir(parents=True)

out = lane / "evidence" / args.label
out.mkdir()
subprocess.run(["cp", "-c", "-R", str(lane / "mac-game/game"), str(stage)], check=True)
bms = stage / "bms"
cfg = bms / "cfg"
for name in ("console.log", "glshaders.cfg"):
    (bms / name).unlink(missing_ok=True)
manifest = cfg / "skill_manifest.cfg"
original = manifest.read_text()
manifest.unlink()
manifest.write_text(original.rstrip() + "\nr9_hook\n")

coords = [
    ("1837.83 -3589.51 3712", "20 0 0"),
    ("1810.78 -3582.26 3056", "0 90 0"),
    ("1312 8000 1472", "0 270 0"),
    ("10240 2032 -2386", "0 180 0"),
]
steps = [
    ["wait 320", "gameui_hide", "noclip", "ai_disable", "ent_fire env_fade Kill"],
    [f"setpos_exact {coords[0][0]}", f"setang {coords[0][1]}", "wait 160",
     "getpos", "jpeg r9_outdoor 90", "wait 60"],
    ["echo R9_STEADY_START", "bench_start r9", "wait 650", "bench_end", "echo R9_STEADY_END"],
    ["echo R9_WALK_START", "wait 40"],
]
for pos, ang in coords[1:] + coords[:1]:
    steps.append([f"setpos_exact {pos}", f"setang {ang}", "wait 100",
                  "+forward", "wait 60", "-forward", "wait 30"])
steps.append(["echo R9_WALK_END", "wait 15", "quit"])
lines = [
    'alias r9_idle ""',
    'alias r9_menu0 "gameui_activate; hideconsole; fps_max 30; echo R9_MENU_BEGIN; wait 120; r9_menu1"',
    'alias r9_menu1 "jpeg r9_menu 90; wait 2580; echo R9_MAP_REQUEST; fps_max 0; alias r9_hook r9_start_walk; map bm_c2a5a"',
    'alias r9_start_walk "alias r9_hook r9_idle; sv_cheats 1; notarget; god; hideconsole; fps_max 0; mat_vsync 0; r9_0"',
]
if args.menu_smoke:
    lines[2] = 'alias r9_menu1 "jpeg r9_menu 90; wait 1800; quit"'
lines.append("alias r9_hook " + ("r9_start_walk" if args.scenario == "direct" else "r9_idle"))
for i, commands in enumerate(steps):
    if i + 1 < len(steps):
        commands = commands + [f"r9_{i+1}"]
    lines.append(f'alias r9_{i} "' + "; ".join(commands) + '"')
cfg_content = "\n".join(lines) + "\n"
(out / "run.cfg").write_text(cfg_content)
(cfg / "r9_shader_idle.cfg").write_text(cfg_content)
launch = lane.parent / "playtest/nofocus/launch.sh"
cmd = [str(launch), str(stage), "-port", "28662", "+clientport", "28663", "-gl_trace_frames", "-gl_trace_shader_links",
       "+engine_no_focus_sleep", "0", "+mat_queue_mode", "2", "+mat_vsync", "0",
       "+exec", "r9_shader_idle"]
if not args.backdrop:
    cmd.extend(["-console", "-hideconsole"])
if args.seeded:
    cmd.append("-random_invariant")
if args.blocking:
    cmd.append("-preloadglshaders")
cmd.extend(["+echo", "R9_MAP_REQUEST", "+map", "bm_c2a5a"] if args.scenario == "direct" else ["+r9_menu0"])

read_fd, write_fd = pty.openpty()
tty.setraw(write_fd)
env = dict(os.environ, TMPDIR=str(lane / "scratch"))
(lane / "scratch").mkdir(exist_ok=True)
with (out / "frontwatch.log").open("w") as front, (out / "stdout.log").open("wb") as log:
    watcher = subprocess.Popen([launch.with_name("frontwatch"), "710"], stdout=front)
    start = time.monotonic()
    process = subprocess.Popen(cmd, stdout=write_fd, stderr=write_fd, env=env)
    print(f"{args.label} PID {process.pid}", flush=True)
    os.close(write_fd)
    selector = selectors.DefaultSelector()
    selector.register(read_fd, selectors.EVENT_READ)
    pending = b""
    try:
        while time.monotonic() - start < 700:
            if not selector.select(0.2):
                log.flush()
                continue
            try:
                chunk = os.read(read_fd, 65536)
            except OSError:
                break
            if not chunk:
                break
            pending += chunk
            lines = pending.split(b"\n")
            pending = lines.pop()
            prefix = f"{time.monotonic() - start:9.3f} ".encode()
            for line in lines:
                line = re.sub(rb"(Steam\s*ID:\s*)[0-9]+", rb"\1[redacted]", line)
                log.write(prefix + line + b"\n")
    finally:
        for child in (process, watcher):
            if child.poll() is None:
                child.terminate()
                try:
                    child.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    child.kill()
                    child.wait()
        print(f"{args.label} exit {process.returncode} after {time.monotonic()-start:.2f} s", flush=True)
        log.write(f"{time.monotonic()-start:9.3f} exit {process.returncode}\n".encode())
for name in ("console.log", "screenshots/r9_menu.jpg", "screenshots/r9_outdoor.jpg"):
    source = bms / name
    if source.is_file():
        shutil.copy2(source, out / source.name)
raise SystemExit(process.returncode)
