#!/usr/bin/env python3
"""Integration 30: MSAA 4x switched on through the Video options row, on one renderer, then a restart.

usage: msaa_checks.py <int30-dir> <user bms folder (read)> <gl|metal>
A private stage <int30-dir>/s-msaa-<renderer> with the user's settings (windowed, ScreenMSAA as saved: 0); metal
uses the saved renderer choice and runs with MTL_DEBUG_LAYER=1 (Metal API validation), gl has no choice saved.
Step "set": the menu; macos/metal/msaa_ui_hook.py opens the Video page, logs the Multisample Anti-Aliasing row
and sets 4x through the page's own Apply path; then bm_c2a5a, a jpeg, quit.
Step "restart": the same stage again; the hook reads the row (it must say 4); the same map, jpeg, quit.
Passes when both runs say "MSAA: 4 samples requested, 4 in use", the video config keeps ScreenMSAA 4, the exit is
clean, and (Metal) validation is on with nothing it reports. Results: <int30-dir>/evidence/msaa/<renderer>/<step>/.
"""
import json
import os
import re
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path.insert(0, str(HERE.parent / 'int23'))
import probe  # noqa: E402
import identity  # noqa: E402
import seed  # noqa: E402

HOOK = HERE.parents[1] / 'macos/metal/msaa_ui_hook.py'
CFG = '''con_timestamp 1
engine_no_focus_sleep 0
alias i30_idle "echo I30_HOOK_IDLE"
alias i30_hook i30_idle
alias i30_a "wait 200; echo I30_SET; mat_antialias; i30_b"
alias i30_b "alias i30_hook i30_c; wait 100; map bm_c2a5a"
alias i30_c "alias i30_hook i30_idle; wait 900; gameui_hide; hideconsole; wait 300; i30_d"
alias i30_d "echo I30_MAP_RAN; status; getpos; mat_antialias; jpeg i30_msaa 95; wait 60; i30_e"
alias i30_e "echo I30_QUIT; wait 10; quit"
i30_a
'''
# Metal's API validation reports a fault with an assertion (stderr), and warnings with these prefixes.
VALIDATION = (r'.*(?:failed assertion|_MTLDebug\w+ validate\w*|-\[MTLDebug\w+ [^\]]*\]:\d+|validateRenderPassDescriptor'
              r'|Metal API Validation Error).*')
LEFT_OUT = r"\[tometal\] pipeline left out of archive .*expecting 'fragment' stage.*"


