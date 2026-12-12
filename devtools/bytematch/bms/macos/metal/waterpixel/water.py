#!/usr/bin/env python3
"""Lane bms-r13-waterpixel: scripted camera poses on a copy of the user's save, one background game per run
(adapted from the bms-r13-occlusion lane's occl.py).

usage: grass.py <lane-dir> <run-name> <route.json> [--source <game dir>] [--gl] [--queue N] [--save NAME]
               [--pre "<cmds>"] [--build <darwin-arm64 dir>] [--libs a,b] [--custom <dir>] [--keep] [-- launch args]

A private stage <lane-dir>/stages/s-<run-name> (bundle id com.crowbarcollective.bg*******, offline Steam stand-in,
invisible window) is APFS-cloned from --source (default: int42/mac-game/game) and gets the read-only snapshot of
the user's settings in <lane-dir>/usercfg (ScreenWindowed forced to 1; renderer_mac.cfg only without --gl) and the
saves in <lane-dir>/usersaves. After the save loads: cheats, god, notarget, HUD and viewmodel off, a 1920x1200
window at the user's 8x MSAA, then the route; then quit.

route.json: list of steps, each one of
  {"name": "...", "pos": [x,y,z], "ang": [p,y,r], "settle": 90, "shots": 1, "cmd": "..."}
      move (pos/ang optional), wait <settle> frames, then <shots> consecutive frames each captured with jpeg;
  {"name": "...", "sweep": {"from": [p,y,r], "to": [p,y,r], "steps": N, "pos": [x,y,z] (optional),
                            "shot": true, "frames": 1}, "cmd": "..."}
      sets the angle once per <frames> frames, interpolated from..to over N steps, capturing each step if shot.
Results in <lane-dir>/runs/<run-name>/: NNNN-<name>.jpg, console.log, result.json, and any occtrace*.txt the route
wrote into the stage root (r_occlusion_tracker_trace_dump occtrace.txt, client built from this branch).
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
INTEG = HERE.parents[2] / 'integration'
sys.dont_write_bytecode = True
sys.path[:0] = [str(INTEG / 'int33'), str(INTEG / 'int23')]
import probe  # noqa: E402
import identity  # noqa: E402,F401  (sets BMS_STEAMSTUB=1)
probe.test_identifier = lambda stage: b'com.crowbarcollective.bg' + hashlib.sha1(
    str(stage.resolve()).encode()).hexdigest()[:7].encode()
import seed  # noqa: E402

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
    opts = dict(source=str(WORK / 'int42/mac-game/game'), save='bms-107', libs='bms/bin/client.dylib,bin/libtometal.dylib', queue=None, pre='', build=None, custom=None, cfg='')
    flags, pos = set(), []
    i = 0
    while i < len(args):
        a = args[i]
        if a in ('--gl', '--keep'):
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
    stage, out = lane / 'stages' / ('s-' + name), lane / 'runs' / name
    (lane / 'stages').mkdir(exist_ok=True)
    if stage.exists():
        shutil.rmtree(stage)
    seed.clone(Path(opts['source']), stage)
    # Runtime files the user's play may have left in the cloned folder are replaced by the lane's snapshot.
    for junk in ('screenshots', 'save', 'console.log'):
        p = stage / 'bms' / junk
        if p.is_dir():
            shutil.rmtree(p)
        elif p.exists():
            p.unlink()
    # --build <dir>: this lane's client and tometal (ad-hoc signed like the staged ones) replace the staged copies.
    if opts['build']:
        for rel in opts['libs'].split(','):
            dst = stage / rel
            dst.unlink()
            shutil.copyfile(Path(opts['build']) / 'game' / rel, dst)
            os.chmod(dst, 0o755)
            subprocess.run(['codesign', '--force', '--sign', '-', str(dst)], check=True, capture_output=True)
    # --custom <dir>: loose content overrides, copied to bms/custom/lane (searched before the VPKs).
    if opts['custom']:
        shutil.copytree(opts['custom'], stage / 'bms/custom/lane')
    seed.user_data(stage, lane / 'usercfg', None if '--gl' in flags else 'saved')
    (stage / 'bms/save').mkdir(exist_ok=True)
    for f in (lane / 'usersaves').iterdir():
        shutil.copy2(f, stage / 'bms/save' / f.name)
    config = stage / 'bms/cfg/config.cfg'
    text = config.read_text(errors='surrogateescape')
    if opts['queue'] is not None:
        text = re.sub(r'^mat_queue_mode .*$', 'mat_queue_mode "%s"' % opts['queue'], text, flags=re.M)
    # --cfg "a; b": extra lines for config.cfg (settings that only apply at startup, e.g. mat_hdr_level).
    if opts['cfg']:
        text += '\n' + opts['cfg'].replace(';', '\n') + '\n'
    config.write_text(text, errors='surrogateescape')
    cache = seed.metal_cache(stage)
    shutil.rmtree(cache, ignore_errors=True)
    identifier = probe.test_identifier(stage)
    exe = (stage / 'bms_osx').read_bytes()
    assert identifier in exe and b'com.crowbarcollective.blackmesa\0' not in exe

    probe.private_copy(stage / 'bms/cfg/skill_manifest.cfg', 'oc_hook\n')
    lines = ['engine_no_focus_sleep 0', 'alias oc_none ""', 'alias oc_hook "alias oc_hook oc_none; oc_start"',
             'alias oc_start "wait 300; oc_go"',
             'alias oc_go "sv_cheats 1; jpeg_quality 98; god; notarget; cl_drawhud 0; r_drawviewmodel 0; '
             'mat_setvideomode 1920 1200 1 0; wait 120; mat_queue_mode; mat_antialias; mat_alphacoverage; '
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
    lines.append('alias oc_s%d "wait 30; echo WATER_DONE; quit"' % len(steps))
    (stage / 'bms/cfg/grass.cfg').write_text('\n'.join(lines) + '\n')

    command = [str(probe.LAUNCH), str(stage)] + launch_args
    if '--gl' in flags:
        command += ['-gl']
    command += ['+sv_allow_wait_command', '1', '+exec', 'grass', '+load', opts['save']]
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    (out / 'command.txt').write_text(' '.join(command) + '\n')
    (out / 'route.json').write_text(json.dumps(route, indent=1))
    load0 = os.getloadavg()
    start = time.time()
    with open(out / 'stdout.log', 'wb') as stream:
        game = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT, start_new_session=True)
        try:
            code = game.wait(timeout=int(os.environ.get('WATER_TIMEOUT', '1200')))
        except subprocess.TimeoutExpired:
            game.kill()
            code = 'killed %s' % game.wait()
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
                  identifier=identifier.decode(), done='WATER_DONE' in text, shots=len(shots),
                  expected=len(shot_labels),
                  renderer=sorted(set(re.findall(r'^.*(?:Renderer: |game window: |\[tometal\] device).*$', text, re.M)))[:4],
                  cvars=re.findall(r'^"(?:mat_queue_mode|mat_antialias|mat_alphacoverage)" = .*$', text, re.M),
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
