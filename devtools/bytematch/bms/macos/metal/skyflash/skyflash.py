#!/usr/bin/env python3
"""Lane bms-r12-skyflash: fast scripted yaw turns from a copy of the user's save, one background game.

usage: skyflash.py <lane-dir> <run-name> <script.json> [--source <game dir>] [--save <name>] [--queue N] [--gl]
                   [--warm] [--keep] [--pre "<cmds>"] [-- launch args]

A private stage <lane-dir>/stages/s-<run-name> (bundle id com.crowbarcollective.sf*******, offline Steam stand-in)
is cloned from --source (default <lane-dir>/stages/base35/game) and gets the user's int35 settings (windowed), shader
list and renderer choice (read only) plus the save copies in <lane-dir>/usersaves. --gl: no renderer choice (OpenGL).
--warm: the stage also gets a copy of the user's game-folder Metal caches (mtlpipelines*, mtlshadercache), read only.

script.json is a list of steps, run in order after the save loads (cheats, god, notarget, HUD and viewmodel off,
a 1920x1200 window at the user's 8x MSAA):
  {"pose": "name", "pos": [x, y, z], "ang": [p, y, r], "settle": 90, "shot": true}   setpos/setang, wait, jpeg
  {"turn": "name", "pitch": p, "from": yaw, "step": deg, "n": frames, "record": true, "ref": 8}
      one setang per frame from yaw `from` in `step` degree steps for n frames. Metal: the frames are recorded as played
      (-mtl_test_record, 480x300 PPMs); GL: a jpeg every frame. ref > 0 then repeats the same angles slowly (`ref`
      frames per angle) and records those too, as references.
  {"cmd": "console commands"}
Results in <lane-dir>/runs/<run-name>/: jpegs, rec/ (PPMs), console.log, stdout.log (GL_SKIPPED lines), result.json.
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
sys.path[:0] = [str(INTEG / 'int34'), str(INTEG / 'int33'), str(INTEG / 'int23')]
import probe  # noqa: E402
import identity  # noqa: E402,F401  (BMS_STEAMSTUB=1)
probe.test_identifier = lambda stage: b'com.crowbarcollective.sf' + hashlib.sha1(
    str(stage.resolve()).encode()).hexdigest()[:7].encode()
import seed  # noqa: E402

USER = Path('/Volumes/Expansion/mac-ports/blackmesa-work/int35/mac-game/game/bms')   # read only


def build_cfg(steps, gl, pre):
    lines = ['engine_no_focus_sleep 0', 'alias sf_none ""', 'alias sf_hook "alias sf_hook sf_none; sf_start"',
             'alias sf_start "wait 300; sf_go"',
             'alias sf_go "sv_cheats 1; god; notarget; cl_drawhud 0; r_drawviewmodel 0; '
             'mat_setvideomode 1920 1200 1 0; wait 120; sf_info"',
             'alias sf_info "mat_queue_mode; mat_antialias; r_occlusion_tracker_enabled; getpos; %s; wait 60; sf_s0"'
             % (pre or 'echo pre')]
    k = 0          # alias counter

    def chain(name, body):
        lines.append('alias %s "%s"' % (name, body))

    for n, s in enumerate(steps):
        nxt = 'sf_s%d' % (n + 1)
        if 'pose' in s:
            move = ''
            if s.get('pos'):
                move += 'setpos %s %s %s; ' % tuple(s['pos'])
            if s.get('ang'):
                move += 'setang %s %s %s; ' % tuple(s['ang'])
            shot = 'jpeg; wait 10; ' if s.get('shot', True) else ''
            chain('sf_s%d' % n, 'echo SF_POSE %s; %swait %d; getpos; %s%s' % (s['pose'], move, s.get('settle', 90), shot, nxt))
        elif 'cmd' in s:
            chain('sf_s%d' % n, '%s; wait %d; %s' % (s['cmd'], s.get('settle', 5), nxt))
        elif 'turn' in s:
            pitch, y0, step, count = s.get('pitch', 0), s['from'], s['step'], s['n']
            ref = s.get('ref', 0)
            angs = [round((y0 + step * i) % 360, 3) for i in range(count)]
            nrec = count + 4 + (len(angs) * ref + 4 if ref else 0)
            start = 'sf_t%d_0' % n
            rec = '' if gl else 'mtl_test_record %d; ' % nrec
            chain('sf_s%d' % n, 'echo SF_TURN %s fast; setang %s %s 0; wait 30; %s%s' % (s['turn'], pitch, angs[0], rec, start))
            for i, a in enumerate(angs):
                cap = 'jpeg; ' if gl and s.get('record', True) else ''
                after = 'sf_t%d_%d' % (n, i + 1) if i + 1 < len(angs) else ('sf_r%d_0' % n if ref else nxt)
                chain('sf_t%d_%d' % (n, i), 'setang %s %s 0; %swait 1; %s' % (pitch, a, cap, after))
            if ref:
                for i, a in enumerate(angs):
                    cap = 'jpeg; ' if gl else ''
                    after = 'sf_r%d_%d' % (n, i + 1) if i + 1 < len(angs) else nxt
                    chain('sf_r%d_%d' % (n, i), 'setang %s %s 0; wait %d; %swait 1; %s' % (pitch, a, ref - 1, cap, after))
        k += 1
    chain('sf_s%d' % len(steps), 'wait 30; echo SKYFLASH_DONE; quit')
    return '\n'.join(lines) + '\n'


def main():
    args = sys.argv[1:]
    launch_args = []
    if '--' in args:
        launch_args = args[args.index('--') + 1:]
        args = args[:args.index('--')]
    opts = dict(source=None, save='bms-055', queue=None, pre='')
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
    lane, name, steps = Path(pos[0]).resolve(), pos[1], json.loads(Path(pos[2]).read_text())
    gl = '--gl' in flags
    source = Path(opts['source']).resolve() if opts['source'] else lane / 'stages/base35/game'
    stage, out = lane / 'stages' / ('s-' + name), lane / 'runs' / name
    if stage.exists():
        shutil.rmtree(stage)
    seed.clone(source, stage)
    seed.user_data(stage, USER, None if gl else 'saved')
    if gl:
        (stage / 'bms/cfg/renderer_mac.cfg').unlink(missing_ok=True)
    (stage / 'bms/save').mkdir(exist_ok=True)
    for f in (lane / 'usersaves').glob('*.sav'):
        shutil.copy2(f, stage / 'bms/save' / f.name)
    if '--warm' in flags:
        snap = lane / 'usersnap'
        for f in snap.iterdir():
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

    probe.private_copy(stage / 'bms/cfg/skill_manifest.cfg', 'sf_hook\n')
    (stage / 'bms/cfg/skyflash.cfg').write_text(build_cfg(steps, gl, opts['pre']))

    shutil.rmtree(out, ignore_errors=True)
    (out / 'rec').mkdir(parents=True)
    command = [str(probe.LAUNCH), str(stage)] + launch_args
    if gl:
        command += ['-gl']
    else:
        command += ['-gl_trace_frames', '-mtl_test_record', str(out / 'rec')]
    command += ['+sv_allow_wait_command', '1', '+exec', 'skyflash', '+load', opts['save']]
    (out / 'command.txt').write_text(' '.join(command) + '\n')
    (out / 'script.json').write_text(json.dumps(steps, indent=1))
    load0 = os.getloadavg()
    start = time.time()
    with open(out / 'stdout.log', 'wb') as stream:
        game = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT, start_new_session=True)
        try:
            code = game.wait(timeout=int(os.environ.get('SF_TIMEOUT', '900')))
        except subprocess.TimeoutExpired:
            game.kill()
            code = 'killed %s' % game.wait()
    seconds = round(time.time() - start)
    log = stage / 'bms/console.log'
    text = log.read_text(errors='replace') if log.is_file() else ''
    if log.is_file():
        shutil.copy2(log, out / 'console.log')
    shots = sorted((stage / 'bms/screenshots').glob('*.jpg')) if (stage / 'bms/screenshots').is_dir() else []
    (out / 'shots').mkdir()
    for k, shot in enumerate(shots):
        shutil.copy2(shot, out / 'shots' / ('%04d.jpg' % k))
    stdout = (out / 'stdout.log').read_text(errors='replace')
    result = dict(exit=code, seconds=seconds, load=[round(load0[0], 1), round(os.getloadavg()[0], 1)],
                  identifier=identifier.decode(), done='SKYFLASH_DONE' in text, shots=len(shots),
                  recorded=len(list((out / 'rec').glob('*.ppm'))),
                  skipped_frames=len(re.findall(r'^GL_SKIPPED ', stdout, re.M)),
                  cvars=re.findall(r'^"(?:mat_queue_mode|mat_antialias|r_occlusion_tracker_enabled)" = .*$', text, re.M),
                  getpos=re.findall(r'^setpos .*$', text, re.M)[:6])
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))
    if '--keep' not in flags:
        shutil.rmtree(stage)
    shutil.rmtree(cache, ignore_errors=True)


if __name__ == '__main__':
    main()
