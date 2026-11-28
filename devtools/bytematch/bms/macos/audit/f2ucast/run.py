#!/usr/bin/env python3
"""run.py <stage> <label> <cfg> [engine args...]: background game via launch.sh (Steam app 480, windowed, no focus).
Copies <cfg> to <stage>/bms/cfg/fc_post.cfg (chained from the stage's private skill_manifest.cfg), sets UBSAN_OPTIONS
log_path into the evidence dir, collects console.log, fc_*.jpg and ubsan logs into evidence/<label>."""
from pathlib import Path
import sys, subprocess, shutil, os, signal
lane = Path(os.environ.get('FC_LANE', '/Volumes/Expansion/mac-ports/blackmesa-work/bms-r11-f2ucast'))
stage, label, cfg, *extra = sys.argv[1:]
stage = lane / stage; out = lane / 'evidence' / label; out.mkdir(parents=True, exist_ok=False)
shutil.copy2(cfg, stage / 'bms/cfg/fc_post.cfg'); shutil.copy2(cfg, out / 'fc_post.cfg')
(stage / 'bms/console.log').unlink(missing_ok=True)
shots = stage / 'bms/screenshots'
for p in shots.glob('fc_*.jpg'): p.unlink()
base = Path('/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus')
env = {**os.environ, 'TMPDIR': str(lane / 'scratch'),
       'UBSAN_OPTIONS': f'log_path={out}/ubsan:print_stacktrace=1:report_error_type=1:halt_on_error=0'}
timeout = int(os.environ.get('FC_TIMEOUT', '240'))
with (out / 'frontmost.txt').open('w') as front, (out / 'run.log').open('w') as log:
    watch = subprocess.Popen([str(base / 'frontwatch'), str(timeout + 20)], stdout=front, stderr=subprocess.STDOUT)
    game = subprocess.Popen([str(base / 'launch.sh'), str(stage), '+engine_no_focus_sleep', '0', *extra],
                            stdout=log, stderr=subprocess.STDOUT, env=env, start_new_session=True)
    try: print('exit', game.wait(timeout=timeout), flush=True)
    except subprocess.TimeoutExpired:
        print('timed out', flush=True); os.killpg(game.pid, signal.SIGKILL); game.wait()
    finally: watch.terminate(); watch.wait()
for src in [stage / 'bms/console.log', *shots.glob('fc_*.jpg')]:
    if src.exists(): shutil.copy2(src, out / src.name)
print(sorted(p.name for p in out.iterdir()))
