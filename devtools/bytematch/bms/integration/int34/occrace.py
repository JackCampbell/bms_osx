#!/usr/bin/env python3
"""Lane bms-r12-occrace: the occlusion query race on one background game, with lldb attached to catch a fault.

usage: occrace.py <int34-dir> <user bms folder (read)> <run-name> [--source <game dir>] [--hook] [--user]
                  [--frames N] [--swap <materialsystem.dylib>] [--save <name>] [-- launch args]
A private stage <int34-dir>/s-<run-name> (identity.py: com.crowbarcollective.i34*, offline Steam stand-in) is cloned
from --source (default: <int34-dir>/staging-game/game) and gets the user's settings (ScreenWindowed 1), shader list,
saves and saved renderer choice, with mat_queue_mode 2 (the queued mode the crash happened in; the user's int33
config.cfg was set to 0 after the crash). --swap replaces the stage's bin/materialsystem.dylib (an A/B on one stage
source).
--hook adds -mat_test_occrace and loads bm_c2a1a with +map.
--user loads the user's newest save (or --save <name>) instead, in a 1920x1200 window at the user's 8x MSAA,
flashlight on.
Both then walk and turn for --frames frames (default 6000) with god mode, then quit. The flashlight is toggled at
the start and again halfway (impulse 100 toggles), with a jpeg after each, so one half runs with it on.
lldb (batch) is attached right after the launch: a fault prints the faulting thread's stack, the registers and every
thread's stack into lldb.log, then kills the game. Results: <int34-dir>/evidence/occrace/<run-name>/. The stage and its
Metal cache are removed afterwards.
"""
import json
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path[:0] = [str(HERE), str(HERE.parent / 'int33'), str(HERE.parent / 'int23')]
import probe  # noqa: E402
import identity  # noqa: E402
import seed  # noqa: E402  (int33's: clone + user data; uses probe.test_identifier, patched by identity)

SEGMENT = 250   # frames per walk segment


