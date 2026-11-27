#!/usr/bin/env python3
"""Targeted background checks of the native Mac game (integration 14).

usage: probe.py <int15-dir> <scenario> [...] [--parallel N] [--source GAME] [--stage-prefix P]
scenarios: quoted-map, saveload, c1a1a-control, linuxtrans, crossbow, quit, load:<map>
(INT15_TIMEOUT=<seconds> in the environment overrides the 600 s limit per game.)

Each scenario gets one game run through playtest/nofocus/launch.sh (never activates, muted,
Steam Cloud off) in one of N private stages cloned from <int15-dir>/mac-game/game. BMS executes
cfg/skill_manifest.cfg on every map load; each stage has a private copy that runs the alias
`int15_hook`, which the scenario's cfg defines. Nothing is sent to the game from outside: the
cfg drives it and the engine's `jpeg` command takes the frames. Results (console.log, frames,
crash reports, result.json) go to <int15-dir>/evidence/<scenario>/ (--evidence moves them, so the
stages can sit on the internal SSD while results go to the work volume).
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
LINUX_SAVES = PLAY.parent / 'bms-r8-save-compat/evidence/input'
REPORTS = Path.home() / 'Library/Logs/DiagnosticReports'
EYE_HEIGHT_KINDS = ('info_player_start', 'info_landmark', 'info_target', 'info_teleport_destination')


def shot(name):
    return ['jpeg %s 90' % name, 'echo INT15_SHOT %s' % name, 'wait 40']


def views(mapname, count=4):
    """The coordinator tour's viewpoints for one map (devtools/.../playtest/bgtour.py)."""
    maps = {m['map']: m for m in json.loads(VIEWPOINTS.read_text())['maps']}
    steps = [['wait 250', 'echo INT15_READY %s' % mapname] + shot('%s_0' % mapname)]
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


def settled(mapname, label):
    """Gameplay frame once the loading overlay is gone, with the engine's own map/pose report."""
    return ['wait 500', 'gameui_hide', 'wait 100', 'echo INT15_READY %s' % mapname, 'status', 'getpos'] + shot(label)


def scenario(name):
    if name == 'quoted-map':
        # RemoveParm: with -insecure on argv before +map, the engine's own AppendParm("-insecure")
        # removed the opening quote of "+map" and the map name gained a leading space.
        # The old walk ran from -insecure to the next '+', so the two must be adjacent.
        return dict(map='bm_c1a0a', before_map=['-insecure'], shots=1, steps=[settled('bm_c1a0a', 'quoted_map')],
                    expect=[r'map\s*:\s*bm_c1a0a at:'], reject=[r'map load failed'])
    if name == 'saveload':
        # The load runs skill_manifest.cfg again; the hook then points at part two. The save falls
        # inside bm_c1a1a's opening camera shot, so the first frame after the load shows whether the
        # camera came back; the second shows gameplay.
        return dict(map='bm_c1a1a', shots=3, steps=[
            settled('bm_c1a1a', 'save_before'),
            ['alias int15_hook int15_second', 'echo INT15_SAVE', 'save int15save', 'wait 200'],
            ['echo INT15_LOAD', 'load int15save']],
            second=[['wait 40', 'gameui_hide', 'wait 20', 'status', 'getpos'] + shot('save_loaded_early'),
                    settled('bm_c1a1a-loaded', 'save_loaded')],
            expect=[r'INT15_READY bm_c1a1a-loaded'], reject=[r'map load failed'])
    if name == 'c1a1a-control':
        # the same timeline as saveload without the save and load
        return dict(map='bm_c1a1a', shots=3, steps=[
            settled('bm_c1a1a', 'control_first'),
            ['wait 200'],
            ['wait 40', 'gameui_hide', 'wait 20', 'status', 'getpos'] + shot('control_early'),
            settled('bm_c1a1a-later', 'control_later')])
    if name == 'linuxtrans':
        return dict(map=None, load='linuxtrans', args=['+save_spew', '1'], shots=2, steps=[
            settled('bm_c1a0b', 'linuxtrans_loaded'),
            ['wait 600', 'status', 'getpos'] + shot('linuxtrans_later')],
            expect=[r'map\s*:\s*bm_c1a0b at:'], reject=[r'map load failed'])
    if name == 'quit':
        # round 7: quit crashed with the FPS overlay off
        return dict(map='background01', shots=1, steps=[['cl_showfps 0', 'wait 250'] + shot('quit_01')])
    if name == 'crossbow':
        # bms-r8-render-verify's pose in bm_c1a1a: release the HEV camera, give the weapons, aim at
        # the wood wall, toggle sticky ironsights on, shoot a frame, toggle off.
        return dict(map='bm_c1a1a', shots=3, steps=[
            ['wait 45', 'host_framerate 60', 'ai_disable 1', 'cl_ironsight_sticky 1', 'hideconsole', 'gameui_hide'],
            ['wait 600', 'ent_fire point_viewcontrol Disable', 'noclip', 'firstperson', 'r_drawviewmodel 1'],
            ['wait 40', 'ent_fire point_viewcontrol Disable', 'wait 8', 'impulse 101', 'wait 50',
             'use weapon_crossbow', 'wait 90'],
            ['setpos_exact 1326 671 -436', 'setang_exact 5 10 0', 'wait 30', 'getpos'] + shot('scope_off'),
            ['+attack2', 'wait 2', '-attack2', 'wait 90'] + shot('scope_on'),
            ['+attack2', 'wait 2', '-attack2', 'wait 90'] + shot('scope_after') + ['host_framerate 0']])
    if name.startswith('load:'):
        # A plain load to gameplay, then the engine's own quit. A deathmatch map loaded with one
        # player slot spawns at the map origin, so the coordinator tour's viewpoints follow.
        mapname = name[5:]
        extra = [['noclip'] + step for step in views(mapname, 3)[1:2]]
        return dict(map=mapname, shots=1 + len(extra), steps=[settled(mapname, mapname)] + extra,
                    expect=[r'map\s*:\s*%s at:' % mapname], reject=[r'map load failed'])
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

    done = ['int15_done']
    lines.append('alias int15_done "echo INT15_DONE; wait 20; quit"')
    second = spec.get('second')
    chain('int15_a', spec['steps'], [] if second else done)
    if second:
        chain('int15_b', second, done)
        lines.append('alias int15_second "alias int15_hook int15_idle; int15_b0"')
    lines.append('alias int15_idle "echo INT15_HOOK_IDLE"')
    pre = 'sv_cheats 1; notarget; god; fps_max 90'
    lines.append('alias int15_first "alias int15_hook int15_idle; %s; int15_a0"' % pre)
    lines.append('alias int15_hook int15_first')
    if spec['map'] is None and not spec.get('load'):
        lines.append('int15_first')
    (cfg / 'int15_def.cfg').write_text('\n'.join(lines) + '\n')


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
    private_copy(stage / 'bms/cfg/skill_manifest.cfg', 'int15_hook\n')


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


