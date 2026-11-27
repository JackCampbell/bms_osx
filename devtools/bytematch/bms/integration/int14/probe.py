#!/usr/bin/env python3
"""Targeted background checks of the native Mac game (integration 14).

usage: probe.py <int14-dir> <scenario> [...] [--parallel N] [--source GAME] [--stage-prefix P]

Each scenario gets one game run through playtest/nofocus/launch.sh (never activates, muted,
Steam Cloud off) in one of N private stages cloned from <int14-dir>/mac-game/game. BMS executes
cfg/skill_manifest.cfg on every map load; each stage has a private copy that runs the alias
`int14_hook`, which the scenario's cfg defines. Nothing is sent to the game from outside: the
cfg drives it and the engine's `jpeg` command takes the frames. Results (console.log, frames,
crash reports, result.json) go to <int14-dir>/evidence/<scenario>/.
"""
import argparse
import concurrent.futures
import glob
import json
import os
import queue
import re
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

PLAY = Path('/Volumes/Expansion/mac-ports/blackmesa-work/playtest')
LAUNCH = PLAY / 'nofocus/launch.sh'
VIEWPOINTS = PLAY / 'retail-26768221/viewpoints.json'
REPORTS = Path.home() / 'Library/Logs/DiagnosticReports'
EYE_HEIGHT_KINDS = ('info_player_start', 'info_landmark', 'info_target', 'info_teleport_destination')


def shot(name):
    return ['jpeg %s 90' % name, 'echo INT14_SHOT %s' % name, 'wait 40']


def views(mapname, count=4):
    """The coordinator tour's viewpoints for one map (devtools/.../playtest/bgtour.py)."""
    maps = {m['map']: m for m in json.loads(VIEWPOINTS.read_text())['maps']}
    steps = [['wait 250', 'echo INT14_READY %s' % mapname] + shot('%s_0' % mapname)]
    index = 1
    for view in maps.get(mapname, {}).get('views', [])[:count]:
        if 'origin' not in view:
            continue
        x, y, z = view['origin']
        pitch, yaw, roll = view.get('angles', [0, 0, 0])
        if view['kind'] in EYE_HEIGHT_KINDS:
            z += 64
        steps.append(['setpos %.1f %.1f %.1f' % (x, y, z), 'setang %.1f %.1f 0' % (pitch, yaw), 'wait 120']
                     + shot('%s_%d' % (mapname, index)))
        index += 1
    return steps


def tour(mapname):
    steps = views(mapname)
    return dict(map=mapname, steps=steps, shots=len(steps))


def scenario(name):
    quiet = ['cl_showfps 0']
    if name == 'background03':
        return tour('background03')
    if name == 'transition':
        # The second map's load runs skill_manifest.cfg again; the hook then points at part two.
        return dict(map='background13', shots=2, steps=[
            ['wait 300', 'echo INT14_READY background13'] + shot('transition_13'),
            ['alias int14_hook int14_second', 'echo INT14_CHANGE', 'changelevel background16']],
            second=[['wait 300', 'echo INT14_READY background16'] + shot('transition_16')])
    if name == 'quit':
        # round 7: quit crashed with the FPS overlay off
        return dict(map='background01', shots=1, steps=[quiet + ['wait 250'] + shot('quit_01')])
    if name in ('credits', 'bm_c4a3c2'):
        # The first frame times the load; the second shows the map once the loading overlay is gone.
        return dict(map=name, shots=2, steps=[
            ['echo INT14_READY %s' % name] + shot('%s_load' % name),
            ['r_studio_validate_triangles', 'r_studio_validate_vertices', 'wait 600']
            + shot('%s_settled' % name)])
    if name == 'csm':
        return dict(map='dm_stalkyard', shots=3, steps=[
            ['wait 250', 'noclip'], ['setpos_exact 2428 -408 144', 'setang 14 45 0', 'wait 30'],
            ['cl_csm_qualitymode 2', 'cl_csm_enabled 0', 'wait 50', 'cl_csm_status'] + shot('csm_off'),
            ['cl_csm_enabled 1', 'wait 90', 'cl_csm_status'] + shot('csm_on'),
            ['cl_csm_debug_2d 1', 'wait 30'] + shot('csm_atlas'),
            ['cl_csm_debug_2d 0', 'cl_csm_enabled 0', 'wait 30']])
    if name == 'console-menu':
        return dict(map=None, shots=3, steps=[
            ['wait 600', 'echo INT14_READY menu'] + shot('menu'),
            ['con_enable 1', 'showconsole', 'wait 120'] + shot('console_menu'),
            ['version', 'wait 60'] + shot('console_menu_text'),
            ['hideconsole', 'wait 30']])
    if name == 'console-map':
        return dict(map='bm_c1a0a', shots=2, steps=[
            ['wait 400', 'echo INT14_READY bm_c1a0a', 'gameui_hide', 'wait 30'] + shot('hud'),
            ['con_enable 1', 'gameui_activate', 'showconsole', 'wait 150'] + shot('console_map'),
            ['hideconsole', 'wait 30']])
    if name == 'fps':
        return dict(map='dm_crossfire', shots=2, steps=[
            ['wait 400', 'gameui_hide', 'cl_showfps 1', 'wait 90', 'echo INT14_READY dm_crossfire'] + shot('fps_1'),
            ['cl_showfps 2', 'wait 90'] + shot('fps_2'),
            # lossless copy of the overlay, for judging the small outlined glyphs
            ['cl_showfps 1', 'wait 90', 'screenshot', 'wait 40']])
    if name.startswith('map:'):
        return tour(name[4:])
    sys.exit('unknown scenario %s' % name)