def run(root, stage, renderer, step, port):
    bms = stage / 'bms'
    out = root / 'evidence/msaa' / renderer / step
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    shutil.rmtree(bms / 'custom/msaatest', ignore_errors=True)
    subprocess.run([sys.executable, '-I', str(HOOK), str(stage), '4', 'then=exec i30_msaa'], check=True,
                   env=dict(os.environ, PYTHONDONTWRITEBYTECODE='1'))
    probe.private_copy(bms / 'cfg/skill_manifest.cfg', 'i30_hook\n')
    (bms / 'cfg/i30_msaa.cfg').write_text(CFG)
    # skill_manifest.cfg runs i30_hook on every map load, the menu's background map included.
    (bms / 'cfg/i30_boot.cfg').write_text('alias i30_hook ""\n')
    shutil.rmtree(bms / 'screenshots', ignore_errors=True)
    (bms / 'console.log').unlink(missing_ok=True)
    shutil.copy2(bms / 'cfg/videoconfig_mac.cfg', out / 'videoconfig-before.cfg')
    command = [str(probe.LAUNCH), str(stage), '-port', str(port), '+clientport', str(port + 1),
               '+con_timestamp', '1', '+exec', 'i30_boot']
    environment = dict(os.environ, BMS_STEAMSTUB='1', TMPDIR=str(root / 'tmp'), PYTHONDONTWRITEBYTECODE='1')
    environment.pop('MTL_DEBUG_LAYER', None)
    if renderer == 'metal':
        environment['MTL_DEBUG_LAYER'] = '1'
    (out / 'command.json').write_text(json.dumps(dict(command=command, mtl_debug_layer=renderer == 'metal'), indent=1))
    load = [os.getloadavg()[0]]
    with open(out / 'stdout.log', 'wb') as stream, open(out / 'frontwatch.log', 'w') as front:
        watcher = subprocess.Popen([str(root / 'tools/frontpid'), '1000'], stdout=front)
        started = time.time()
        game = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT, start_new_session=True,
                                env=environment)
        try:
            status = game.wait(timeout=900)
        except subprocess.TimeoutExpired:
            os.killpg(game.pid, signal.SIGKILL)
            game.wait()
            status = 'timeout'
        finally:
            watcher.kill()
            watcher.wait()
    load.append(os.getloadavg()[0])
    log = bms / 'console.log'
    text = log.read_text(errors='replace') if log.is_file() else ''
    (out / 'console.log').write_text(text)
    stdout = (out / 'stdout.log').read_text(errors='replace')
    both = stdout + text
    for jpg in (bms / 'screenshots').glob('i30_*.jpg'):
        shutil.copy2(jpg, out / jpg.name)
    video = (bms / 'cfg/videoconfig_mac.cfg').read_text(errors='replace')
    shutil.copy2(bms / 'cfg/videoconfig_mac.cfg', out / 'videoconfig-after.cfg')
    shutil.rmtree(bms / 'custom/msaatest', ignore_errors=True)
    if status != 0:
        time.sleep(20)
    shot = out / 'i30_msaa.jpg'
    expected = 'Renderer: %s' % ('Metal (saved setting)' if renderer == 'metal' else 'OpenGL (default)')
    result = dict(
        renderer=sorted(set(re.findall(r'^Renderer: .*$', stdout, re.M))), step=step, exit=status,
        seconds=round(time.time() - started, 1),
        row=sorted(set(re.findall(r'MSAATEST (row = .*|applied \d+|.*not listed.*|no Multisample.*)', both))),
        msaa=sorted(set(re.findall(r'(MSAA(?: sample counts supported)?: [^\n]*)', both))),
        samples=sorted(set(re.findall(r'(\[tometal\] device .*samples)', stdout))),
        videoconfig={k: v for k, v in re.findall(r'"(ScreenMSAA|ScreenMSAAQuality|mat_antialias)"\s+"([^"]*)"', video)},
        map_ran=bool(re.search(r'map\s*:\s*bm_c2a5a at:', text)),
        shot_size=probe.jpeg_size(shot) if shot.is_file() else None,
        validation_enabled=sorted(set(re.findall(r'.*Metal (?:API )?(?:GPU )?Validation Enabled.*', stdout))),
        validation_reports=sorted(set(re.findall(VALIDATION, stdout)))[:20],
        problems=sorted({l for l in re.findall(
            r'.*(?:Host_Error|GL_INVALID|GL error 0x[1-9a-f]|\[tometal\].*(?:fail|error)).*', both, re.I)
            if not re.search(LEFT_OUT, l) and not identity.zero_failures_only(l)})[:20],
        suppressed=re.findall(r'.*\[nofocus\] suppressed.*', stdout),
        frontmost=[l for l in (out / 'frontwatch.log').read_text().splitlines()
                   if l.split()[1:2] == [str(game.pid)]],
        crash_reports=probe.crash_reports(started - 5, game.pid),
        load=[round(v, 1) for v in load], identifier=probe.test_identifier(stage).decode())
    row = ' '.join(result['row'])
    result['passed'] = bool(
        status == 0 and result['renderer'] == [expected] and result['map_ran'] and result['shot_size'] == (1280, 720)
        and 'MSAA: 4 samples requested, 4 in use' in ' '.join(result['msaa'])
        and result['videoconfig'].get('ScreenMSAA') == '4' and result['videoconfig'].get('mat_antialias') == '4'
        and re.search(r'row = %s \(' % ('4' if step == 'restart' else '0'), row)
        and not result['problems'] and not result['suppressed'] and not result['frontmost']
        and not result['crash_reports']
        and (renderer != 'metal' or (result['validation_enabled'] and not result['validation_reports'])))
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1), flush=True)
    return result['passed']


def main():
    if len(sys.argv) != 4 or sys.argv[3] not in ('gl', 'metal'):
        sys.exit(__doc__)
    root, user, renderer = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve(), sys.argv[3]
    (root / 'tmp').mkdir(exist_ok=True)
    stage = root / ('s-msaa-' + renderer)
    seed.clone(identity.source(root), stage)
    seed.user_data(stage, user, 'saved' if renderer == 'metal' else None)
    cache = seed.metal_cache(stage)
    assert not cache.exists(), cache
    base = 29100 if renderer == 'metal' else 29110
    passed = [run(root, stage, renderer, step, base + 2 * k) for k, step in enumerate(('set', 'restart'))]
    print('passed %d / %d' % (sum(passed), len(passed)))
    sys.exit(0 if all(passed) else 1)


if __name__ == '__main__':
    main()
