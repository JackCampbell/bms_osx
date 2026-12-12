#!/usr/bin/env python3
"""Lane bms-r12-proppop: fixed camera poses on bm_c2a1b from a copy of the user's save, one background game.

usage: proppop.py <lane-dir> <run-name> <poses.json> [--source <game dir>] [--save <name>] [--queue N] [--gl]
                  [--settle N] [--pre "<cmds>"] [--warm] [--keep] [-- launch args]
A private stage <lane-dir>/stages/s-<run-name> (bundle id com.crowbarcollective.pp*****, offline Steam stand-in) is
cloned from --source (default <lane-dir>/stages/base-i34) and gets the user's settings (ScreenWindowed 1), shader list
and renderer choice from int34 (read only), plus the save copies in <lane-dir>/usersaves. --gl leaves no renderer
choice (OpenGL). --warm copies the snapshot of the user's Metal pipeline cache (<lane-dir>/usersnap) into the stage.
After the save loads: cheats, god, notarget, noclip, HUD and viewmodel off, a 1920x1200 window at the user's 8x MSAA,
then for each pose: setpos/setang, <settle> frames (default 90), jpeg, the pose's own commands, and so on; then quit.
poses.json: [{"name": "...", "pos": [x, y, z], "ang": [p, y, r], "cmd": "optional console commands before the pose"}].
Results in <lane-dir>/runs/<run-name>/: <pose>.jpg, console.log, result.json.
"""
import hashlib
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
sys.path[:0] = [str(HERE.parent / 'int34'), str(HERE.parent / 'int33'), str(HERE.parent / 'int23')]
import probe  # noqa: E402
import identity  # noqa: E402,F401
probe.test_identifier = lambda stage: b'com.crowbarcollective.pp' + hashlib.sha1(
    str(stage.resolve()).encode()).hexdigest()[:7].encode()
import seed  # noqa: E402

USER = Path('/Volumes/Expansion/mac-ports/blackmesa-work/int34/mac-game/game/bms')   # read only