def run(evidence, stages, name, extra_env):
    spec = scenario(name)
    stage = stages.get()
    try:
        out = evidence / name.replace('load:', '')
        shutil.rmtree(out, ignore_errors=True)
        out.mkdir(parents=True)
        cfg = stage / 'bms/cfg'
        write_cfgs(cfg, spec)
        if spec.get('load'):
            # the retail Linux i386 transition save from bms-r8-save-compat, as a private copy
            (stage / 'bms/save').mkdir(exist_ok=True)
            shutil.copy2(LINUX_SAVES / (spec['load'] + '.sav'), stage / 'bms/save')
        shutil.copy2(cfg / 'int15_def.cfg', out)
        shots = stage / 'bms/screenshots'
        shutil.rmtree(shots, ignore_errors=True)
        log = stage / 'bms/console.log'
        if log.exists():
            log.unlink()
        args = [str(LAUNCH), str(stage), '+engine_no_focus_sleep', '0', '+con_timestamp', '1',
                '+exec', 'int15_def']
        args += spec.get('args', [])
        if spec['map']:
            args += ['+echo', 'INT15_BEFORE_MAP'] + spec.get('before_map', []) + ['+map', spec['map']]
        if spec.get('load'):
            args += ['+echo', 'INT15_BEFORE_MAP', '+load', spec['load']]
        (out / 'command.json').write_text(json.dumps(args, indent=1))
        started = time.time()
        with open(out / 'stdout.log', 'wb') as stream:
            process = subprocess.Popen(args, stdout=stream, stderr=subprocess.STDOUT,
                                       start_new_session=True, env=dict(os.environ, **extra_env))
        first_frame = None
        limit = int(extra_env.get('INT15_TIMEOUT', spec.get('timeout', 600)))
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
            if 'INT15_BEFORE_MAP' in line and before is None:
                before = stamp(line)
            if 'INT15_SHOT' in line and shot_time is None:
                shot_time = stamp(line)
        done = 'INT15_DONE' in text
        missing = [p for p in spec.get('expect', []) if not re.search(p, text)]
        seen = [p for p in spec.get('reject', []) if re.search(p, text)]
        result = dict(scenario=name, map=spec['map'], exit=status, seconds=round(seconds, 1),
                      first_frame_seconds=first_frame and round(first_frame, 1),
                      map_to_frame_seconds=(shot_time - before) if before and shot_time else None,
                      frames=len(frames), expected_frames=spec['shots'], done=done,
                      crash_reports=[os.path.basename(r) for r in reports], stage=str(stage),
                      missing_output=missing, rejected_output=seen,
                      passed=bool(done and status == 0 and len(frames) >= spec['shots'] and not missing
                                  and not seen))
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
    parser.add_argument('--evidence', type=Path, help='result directory (default <int15-dir>/evidence)')
    args = parser.parse_args()
    root = args.root.resolve()
    source = args.source or root / 'mac-game/game'
    stages = queue.Queue()
    for number in range(1, args.parallel + 1):
        stage = root / ('%s%d' % (args.stage_prefix, number))
        make_stage(source, stage)
        stages.put(stage)
    with concurrent.futures.ThreadPoolExecutor(args.parallel) as pool:
        env = {k: v for k, v in os.environ.items() if k == 'INT15_TIMEOUT'}
        results = list(pool.map(lambda name: run((args.evidence or root / 'evidence').resolve(), stages, name, env), args.scenarios))
    print('passed %d / %d' % (sum(r['passed'] for r in results), len(results)))
    sys.exit(0 if all(r['passed'] for r in results) else 1)


if __name__ == '__main__':
    main()
