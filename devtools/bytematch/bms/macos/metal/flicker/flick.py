#!/usr/bin/env python3
"""Lane bms-r12-flicker: one background run of the user's save with the flashlight on, turning, with as-played jpegs.

usage: flick.py mkstage <name> <3-char id> <libtometal.dylib>
       flick.py run <stage> <run name> [--msaa N] [--fxaa 0|1] [--hidpi 0|1] [--vsync 0|1] [--fence 0|1]
                    [--size WxH] [--shots N] [--every N] [--turns N] [--flashlight 0|1] [--save NAME] [-- extra args]

Stages are APFS clones of <lane>/base (int30's game, int31's libtometal, the user's cfgs and saves; no tometal
caches), with a private bundle id (checked) and that id's Metal cache removed. Games only through nofocus/launch.sh,
with the offline Steam stand-in. Results: <lane>/ev/<run name>/.
"""
import json
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

LANE = Path('/Volumes/Expansion/mac-ports/blackmesa-work/bms-r12-flicker')
LAUNCH = '/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/launch.sh'
PRIVID = '/Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-r12-flicker/devtools/bytematch/bms/macos/metal/required/privid.sh'


def sh(*cmd, **kw):
    return subprocess.run(cmd, check=True, text=True, capture_output=True, **kw).stdout


def cache_dir(ident):
    return Path(sh('getconf', 'DARWIN_USER_CACHE_DIR').strip()) / ('com.crowbarcollective.bmsmtl' + ident)


def mkstage(name, ident, lib):
    stage = LANE / name
    if subprocess.run(['pgrep', '-f', str(stage) + '/bms_osx'], capture_output=True).returncode == 0:
        sys.exit('a game of %s is running' % stage)
    shutil.rmtree(stage, ignore_errors=True)
    subprocess.run(['cp', '-c', '-R', str(LANE / 'base'), str(stage)], check=True)
    (stage / 'bin/libtometal.dylib').unlink()
    shutil.copy2(lib, stage / 'bin/libtometal.dylib')
    subprocess.run(['codesign', '--force', '--sign', '-', str(stage / 'bin/libtometal.dylib')], capture_output=True)
    sh('bash', PRIVID, str(stage), ident)
    plist = sh('otool', '-s', '__TEXT', '__info_plist', '-v', str(stage / 'bms_osx'))
    if 'com.crowbarcollective.bmsmtl' + ident not in plist or 'com.crowbarcollective.blackmesa' in plist:
        sys.exit('bundle id not private')
    shutil.rmtree(cache_dir(ident), ignore_errors=True)
    (stage / '.flk-id').write_text(ident)
    print('stage', stage, 'id', 'com.crowbarcollective.bmsmtl' + ident, 'libtometal',
          sh('shasum', str(stage / 'bin/libtometal.dylib'))[:12])


def set_kv(path, key, value, quoted_kv):
    """Set `"key" "value"` (videoconfig) or `key "value"` (config.cfg) in a cfg copy."""
    text = path.read_text(errors='replace')
    if quoted_kv:
        pat = re.compile(r'^(\s*)"%s"(\s+)"[^"]*"' % re.escape(key), re.M)
        new = r'\1"%s"\2"%s"' % (key, value)
    else:
        pat = re.compile(r'^%s "[^"]*"' % re.escape(key), re.M)
        new = '%s "%s"' % (key, value)
    if not pat.search(text):
        text = text.rstrip('}\n') + ('\n\t"%s"\t\t"%s"\n}\n' % (key, value) if quoted_kv else '\n%s "%s"\n' % (key, value))
    else:
        text = pat.sub(new, text)
    path.write_text(text)


def hook(stage, line):
    path = stage / 'bms/cfg/skill_manifest.cfg'
    text = path.read_text(errors='replace')
    if path.is_symlink():
        path.unlink()
    text = '\n'.join(l for l in text.splitlines() if 'flk_' not in l)
    path.write_text(text.rstrip('\n') + '\n' + (line + '\n' if line else ''))


def chain(prefix, steps, limit=360):
    chunks, cur = [], []
    for s in steps:
        if cur and len('; '.join(cur + [s])) > limit:
            chunks.append(cur)
            cur = []
        cur.append(s)
    chunks.append(cur)
    return ['alias %s%d "%s"' % (prefix, k, '; '.join(c + (['%s%d' % (prefix, k + 1)] if k + 1 < len(chunks) else [])))
            for k, c in enumerate(chunks)]