def main():
    args = sys.argv[1:]
    launch_args = []
    if '--' in args:
        launch_args = args[args.index('--') + 1:]
        args = args[:args.index('--')]
    opts = dict(source=None, save='bms-023', queue=None, settle='90', pre='')
    flags, pos = set(), []
    i = 0
    while i < len(args):
        a = args[i]
        if a in ('--gl', '--warm', '--keep'):
            flags.add(a)
        elif a.startswith('--') and a[2:] in opts:
            opts[a[2:]] = args[i + 1]
            i += 1
        else:
            pos.append(a)
        i += 1
    if len(pos) != 3:
        sys.exit(__doc__)
    lane, name, poses = Path(pos[0]).resolve(), pos[1], json.loads(Path(pos[2]).read_text())
    source = Path(opts['source']).resolve() if opts['source'] else lane / 'stages/base-i34'
    stage, out = lane / 'stages' / ('s-' + name), lane / 'runs' / name
    if stage.exists():
        shutil.rmtree(stage)
    seed.clone(source, stage)
    seed.user_data(stage, USER, None if '--gl' in flags else 'saved')
    if '--gl' in flags:
        (stage / 'bms/cfg/renderer_mac.cfg').unlink(missing_ok=True)
    (stage / 'bms/save').mkdir(exist_ok=True)
    for f in (lane / 'usersaves').glob('*.sav'):
        shutil.copy2(f, stage / 'bms/save' / f.name)
    if '--warm' in flags:
        for f in (lane / 'usersnap').iterdir():
            dst = stage / 'bms' / f.name
            if f.is_dir():
                subprocess.run(['cp', '-c', '-R', str(f), str(dst)], check=True)
            else:
                shutil.copy2(f, dst)
    config = stage / 'bms/cfg/config.cfg'
    text = config.read_text(errors='surrogateescape')
    if opts['queue'] is not None:
        text = re.sub(r'^mat_queue_mode .*$', 'mat_queue_mode "%s"' % opts['queue'], text, flags=re.M)
        if 'mat_queue_mode' not in text:
            text += 'mat_queue_mode "%s"\n' % opts['queue']
    config.write_text(text, errors='surrogateescape')
    cache = seed.metal_cache(stage)
    shutil.rmtree(cache, ignore_errors=True)
    identifier = probe.test_identifier(stage)
    exe = (stage / 'bms_osx').read_bytes()
    assert identifier in exe and b'com.crowbarcollective.blackmesa\0' not in exe

    probe.private_copy(stage / 'bms/cfg/skill_manifest.cfg', 'pp_hook\n')
    settle = int(opts['settle'])
    lines = ['engine_no_focus_sleep 0', 'alias pp_none ""', 'alias pp_hook "alias pp_hook pp_none; pp_start"',
             'alias pp_start "wait 300; pp_go"',
             'alias pp_go "sv_cheats 1; god; notarget; noclip; cl_drawhud 0; r_drawviewmodel 0; '
             'mat_setvideomode 1920 1200 1 0; wait 120; mat_queue_mode; mat_antialias; r_occlusion_tracker_enabled; '
             'getpos; %s; wait 60; pp_p0"' % (opts['pre'] or 'echo pre')]
    for n, p in enumerate(poses):
        cmd = p.get('cmd', '')
        # "pos"/"ang" null: keep the camera where it is (the save's own view, or the last pose).
        move = ''
        if p.get('pos'):
            move += 'setpos %s %s %s; ' % tuple(p['pos'])
        if p.get('ang'):
            move += 'setang %s %s %s; ' % tuple(p['ang'])
        # jpeg captures at the end of a later frame: wait before the next pose moves the camera.
        body = '%s%secho PP_POSE %s; %swait %d; getpos; jpeg; wait 10; pp_p%d' % (
            cmd, '; ' if cmd else '', p['name'], move, p.get('settle', settle), n + 1)
        # Keep each alias body short: split the pose into two aliases.
        lines.append('alias pp_p%d "pp_q%d"' % (n, n))
        lines.append('alias pp_q%d "%s"' % (n, body))
    lines.append('alias pp_p%d "wait 30; echo PROPPOP_DONE; quit"' % len(poses))
    (stage / 'bms/cfg/proppop.cfg').write_text('\n'.join(lines) + '\n')

    command = [str(probe.LAUNCH), str(stage)] + launch_args
    if '--gl' in flags:
        command += ['-gl']
    command += ['+sv_allow_wait_command', '1', '+exec', 'proppop', '+load', opts['save']]
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    (out / 'command.txt').write_text(' '.join(command) + '\n')
    (out / 'poses.json').write_text(json.dumps(poses, indent=1))
    load0 = os.getloadavg()
    start = time.time()
    with open(out / 'stdout.log', 'wb') as stream:
        game = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT, start_new_session=True)
        try:
            code = game.wait(timeout=int(os.environ.get('PP_TIMEOUT', '900')))
        except subprocess.TimeoutExpired:
            game.kill()
            code = 'killed %s' % game.wait()
    seconds = round(time.time() - start)
    log = stage / 'bms/console.log'
    text = log.read_text(errors='replace') if log.is_file() else ''
    if log.is_file():
        shutil.copy2(log, out / 'console.log')
    shots = sorted((stage / 'bms/screenshots').glob('*.jpg')) if (stage / 'bms/screenshots').is_dir() else []
    names = [p['name'] for p in poses]
    for k, shot in enumerate(shots):
        label = names[k] if k < len(names) else 'extra%d' % k
        shutil.copy2(shot, out / ('%02d-%s.jpg' % (k, label)))
    result = dict(exit=code, seconds=seconds, load=[round(load0[0], 1), round(os.getloadavg()[0], 1)],
                  identifier=identifier.decode(), done='PROPPOP_DONE' in text, shots=len(shots), poses=len(poses),
                  renderer=sorted(set(re.findall(r'^.*(?:Renderer: |game window: ).*$', text, re.M))),
                  cvars=re.findall(r'^"(?:mat_queue_mode|mat_antialias|r_occlusion_tracker_enabled)" = .*$', text, re.M),
                  getpos=re.findall(r'^setpos .*$', text, re.M)[:3])
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))
    if '--keep' not in flags:
        shutil.rmtree(stage)
        shutil.rmtree(cache, ignore_errors=True)


if __name__ == '__main__':
    main()
