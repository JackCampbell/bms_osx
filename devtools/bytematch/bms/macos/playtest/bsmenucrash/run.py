#!/usr/bin/env python3
"""Lane bms-r16-bsmenucrash: one background Blue Shift run of stage s1 through playtest/nofocus/launch.sh (offline
Steam stub, windowed, -nosound), with the TEST-ONLY UI hook reading <stage>/uicmd.txt.
usage: run.py start <cfg>   |  run.py ui <cmdfile|-> [timeout]  |  run.py stop"""
import os, shutil, signal, subprocess, sys, time
from pathlib import Path
L = Path('/Volumes/Expansion/mac-ports/blackmesa-work/bms-r16-bsmenucrash')
STAGE = L / 's1'; GAME = STAGE / 'ws/2424633574/bshift'
LAUNCH = '/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/launch.sh'
what = sys.argv[1]
if what == 'start':
    assert b'com.crowbarcollective.blackmesa' not in (STAGE / 'bms_osx').read_bytes()
    shutil.copy(sys.argv[2], GAME / 'cfg/r16m.cfg')
    (GAME / 'cfg/r16mpoll.cfg').write_text('')
    for p in (STAGE / 'uicmd.txt', STAGE / 'uicmd.txt.taken', GAME / 'console.log'):
        p.unlink(missing_ok=True)
    env = dict(os.environ, BMS_STEAMSTUB='1', BMS_GAME=str(GAME), BMS_UI_TESTCMD=str(STAGE / 'uicmd.txt'))
    cmd = [LAUNCH, str(STAGE), '+engine_no_focus_sleep', '0', '+sv_allow_wait_command', '1', '+exec', 'r16m'] + sys.argv[3:]
    p = subprocess.Popen(cmd, stdout=open(STAGE / 'stdout.log', 'wb'), stderr=subprocess.STDOUT, env=env, start_new_session=True)
    (STAGE / 'game.pid').write_text(str(p.pid)); print('pid', p.pid)
elif what == 'ui':
    src = sys.stdin.read() if sys.argv[2] == '-' else Path(sys.argv[2]).read_text()
    log = STAGE / 'stdout.log'; start = log.stat().st_size
    (STAGE / 'uicmd.txt').write_text(src.rstrip('\n') + '\njs "UIDONE"\n')
    deadline = time.time() + float(sys.argv[3] if len(sys.argv) > 3 else 60)
    pid = int((STAGE / 'game.pid').read_text())
    while time.time() < deadline:
        time.sleep(0.5)
        if b'js = UIDONE' in log.read_bytes()[start:]: break
        try: os.kill(pid, 0)
        except OSError: print('GAME EXITED'); break
    for l in log.read_bytes()[start:].decode(errors='replace').splitlines():
        if ('[uihook]' in l and 'UIDONE' not in l) or 'qml' in l.lower() or 'rror' in l:
            if 'duplicate state name' not in l and 'Implicitly defined' not in l: print(l[:400])
elif what == 'stop':
    pid = int((STAGE / 'game.pid').read_text())
    try: os.killpg(pid, signal.SIGTERM)
    except OSError: pass
