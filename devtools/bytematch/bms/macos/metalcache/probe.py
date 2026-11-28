#!/usr/bin/env python3
"""Targeted background checks of the native Mac game (integration 20).

usage: probe.py <int20-dir> <scenario> [...] [--source GAME] [--stage-prefix P] [--evidence DIR]
scenarios: resize, points720, saveload, trans-c4a3b, quit-menu

Each scenario gets one game run through playtest/nofocus/launch.sh (never activates, muted,
Steam app 480) in a private stage cloned from <int20-dir>/mac-game/game. BMS executes
cfg/skill_manifest.cfg on every map load; the stage has a private copy that runs the alias
`int20_hook`. Nothing is sent to the game from outside: the cfg drives it and the engine's `jpeg`
command takes the frames. Results go to <int20-dir>/evidence/<scenario>/.

resize moves the window to the second display (the built-in Retina panel) and expects a
1280x720-point window with a 2560x1440 drawable there.
"""
import argparse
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
HERE = Path(__file__).resolve().parent
REPORTS = Path.home() / 'Library/Logs/DiagnosticReports'


def shot(name):
    return ['jpeg %s 90' % name, 'echo INT20_SHOT %s' % name, 'wait 40']


def arrived(tag, mapname):
    """Report and keep running in the destination long enough for restored thinks to fire."""
    return [['wait 100', 'gameui_hide', 'echo INT20_%s %s' % (tag, mapname), 'status', 'getpos'],
            shot('%s_%s' % (tag.lower(), mapname)),
            ['wait 900', 'echo INT20_%s_LATER %s' % (tag, mapname), 'status', 'getpos'],
            shot('%s_%s_later' % (tag.lower(), mapname)),
            # a short step back and a jump: the position changes if the game is running
            ['+back', '+jump', 'wait 30', '-jump', 'wait 30', '-back', 'echo INT20_%s_MOVED' % tag, 'getpos']]


PLAYER = ['getpos', 'ent_dump !player']


