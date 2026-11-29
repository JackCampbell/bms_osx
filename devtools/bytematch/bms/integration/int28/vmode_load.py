#!/usr/bin/env python3
"""Integration 28: mat_setvideomode while a map loads, on one renderer (lane bms-metal-vmode's load1 run).

usage: vmode_load.py <int28-dir> <user game folder (read)> <metal|gl>
A private stage <int28-dir>/s-vmode-<renderer> with the user's settings (windowed); metal uses the saved choice,
gl has none. skill_manifest.cfg, which the game runs while bm_c2a5a loads, execs a cfg that changes the mode to
2560x1440, waits, takes a jpeg and quits. Passes if the device reset happened during the load, the game ran on
at the new size and exited 0 with no crash report. Results: <int28-dir>/evidence/vmode/<renderer>/.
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

CFG = '''con_timestamp 1
sv_cheats 1
engine_no_focus_sleep 0
echo VM_SET
mat_setvideomode 2560 1440 1
alias vm1 "wait 400; gameui_hide; wait 60; echo VM_STATUS; status; jpeg vm_a 90; echo VM_SHOT; wait 30; vmz"
alias vmz "echo VM_QUIT; wait 10; quit"
vm1
'''


# A pipeline that writes no colour cannot go into tometal's local archive (it is compiled again, in the background,
# next launch); lane bms-metal-stutter's cold runs log 6 to 9 of these. Counted, not a failure.
LEFT_OUT = r"\[tometal\] pipeline left out of archive .*expecting 'fragment' stage.*"


def problems(text):
    found = re.findall(r'.*(?:GL_INVALID|GL error 0x[1-9a-f]|failed assertion|\[tometal\].*(?:fail|error)).*',
                       text, re.I)
    return sorted({l for l in found if not re.search(LEFT_OUT, l) and ' (0 failed; ' not in l})


def main():
    if len(sys.argv) != 4 or sys.argv[3] not in ('metal', 'gl'):
        sys.exit(__doc__)
    root, user, renderer = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve(), sys.argv[3]
    stage = root / ('s-vmode-' + renderer)
    out = root / 'evidence/vmode' / renderer
    seed.clone(identity.source(root), stage)
    seed.user_data(stage, user, 'saved' if renderer == 'metal' else None)
    out.mkdir(parents=True)
    cfg = stage / 'bms/cfg'
    probe.private_copy(cfg / 'skill_manifest.cfg', 'exec vmtest\n')
    (cfg / 'vmtest.cfg').write_text(CFG)
    shutil.copy2(cfg / 'videoconfig_mac.cfg', out / 'videoconfig-before.cfg')
    port = 28980 if renderer == 'metal' else 28982
    command = [str(probe.LAUNCH), str(stage), '-port', str(port), '+clientport', str(port + 1), '+map', 'bm_c2a5a']
    (out / 'command.json').write_text(json.dumps(command, indent=1))
    load = [os.getloadavg()[0]]
    with open(out / 'stdout.log', 'wb') as stream, open(out / 'frontwatch.log', 'w') as front:
        watcher = subprocess.Popen([str(root / 'tools/frontpid'), '500'], stdout=front)
        started = time.time()
        game = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT, start_new_session=True,
                                env=dict(os.environ, BMS_STEAMSTUB='1', TMPDIR=str(root / 'tmp')))
        try:
            status = game.wait(timeout=420)
        except subprocess.TimeoutExpired:
            os.killpg(game.pid, signal.SIGKILL)
            game.wait()
            status = 'timeout'
        finally:
            watcher.kill()
            watcher.wait()
    load.append(os.getloadavg()[0])
    log = stage / 'bms/console.log'
    text = log.read_text(errors='replace') if log.is_file() else ''
    (out / 'console.log').write_text(text)
    stdout = (out / 'stdout.log').read_text(errors='replace')
    for jpg in (stage / 'bms/screenshots').glob('vm_*.jpg'):
        shutil.copy2(jpg, out / jpg.name)
    if status != 0:
        time.sleep(20)
    lines = text.splitlines()

    def first(pattern, start=0):
        return next((k for k in range(start, len(lines)) if re.search(pattern, lines[k])), None)
    asked = first(r'VM_SET')
    reset = None if asked is None else first(r'Reset: BackBufWidth: 2560, BackBufHeight: 1440', asked)
    loaded = first(r'Redownloading all lightmaps', asked or 0)
    shot = out / 'vm_a.jpg'
    result = dict(
        renderer=sorted(set(re.findall(r'^Renderer: .*$', stdout, re.M))), exit=status,
        seconds=round(time.time() - started, 1), requested_line=asked, reset_line=reset, load_end_line=loaded,
        reset_during_load=None not in (asked, reset, loaded) and asked < reset < loaded,
        map_ran=bool(re.search(r'map\s*:\s*bm_c2a5a at:', text)),
        shot_size=probe.jpeg_size(shot) if shot.is_file() else None, quit_ran='VM_QUIT' in text,
        reset_text=[lines[k] for k in (reset,) if k is not None],
        suppressed=re.findall(r'.*\[nofocus\] suppressed.*', stdout),
        frontmost=[l for l in (out / 'frontwatch.log').read_text().splitlines()
                   if l.split()[1:2] == [str(game.pid)]],
        crash_reports=probe.crash_reports(started - 5, game.pid),
        problems=problems(stdout + text),
        left_out_of_archive=len(set(re.findall(LEFT_OUT, stdout))),
        load=[round(v, 1) for v in load], identifier=probe.test_identifier(stage).decode())
    result['passed'] = bool(status == 0 and result['reset_during_load'] and result['map_ran'] and result['quit_ran']
                            and result['shot_size'] == (2560, 1440) and not result['suppressed']
                            and not result['frontmost'] and not result['crash_reports'] and not result['problems']
                            and result['renderer'] == ['Renderer: %s' % (
                                'Metal (saved setting)' if renderer == 'metal' else 'OpenGL (default)')])
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))
    sys.exit(0 if result['passed'] else 1)


if __name__ == '__main__':
    main()