def walk_cfg(frames):
    """Alias chain: forward + turn segments of SEGMENT frames, then quit. Short alias lines only."""
    n = max(1, frames // SEGMENT)
    moves = ['+forward; +right', '-right; +left', '-left; -forward; +back', '-back; +moveleft; +right',
             '-moveleft; -right; +forward']
    lines = ['alias occ_stop "-forward; -back; -moveleft; -left; -right"']
    for i in range(n):
        # Halfway: toggle the flashlight again (impulse 100 toggles, and a save may have it on already), so one half
        # of the walk has it on whatever the save's state; a jpeg after each toggle shows which.
        extra = '; impulse 100; wait 60; jpeg' if i == n // 2 else ''
        lines.append('alias occ_s%d "%s%s; wait %d; occ_s%d"' % (i, moves[i % len(moves)], extra, SEGMENT, i + 1))
    lines.append('alias occ_s%d "occ_stop; jpeg; wait 30; echo OCCRACE_DONE; quit"' % n)
    return lines


def main():
    args = sys.argv[1:]
    launch_args = []
    if '--' in args:
        launch_args = args[args.index('--') + 1:]
        args = args[:args.index('--')]
    opts = dict(source=None, frames='6000', swap=None, save=None)
    flags = set()
    pos = []
    i = 0
    while i < len(args):
        a = args[i]
        if a in ('--hook', '--user'):
            flags.add(a)
        elif a.startswith('--') and a[2:] in opts:
            opts[a[2:]] = args[i + 1]
            i += 1
        else:
            pos.append(a)
        i += 1
    if len(pos) != 3 or len(flags) != 1:
        sys.exit(__doc__)
    root, user = Path(pos[0]).resolve(), Path(pos[1]).resolve()
    name = pos[2]
    source = Path(opts['source']).resolve() if opts['source'] else identity.source(root)
    stage, out = root / ('s-' + name), root / 'evidence/occrace' / name
    seed.clone(source, stage)
    seed.user_data(stage, user, 'saved', saves='--user' in flags)
    if opts['swap']:
        (stage / 'bin/materialsystem.dylib').unlink()
        shutil.copy2(opts['swap'], stage / 'bin/materialsystem.dylib')
    config = stage / 'bms/cfg/config.cfg'
    text = config.read_text(errors='surrogateescape')
    text = re.sub(r'^mat_queue_mode .*$', 'mat_queue_mode "2"', text, flags=re.M)
    if 'mat_queue_mode' not in text:
        text += 'mat_queue_mode "2"\n'
    config.write_text(text, errors='surrogateescape')
    cache = seed.metal_cache(stage)
    assert not cache.exists(), cache
    identifier = probe.test_identifier(stage)
    exe = (stage / 'bms_osx').read_bytes()
    assert identifier in exe and b'com.crowbarcollective.blackmesa\0' not in exe

    # BMS execs skill_manifest.cfg on every map load: the first load starts the walk (later loads do nothing).
    probe.private_copy(stage / 'bms/cfg/skill_manifest.cfg', 'occ_hook\n')
    # Nothing may run during a save's restore (stutterwalk.py: a Host_Error), so the walk starts 300 frames later.
    # engine_no_focus_sleep 0: a test window never has focus, and the engine would otherwise sleep every frame.
    lines = ['engine_no_focus_sleep 0', 'alias occ_none ""',
             'alias occ_hook "alias occ_hook occ_none; occ_start"',
             'alias occ_start "wait 300; occ_go"',
             'alias occ_go "sv_cheats 1; god; notarget; mat_queue_mode; wait 30; impulse 100; wait 60; jpeg; occ_s0"']
    if '--user' in flags:
        lines.append('mat_setvideomode 1920 1200 1 0')
    lines += walk_cfg(int(opts['frames']))
    (stage / 'bms/cfg/occrace.cfg').write_text('\n'.join(lines) + '\n')

    command = [str(probe.LAUNCH), str(stage)] + launch_args
    if '--hook' in flags:
        command += ['-mat_test_occrace', '+sv_allow_wait_command', '1', '+exec', 'occrace', '+sv_cheats', '1',
                    '+map', 'bm_c2a1a']
    else:
        saves = sorted((stage / 'bms/save').glob('*.sav'), key=lambda p: p.stat().st_mtime)
        command += ['+sv_allow_wait_command', '1', '+exec', 'occrace', '+load', opts['save'] or saves[-1].stem]
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    (out / 'command.txt').write_text(' '.join(command) + '\n')
    load0 = os.getloadavg()
    start = time.time()
    with open(out / 'stdout.log', 'wb') as stream:
        game = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT, start_new_session=True)
        time.sleep(3)
        lldb = subprocess.Popen(['lldb', '--batch', '-p', str(game.pid),
                                 '-o', 'process handle SIGPIPE SIGUSR1 SIGUSR2 -n false -p true -s false',
                                 '-o', 'continue',
                                 '-k', 'thread backtrace', '-k', 'register read', '-k', 'thread backtrace all',
                                 '-k', 'process kill'],
                                stdout=open(out / 'lldb.log', 'w'), stderr=subprocess.STDOUT, start_new_session=True)
        try:
            lldb.wait(timeout=1800)
        except subprocess.TimeoutExpired:
            lldb.kill()
            game.kill()
        try:
            code = game.wait(timeout=60)
        except subprocess.TimeoutExpired:
            game.kill()
            code = 'killed %s' % game.wait()
    seconds = round(time.time() - start)
    text = (out / 'stdout.log').read_text(errors='replace')
    log = stage / 'bms/console.log'
    if log.is_file():
        shutil.copy2(log, out / 'console.log')
        text += log.read_text(errors='replace')
    shots = sorted((stage / 'bms/screenshots').glob('*.jpg')) if (stage / 'bms/screenshots').is_dir() else []
    for shot in shots:
        shutil.copy2(shot, out / shot.name)
    debugger = (out / 'lldb.log').read_text(errors='replace')
    stop = [r for r in re.findall(r'stop reason = (.*)', debugger) if 'SIGSTOP' not in r]
    # The faulting thread's stack: the first 'thread backtrace' after the fault (lldb's -k commands).
    fault_part = debugger.split('(lldb) thread backtrace\n', 1)[-1].split('(lldb) register read', 1)[0] if stop else ''
    frames = re.findall(r'^\s*\*? ?frame #\d+: .*$', fault_part, re.M)
    result = dict(exit=code, seconds=seconds, load=[round(load0[0], 1), round(os.getloadavg()[0], 1)],
                  identifier=identifier.decode(), done='OCCRACE_DONE' in text,
                  fault=stop[:1], fault_stack=[f.strip() for f in frames[:12]],
                  exited=re.findall(r'Process \d+ exited with status = .*', debugger),
                  occrace=re.findall(r'^.*\[occrace\].*$', text, re.M)[-4:],
                  renderer=sorted(set(re.findall(r'^.*(?:Renderer: |game window: ).*$', text, re.M))),
                  backbuffer=sorted(set(re.findall(r'^.*Reset: BackBufWidth.*$|^.*IDirect3DDevice9::Create: .*$', text, re.M)))[-3:],
                  queue=re.findall(r'^.*"mat_queue_mode" = .*$', text, re.M)[-1:], screenshots=[p.name for p in shots],
                  map=sorted(set(re.findall(r'^.*(?:Loading game from|map bm_c\w+ \(load).*$', text, re.M))),
                  flashlight='impulse 100' in (stage / 'bms/cfg/occrace.cfg').read_text())
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))
    shutil.rmtree(stage)
    shutil.rmtree(cache, ignore_errors=True)


if __name__ == '__main__':
    main()