def scenario(name):
    if name == 'trans-c4a3b':
        # Under water: swim into the retail trigger with noclip off. The hook switches before the
        # walk, so whenever the trigger fires, the next map load runs the next part.
        first = [['wait 400', 'gameui_hide', 'echo INT20_SOURCE', 'status'] + shot('source'),
                 ['setpos_exact -3040 3344 -1100', 'setang 0 180 0', 'wait 40', 'echo INT20_WALK', 'getpos'],
                 ['alias int20_hook int20_p1', '+forward', 'wait 220', '-forward'],
                 ['wait 60', 'echo INT20_WALK_OVER', 'getpos', 'wait 300', 'int20_fail']]
        # setpos_exact switches noclip on when the spot is solid, which would void the walk.
        return dict(map='bm_c4a3b', parts=[first, [['-forward'] + arrived('DEST', 'bm_c4a3a1')[0]]
                                           + arrived('DEST', 'bm_c4a3a1')[1:]],
                    shots=3, timeout=900,
                    expect=[r'INT20_WALK', r'INT20_DEST_LATER bm_c4a3a1[\s\S]*?map\s*:\s*bm_c4a3a1 at:'],
                    reject=[r'map load failed', r'INT20_NO_TRANSITION', r'noclip ON'])
    if name == 'resize':
        # Live windowed mode changes with the queued material system: the call that deadlocked.
        # Every step prints a marker, takes a jpeg of the new backbuffer and lets frames run.
        def change(tag, width, height, before=()):
            return [list(before) + ['echo INT20_TO_%s' % tag, 'mat_setvideomode %d %d 1 0' % (width, height),
                                    'echo INT20_AT_%s' % tag],
                    ['wait 90'] + shot('resize_' + tag.lower()) + ['getpos']]
        steps = [['wait 400', 'gameui_hide', 'mat_queue_mode', 'mat_hidpi', 'echo INT20_START'] + shot('resize_start')]
        sizes = {'resize_start': (2560, 1440)}
        for k in (1, 2, 3):
            steps += change('LARGE%d' % k, 3456, 2160) + change('SMALL%d' % k, 2560, 1440)
            sizes.update({'resize_large%d' % k: (3456, 2160), 'resize_small%d' % k: (2560, 1440)})
        steps += change('POINTS', 1280, 720, ['mat_hidpi 0']) + change('NATIVE', 2560, 1440, ['mat_hidpi 1'])
        sizes.update({'resize_points': (1280, 720), 'resize_native': (2560, 1440)})
        steps += [['wait 600', 'mat_queue_mode', 'echo INT20_RESIZED', 'status']]
        return dict(map='bm_c4a3a', parts=[steps], shots=len(sizes), sizes=sizes, timeout=600,
                    args=['-negx', '1400', '-y', '120', '+mat_queue_mode', '2', '+mat_hidpi', '1',
                          '+sdl_displayindex', '1'],
                    expect=[r'"mat_queue_mode" = "2"', r'INT20_AT_NATIVE', r'INT20_RESIZED[\s\S]*?bm_c4a3a at:',
                            r'InstallChangeCallback called with NULL callback, ignoring!!!\s*\Z'],
                    reject=[r'map load failed'])
    if name == 'points720':
        # The same 1280x720 backbuffer in a 1280x720-point and a 640x360-point window (lane
        # bms-r9-resizecheck): the fixed UI scale and its fonts must follow each switch.
        # screen_scale.py measures the FPS text and the health HUD in the frames.
        steps = [['wait 400', 'gameui_hide', 'hideconsole', 'noclip', 'setpos 113 -1120 524', 'setang 10 90 0'],
                 ['wait 12', 'noclip', 'wait 10', 'give item_suit', 'give weapon_mp5', 'wait 35', 'use weapon_mp5'],
                 ['cl_showfps 1', 'wait 150', 'mat_queue_mode', 'echo INT20_START']]
        for tag, commands in (('POINTS_START', []), ('NATIVE', ['mat_hidpi 1']), ('POINTS', ['mat_hidpi 0']),
                              ('NATIVE_AGAIN', ['mat_hidpi 1'])):
            if commands:
                steps.append(commands + ['mat_setvideomode 1280 720 1 0', 'echo INT20_AT_%s' % tag])
            steps.append(['wait 240', 'echo INT20_STATE_%s' % tag, 'mat_hidpi_info', 'mat_hidpi_ui_scale', 'wait 20'])
            steps.append(shot('points720_' + tag.lower()))
        steps += [['wait 300', 'echo INT20_RESIZED', 'status']]
        tags = ('points_start', 'native', 'points', 'native_again')
        return dict(map='bm_c1a0a', parts=[steps], shots=4, timeout=600,
                    sizes={'points720_' + t: (1280, 720) for t in tags},
                    args=['-negx', '1400', '-y', '120', '+mat_queue_mode', '2', '+mat_hidpi', '0',
                          '+sdl_displayindex', '1', '+con_notifytime', '0'],
                    expect=[r'"mat_queue_mode" = "2"', r'INT20_RESIZED[\s\S]*?bm_c1a0a at:',
                            r'InstallChangeCallback called with NULL callback, ignoring!!!\s*\Z'],
                    reject=[r'map load failed'])
    if name == 'saveload':
        first = [['wait 400', 'gameui_hide', 'ent_fire point_viewcontrol Disable', 'wait 20', 'give item_suit'],
                 ['wait 20', 'impulse 101', 'wait 40', 'ent_fire !player SetHealth 83', 'wait 100']
                 + shot('save_before'),
                 ['echo INT20_PRE_SAVE'] + PLAYER,
                 # change health once the save is written (god mode blocks damage, so heal)
                 ['wait 30', 'save int20sl', 'wait 300', 'ent_fire !player SetHealth 97', 'wait 100'],
                 ['echo INT20_CHANGED'] + PLAYER,
                 # The waits after each dump matter: ent_dump runs on a later server tick, so a
                 # `load` in the same frame would drop it and a marker would overtake its output.
                 ['wait 100', 'alias int20_hook int20_p1', 'load int20sl'],
                 ['wait 900', 'int20_fail']]
        # The restore finishes some frames after the map load runs the hook.
        second = [['wait 400', 'gameui_hide', 'echo INT20_LOADED', 'status'] + PLAYER,
                  ['wait 30'] + shot('save_loaded'),
                  ['wait 900', 'echo INT20_LATER', 'status', 'getpos'] + shot('save_later'),
                  ['+back', 'wait 60', '-back', 'echo INT20_MOVED', 'getpos']]
        return dict(map='bm_c1a1a', parts=[first, second], shots=3, timeout=900, restored=True,
                    expect=[r'INT20_LATER[\s\S]*?map\s*:\s*bm_c1a1a at:',
                            r'Host_WriteConfiguration: Wrote cfg/config\.cfg',
                            r'InstallChangeCallback called with NULL callback, ignoring!!!\s*\Z'],
                    reject=[r'map load failed', r'INT20_NO_TRANSITION'])
    if name == 'quit-menu':
        # `quit` while the factory shader list is still warming behind the main menu.
        return dict(map=None, shots=1, parts=[[
            ['wait 120', 'gameui_activate', 'hideconsole', 'wait 120'] + shot('menu_quit')]],
            expect=[r'InstallChangeCallback called with NULL callback, ignoring!!!\s*\Z'])
    sys.exit('unknown scenario %s' % name)


