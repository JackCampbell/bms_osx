#!/usr/bin/env python3
"""Integration 37 smoke runs (lane bms-int-37): scripted poses on a copy of the user's save, one invisible background
game per run on a private stage. Adapted from the bms-r13-blackgrass lane's grass.py.

usage: smoke37.py <lane-dir> <run-name> <route.json> [--stage NAME] [--reuse] [--keep] [--source <game dir>] [--gl]
                  [--save NAME] [--pre "<cmds>"] [--dropcvar a,b] [--idle N] [-- launch args]

A private stage <lane-dir>/stages/s-<stage> (default: the run name; bundle id com.crowbarcollective.i37******,
offline Steam stand-in, invisible window) is APFS-cloned from --source (default: int37's pristine copy) with the
read-only snapshot of the user's settings in <lane-dir>/usercfg and the saves in <lane-dir>/usersaves, and starts
with an empty private Metal cache. --reuse runs again on an existing stage with its archive and Metal cache (a second
launch); --keep leaves stage and cache for that. --dropcvar removes those cvars from the stage's config.cfg, so their
defaults apply. After the save loads: cheats, god, notarget, HUD and viewmodel off, a 1920x1200 window at the user's
8x MSAA, then the route, then `wait <idle>` and quit.

route.json: as grass.py: {"name", "pos", "ang", "settle", "shots", "cmd"} steps and {"name", "sweep": {...}} sweeps.
Results in <lane-dir>/runs/<run-name>/: NNNN-<name>.jpg, console.log, stdout.log (each line prefixed with the seconds
since launch), result.json.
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
INTEG = HERE.parent
sys.dont_write_bytecode = True
sys.path[:0] = [str(INTEG / 'int33'), str(INTEG / 'int23')]
import probe  # noqa: E402
import identity  # noqa: E402,F401  (sets BMS_STEAMSTUB=1)
probe.test_identifier = lambda stage: b'com.crowbarcollective.i37' + hashlib.sha1(
    str(stage.resolve()).encode()).hexdigest()[:6].encode()
import seed  # noqa: E402
import threading  # noqa: E402

WORK = Path('/Volumes/Expansion/mac-ports/blackmesa-work')


def expand(route):
    """-> list of (label, commands-before-frame, capture) one entry per scripted frame or wait block."""
    out = []
    for step in route:
        name = step['name']
        if 'sweep' in step:
            sw = step['sweep']
            a, b, n = sw['from'], sw['to'], sw['steps']
            pa, pb = sw.get('pos'), sw.get('pto')
            pre = step.get('cmd', '')
            if pa:
                pre += '; setpos %s %s %s' % tuple(pa)
            out.append((name + '-pre', pre + '; setang %s %s %s' % tuple(a), int(sw.get('settle', 90)), False))
            for k in range(n + 1):
                t = k / float(n)
                ang = [a[i] + (b[i] - a[i]) * t for i in range(3)]
                cmd = 'setang %.3f %.3f %.3f' % tuple(ang)
                if pa and pb:
                    cmd = 'setpos %.2f %.2f %.2f; ' % tuple(pa[i] + (pb[i] - pa[i]) * t for i in range(3)) + cmd
                out.append(('%s-%03d' % (name, k), cmd, int(sw.get('frames', 1)), bool(sw.get('shot', True))))
        else:
            move = step.get('cmd', '')
            if step.get('pos'):
                move += '; setpos %s %s %s' % tuple(step['pos'])
            if step.get('ang'):
                move += '; setang %s %s %s' % tuple(step['ang'])
            out.append((name + '-pre', move + '; getpos', int(step.get('settle', 90)), False))
            for k in range(int(step.get('shots', 1))):
                out.append(('%s-%03d' % (name, k), 'echo .', 1, True))
    return out


def main():
    args = sys.argv[1:]
    launch_args = []
    if '--' in args:
        launch_args = args[args.index('--') + 1:]
        args = args[:args.index('--')]
    opts = dict(source=str(WORK / 'int37/pristine/game'), save='bms-080', queue=None, pre='', stage=None, dropcvar='', idle='30')
    flags, pos = set(), []
    i = 0
    while i < len(args):
        a = args[i]
        if a in ('--gl', '--keep', '--reuse'):
            flags.add(a)
        elif a.startswith('--') and a[2:] in opts:
            opts[a[2:]] = args[i + 1]
            i += 1
        else:
            pos.append(a)
        i += 1
    if len(pos) != 3:
        sys.exit(__doc__)
    lane, name = Path(pos[0]).resolve(), pos[1]
    route = json.loads(Path(pos[2]).read_text())
    stage, out = lane / 'stages' / ('s-' + (opts['stage'] or name)), lane / 'runs' / name
    (lane / 'stages').mkdir(exist_ok=True)
    cache = seed.metal_cache(stage)
    if '--reuse' in flags:
        assert stage.is_dir(), stage
        for p in (stage / 'bms/screenshots', stage / 'bms/console.log'):
            if p.is_dir():
                shutil.rmtree(p)
            elif p.exists():
                p.unlink()
    else:
        if stage.exists():
            shutil.rmtree(stage)
        seed.clone(Path(opts['source']), stage)
        # Runtime files a play of the source folder may have left are replaced by the lane's snapshot.
        for junk in ('screenshots', 'save', 'console.log'):
            p = stage / 'bms' / junk
            if p.is_dir():
                shutil.rmtree(p)
            elif p.exists():
                p.unlink()
        seed.user_data(stage, lane / 'usercfg', None if '--gl' in flags else 'saved')
        (stage / 'bms/save').mkdir(exist_ok=True)
        for f in (lane / 'usersaves').glob('*.sav'):
            shutil.copy2(f, stage / 'bms/save' / f.name)
        shutil.rmtree(cache, ignore_errors=True)
    if '--gl' in flags:
        (stage / 'bms/cfg/renderer_mac.cfg').unlink(missing_ok=True)
    config = stage / 'bms/cfg/config.cfg'
    text = config.read_text(errors='surrogateescape')
    for cvar in filter(None, opts['dropcvar'].split(',')):
        text = re.sub(r'^%s .*\n' % re.escape(cvar), '', text, flags=re.M)
    config.write_text(text, errors='surrogateescape')
    identifier = probe.test_identifier(stage)
    exe = (stage / 'bms_osx').read_bytes()
    assert identifier in exe and b'com.crowbarcollective.blackmesa\0' not in exe
    assert 'cl_cloud_settings' not in text

    probe.private_copy(stage / 'bms/cfg/skill_manifest.cfg', 'oc_hook\n')
    lines = ['engine_no_focus_sleep 0', 'alias oc_none ""', 'alias oc_hook "alias oc_hook oc_none; oc_start"',
             'alias oc_start "wait 300; oc_go"',
             'alias oc_go "sv_cheats 1; jpeg_quality 98; god; notarget; cl_drawhud 0; r_drawviewmodel 0; '
             'mat_setvideomode 1920 1200 1 0; wait 120; mat_queue_mode; mat_antialias; mat_alphacoverage; '
             'r_occlusion_tracker_enabled; mtl_prebuild_siblings; mtl_occlusion_commit; '
             'getpos; %s; wait 60; oc_s0"' % (opts['pre'] or 'echo pre')]
    steps = expand(route)
    shot_labels = []
    for n, (label, cmd, wait, capture) in enumerate(steps):
        body = '%s; wait %d; ' % (cmd, wait)
        if capture:
            body += 'jpeg; wait 15; '
            shot_labels.append(label)
        lines.append('alias oc_s%d "oc_t%d"' % (n, n))
        lines.append('alias oc_t%d "%soc_s%d"' % (n, body, n + 1))
    lines.append('alias oc_s%d "echo SMOKE_IDLE; wait %s; echo SMOKE_DONE; quit"' % (len(steps), opts['idle']))
    (stage / 'bms/cfg/smoke37.cfg').write_text('\n'.join(lines) + '\n')

    command = [str(probe.LAUNCH), str(stage)] + launch_args
    if '--gl' in flags:
        command += ['-gl']
    command += ['+sv_allow_wait_command', '1', '+exec', 'smoke37', '+load', opts['save']]
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    (out / 'command.txt').write_text(' '.join(command) + '\n')
    (out / 'route.json').write_text(json.dumps(route, indent=1))
    load0 = os.getloadavg()
    start = time.time()
    with open(out / 'stdout.log', 'wb') as stream:
        game = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, start_new_session=True)

        def pump():         # each line with the seconds since launch (first-launch timings)
            for line in game.stdout:
                stream.write(b'+%.3f ' % (time.time() - start) + line)
            stream.flush()
        reader = threading.Thread(target=pump)
        reader.start()
        try:
            code = game.wait(timeout=int(os.environ.get('SMOKE_TIMEOUT', '1200')))
        except subprocess.TimeoutExpired:
            game.kill()
            code = 'killed %s' % game.wait()
        reader.join()
    seconds = round(time.time() - start)
    log = stage / 'bms/console.log'
    text = log.read_text(errors='replace') if log.is_file() else ''
    if log.is_file():
        shutil.copy2(log, out / 'console.log')
    shots = sorted((stage / 'bms/screenshots').glob('*.jpg')) if (stage / 'bms/screenshots').is_dir() else []
    for k, shot in enumerate(shots):
        label = shot_labels[k] if k < len(shot_labels) else 'extra'
        shutil.move(str(shot), str(out / ('%04d-%s.jpg' % (k, label))))
    result = dict(exit=code, seconds=seconds, load=[round(load0[0], 1), round(os.getloadavg()[0], 1)],
                  identifier=identifier.decode(), done='SMOKE_DONE' in text, shots=len(shots),
                  expected=len(shot_labels),
                  renderer=sorted(set(re.findall(r'^.*(?:Renderer: |game window: |\[tometal\] device).*$', text, re.M)))[:4],
                  cvars=re.findall(r'^"(?:mat_queue_mode|mat_antialias|mat_alphacoverage|r_occlusion_tracker_enabled|mtl_prebuild_siblings|mtl_occlusion_commit)" = .*$', text, re.M),
                  getpos=re.findall(r'^setpos .*$', text, re.M)[:6])
    for trace in stage.glob('occtrace*.txt'):
        shutil.move(str(trace), str(out / trace.name))
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))
    if '--keep' not in flags:
        shutil.rmtree(stage)
        shutil.rmtree(cache, ignore_errors=True)


if __name__ == '__main__':
    main()