def write_cfgs(cfg, spec):
    lines = ['con_timestamp 1']

    def chain(prefix, steps, tail):
        count = len(steps)
        for k, step in enumerate(steps):
            following = ['%s%d' % (prefix, k + 1)] if k + 1 < count else tail
            line = 'alias %s%d "%s"' % (prefix, k, '; '.join(step + following))
            if len(line) > 480:
                sys.exit('alias too long (%d): %s' % (len(line), line))
            lines.append(line)

    done = ['int14_done']
    lines.append('alias int14_done "echo INT14_DONE; wait 20; quit"')
    second = spec.get('second')
    chain('int14_a', spec['steps'], [] if second else done)
    if second:
        chain('int14_b', second, done)
        lines.append('alias int14_second "alias int14_hook int14_idle; int14_b0"')
    lines.append('alias int14_idle "echo INT14_HOOK_IDLE"')
    pre = 'sv_cheats 1; notarget; god; fps_max 90'
    lines.append('alias int14_first "alias int14_hook int14_idle; %s; int14_a0"' % pre)
    lines.append('alias int14_hook int14_first')
    if spec['map'] is None:
        lines.append('int14_first')
    (cfg / 'int14_def.cfg').write_text('\n'.join(lines) + '\n')


def private_copy(path, append=''):
    """Replace a depot link in the stage with a writable copy (the depot itself is never written)."""
    if path.is_symlink():
        text = path.read_text(errors='replace')
        path.unlink()
        path.write_text(text.rstrip() + '\n' + append)
    elif append and append.strip() not in path.read_text(errors='replace'):
        path.write_text(path.read_text(errors='replace').rstrip() + '\n' + append)


def make_stage(source, stage):
    if not stage.exists():
        subprocess.run(['cp', '-c', '-R', str(source), str(stage)], check=True)
    private_copy(stage / 'bms/cfg/skill_manifest.cfg', 'int14_hook\n')


def crash_reports(since, pid):
    found = []
    for path in glob.glob(str(REPORTS / 'bms_osx-*.ips')):
        if os.path.getmtime(path) < since:
            continue
        try:
            body = json.loads(open(path).read().split('\n', 1)[1])
        except (OSError, ValueError, IndexError):
            continue
        if body.get('pid') == pid:
            found.append(path)
    return found


def stamp(line):
    match = re.match(r'(\d\d/\d\d/\d{4}) - (\d\d:\d\d:\d\d):', line)
    return time.mktime(time.strptime(' '.join(match.groups()), '%m/%d/%Y %H:%M:%S')) if match else None