def player_state(text, marker):
    """The getpos line and the health key that follow a marker, before the next marker."""
    match = re.search(r': %s\s*$' % marker, text, re.M)
    if not match:
        return None
    tail = re.split(r': INT20_', text[match.end():])[0]
    pos = re.search(r'setpos ([-\d.]+) ([-\d.]+) ([-\d.]+);', tail)
    health = re.search(r'\bhealth: (-?\d+)', tail)
    return dict(pos=pos and [float(v) for v in pos.groups()], health=health and int(health[1]))


def jpeg_size(path):
    data = path.read_bytes()
    k = 2
    while k + 9 < len(data):
        kind, length = data[k + 1], int.from_bytes(data[k + 2:k + 4], 'big')
        if kind in (0xC0, 0xC1, 0xC2):
            return (int.from_bytes(data[k + 7:k + 9], 'big'), int.from_bytes(data[k + 5:k + 7], 'big'))
        k += 2 + length
    return None


def write_cfgs(cfg, spec):
    """One alias chain per part. Part 0 starts on the first map load (or at once without a map);
    a part that changes map points int20_hook at int20_p<k> first. Every chain but a quitting one
    ends in int20_done; int20_fail reports a level change that never happened."""
    lines = ['con_timestamp 1']

    def chain(prefix, steps, tail):
        count = len(steps)
        for k, step in enumerate(steps):
            following = ['%s%d' % (prefix, k + 1)] if k + 1 < count else tail
            line = 'alias %s%d "%s"' % (prefix, k, '; '.join(step + following))
            if len(line) > 480:
                sys.exit('alias too long (%d): %s' % (len(line), line))
            lines.append(line)

    lines.append('alias int20_done "echo INT20_DONE; wait 20; quit"')
    lines.append('alias int20_fail "echo INT20_NO_TRANSITION; wait 20; quit"')
    lines.append('alias int20_idle "echo INT20_HOOK_IDLE"')
    parts = spec['parts']
    for number, steps in enumerate(parts):
        last = number + 1 == len(parts)
        chain('int20_%d_' % number, steps, ['int20_done'] if last else [])
        if number:
            lines.append('alias int20_p%d "alias int20_hook int20_idle; alias int20_fail echo; int20_%d_0"'
                         % (number, number))
    pre = 'sv_cheats 1; notarget; god; fps_max 90; sv_allow_wait_command 1'
    lines.append('alias int20_first "alias int20_hook int20_idle; %s; int20_0_0"' % pre)
    lines.append('alias int20_hook int20_first')
    if spec['map'] is None:
        lines.append('int20_first')
    (cfg / 'int20_def.cfg').write_text('\n'.join(lines) + '\n')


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
    private_copy(stage / 'bms/cfg/skill_manifest.cfg', 'int20_hook\n')
    # Test stages only: stage.py's hardened-runtime signature refuses lldb, so the private copy
    # of the executable is signed again with get-task-allow added to the same entitlements.
    subprocess.run(['codesign', '--force', '--sign', '-', '--options', 'runtime', '--entitlements',
                    str(HERE / 'test-entitlements.plist'), str(stage / 'bms_osx')], check=True,
                   capture_output=True)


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
        out = evidence / name.replace(':', '-')
        shutil.rmtree(out, ignore_errors=True)
        out.mkdir(parents=True)
        cfg = stage / 'bms/cfg'
        write_cfgs(cfg, spec)
        shutil.copy2(cfg / 'int20_def.cfg', out)
        shots = stage / 'bms/screenshots'
        shutil.rmtree(shots, ignore_errors=True)
        log = stage / 'bms/console.log'
        if log.exists():
            log.unlink()
        args = [str(LAUNCH), str(stage), '+engine_no_focus_sleep', '0', '+con_timestamp', '1',
                '+exec', 'int20_def']
        args += spec.get('args', [])
        port = 28700 + 2 * int(stage.name.rsplit('-', 1)[1])
        args += ['-port', str(port), '+clientport', str(port + 1)]
        if spec['map']:
            args += ['+echo', 'INT20_BEFORE_MAP', '+map', spec['map']]
        (out / 'command.json').write_text(json.dumps(args, indent=1))
        limit = int(extra_env.get('INT20_TIMEOUT', spec.get('timeout', 600)))
        front = open(out / 'frontwatch.log', 'w')
        watcher = subprocess.Popen([str(LAUNCH.with_name('frontwatch')), str(limit + 120)], stdout=front)
        started = time.time()
        with open(out / 'stdout.log', 'wb') as stream:
            process = subprocess.Popen(args, stdout=stream, stderr=subprocess.STDOUT,
                                       start_new_session=True, env=dict(os.environ, **extra_env))
        first_frame = None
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
        watcher.terminate()
        watcher.wait()
        front.close()
        fronted = [line for line in (out / 'frontwatch.log').read_text().splitlines()
                   if re.search(r'bms_osx|black mesa', line, re.I)]
        suppressed = [line for line in (out / 'stdout.log').read_text(errors='replace').splitlines()
                      if '[nofocus] suppressed' in line]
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
            if 'INT20_BEFORE_MAP' in line and before is None:
                before = stamp(line)
            if 'INT20_SHOT' in line and shot_time is None:
                shot_time = stamp(line)
        done = 'INT20_DONE' in text
        missing = [p for p in spec.get('expect', []) if not re.search(p, text)]
        seen = [p for p in spec.get('reject', []) if re.search(p, text)]
        sizes = {}
        wrong = []
        for shot_name, size in spec.get('sizes', {}).items():
            path = out / (shot_name + '.jpg')
            sizes[shot_name] = jpeg_size(path) if path.is_file() else None
            if sizes[shot_name] != size:
                wrong.append(shot_name)
        states = None
        if spec.get('restored'):
            states = {m: player_state(text, m) for m in ('INT20_PRE_SAVE', 'INT20_CHANGED', 'INT20_LOADED')}
            before_save, changed, loaded = states.values()
            # The load puts back the saved health (changed after the save) at the saved position.
            def same(a, b):
                return a['health'] == b['health'] and max(abs(x - y) for x, y in zip(a['pos'], b['pos'])) < 1
            complete = all(v and v['pos'] and v['health'] is not None for v in states.values())
            if not (complete and same(before_save, loaded) and changed['health'] != before_save['health']):
                wrong.append('restored player state')
        result = dict(scenario=name, sizes=sizes, states=states, wrong=wrong,
                      map=spec['map'], exit=status, seconds=round(seconds, 1),
                      first_frame_seconds=first_frame and round(first_frame, 1),
                      map_to_frame_seconds=(shot_time - before) if before and shot_time else None,
                      frames=len(frames), expected_frames=spec['shots'], done=done,
                      crash_reports=[os.path.basename(r) for r in reports], stage=str(stage),
                      missing_output=missing, rejected_output=seen, suppressed_dialogs=suppressed,
                      game_frontmost=fronted,
                      passed=bool(done and status == 0 and len(frames) >= spec['shots'] and not missing
                                  and not seen and not suppressed and not fronted and not wrong))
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
    parser.add_argument('--source', type=Path, help='staged game to clone (default <root>/mac-game/game)')
    parser.add_argument('--stage-prefix', default='stage-')
    parser.add_argument('--evidence', type=Path, help='result directory (default <int20-dir>/evidence)')
    args = parser.parse_args()
    root = args.root.resolve()
    source = args.source or root / 'mac-game/game'
    stages = queue.Queue()
    for number in range(1, 2):
        stage = root / ('%s%d' % (args.stage_prefix, number))
        make_stage(source, stage)
        stages.put(stage)
    env = {k: v for k, v in os.environ.items() if k == 'INT20_TIMEOUT'}
    results = [run((args.evidence or root / 'evidence').resolve(), stages, name, env) for name in args.scenarios]
    print('passed %d / %d' % (sum(r['passed'] for r in results), len(results)))
    sys.exit(0 if all(r['passed'] for r in results) else 1)


if __name__ == '__main__':
    main()
