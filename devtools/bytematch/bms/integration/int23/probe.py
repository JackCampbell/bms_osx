#!/usr/bin/env python3
"""Targeted background checks of the native Mac game (integration 23).

usage: probe.py <int23-dir> <scenario> [...] [--source GAME] [--stage-prefix P] [--evidence DIR]
scenarios: modes-dell restart-dell modes-retina restart-retina menu-map saveload trans-c4a3b quit-menu

Each scenario gets one game run through playtest/nofocus/launch.sh (never activates, muted,
windows invisible, Steam app 480) in a private stage cloned from <int23-dir>/mac-game/game. BMS
executes cfg/skill_manifest.cfg on every map load; the stage has a private copy that runs the alias
`int23_hook`. Nothing is sent to the game from outside: the cfg drives it and the engine's `jpeg`
command takes the frames. Results go to <int23-dir>/evidence/<scenario>/.

modes-<display> changes windowed -> borderless -> windowed (-> borderless, the state saved) at the
main menu: "dell" is SDL display 0, "retina" the built-in panel (SDL display 1) with native Retina
rendering. restart-<display> must follow it in the same stage: it keeps
bms/cfg/videoconfig_mac.cfg and starts without a display or mat_hidpi override (see VIDEO_CVARS
for what proves the read-back). The launcher's -windowed -w 1280 -h 720 still override the saved
size. No scenario enters fullscreen.
"""
import argparse
import glob
import hashlib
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
    return ['jpeg %s 90' % name, 'echo INT23_SHOT %s' % name, 'wait 40']


def arrived(tag, mapname):
    """Report and keep running in the destination long enough for restored thinks to fire."""
    return [['wait 100', 'gameui_hide', 'echo INT23_%s %s' % (tag, mapname), 'status', 'getpos'],
            shot('%s_%s' % (tag.lower(), mapname)),
            ['wait 900', 'echo INT23_%s_LATER %s' % (tag, mapname), 'status', 'getpos'],
            shot('%s_%s_later' % (tag.lower(), mapname)),
            # a short step back and a jump: the position changes if the game is running
            ['+back', '+jump', 'wait 30', '-jump', 'wait 30', '-back', 'echo INT23_%s_MOVED' % tag, 'getpos']]


PLAYER = ['getpos', 'ent_dump !player']


# Settings the mode scenarios save and the restart scenarios read back. config.cfg never holds
# sdl_displayindex, mat_trilinear or mat_forcehardwaresync, so after a restart those (and the
# border flag) can only come from bms/cfg/videoconfig_mac.cfg. The others are also in config.cfg,
# which test games share through Steam app 480's cloud copy; for them the proof is the video config
# the game rewrites while creating its window, before config.cfg runs.
VIDEO_CVARS = ('sdl_displayindex', 'mat_hidpi', 'mat_forceaniso', 'mat_picmip', 'mat_trilinear',
               'mat_forcehardwaresync')
SAVED_MARKERS = dict(mat_forceaniso='8', mat_picmip='1', mat_trilinear='1', mat_forcehardwaresync='0')


