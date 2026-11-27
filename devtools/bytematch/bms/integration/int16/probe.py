#!/usr/bin/env python3
"""Targeted background checks of the native Mac game (integration 16).

usage: probe.py <int16-dir> <scenario> [...] [--parallel N] [--source GAME] [--stage-prefix P]
scenarios: retina, hud, crossbow, crossbow-classic, v1vpk, apache-cause, apache, gonarch, quit, saveload,
           linuxtrans, quoted-map, load:<map>
(INT16_TIMEOUT=<seconds> in the environment overrides the 600 s limit per game.)

Each scenario gets one game run through playtest/nofocus/launch.sh (never activates, muted,
Steam Cloud off) in one of N private stages cloned from <int16-dir>/mac-game/game. BMS executes
cfg/skill_manifest.cfg on every map load; each stage has a private copy that runs the alias
`int16_hook`, which the scenario's cfg defines. Nothing is sent to the game from outside: the
cfg drives it and the engine's `jpeg` command takes the frames. Results (console.log, frames,
crash reports, result.json) go to <int16-dir>/evidence/<scenario>/ (--evidence moves them, so the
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
# bms-r9-casesens's VPK v1 add-on: a map, a cfg and a material in one embedded archive
ADDON_VPK = PLAY.parent / 'bms-r9-casesens/stage-insens/bms/custom/r9_casesens.vpk'
HERE = Path(__file__).resolve().parent
REPORTS = Path.home() / 'Library/Logs/DiagnosticReports'
EYE_HEIGHT_KINDS = ('info_player_start', 'info_landmark', 'info_target', 'info_teleport_destination')


def shot(name):
    return ['jpeg %s 90' % name, 'echo INT16_SHOT %s' % name, 'wait 40']


def views(mapname, count=4):
    """The coordinator tour's viewpoints for one map (devtools/.../playtest/bgtour.py)."""
    maps = {m['map']: m for m in json.loads(VIEWPOINTS.read_text())['maps']}
    steps = [['wait 250', 'echo INT16_READY %s' % mapname] + shot('%s_0' % mapname)]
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
    return ['wait 500', 'gameui_hide', 'wait 100', 'echo INT16_READY %s' % mapname, 'status', 'getpos'] + shot(label)