def run(stage, name, opts, extra):
    stage = (LANE / stage).resolve()
    bms = stage / 'bms'
    vc, cc = bms / 'cfg/videoconfig_mac.cfg', bms / 'cfg/config.cfg'
    for p in (vc, cc):			# restore the user's settings, then apply this run's
        shutil.copy2(LANE / 'user-settings' / p.name, p)
    msaa = str(opts['msaa'])
    set_kv(vc, 'ScreenMSAA', msaa, True)
    set_kv(vc, 'mat_antialias', msaa, True)
    set_kv(vc, 'mat_hidpi', str(opts['hidpi']), True)
    set_kv(vc, 'mat_vsync', str(opts['vsync']), True)
    set_kv(cc, 'mat_antialias', msaa, False)
    set_kv(cc, 'mat_fxaa_enabled', str(opts['fxaa']), False)
    set_kv(cc, 'mat_hidpi', str(opts['hidpi']), False)
    for f in bms.glob('screenshots/*'):
        f.unlink()
    wide, tall = opts['size'].split('x')
    steps = ['gameui_hide', 'sv_cheats 1', 'god', 'notarget', 'cl_yawspeed %d' % opts['yawspeed']]
    steps += ['ent_fire player_speedmod ModifySpeed 1', 'wait 20', 'give weapon_mp5', 'wait 60']
    if opts['flashlight']:
        steps += ['impulse 100']
    if opts['flfix']:
        steps += ['gb_flashlight_angles_override 1', 'gb_flashlight_angles "0.2 -1 0.35"']
    steps += ['wait %d' % opts['prewait'], 'echo FLK_WALK_START', 'mtl_stats 1']
    if opts['hf']:
        steps += ['host_framerate %g' % (opts['hf'] / 1000.0)]
    if opts['record']:
        steps += ['mtl_test_record %d' % opts['record']]
    # Turn left and right; a jpeg every `every` frames while turning.
    shots = 0
    for t in range(opts['turns']):
        steps += ['+left' if t % 2 == 0 else '+right']
        for _ in range(opts['shots_per_turn']):
            steps += ['wait %d' % opts['every']] + ([] if opts['record'] else ['jpeg'])
            shots += 1
        steps += ['-left', '-right']
        if opts['forward'] and t % 3 == 2:
            steps += ['+forward', 'wait 60', '-forward']
    steps += ['wait 60', 'echo FLK_WALK_END', 'mtl_stats 0', 'host_framerate 0', 'wait 120', 'quit']
    cfg = (['mat_queue_mode %d' % opts['queue']] if opts['queue'] >= -1 else []) + (['gb_flashlight_shadow_enabled 0'] if opts['noshadow'] else []) + ['con_timestamp 1', 'engine_no_focus_sleep 0', 'mat_vsync %d' % opts['vsync'], 'mtl_fence %d' % opts['fence'],
           'jpeg_quality 95', 'mat_setvideomode %s %s 1 0' % (wide, tall)]
    cfg += chain('flk_', steps)
    # Once, 300 frames after the first map-load hook: nothing may run during the save's restore.
    if opts.get('startshots'):
        cfg += chain('flk_s', ['wait 2', 'jpeg'] * opts['startshots'] + ['wait 600', 'quit'])
        cfg += ['alias flk_kick "alias flk_kick; flk_s0"']
    else:
        cfg += ['alias flk_kick "alias flk_kick; wait 300; flk_0"']
    (bms / 'cfg/flk.cfg').write_text('\n'.join(cfg) + '\n')
    hook(stage, 'flk_kick')
    out = LANE / 'ev' / name
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    (bms / 'console.log').unlink(missing_ok=True)
    cmd = [LAUNCH, str(stage), '-' + opts['renderer'], '-gl_trace_frames', '-mtl_test_capture_asplayed', '+mat_vsync', str(opts['vsync'])]
    if opts['record']:
        rec = out / 'rec'
        rec.mkdir()
        cmd += ['-mtl_test_record', str(rec)]
    cmd += extra + ['+exec', 'flk', '+load', opts['save']]
    load0 = [round(v, 1) for v in os.getloadavg()]
    others = sh('sh', '-c', 'pgrep -fl bms_osx || true').strip().splitlines()
    t0 = time.time()
    env = dict(os.environ, BMS_STEAMSTUB='1')
    with open(out / 'stdout.log', 'wb') as log:
        game = subprocess.Popen(cmd, stdout=log, stderr=subprocess.STDOUT, env=env, start_new_session=True)
        try:
            code = game.wait(timeout=opts['timeout'])
        except subprocess.TimeoutExpired:
            game.kill()
            code = game.wait()
    hook(stage, '')
    if (bms / 'console.log').exists():
        shutil.copy2(bms / 'console.log', out / 'console.log')
    shots_dir = out / 'shots'
    shots_dir.mkdir()
    for f in sorted(bms.glob('screenshots/*.jpg')):
        shutil.move(str(f), shots_dir / f.name)
    meta = dict(run=name, stage=str(stage), opts=opts, extra=extra, exit=code, seconds=round(time.time() - t0),
                load=load0, load_end=round(os.getloadavg()[0], 1), other_games=others,
                libtometal=sh('shasum', str(stage / 'bin/libtometal.dylib'))[:12])
    (out / 'run.json').write_text(json.dumps(meta, indent=1))
    print(json.dumps(meta))


def main():
    a = sys.argv[1:]
    if a[0] == 'mkstage':
        return mkstage(a[1], a[2], a[3])
    if a[0] == 'run':
        extra = []
        if '--' in a:
            extra = a[a.index('--') + 1:]
            a = a[:a.index('--')]
        opts = dict(msaa=8, fxaa=1, hidpi=1, vsync=0, fence=1, size='1920x1200', every=6, shots_per_turn=8, turns=10,
                    flashlight=1, save='autosave', renderer='metal', prewait=300, startshots=0, record=0, queue=-9, flfix=0, hf=0, noshadow=0, yawspeed=60, forward=1, timeout=900)
        i = 3
        while i < len(a):
            k = a[i].lstrip('-').replace('-', '_')
            v = a[i + 1]
            opts[k] = v if k in ('size', 'save', 'renderer') else int(v)
            i += 2
        return run(a[1], a[2], opts, extra)


if __name__ == '__main__':
    main()