def scenario(name):
    if name == 'trans-c4a3b':
        # Under water: swim into the retail trigger with noclip off. The hook switches before the
        # walk, so whenever the trigger fires, the next map load runs the next part. (From int20.)
        first = [['wait 400', 'gameui_hide', 'echo INT23_SOURCE', 'status'] + shot('source'),
                 ['setpos_exact -3040 3344 -1100', 'setang 0 180 0', 'wait 40', 'echo INT23_WALK', 'getpos'],
                 ['alias int23_hook int23_p1', '+forward', 'wait 220', '-forward'],
                 ['wait 60', 'echo INT23_WALK_OVER', 'getpos', 'wait 300', 'int23_fail']]
        # setpos_exact switches noclip on when the spot is solid, which would void the walk.
        return dict(map='bm_c4a3b', parts=[first, [['-forward'] + arrived('DEST', 'bm_c4a3a1')[0]]
                                           + arrived('DEST', 'bm_c4a3a1')[1:]],
                    shots=3, timeout=900,
                    # The Mac console can write neighbouring lines or words out of order (int21 too),
                    # so the marker and the map name are not matched as one string.
                    expect=[r'INT23_WALK', r'INT23_DEST_LATER[\s\S]*?map\s*:\s*bm_c4a3a1 at:'],
                    reject=[r'map load failed', r'INT23_NO_TRANSITION', r'noclip ON'])
    if name.startswith(('modes-', 'restart-')):
        kind, display = name.split('-')
        retina = display == 'retina'
        index = 1 if retina else 0
        scale = 2 if retina else 1
        # The same placement on both runs; it is relative to the selected display's origin.
        place = ['-negx', '160', '-negy', '80']

        def state(tag, wide, tall, borderless):
            # window points, drawable and backbuffer pixels, and SDL_WINDOW_BORDERLESS (0x10)
            return (r'INT23_STATE_%s\s*\n(?:.*\n){0,3}?.*Display %d: window %dx%d points, drawable %dx%d pixels, '
                    r'backbuffer %dx%d pixels, SDL flags 0x20%s6' % (
                        tag, index, wide // scale, tall // scale, wide, tall, wide, tall, '1' if borderless else '0'))

        def report(tag, shot_name):
            return [['wait 120', 'hideconsole', 'echo INT23_STATE_%s' % tag, 'mat_hidpi_info', 'wait 10'],
                    shot(shot_name)]
        video = list(VIDEO_CVARS)
        if kind == 'restart':
            tag = 'RESTORED'
            sizes = {name.replace('-', '_'): (1280 * scale, 720 * scale)}
            steps = [['wait 300', 'gameui_activate']] + report(tag, name.replace('-', '_')) + [video]
            expect = [state(tag, 1280 * scale, 720 * scale, True),
                      r'"sdl_displayindex" = "%d"' % index, r'"mat_hidpi" = "%d"' % (1 if retina else 0),
                      ] + [r'"%s" = "%s"' % item for item in SAVED_MARKERS.items()]
            return dict(map=None, parts=[steps], shots=1, sizes=sizes, args=place, timeout=300,
                        needs_config=True, video_config=True, expect=expect, reject=[r'macOS video:'])
        first, small, big = ((2560, 1440), (1600, 900), (1920, 1080)) if retina else (
            (1280, 720), (800, 500), (1024, 640))
        prefix = name.replace('-', '_')
        sizes = {prefix + '_0_start': first}
        steps = [['wait 300', 'gameui_activate'] + video] + report('START', prefix + '_0_start')
        expect = [state('START', first[0], first[1], False)]
        for k, (tag, size, borderless) in enumerate((('WINDOWED', small, 0), ('BORDERLESS', big, 1),
                                                      ('WINDOWED_AGAIN', small, 0), ('BORDERLESS_SAVED', big, 1)), 1):
            if (retina, tag) == (False, 'WINDOWED'):
                continue  # the Dell starts windowed at 1280x720
            shot_name = '%s_%d_%s' % (prefix, k, tag.lower())
            change = ['mat_setvideomode %d %d 1 %d' % (size[0], size[1], borderless), 'echo INT23_AT_%s' % tag]
            if tag == 'BORDERLESS_SAVED':
                change = ['%s %s' % item for item in SAVED_MARKERS.items()] + ['wait 60'] + change
            steps += [change] + report(tag, shot_name)
            sizes[shot_name] = size
            expect.append(state(tag, size[0], size[1], borderless))
        steps += [['wait 60', 'mat_savechanges', 'wait 30'] + video + ['echo INT23_SAVED']]
        # mat_hidpi is set on both: otherwise the shared config.cfg decides it.
        args = place + (['+sdl_displayindex', '1', '+mat_hidpi', '1'] if retina else ['+mat_hidpi', '0'])
        return dict(map=None, parts=[steps], shots=len(sizes), sizes=sizes, args=args, timeout=300,
                    fresh_config=True, video_config=True,
                    expect=expect + [r'INT23_SAVED',
                                     r'InstallChangeCallback called with NULL callback, ignoring!!!\s*\Z'],
                    reject=[r'macOS video:'])
    if name == 'menu-map':
        # From the main menu to a campaign map, then quit from the map.
        # The mode scenarios leave their markers in the config.cfg that test games share (Steam app
        # 480 cloud); put the usual values back first.
        first = [['mat_forceaniso 2', 'mat_picmip 0', 'mat_hidpi 0'],
                 ['wait 400', 'gameui_activate', 'hideconsole', 'wait 200'] + shot('menu'),
                 ['echo INT23_MAP_REQUEST', 'alias int23_hook int23_p1', 'map bm_c1a0a'],
                 ['wait 900', 'int23_fail']]
        second = [['wait 400', 'gameui_hide', 'hideconsole', 'echo INT23_ARRIVED', 'status', 'getpos']
                  + shot('map_bm_c1a0a'),
                  ['wait 600', 'echo INT23_LATER', 'status', 'getpos'] + shot('map_bm_c1a0a_later'),
                  ['+back', 'wait 60', '-back', 'echo INT23_MOVED', 'getpos']]
        return dict(map=None, parts=[first, second], shots=3, timeout=600,
                    expect=[r'INT23_ARRIVED[\s\S]*?map\s*:\s*bm_c1a0a at:', r'INT23_LATER[\s\S]*?map\s*:\s*bm_c1a0a at:',
                            r'Host_WriteConfiguration: Wrote cfg/config\.cfg',
                            r'InstallChangeCallback called with NULL callback, ignoring!!!\s*\Z'],
                    reject=[r'map load failed', r'INT23_NO_TRANSITION', r'GL_INVALID'])
    if name == 'saveload':
        first = [['wait 400', 'gameui_hide', 'ent_fire point_viewcontrol Disable', 'wait 20', 'give item_suit'],
                 ['wait 20', 'impulse 101', 'wait 40', 'ent_fire !player SetHealth 83', 'wait 100']
                 + shot('save_before'),
                 ['echo INT23_PRE_SAVE'] + PLAYER,
                 # change health once the save is written (god mode blocks damage, so heal)
                 ['wait 30', 'save int23sl', 'wait 300', 'ent_fire !player SetHealth 97', 'wait 100'],
                 ['echo INT23_CHANGED'] + PLAYER,
                 # The waits after each dump matter: ent_dump runs on a later server tick, so a
                 # `load` in the same frame would drop it and a marker would overtake its output.
                 ['wait 100', 'alias int23_hook int23_p1', 'load int23sl'],
                 ['wait 900', 'int23_fail']]
        # The restore finishes some frames after the map load runs the hook.
        second = [['wait 400', 'gameui_hide', 'echo INT23_LOADED', 'status'] + PLAYER,
                  ['wait 30'] + shot('save_loaded'),
                  ['wait 900', 'echo INT23_LATER', 'status', 'getpos'] + shot('save_later'),
                  ['+back', 'wait 60', '-back', 'echo INT23_MOVED', 'getpos']]
        return dict(map='bm_c1a1a', parts=[first, second], shots=3, timeout=900, restored=True,
                    expect=[r'INT23_LATER[\s\S]*?map\s*:\s*bm_c1a1a at:',
                            r'Host_WriteConfiguration: Wrote cfg/config\.cfg',
                            r'InstallChangeCallback called with NULL callback, ignoring!!!\s*\Z'],
                    reject=[r'map load failed', r'INT23_NO_TRANSITION'])
    if name == 'quit-menu':
        # `quit` while the factory shader list is still warming behind the main menu.
        return dict(map=None, shots=1, parts=[[
            ['wait 120', 'gameui_activate', 'hideconsole', 'wait 120'] + shot('menu_quit')]],
            expect=[r'InstallChangeCallback called with NULL callback, ignoring!!!\s*\Z'])
    sys.exit('unknown scenario %s' % name)


def player_state(text, marker):
    """The getpos line and the health key that follow a marker, before the next marker."""
    # The getpos line can land on the marker's own line (the Mac console's line order).
    match = re.search(r': %s(?!\w)' % marker, text)
    if not match:
        return None
    tail = re.split(r': INT23_', text[match.end():])[0]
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
    a part that changes map points int23_hook at int23_p<k> first. Every chain but a quitting one
    ends in int23_done; int23_fail reports a level change that never happened."""
    lines = ['con_timestamp 1']

    def chain(prefix, steps, tail):
        count = len(steps)
        for k, step in enumerate(steps):
            following = ['%s%d' % (prefix, k + 1)] if k + 1 < count else tail
            line = 'alias %s%d "%s"' % (prefix, k, '; '.join(step + following))
            if len(line) > 480:
                sys.exit('alias too long (%d): %s' % (len(line), line))
            lines.append(line)

    lines.append('alias int23_done "echo INT23_DONE; wait 20; quit"')
    lines.append('alias int23_fail "echo INT23_NO_TRANSITION; wait 20; quit"')
    lines.append('alias int23_idle "echo INT23_HOOK_IDLE"')
    parts = spec['parts']
    for number, steps in enumerate(parts):
        last = number + 1 == len(parts)
        chain('int23_%d_' % number, steps, ['int23_done'] if last else [])
        if number:
            lines.append('alias int23_p%d "alias int23_hook int23_idle; alias int23_fail echo; int23_%d_0"'
                         % (number, number))
    pre = 'sv_cheats 1; notarget; god; fps_max 90; sv_allow_wait_command 1'
    lines.append('alias int23_first "alias int23_hook int23_idle; %s; int23_0_0"' % pre)
    lines.append('alias int23_hook int23_first')
    if spec['map'] is None:
        lines.append('int23_first')
    (cfg / 'int23_def.cfg').write_text('\n'.join(lines) + '\n')


def private_copy(path, append=''):
    """Replace a depot link in the stage with a writable copy (the depot itself is never written)."""
    if path.is_symlink():
        text = path.read_text(errors='replace')
        path.unlink()
        path.write_text(text.rstrip() + '\n' + append)
    elif append and append.strip() not in path.read_text(errors='replace'):
        path.write_text(path.read_text(errors='replace').rstrip() + '\n' + append)


# Apple keys the per-application Metal cache on the identifier embedded in the executable. Test
# stages never use the game's: each gets its own, of the same length. Delete those caches after
# the checks: "$(getconf DARWIN_USER_CACHE_DIR)"com.crowbarcollective.i23*
GAME_ID = b'com.crowbarcollective.blackmesa'


def test_identifier(stage):
    return b'com.crowbarcollective.i23' + hashlib.sha1(str(stage.resolve()).encode()).hexdigest()[:6].encode()


def private_identity(stage):
    """Give the stage's executable its private bundle identifier and sign it again. Test stages
    only: stage.py's hardened-runtime signature refuses lldb, so the same signature also adds
    get-task-allow to the same entitlements."""
    exe = stage / 'bms_osx'
    identifier = test_identifier(stage)
    assert len(identifier) == len(GAME_ID)
    data = exe.read_bytes()
    if GAME_ID in data:
        exe.write_bytes(data.replace(GAME_ID, identifier))
    data = exe.read_bytes()
    assert GAME_ID not in data and identifier in data, exe
    subprocess.run(['codesign', '--force', '--sign', '-', '--options', 'runtime', '--entitlements',
                    str(HERE / 'test-entitlements.plist'), str(exe)], check=True, capture_output=True)


def make_stage(source, stage):
    if not stage.exists():
        subprocess.run(['cp', '-c', '-R', str(source), str(stage)], check=True)
    private_copy(stage / 'bms/cfg/skill_manifest.cfg', 'int23_hook\n')
    private_identity(stage)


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


def copy_video_config(stage, out, name):
    for path, label in ((stage / 'bms/cfg/videoconfig_mac.cfg', 'cfg'), (stage / 'bms/videoconfig_mac.cfg', 'root')):
        if path.is_file():
            shutil.copy2(path, out / ('videoconfig_mac.%s.%s.cfg' % (label, name)))


def run(evidence, source, stages, name, extra_env):
    spec = scenario(name)
    stage = stages.get()
    try:
        out = evidence / name.replace(':', '-')
        shutil.rmtree(out, ignore_errors=True)
        out.mkdir(parents=True)
        cfg = stage / 'bms/cfg'
        write_cfgs(cfg, spec)
        shutil.copy2(cfg / 'int23_def.cfg', out)
        shots = stage / 'bms/screenshots'
        shutil.rmtree(shots, ignore_errors=True)
        log = stage / 'bms/console.log'
        if log.exists():
            log.unlink()
        video = cfg / 'videoconfig_mac.cfg'
        if spec.get('fresh_config'):
            for path in (video, stage / 'bms/videoconfig_mac.cfg'):
                path.unlink(missing_ok=True)
        if spec.get('needs_config') and not video.is_file():
            sys.exit('%s: no saved %s; run the modes scenario in this stage first' % (name, video))
        if spec.get('video_config'):
            copy_video_config(stage, out, 'before')
        args = [str(LAUNCH), str(stage), '+engine_no_focus_sleep', '0', '+con_timestamp', '1',
                '+exec', 'int23_def']
        args += spec.get('args', [])
        port = 28700 + 2 * int(stage.name.rsplit('-', 1)[1])
        args += ['-port', str(port), '+clientport', str(port + 1)]
        if spec['map']:
            args += ['+echo', 'INT23_BEFORE_MAP', '+map', spec['map']]
        (out / 'command.json').write_text(json.dumps(args, indent=1))
        limit = int(extra_env.get('INT23_TIMEOUT', spec.get('timeout', 600)))
        front = open(out / 'frontwatch.log', 'w')
        watcher = subprocess.Popen([str(source.parents[1] / 'tools/frontpid'), str(limit + 120)], stdout=front)
        started = time.time()
        with open(out / 'stdout.log', 'wb') as stream:
            process = subprocess.Popen(args, stdout=stream, stderr=subprocess.STDOUT,
                                       start_new_session=True, env=dict(os.environ, **extra_env))
        first_frame = None
        status = None
        windows = []
        while status is None:
            status = process.poll()
            if first_frame is None and shots.is_dir() and any(shots.glob('*.jpg')):
                first_frame = time.time() - started
                # The window server's view of the game's windows once it renders.
                windows = subprocess.run([str(LAUNCH.with_name('winlist')), str(process.pid)],
                                         capture_output=True, text=True).stdout.splitlines()
                (out / 'winlist.log').write_text('\n'.join(windows) + '\n')
            if status is None:
                if time.time() - started > limit:
                    os.killpg(process.pid, signal.SIGKILL)
                    process.wait()
                    status = 'timeout'
                else:
                    time.sleep(0.25)
        seconds = time.time() - started
        saved = None
        if spec.get('video_config'):
            copy_video_config(stage, out, 'after')
            if video.is_file():
                saved = dict(re.findall(r'^\s*"(\w+)"\s+"([^"]*)"', video.read_text(), re.M))
        watcher.terminate()
        watcher.wait()
        front.close()
        fronted = [line for line in (out / 'frontwatch.log').read_text().splitlines()
                   if line.split()[1:2] == [str(process.pid)]]
        # On-screen windows of the test game that the user could see: not fully transparent.
        visible = [line for line in windows if ' onscreen 1 ' in line and not re.search(r' alpha 0 ', line)]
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
            if 'INT23_BEFORE_MAP' in line and before is None:
                before = stamp(line)
            if 'INT23_SHOT' in line and shot_time is None:
                shot_time = stamp(line)
        done = 'INT23_DONE' in text
        missing = [p for p in spec.get('expect', []) if not re.search(p, text)]
        seen = [p for p in spec.get('reject', []) if re.search(p, text)]
        sizes = {}
        wrong = []
        for shot_name, size in spec.get('sizes', {}).items():
            path = out / (shot_name + '.jpg')
            sizes[shot_name] = jpeg_size(path) if path.is_file() else None
            if sizes[shot_name] != size:
                wrong.append(shot_name)
        if spec.get('video_config'):
            # The file the modes run saves and the restart run starts from.
            retina = name.endswith('retina')
            want = dict(ScreenDisplayIndex=str(int(retina)), ScreenWindowed='1', ScreenWindoNoBorder='1',
                        mat_hidpi=str(int(retina)), **SAVED_MARKERS)
            if name.startswith('modes-'):
                # saved sizes are window points
                want.update(ScreenWidth='960' if retina else '1024', ScreenHeight='540' if retina else '640')
            for key, value in want.items():
                if (saved or {}).get(key) != value:
                    wrong.append('videoconfig %s=%s, expected %s' % (key, (saved or {}).get(key), value))
        if visible or not windows:
            wrong.append('window list: %s' % (visible or 'no window seen'))
        states = None
        if spec.get('restored'):
            states = {m: player_state(text, m) for m in ('INT23_PRE_SAVE', 'INT23_CHANGED', 'INT23_LOADED')}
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
                      video_config=saved,
                      frames=len(frames), expected_frames=spec['shots'], done=done,
                      crash_reports=[os.path.basename(r) for r in reports], stage=str(stage),
                      missing_output=missing, rejected_output=seen, suppressed_dialogs=suppressed,
                      game_frontmost=fronted, windows=windows,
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
    parser.add_argument('--evidence', type=Path, help='result directory (default <int23-dir>/evidence)')
    args = parser.parse_args()
    root = args.root.resolve()
    source = args.source or root / 'mac-game/game'
    stages = queue.Queue()
    for number in range(1, 2):
        stage = root / ('%s%d' % (args.stage_prefix, number))
        make_stage(source, stage)
        stages.put(stage)
    env = {k: v for k, v in os.environ.items() if k == 'INT23_TIMEOUT'}
    results = [run((args.evidence or root / 'evidence').resolve(), source, stages, name, env)
               for name in args.scenarios]
    print('passed %d / %d' % (sum(r['passed'] for r in results), len(results)))
    sys.exit(0 if all(r['passed'] for r in results) else 1)


if __name__ == '__main__':
    main()
