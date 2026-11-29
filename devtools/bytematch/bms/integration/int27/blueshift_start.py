#!/usr/bin/env python3
"""Integration 27: does Black Mesa: Blue Shift start through the game folder's play_blueshift.sh?

usage: blueshift_start.py <int27-dir>
APFS-clones <int27-dir>/mac-game into <int27-dir>/t (private bundle identifier, the offline
libsteam_api stand-in in place of the real library) and runs the clone's play_blueshift.sh in the
background through playtest/nofocus/launch.sh: menu, bs_c0m0a, quit. launch.sh's "game" is a
wrapper that runs the script under Homebrew bash (/bin/bash would drop the shim's DYLD_ variables)
and adds -game with the clone's absolute bshift path, so the run cannot take the single-instance
lock of the user's own game. Results go to <int27-dir>/evidence/blueshift/.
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

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / 'int23'))
import probe  # noqa: E402
import identity  # noqa: E402,F401  (private i27 bundle identifier)

BASH = '/opt/homebrew/bin/bash'
PLAY = Path('/Volumes/Expansion/mac-ports/blackmesa-work/playtest')
STUB = PLAY / 'steamstub/libsteam_api.dylib'
CFG = '''con_timestamp 1
sv_allow_wait_command 1
alias int27_idle "echo INT27_HOOK_IDLE"
alias int27_hook int27_idle
alias int27_m "wait 400; echo INT27_MENU; wait 200; jpeg i27_bs_menu 90; wait 200; int27_m1"
alias int27_m1 "alias int27_hook int27_a; map bs_c0m0a"
alias int27_a "alias int27_hook int27_idle; wait 600; echo INT27_C0M0A; status; getpos; int27_a1"
alias int27_a1 "jpeg i27_c0m0a 90; wait 600; echo INT27_LATER; getpos; jpeg i27_later 90; wait 60; int27_q"
alias int27_q "echo INT27_DONE; quit"
int27_m
'''


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    root = Path(sys.argv[1]).resolve()
    t, out, wrap = root / 't', root / 'evidence/blueshift', root / 'wrap-blueshift'
    if t.exists() or out.exists():
        sys.exit('%s or %s exists' % (t, out))
    game, mod = t / 'game', t / 'game/bshift'
    subprocess.run(['cp', '-c', '-R', str(root / 'mac-game'), str(t)], check=True)
    probe.private_identity(game)
    steam = game / 'bin/libsteam_api.dylib'
    steam.unlink()
    shutil.copy2(STUB, steam)
    assert re.search(r'"ScreenWindowed"\s+"1"', (mod / 'cfg/videoconfig_mac.cfg').read_text())
    (mod / 'cfg/int27bs.cfg').write_text(CFG)
    probe.private_copy(mod / 'cfg/skill_manifest.cfg', 'int27_hook\n')
    out.mkdir(parents=True)
    (wrap / 'bms').mkdir(parents=True)
    (wrap / 'bms_osx').write_text(
        '#!%s\nshift 2\nunset DYLD_FRAMEWORK_PATH QT_QPA_PLATFORM_PLUGIN_PATH QT_PLUGIN_PATH QML2_IMPORT_PATH\n'
        'cd \'%s\' || exit 99\nexec %s ./play_blueshift.sh -game \'%s\' "$@"\n' % (BASH, game, BASH, mod))
    (wrap / 'bms_osx').chmod(0o755)
    command = [str(probe.LAUNCH), str(wrap), '+engine_no_focus_sleep', '0', '+exec', 'int27bs',
               '-port', '28970', '+clientport', '28971']
    (out / 'command.json').write_text(json.dumps(dict(command=command, wrapper=(wrap / 'bms_osx').read_text()),
                                                 indent=1))
    pids, windows, libraries, load = set(), [], set(), []
    with open(out / 'stdout.log', 'wb') as stream, open(out / 'frontwatch.log', 'w') as front:
        watcher = subprocess.Popen([str(root / 'tools/frontpid'), '600'], stdout=front)
        started = time.time()
        process = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT, start_new_session=True)
        looked = 0
        while process.poll() is None:
            if time.time() - started > 420:
                os.killpg(process.pid, signal.SIGKILL)
                break
            load.append(os.getloadavg()[0])
            log = mod / 'console.log'
            text = log.read_text(errors='replace') if log.exists() else ''
            stage = ('INT27_MENU' in text) + ('INT27_C0M0A' in text)
            if stage > looked:          # at the menu, then on the map
                looked = stage
                for pid in subprocess.run(['pgrep', '-f', '^%s/bms_osx ' % game], capture_output=True,
                                          text=True).stdout.split():
                    pids.add(int(pid))
                    windows += subprocess.run([str(PLAY / 'nofocus/winlist'), pid], capture_output=True,
                                              text=True).stdout.splitlines()
                    files = subprocess.run(['lsof', '-p', pid, '-Fn'], capture_output=True, text=True).stdout
                    libraries.update(re.findall(
                        r'^n(.*/(?:libnofocus|libsteam_api|libtogl|shaderapidx9|client)\.dylib)$', files, re.M))
            time.sleep(0.5)
        status = process.wait()
        watcher.terminate()
        watcher.wait()
    text = (mod / 'console.log').read_text(errors='replace') if (mod / 'console.log').exists() else ''
    (out / 'console-bshift.log').write_text(text)
    for shot in sorted((mod / 'screenshots').glob('i27_*.jpg')):
        shutil.copy2(shot, out / shot.name)
    stdout = (out / 'stdout.log').read_text(errors='replace')
    reports = []
    if status != 0:
        time.sleep(20)
    for pid in pids:
        reports += probe.crash_reports(started - 5, pid)
    # Blue Shift does not mount bms_maps.vpk, so the engine's startup background01 fails on every platform.
    bad = sorted(set(re.findall(r'.*(?:map load failed: (?!background01 )|GL_INVALID|GL error 0x[1-9a-f]|'
                                r'Could not link|Invalid shader linkage|Could not load program cache).*',
                                text + stdout)))
    visible = [w for w in windows if ' onscreen 1 ' in w and not re.search(r' alpha 0 ', w)]
    result = dict(
        exit=status, seconds=round(time.time() - started, 1), pids=sorted(pids),
        identifier=probe.test_identifier(game).decode(),
        markers=[m for m in ('INT27_MENU', 'INT27_C0M0A', 'INT27_LATER', 'INT27_DONE') if m in text],
        map_ran=bool(re.search(r'INT27_C0M0A[\s\S]*?map\s*:\s*bs_c0m0a at:', text)),
        shots=sorted(f.name for f in out.glob('*.jpg')), libraries=sorted(libraries), visible_windows=visible,
        windows_seen=len(windows), problems=bad, crash_reports=[os.path.basename(r) for r in reports],
        frontmost=[l for l in (out / 'frontwatch.log').read_text().splitlines()
                   if l.split()[1:2] and int(l.split()[1]) in pids],
        suppressed=re.findall(r'.*\[nofocus\] suppressed.*', stdout),
        shader_lists=sorted(set(re.findall(r'Loaded program cache file ".{1,40}?", total.{1,80}?linked: \d+',
                                           text + stdout))),
        load_median=load and round(sorted(load)[len(load) // 2], 1))
    result['passed'] = bool(status == 0 and len(result['markers']) == 4 and result['map_ran'] and pids
                            and any(f.endswith('libnofocus.dylib') for f in libraries) and windows
                            and not visible and not bad and not reports and not result['frontmost']
                            and not result['suppressed'])
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))
    sys.exit(0 if result['passed'] else 1)


if __name__ == '__main__':
    main()