def drawable(name):
    """lldb commands: stop at the next swap, dump the window's back buffer, detach."""
    return ['breakpoint set -s libSDL2-2.0.0.dylib -n SDL_GL_SwapWindow -o true', 'continue',
            'command script import %s' % (HERE / 'drawable_dump.py'), 'drawable_dump %s' % name]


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
            ['alias int16_hook int16_second', 'echo INT16_SAVE', 'save int16save', 'wait 200'],
            ['echo INT16_LOAD', 'load int16save']],
            second=[['wait 40', 'gameui_hide', 'wait 20', 'status', 'getpos'] + shot('save_loaded_early'),
                    settled('bm_c1a1a-loaded', 'save_loaded')],
            expect=[r'INT16_READY bm_c1a1a-loaded'], reject=[r'map load failed'])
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
    if name == 'crossbow-classic':
        # the same pose with the classic zoom setting: field of view only, no scope post-process
        spec = scenario('crossbow')
        return dict(spec, args=['+cl_ironsight_classic', '1'])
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
    if name == 'retina':
        # Built-in Retina display (left of the main one), 1280x720 points. mat_setvideomode takes
        # render pixels. The jpeg reads the game's backbuffer; at each marker lldb reads the window's
        # own back buffer before the swap, with the GL viewport and scissor.
        steps = [settled('retina', 'retina_native') + ['mat_hidpi_info'],
                 ['mat_setvideomode 1920 1080 1', 'wait 240', 'gameui_hide', 'wait 20', 'mat_hidpi_info']
                 + shot('retina_small'),
                 ['echo INT16_DRAWABLE_SMALL', 'wait 3000'],
                 ['mat_setvideomode 2560 1440 1', 'wait 240', 'gameui_hide', 'wait 20', 'mat_hidpi_info']
                 + shot('retina_back'),
                 ['echo INT16_DRAWABLE_BACK', 'wait 3000']]
        return dict(map='bm_c1a0a', args=['-negx', '1500'], shots=3, steps=steps,
                    lldb={'INT16_DRAWABLE_SMALL': drawable('drawable_small'),
                          'INT16_DRAWABLE_BACK': drawable('drawable_back')},
                    expect=[r'Display 1: window 1280x720 points, drawable 2560x1440',
                            r'Display 1: window 960x540 points, drawable 1920x1080'])
    if name == 'hud':
        # HUD with the suit (its glow pass paints with the client mode's fade flag set), then damage
        # with the chromatic post-process proxy on and off. The player is mortal here: `god` in the
        # first hook runs before the player exists. hud_post is development-only, so it stays on.
        return dict(map='bm_c1a1a', shots=4, steps=[
            ['wait 45', 'host_framerate 60', 'ai_disable 1', 'hideconsole', 'gameui_hide'],
            ['wait 600', 'ent_fire point_viewcontrol Disable', 'noclip', 'firstperson', 'r_drawviewmodel 1'],
            ['wait 40', 'ent_fire point_viewcontrol Disable', 'wait 8', 'give item_suit', 'wait 20',
             'impulse 101', 'wait 60', 'use weapon_glock', 'wait 90'],
            ['setpos_exact 1326 671 -436', 'setang_exact 5 10 0', 'wait 240', 'getpos'] + shot('hud_before'),
            ['hurtme 20', 'wait 4'] + shot('hud_damage'),
            ['wait 400', 'mat_chromatic_damage_enable 0', 'hurtme 20', 'wait 4'] + shot('hud_damage_off'),
            ['mat_chromatic_damage_enable 1', 'wait 400'] + shot('hud_after') + ['host_framerate 0']])
    if name == 'v1vpk':
        return dict(map='r9_cs_addon', files={'bms/custom/r9_casesens.vpk': ADDON_VPK}, shots=1,
                    steps=[settled('r9_cs_addon', 'v1vpk') + ['exec r9_casesens_addon', 'wait 20', 'path']],
                    expect=[r'R9_CASESENS_ADDON_MOUNTED', r'map\s*:\s*r9_cs_addon at:'],
                    reject=[r'map load failed'])
    if name == 'gonarch':
        # bm_c4a2c's canyon fight: a trigger_once at 5120 -4096 -576 sends Spawn to
        # main_canyon_gonarch_m (template main_canyon_gonarch) and starts its first sequence. The
        # player walks into it; then a save and a load with the Gonarch alive.
        look = ['setpos 6500 -3560 120', 'setang 4 -18 0', 'wait 30']
        state = ['find_ent npc_gonarch', 'ent_dump main_canyon_gonarch']
        return dict(map='bm_c4a2c', shots=3, steps=[
            ['wait 300', 'gameui_hide', 'echo INT16_BEFORE_TRIGGER', 'find_ent npc_gonarch'],
            ['setpos 5120 -4096 -600', 'wait 200', 'echo INT16_AFTER_TRIGGER', 'find_ent npc_gonarch', 'getpos'],
            look + ['wait 200'] + shot('gonarch_spawned'),
            ['echo INT16_PRE_SAVE'] + state + ['alias int16_hook int16_second', 'save int16gon', 'wait 200'],
            ['echo INT16_LOAD', 'load int16gon']],
            second=[['wait 100', 'gameui_hide', 'echo INT16_LOADED'] + state,
                    look + shot('gonarch_loaded') + ['wait 400'],
                    ['echo INT16_LATER'] + state + shot('gonarch_later')],
            expect=[r"INT16_AFTER_TRIGGER[\s\S]*'main_canyon_gonarch'", r"INT16_LOADED[\s\S]*'main_canyon_gonarch'"],
            reject=[r"Can't savegame"])
    if name == 'apache-cause':
        # bms-r9-setpieces' pose on bm_c2a5c, without any Apache. The teleport sweeps the player
        # through trigger_multiple fall_off, whose output reloads (player_loadsaved): the dead flag
        # is set although nothing is killed. The save comes before the reload's 4 s delay.
        return dict(map='bm_c2a5c', shots=1, timeout=900, steps=[
            ['wait 90', 'god', 'noclip', 'gameui_hide', 'find_ent npc_apache', 'status'],
            ['developer 2', 'setpos -11228 -12570 7200', 'setang 71.6 49.8 0', 'wait 30', 'developer 0'],
            ['echo INT16_AFTER_SETPOS', 'find_ent npc_apache', 'getpos'] + shot('apache_cause')
            + ['save int16cause', 'wait 5']],
            expect=[r'input fall_off: reload\.Reload', r"Can't savegame with a dead player"])
    if name == 'apache':
        # The scripted fight: stand in the arena (fall_off off only while teleporting), then
        # boss_relay spawns apache_boss through its template maker. Save with it alive, load, and
        # let it fly on.
        state = ['find_ent npc_apache', 'ent_dump apache_boss']
        return dict(map='bm_c2a5c', shots=3, timeout=900, steps=[
            ['wait 90', 'god', 'impulse 101', 'gameui_hide', 'ent_fire fall_off Disable', 'wait 5'],
            ['setpos -12100 -9760 4140', 'setang -18 -12 0', 'wait 30', 'ent_fire fall_off Enable', 'wait 30'],
            ['ent_fire boss_relay Trigger', 'wait 600', 'echo INT16_PRE_SAVE', 'getpos'] + state,
            ['ent_bbox apache_boss', 'wait 4'] + shot('apache_fight')
            + ['alias int16_hook int16_second', 'save int16apache', 'wait 200'],
            ['echo INT16_LOAD', 'load int16apache']],
            second=[['wait 60', 'gameui_hide', 'echo INT16_LOADED', 'getpos'] + state,
                    ['ent_bbox apache_boss', 'wait 4'] + shot('apache_loaded') + ['wait 700'],
                    ['echo INT16_LATER'] + state + shot('apache_later')],
            expect=[r"INT16_PRE_SAVE[\s\S]*'apache_boss'", r"INT16_LOADED[\s\S]*'apache_boss'",
                    r"INT16_LATER[\s\S]*'apache_boss'"],
            reject=[r"Can't savegame"])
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

    done = ['int16_done']
    lines.append('alias int16_done "echo INT16_DONE; wait 20; quit"')
    second = spec.get('second')
    chain('int16_a', spec['steps'], [] if second else done)
    if second:
        chain('int16_b', second, done)
        lines.append('alias int16_second "alias int16_hook int16_idle; int16_b0"')
    lines.append('alias int16_idle "echo INT16_HOOK_IDLE"')
    pre = 'sv_cheats 1; notarget; god; fps_max 90'
    lines.append('alias int16_first "alias int16_hook int16_idle; %s; int16_a0"' % pre)
    lines.append('alias int16_hook int16_first')
    if spec['map'] is None and not spec.get('load'):
        lines.append('int16_first')
    (cfg / 'int16_def.cfg').write_text('\n'.join(lines) + '\n')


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
    private_copy(stage / 'bms/cfg/skill_manifest.cfg', 'int16_hook\n')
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


