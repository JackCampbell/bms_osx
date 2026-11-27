#!/usr/bin/env python3
"""Targeted background checks of the native Mac game (integration 17).

usage: probe.py <int17-dir> <scenario> [...] [--source GAME] [--stage-prefix P] [--evidence DIR]
scenarios: quit-save, quit-load, listen-bot, trans-c4a1c-walk, trans-c4a1c1, trans-c4a3c-walk,
           trans-c4a3c1, trans-c4a3b, parity, lang:<language>, polish
(INT17_TIMEOUT=<seconds> in the environment overrides the 600 s limit per game.)
`polish` also needs the test libraries <evidence>/polish_dump.dylib and polish_quit.dylib, built
from polish_probe.m (the second with -DPOLISH_QUIT) and ad-hoc signed.

Each scenario gets one game run through playtest/nofocus/launch.sh (never activates, muted,
Steam app 480) in a private stage cloned from <int17-dir>/mac-game/game. Scenarios given in one
call share that stage in order, so quit-load reads what quit-save left. BMS executes
cfg/skill_manifest.cfg on every map load; the stage has a private copy that runs the alias
`int17_hook`. Nothing is sent to the game from outside: the cfg drives it and the engine's `jpeg`
command takes the frames. Results go to <int17-dir>/evidence/<scenario>/.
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
    return ['jpeg %s 90' % name, 'echo INT17_SHOT %s' % name, 'wait 40']


# Level changes. `walk` is the retail trigger: noclip stays off and the player moves into it with
# +forward (gravity and collision decide the rest). `back` is the console return used for the two
# directions whose retail trigger_changelevel is NOTOUCH and unnamed, so no player can fire it.
HOPS = {
    # c4a1c's trigger sits past a rock ledge: the player starts above it and moves in while falling.
    'c4a1c-walk': dict(src='bm_c4a1c', dest='bm_c4a1c1', start='2120 -1625 5620', ang='0 0 0', walk=220,
                       back=('1867 -1625 6296', 'bm_c4a1c', 'c4a1c_to_c4a1c1_landmark')),
    'c4a1c1': dict(src='bm_c4a1c1', dest='bm_c4a1c', direct=('1867 -1625 6296', 'c4a1c_to_c4a1c1_landmark')),
    # from the floor into the vent shaft, where the game crouches the player
    'c4a3c-walk': dict(src='bm_c4a3c', dest='bm_c4a3c1', start='-7744 540 -13046', ang='0 90 0', walk=220,
                       back=('-7744 540 -13046', 'bm_c4a3c', 'landmark_c_c1')),
    'c4a3c1': dict(src='bm_c4a3c1', dest='bm_c4a3c', direct=('-7744 540 -13046', 'landmark_c_c1')),
    # under water: swim into the trigger
    'c4a3b': dict(src='bm_c4a3b', dest='bm_c4a3a1', start='-3040 3344 -1100', ang='0 180 0', walk=220),
}


def arrived(tag, mapname):
    """Report and keep running in the destination long enough for restored thinks to fire."""
    return [['wait 100', 'gameui_hide', 'echo INT17_%s %s' % (tag, mapname), 'status', 'getpos'],
            shot('%s_%s' % (tag.lower(), mapname)),
            ['wait 900', 'echo INT17_%s_LATER %s' % (tag, mapname), 'status', 'getpos'],
            shot('%s_%s_later' % (tag.lower(), mapname)),
            # a short step back and a jump: the position changes if the game is running
            ['+back', '+jump', 'wait 30', '-jump', 'wait 30', '-back', 'echo INT17_%s_MOVED' % tag, 'getpos']]


def hop(name):
    h = HOPS[name]
    src, dest = h['src'], h['dest']
    expect = [r'INT17_DEST_LATER %s[\s\S]*?map\s*:\s*%s at:' % (dest, dest)]
    # setpos_exact switches noclip on when the spot is solid, which would void the walk.
    reject = [r'map load failed', r'INT17_NO_TRANSITION', r'noclip ON']
    if 'direct' in h:
        pos, landmark = h['direct']
        parts = [[['wait 400', 'gameui_hide', 'echo INT17_SOURCE', 'status'] + shot('source'),
                  ['setpos_exact %s' % pos, 'echo INT17_CHANGE', 'getpos',
                   'alias int17_hook int17_p1', 'changelevel2 %s %s' % (dest, landmark)],
                  ['wait 600', 'int17_fail']],
                 arrived('DEST', dest)]
        return dict(map=src, parts=parts, shots=3, expect=expect, reject=reject, timeout=900)
    walk = ['setpos_exact %s' % h['start'], 'setang %s' % h['ang'], 'wait 40', 'echo INT17_WALK', 'getpos']
    release = ['-forward']
    first = [['wait 400', 'gameui_hide', 'echo INT17_SOURCE', 'status'] + shot('source'),
             walk,
             # The hook switches before the walk: whenever the trigger fires, the next map load
             # runs the next part.
             ['alias int17_hook int17_p1', '+forward', 'wait %d' % h['walk']] + release,
             ['wait 60', 'echo INT17_WALK_OVER', 'getpos', 'wait 300', 'int17_fail']]
    if 'back' not in h:
        return dict(map=src, parts=[first, [release + arrived('DEST', dest)[0]] + arrived('DEST', dest)[1:]],
                    shots=3, expect=expect + [r'INT17_WALK'], reject=reject, timeout=900)
    pos, back_map, landmark = h['back']
    middle = [release + arrived('DEST', dest)[0]] + arrived('DEST', dest)[1:] + [
        ['setpos_exact %s' % pos, 'echo INT17_CHANGE', 'getpos', 'alias int17_hook int17_p2',
         'changelevel2 %s %s' % (back_map, landmark)],
        ['wait 600', 'int17_fail']]
    return dict(map=src, parts=[first, middle, arrived('BACK', back_map)], shots=5, timeout=1200,
                expect=expect + [r'INT17_BACK_LATER %s[\s\S]*?map\s*:\s*%s at:' % (back_map, back_map)],
                reject=reject)


SETTINGS = ['sensitivity 7.25', 'volume 0.37', 'bind F10 "echo int17_f10"', 'hud_fastswitch 1']
PLAYER = ['getpos', 'ent_dump !player']


def scenario(name):
    if name.startswith('trans-'):
        return hop(name[6:])
    if name == 'quit-save':
        # Settings change, a save, and `quit` in the same command buffer: nothing waits for the
        # save or the config to reach disk. The alias is defined in a separate file because a bind
        # needs quotes.
        return dict(map='bm_c1a0a', shots=1, extra_cfg={'int17_settings.cfg': SETTINGS}, parts=[[
            ['wait 400', 'gameui_hide', 'ent_fire point_viewcontrol Disable', 'wait 20', 'give item_suit'],
            ['wait 20', 'impulse 101', 'wait 40', 'hurtme 13', 'wait 100'] + shot('quit_before'),
            ['exec int17_settings', 'wait 20', 'echo INT17_PRE_SAVE'] + PLAYER,
            ['echo INT17_QUIT_MARK', 'save int17quit', 'quit']]],
            done='INT17_QUIT_MARK',
            expect=[r'Host_WriteConfiguration: Wrote cfg/config\.cfg',
                    r'InstallChangeCallback called with NULL callback, ignoring!!!\s*\Z'])
    if name == 'quit-load':
        return dict(map=None, load='int17quit', shots=1, parts=[[
            ['wait 400', 'gameui_hide', 'echo INT17_LOADED', 'status'] + PLAYER,
            ['sensitivity', 'volume', 'hud_fastswitch', 'key_findbinding int17_f10'] + shot('quit_loaded')]],
            expect=[r'map\s*:\s*bm_c1a0a at:', r'"sensitivity" = "7\.25"', r'"volume" = "0\.37"',
                    r'"hud_fastswitch" = "1"', r'int17_f10'], reject=[r'map load failed'])
    if name == 'listen-bot':
        return dict(map='dm_crossfire', args=['-maxplayers', '4'], shots=1, parts=[[
            ['wait 300', 'gameui_hide', 'bot_add', 'wait 300', 'echo INT17_BOT', 'status'] + shot('listen_bot')]],
            expect=[r'INT17_BOT[\s\S]*?"Bot\d+"[\s\S]*?BOT',
                    r'InstallChangeCallback called with NULL callback, ignoring!!!\s*\Z'])
    if name == 'parity':
        show = ['mat_picmip', 'mat_forceaniso']
        return dict(map=None, shots=0, parts=[[
            ['wait 300', 'echo INT17_PARITY_DEFAULT', 'help mat_picmip'] + show,
            ['echo INT17_SET_MINUS', 'mat_picmip -1', 'wait 30', 'mat_picmip',
             'echo INT17_SET_NINE', 'mat_picmip 9', 'wait 30', 'mat_picmip',
             'echo INT17_SET_MINUS_NINE', 'mat_picmip -9', 'wait 30', 'mat_picmip'],
            ['mat_picmip 0', 'echo INT17_ANISO', 'mat_forceaniso 16', 'wait 30', 'mat_forceaniso',
             'help mat_forceaniso', 'mat_forceaniso 1'],
            ['echo INT17_CUBEMAP', 'help buildparallaxcubemapvolumes', 'help building_parallaxcubemapvolumes',
             'help gl_can_mix_shader_gammas', 'help gl_cannot_mix_shader_gammas', 'wait 20']]],
            # A value the engine clamps to a bound prints as a float.
            expect=[r'INT17_PARITY_DEFAULT[\s\S]*?"mat_picmip" = "0" min\. -1\.000000 max\. 4\.000000',
                    r'INT17_SET_MINUS\b(?:(?!INT17_)[\s\S])*?"mat_picmip" = "-1"',
                    r'INT17_SET_NINE\b(?:(?!INT17_)[\s\S])*?"mat_picmip" = "4(\.0+)?"',
                    r'INT17_SET_MINUS_NINE\b(?:(?!INT17_)[\s\S])*?"mat_picmip" = "-1(\.0+)?"',
                    r'INT17_ANISO\b(?:(?!INT17_)[\s\S])*?"mat_forceaniso" = "16"',
                    r'INT17_CUBEMAP[\s\S]*?"buildparallaxcubemapvolumes"',
                    r'no cvar or command named gl_can_mix_shader_gammas',
                    r'no cvar or command named gl_cannot_mix_shader_gammas'])
    if name.startswith('lang:'):
        language = name[5:]
        return dict(map=None, args=['-language', language], shots=1, parts=[[
            ['wait 200', 'gameui_activate', 'hideconsole', 'wait 900', 'cl_language'] + shot('menu_' + language)]],
            expect=[r'"cl_language" = "%s"' % language])
    if name == 'polish':
        # lldb loads a probe library into this game twice: once to print what AppKit holds, once to
        # send the app menu's Quit item, which must end the game cleanly.
        return dict(map='bm_c1a0a', shots=1, quits_itself=True, parts=[[
            ['wait 500', 'gameui_hide', 'wait 40', 'echo INT17_POLISH', 'wait 600'] + shot('polish'),
            ['wait 60', 'echo INT17_POLISH_QUIT', 'wait 3000', 'int17_fail']]],
            lldb={'INT17_POLISH': ['expr (void*)dlopen("{out}/../polish_dump.dylib", 2)'],
                  'INT17_POLISH_QUIT': ['expr (void*)dlopen("{out}/../polish_quit.dylib", 2)']},
            expect=[r'Host_WriteConfiguration: Wrote cfg/config\.cfg'], reject=[r'INT17_NO_TRANSITION'])
    sys.exit('unknown scenario %s' % name)


def write_cfgs(cfg, spec):
    """One alias chain per part. Part 0 starts on the first map load (or at once without a map);
    a part that changes map points int17_hook at int17_p<k> first. Every chain but a quitting one
    ends in int17_done; int17_fail reports a level change that never happened."""
    lines = ['con_timestamp 1']

    def chain(prefix, steps, tail):
        count = len(steps)
        for k, step in enumerate(steps):
            following = ['%s%d' % (prefix, k + 1)] if k + 1 < count else tail
            line = 'alias %s%d "%s"' % (prefix, k, '; '.join(step + following))
            if len(line) > 480:
                sys.exit('alias too long (%d): %s' % (len(line), line))
            lines.append(line)

    lines.append('alias int17_done "echo INT17_DONE; wait 20; quit"')
    lines.append('alias int17_fail "echo INT17_NO_TRANSITION; wait 20; quit"')
    lines.append('alias int17_idle "echo INT17_HOOK_IDLE"')
    parts = spec['parts']
    for number, steps in enumerate(parts):
        last = number + 1 == len(parts)
        ends = last and not spec.get('quits_itself') and steps[-1][-1] != 'quit'
        chain('int17_%d_' % number, steps, ['int17_done'] if ends else [])
        if number:
            lines.append('alias int17_p%d "alias int17_hook int17_idle; alias int17_fail echo; int17_%d_0"'
                         % (number, number))
    pre = 'sv_cheats 1; notarget; god; fps_max 90; sv_allow_wait_command 1'
    lines.append('alias int17_first "alias int17_hook int17_idle; %s; int17_0_0"' % pre)
    lines.append('alias int17_hook int17_first')
    if spec['map'] is None and not spec.get('load'):
        lines.append('int17_first')
    (cfg / 'int17_def.cfg').write_text('\n'.join(lines) + '\n')
    for name, commands in spec.get('extra_cfg', {}).items():
        (cfg / name).write_text('\n'.join(commands) + '\n')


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
    private_copy(stage / 'bms/cfg/skill_manifest.cfg', 'int17_hook\n')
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
                                stderr=subprocess.STDOUT, env=dict(os.environ, INT17_OUT=str(out)))


def run(evidence, stages, name, extra_env):
    spec = scenario(name)
    stage = stages.get()
    try:
        out = evidence / name.replace(':', '-')
        shutil.rmtree(out, ignore_errors=True)
        out.mkdir(parents=True)
        cfg = stage / 'bms/cfg'
        write_cfgs(cfg, spec)
        shutil.copy2(cfg / 'int17_def.cfg', out)
        shots = stage / 'bms/screenshots'
        shutil.rmtree(shots, ignore_errors=True)
        log = stage / 'bms/console.log'
        if log.exists():
            log.unlink()
        args = [str(LAUNCH), str(stage), '+engine_no_focus_sleep', '0', '+con_timestamp', '1',
                '+exec', 'int17_def']
        args += spec.get('args', [])
        port = 28700 + 2 * int(stage.name.rsplit('-', 1)[1])
        args += ['-port', str(port), '+clientport', str(port + 1)]
        if spec['map']:
            args += ['+echo', 'INT17_BEFORE_MAP'] + spec.get('before_map', []) + ['+map', spec['map']]
        if spec.get('load'):
            args += ['+echo', 'INT17_BEFORE_MAP', '+load', spec['load']]
        (out / 'command.json').write_text(json.dumps(args, indent=1))
        limit = int(extra_env.get('INT17_TIMEOUT', spec.get('timeout', 600)))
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
                    debuggers.append(attach(process.pid, out, marker,
                                            [c.replace('{out}', str(out)) for c in pending.pop(marker)]))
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
        suppressed = [line for line in (out / 'stdout.log').read_text(errors='replace').splitlines()
                      if '[nofocus] suppressed' in line]
        frames = sorted(shots.glob('*.jpg')) + sorted(shots.glob('*.tga')) if shots.is_dir() else []
        for frame in frames:
            shutil.copy2(frame, out / frame.name)
        text = log.read_text(errors='replace') if log.exists() else ''
        for kept in ('bms/cfg/config.cfg', 'bms/save/int17quit.sav'):
            if name.startswith('quit') and (stage / kept).is_file():
                shutil.copy2(stage / kept, out)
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
            if 'INT17_BEFORE_MAP' in line and before is None:
                before = stamp(line)
            if 'INT17_SHOT' in line and shot_time is None:
                shot_time = stamp(line)
        done = spec.get('done', 'Host_WriteConfiguration' if spec.get('quits_itself') else 'INT17_DONE') in text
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
    parser.add_argument('--source', type=Path, help='staged game to clone (default <root>/mac-game/game)')
    parser.add_argument('--stage-prefix', default='stage-')
    parser.add_argument('--evidence', type=Path, help='result directory (default <int17-dir>/evidence)')
    args = parser.parse_args()
    root = args.root.resolve()
    source = args.source or root / 'mac-game/game'
    stages = queue.Queue()
    for number in range(1, 2):
        stage = root / ('%s%d' % (args.stage_prefix, number))
        make_stage(source, stage)
        stages.put(stage)
    env = {k: v for k, v in os.environ.items() if k == 'INT17_TIMEOUT'}
    results = [run((args.evidence or root / 'evidence').resolve(), stages, name, env) for name in args.scenarios]
    print('passed %d / %d' % (sum(r['passed'] for r in results), len(results)))
    sys.exit(0 if all(r['passed'] for r in results) else 1)


if __name__ == '__main__':
    main()