def run(root, stages, name, extra_env):
    spec = scenario(name)
    stage = stages.get()
    try:
        out = root / 'evidence' / name.replace('map:', '')
        shutil.rmtree(out, ignore_errors=True)
        out.mkdir(parents=True)
        cfg = stage / 'bms/cfg'
        write_cfgs(cfg, spec)
        shutil.copy2(cfg / 'int14_def.cfg', out)
        shots = stage / 'bms/screenshots'
        shutil.rmtree(shots, ignore_errors=True)
        log = stage / 'bms/console.log'
        if log.exists():
            log.unlink()
        args = [str(LAUNCH), str(stage), '+engine_no_focus_sleep', '0', '+con_timestamp', '1',
                '+exec', 'int14_def']
        if spec['map']:
            args += ['+echo', 'INT14_BEFORE_MAP', '+map', spec['map']]
        started = time.time()
        with open(out / 'stdout.log', 'wb') as stream:
            process = subprocess.Popen(args, stdout=stream, stderr=subprocess.STDOUT,
                                       start_new_session=True, env=dict(os.environ, **extra_env))
        first_frame = None
        limit = spec.get('timeout', 600)
        status = None
        while status is None:
            status = process.poll()
            if first_frame is None and shots.is_dir() and any(shots.glob('*.jpg')):
                first_frame = time.time() - started
            if status is None:
                if time.time() - started > limit:
                    os.killpg(process.pid, signal.SIGKILL)
                    process.wait()
                    status = 'timeout'
                else:
                    time.sleep(0.25)
        seconds = time.time() - started
        frames = sorted(shots.glob('*.jpg')) + sorted(shots.glob('*.tga')) if shots.is_dir() else []
        for frame in frames:
            shutil.copy2(frame, out / frame.name)
        text = log.read_text(errors='replace') if log.exists() else ''
        (out / 'console.log').write_text(text)
        # Reports appear a few seconds after the process ends.
        reports = []
        if status not in (0, 'timeout'):
            for _ in range(60):
                reports = crash_reports(started - 5, process.pid)
                if reports:
                    break
                time.sleep(1)
        for report in reports:
            shutil.copy2(report, out)
        before = shot_time = None
        for line in text.splitlines():
            if 'INT14_BEFORE_MAP' in line and before is None:
                before = stamp(line)
            if 'INT14_SHOT' in line and shot_time is None:
                shot_time = stamp(line)
        done = 'INT14_DONE' in text
        result = dict(scenario=name, map=spec['map'], exit=status, seconds=round(seconds, 1),
                      first_frame_seconds=first_frame and round(first_frame, 1),
                      map_to_frame_seconds=(shot_time - before) if before and shot_time else None,
                      frames=len(frames), expected_frames=spec['shots'], done=done,
                      crash_reports=[os.path.basename(r) for r in reports], stage=str(stage),
                      passed=bool(done and status == 0 and len(frames) >= spec['shots']))
        (out / 'result.json').write_text(json.dumps(result, indent=1))
        print('%-4s %-22s exit=%-7s %6.1fs first-frame=%s map-to-frame=%s frames=%d/%d' % (
            'PASS' if result['passed'] else 'FAIL', name, status, seconds, result['first_frame_seconds'],
            result['map_to_frame_seconds'], len(frames), spec['shots']), flush=True)
        return result
    finally:
        stages.put(stage)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    parser.add_argument('scenarios', nargs='+')
    parser.add_argument('--parallel', type=int, default=1)
    parser.add_argument('--source', type=Path, help='staged game to clone (default <root>/mac-game/game)')
    parser.add_argument('--stage-prefix', default='stage-')
    args = parser.parse_args()
    root = args.root.resolve()
    source = args.source or root / 'mac-game/game'
    stages = queue.Queue()
    for number in range(1, args.parallel + 1):
        stage = root / ('%s%d' % (args.stage_prefix, number))
        make_stage(source, stage)
        stages.put(stage)
    with concurrent.futures.ThreadPoolExecutor(args.parallel) as pool:
        results = list(pool.map(lambda name: run(root, stages, name, {}), args.scenarios))
    print('passed %d / %d' % (sum(r['passed'] for r in results), len(results)))
    sys.exit(0 if all(r['passed'] for r in results) else 1)


if __name__ == '__main__':
    main()
