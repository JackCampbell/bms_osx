#!/usr/bin/env python3
"""One background run of a lane's cfg-driven scenario in a private stage (integration 23).

usage: lanecheck.py <stage-source GAME> <stage-dir> <out-dir> <cfg> [--user DIR] [--timeout S] [-- args...]
The stage is an APFS clone of <GAME> (made once). Its private skill_manifest.cfg execs the given cfg
on every map load; the game is started through playtest/nofocus/launch.sh (Steam app 480).
--user copies a play-test copy (save/ and cfg/) into the stage and sets ScreenWindowed 1 in its
video config. Frames the cfg takes (screenshots/*.jpg|tga), console.log, a frontmost-app watch on
the game's PID and result.json land in <out-dir>.
"""
import argparse
import json
import os
import re
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

import probe


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('stage', type=Path)
    parser.add_argument('out', type=Path)
    parser.add_argument('cfg', type=Path)
    parser.add_argument('--user', type=Path)
    parser.add_argument('--timeout', type=int, default=300)
    parser.add_argument('--frontpid', type=Path, required=True)
    argv = sys.argv[1:]
    split = argv.index('--') if '--' in argv else len(argv)
    args = parser.parse_args(argv[:split])
    args.args = argv[split + 1:]  # engine arguments
    stage, out = args.stage.resolve(), args.out.resolve()
    if not stage.exists():
        subprocess.run(['cp', '-c', '-R', str(args.source), str(stage)], check=True)
    out.mkdir(parents=True)
    probe.private_identity(stage)
    bms = stage / 'bms'
    probe.private_copy(bms / 'cfg/skill_manifest.cfg', 'exec int23_post\n')
    shutil.copy2(args.cfg, bms / 'cfg/int23_post.cfg')
    shutil.copy2(args.cfg, out / args.cfg.name)
    if args.user:
        (bms / 'save').mkdir(exist_ok=True)
        for source in (args.user / 'save').iterdir():
            target = bms / 'save' / source.name
            shutil.copyfile(source, target)
        for name in ('config.cfg', 'videoconfig_mac.cfg'):
            target = bms / 'cfg' / name
            target.unlink(missing_ok=True)
            shutil.copyfile(args.user / 'cfg' / name, target)
        video = bms / 'cfg/videoconfig_mac.cfg'
        video.write_text(re.sub(r'("ScreenWindowed"\s+)"\d"', r'\g<1>"1"', video.read_text()))
    shots = bms / 'screenshots'
    shutil.rmtree(shots, ignore_errors=True)
    (bms / 'console.log').unlink(missing_ok=True)
    command = [str(probe.LAUNCH), str(stage), '+engine_no_focus_sleep', '0', *args.args]
    (out / 'command.json').write_text(json.dumps(command, indent=1))
    scratch = stage.parent / 'tmp'
    scratch.mkdir(exist_ok=True)
    started = time.time()
    with open(out / 'stdout.log', 'wb') as stream, open(out / 'frontwatch.log', 'w') as front:
        watcher = subprocess.Popen([str(args.frontpid.resolve()), str(args.timeout + 30)], stdout=front)
        game = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT, start_new_session=True,
                                env=dict(os.environ, TMPDIR=str(scratch)))
        try:
            status = game.wait(timeout=args.timeout)
        except subprocess.TimeoutExpired:
            os.killpg(game.pid, signal.SIGKILL)
            game.wait()
            status = 'timeout'
        finally:
            watcher.terminate()
            watcher.wait()
    if (bms / 'console.log').is_file():
        shutil.copy2(bms / 'console.log', out / 'console.log')
    frames = sorted(shots.glob('*.jpg')) + sorted(shots.glob('*.tga')) if shots.is_dir() else []
    for frame in frames:
        shutil.copy2(frame, out / frame.name)
    stdout = (out / 'stdout.log').read_text(errors='replace')
    result = dict(
        exit=status, seconds=round(time.time() - started, 1), frames=[f.name for f in frames],
        suppressed=[l for l in stdout.splitlines() if '[nofocus] suppressed' in l],
        frontmost=[l for l in (out / 'frontwatch.log').read_text().splitlines()
                   if l.split()[1:2] == [str(game.pid)]],
        crash_reports=probe.crash_reports(started - 5, game.pid) if status not in (0, 'timeout') else [],
        pid=game.pid)
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result))
    sys.exit(0 if status == 0 and not result['suppressed'] and not result['frontmost'] else 1)


if __name__ == '__main__':
    main()