def attach(pid, out, marker, commands):
    """Run lldb on the game this script started (never any other process)."""
    script = out / ('lldb_%s.cmds' % marker)
    lines = ['settings set target.process.stop-on-exec false', 'settings set target.preload-symbols false',
             'process attach --pid %d' % pid,
             'process handle SIGUSR1 SIGUSR2 SIGPIPE SIGXFSZ -n false -p true -s false'] + commands
    script.write_text('\n'.join(lines + ['process detach', 'quit']) + '\n')
    with open(out / ('lldb_%s.log' % marker), 'wb') as stream:
        return subprocess.Popen(['lldb', '--no-lldbinit', '--batch', '-s', str(script)], stdout=stream,
                                stderr=subprocess.STDOUT, env=dict(os.environ, INT16_OUT=str(out)))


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
        shutil.copy2(cfg / 'int16_def.cfg', out)
        for target, origin in spec.get('files', {}).items():
            (stage / target).parent.mkdir(parents=True, exist_ok=True)
            (stage / target).unlink(missing_ok=True)
            shutil.copy2(origin, stage / target)
        shots = stage / 'bms/screenshots'
        shutil.rmtree(shots, ignore_errors=True)
        log = stage / 'bms/console.log'
        if log.exists():
            log.unlink()
        args = [str(LAUNCH), str(stage), '+engine_no_focus_sleep', '0', '+con_timestamp', '1',
                '+exec', 'int16_def']
        args += spec.get('args', [])
        port = 28600 + 2 * int(stage.name.rsplit('-', 1)[1])
        args += ['-port', str(port), '+clientport', str(port + 1)]
        if spec['map']:
            args += ['+echo', 'INT16_BEFORE_MAP'] + spec.get('before_map', []) + ['+map', spec['map']]
        if spec.get('load'):
            args += ['+echo', 'INT16_BEFORE_MAP', '+load', spec['load']]
        (out / 'command.json').write_text(json.dumps(args, indent=1))
        limit = int(extra_env.get('INT16_TIMEOUT', spec.get('timeout', 600)))
        front = open(out / 'frontwatch.log', 'w')
        watcher = subprocess.Popen([str(LAUNCH.with_name('frontwatch')), str(limit + 120)], stdout=front)
        started = time.time()
        with open(out / 'stdout.log', 'wb') as stream:
            process = subprocess.Popen(args, stdout=stream, stderr=subprocess.STDOUT,
                                       start_new_session=True, env=dict(os.environ, **extra_env))
        first_frame = None
        pending = dict(spec.get('lldb', {}))
        debuggers = []
        status = None
        while status is None:
            # While lldb is attached the game is its child, not ours: waitpid fails and Popen would
            # report exit 0. Ask only when no debugger is running.
            attached = any(d.poll() is None for d in debuggers)
            if not attached:
                status = process.poll()
            if status is None and not attached and pending and log.exists():
                seen_log = log.read_text(errors='replace')
                for marker in [m for m in pending if re.search(r'^.*: %s\s*$' % m, seen_log, re.M)]:
                    debuggers.append(attach(process.pid, out, marker, pending.pop(marker)))
            if first_frame is None and shots.is_dir() and any(shots.glob('*.jpg')):
                first_frame = time.time() - started
            if status is None:
                if time.time() - started > limit:
                    for debugger in debuggers:
                        debugger.kill()
                        debugger.wait()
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
        for debugger in debuggers:
            try:
                debugger.wait(timeout=60)
            except subprocess.TimeoutExpired:
                debugger.kill()
                debugger.wait()
        for target in spec.get('files', {}):
            (stage / target).unlink(missing_ok=True)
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
            if 'INT16_BEFORE_MAP' in line and before is None:
                before = stamp(line)
            if 'INT16_SHOT' in line and shot_time is None:
                shot_time = stamp(line)
        done = 'INT16_DONE' in text
        missing = [p for p in spec.get('expect', []) if not re.search(p, text)]
        seen = [p for p in spec.get('reject', []) if re.search(p, text)]
        result = dict(scenario=name, map=spec['map'], exit=status, seconds=round(seconds, 1),
                      first_frame_seconds=first_frame and round(first_frame, 1),
                      map_to_frame_seconds=(shot_time - before) if before and shot_time else None,
                      frames=len(frames), expected_frames=spec['shots'], done=done,
                      crash_reports=[os.path.basename(r) for r in reports], stage=str(stage),
                      missing_output=missing, rejected_output=seen, suppressed_dialogs=suppressed,
                      game_frontmost=fronted,
                      lldb_markers_not_seen=sorted(pending),
                      passed=bool(done and status == 0 and len(frames) >= spec['shots'] and not missing
                                  and not seen and not suppressed and not pending and not fronted))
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
    parser.add_argument('--evidence', type=Path, help='result directory (default <int16-dir>/evidence)')
    args = parser.parse_args()
    root = args.root.resolve()
    source = args.source or root / 'mac-game/game'
    stages = queue.Queue()
    for number in range(1, args.parallel + 1):
        stage = root / ('%s%d' % (args.stage_prefix, number))
        make_stage(source, stage)
        stages.put(stage)
    with concurrent.futures.ThreadPoolExecutor(args.parallel) as pool:
        env = {k: v for k, v in os.environ.items() if k == 'INT16_TIMEOUT'}
        results = list(pool.map(lambda name: run((args.evidence or root / 'evidence').resolve(), stages, name, env), args.scenarios))
    print('passed %d / %d' % (sum(r['passed'] for r in results), len(results)))
    sys.exit(0 if all(r['passed'] for r in results) else 1)


if __name__ == '__main__':
    main()
