#!/usr/bin/env python3
"""Integration 28: a plain ./bms.sh -game bms with no environment variables set reaches the menu with fonts.

usage: bmssh_menu.py <int28-dir>
APFS-clones <int28-dir>/mac-game (never the user's folder) into <int28-dir>/b, with a private bundle identifier
and the offline libsteam_api stand-in in place of the real library. playtest/nofocus/launch.sh runs a wrapper
"game" that drops every library, Qt, font and certificate variable, then runs the clone's bms.sh under Homebrew
bash (/bin/bash would drop the shim's DYLD_ variable). Only launch.sh's background settings are left (the
no-focus shim and its hints, app 480, the invisible 1280x720 window). The one difference from the user's command
is that the game folder is spelled ./bms: the single-instance lock is named from that string, so the run cannot
take the lock of the user's own "-game bms" game. At the menu the game takes a jpeg and quits; the running
process's environment is read for the two variables bms.sh sets. Results: <int28-dir>/evidence/bmssh/.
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
import identity  # noqa: E402  (private i28 bundle identifier)

BASH = '/opt/homebrew/bin/bash'
STUB = probe.PLAY / 'steamstub/libsteam_api.dylib'
DROPPED = ('DYLD_LIBRARY_PATH DYLD_FRAMEWORK_PATH QT_QPA_PLATFORM_PLUGIN_PATH QT_PLUGIN_PATH QML2_IMPORT_PATH '
           'FONTCONFIG_FILE FONTCONFIG_PATH SSL_CERT_FILE SSL_CERT_DIR')
CFG = '''con_timestamp 1
sv_allow_wait_command 1
engine_no_focus_sleep 0
alias i28_m "wait 600; gameui_activate; hideconsole; wait 300; echo I28_MENU; jpeg i28_menu 95; wait 300; i28_q"
alias i28_q "echo I28_DONE; quit"
i28_m
'''


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    root = Path(sys.argv[1]).resolve()
    b, out, wrap = root / 'b', root / 'evidence/bmssh', root / 'wrap-bmssh'
    if b.exists() or out.exists():
        sys.exit('%s or %s exists' % (b, out))
    game = b / 'game'
    subprocess.run(['cp', '-c', '-R', str(identity.source(root).parent), str(b)], check=True)
    probe.private_identity(game)
    steam = game / 'bin/libsteam_api.dylib'
    steam.unlink()
    shutil.copy2(STUB, steam)
    (game / 'bms/cfg/int28sh.cfg').write_text(CFG)
    out.mkdir(parents=True)
    (wrap / 'bms').mkdir(parents=True)
    script = ("#!%s\nshift 2\nunset %s\ncd '%s' || exit 99\nenv | sort > '%s'\nexec %s ./bms.sh -game ./bms \"$@\"\n"
              % (BASH, DROPPED, game, out / 'env-before-bms.sh.txt', BASH))
    (wrap / 'bms_osx').write_text(script)
    (wrap / 'bms_osx').chmod(0o755)
    command = [str(probe.LAUNCH), str(wrap), '+exec', 'int28sh', '-port', '28990', '+clientport', '28991']
    (out / 'command.json').write_text(json.dumps(dict(command=command, wrapper=script), indent=1))
    patched = (game / 'bms.sh').read_text()
    (out / 'bms.sh').write_text(patched)
    pids, environment, libraries, windows, load = set(), [], set(), [], []
    with open(out / 'stdout.log', 'wb') as stream, open(out / 'frontwatch.log', 'w') as front:
        watcher = subprocess.Popen([str(root / 'tools/frontpid'), '1000'], stdout=front)
        started = time.time()
        clean = {k: v for k, v in os.environ.items() if k not in DROPPED.split()}
        process = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT, start_new_session=True,
                                   env=dict(clean, BMS_STEAMSTUB='1', TMPDIR=str(root / 'tmp')))
        seen = False
        while process.poll() is None:
            if time.time() - started > 900:
                os.killpg(process.pid, signal.SIGKILL)
                break
            load.append(os.getloadavg()[0])
            log = game / 'bms/console.log'
            if not seen and log.exists() and 'I28_MENU' in log.read_text(errors='replace'):
                seen = True
                for pid in subprocess.run(['pgrep', '-f', '^%s/bms_osx ' % game], capture_output=True,
                                          text=True).stdout.split():
                    pids.add(int(pid))
                    text = subprocess.run(['ps', 'eww', '-o', 'command=', '-p', pid], capture_output=True,
                                          text=True).stdout
                    environment += re.findall(r'(?:^| )((?:FONTCONFIG_FILE|SSL_CERT_FILE|DYLD_LIBRARY_PATH)=\S+)', text)
                    windows += subprocess.run([str(probe.LAUNCH.with_name('winlist')), pid], capture_output=True,
                                              text=True).stdout.splitlines()
                    files = subprocess.run(['lsof', '-p', pid, '-Fn'], capture_output=True, text=True).stdout
                    libraries.update(re.findall(
                        r'^n(.*(?:libnofocus|libsteam_api|libfontconfig[.\d]*|launcher)\.dylib|.*fonts\.conf)$',
                        files, re.M))
            time.sleep(0.5)
        status = process.wait()
        watcher.kill()
        watcher.wait()
    log = game / 'bms/console.log'
    text = log.read_text(errors='replace') if log.exists() else ''
    (out / 'console.log').write_text(text)
    for shot in (game / 'bms/screenshots').glob('i28_*.jpg'):
        shutil.copy2(shot, out / shot.name)
    stdout = (out / 'stdout.log').read_text(errors='replace')
    reports = []
    for pid in pids:
        reports += probe.crash_reports(started - 5, pid) if status else []
    visible = [w for w in windows if ' onscreen 1 ' in w and not re.search(r' alpha 0 ', w)]
    before = (out / 'env-before-bms.sh.txt').read_text()
    result = dict(
        exit=status, seconds=round(time.time() - started, 1), pids=sorted(pids),
        identifier=probe.test_identifier(game).decode(),
        bms_sh_sets=re.findall(r'export (?:FONTCONFIG_FILE|SSL_CERT_FILE)=.*', patched),
        dropped_still_set=[n for n in DROPPED.split() if re.search(r'^%s=' % n, before, re.M)],
        game_environment=sorted(set(environment)), libraries=sorted(libraries), visible_windows=visible,
        markers=[m for m in ('I28_MENU', 'I28_DONE') if m in text],
        renderer=sorted(set(re.findall(r'^Renderer: .*$', stdout, re.M))),
        font_complaints=sorted(set(re.findall(r'.*(?:Fontconfig (?:error|warning)|could not (?:load|find) font'
                                              r'|certificate).*', stdout + text, re.I)))[:20],
        shots=sorted(f.name for f in out.glob('*.jpg')),
        suppressed=re.findall(r'.*\[nofocus\] suppressed.*', stdout),
        frontmost=[l for l in (out / 'frontwatch.log').read_text().splitlines()
                   if l.split()[1:2] and int(l.split()[1]) in pids],
        crash_reports=[os.path.basename(r) for r in reports], load_median=load and round(sorted(load)[len(load) // 2], 1))
    result['passed'] = bool(
        status == 0 and len(result['markers']) == 2 and pids and len(result['bms_sh_sets']) == 2
        and not result['dropped_still_set'] and 'FONTCONFIG_FILE=%s/fonts.conf' % game in result['game_environment']
        and 'SSL_CERT_FILE=/etc/ssl/cert.pem' in result['game_environment'] and result['shots']
        and not visible and not result['suppressed'] and not result['frontmost'] and not reports
        and not any('Fontconfig error' in l for l in result['font_complaints']))
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))
    sys.exit(0 if result['passed'] else 1)


if __name__ == '__main__':
    main()
