#!/usr/bin/env python3
"""Integration 30: does Black Mesa: Blue Shift start on Metal through the game folder's play_blueshift.sh, with no shader
compiled at runtime (mtl_mem's session line before the quit)?

usage: blueshift_start.py <int30-dir> <user game folder (read)>
Metal is the saved choice (bms/cfg/renderer_mac.cfg, which Blue Shift shares); bshift gets the user's
Blue Shift video settings, windowed. The clone's bundle identifier is new, so its Metal cache starts empty.
APFS-clones <int30-dir>/mac-game into <int30-dir>/t (private bundle identifier, the offline
libsteam_api stand-in in place of the real library) and runs the clone's play_blueshift.sh in the
background through playtest/nofocus/launch.sh: menu, bs_c0m0a, quit. launch.sh's "game" is a
wrapper that runs the script under Homebrew bash (/bin/bash would drop the shim's DYLD_ variables)
and adds -game with the clone's absolute bshift path, so the run cannot take the single-instance
lock of the user's own game. Results go to <int30-dir>/evidence/blueshift-metal/.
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
import identity  # noqa: E402  (private i30 bundle identifier)

BASH = '/opt/homebrew/bin/bash'
PLAY = Path('/Volumes/Expansion/mac-ports/blackmesa-work/playtest')
STUB = PLAY / 'steamstub/libsteam_api.dylib'
CFG = '''con_timestamp 1
sv_allow_wait_command 1
fps_max 60
alias int30_idle "echo INT30_HOOK_IDLE"
alias int30_hook int30_idle
alias int30_m "wait 400; echo INT30_MENU; wait 200; jpeg i30_bs_menu 90; wait 200; int30_m1"
alias int30_m1 "alias int30_hook int30_a; map bs_c0m0a"
alias int30_a "alias int30_hook int30_idle; wait 600; echo INT30_C0M0A; status; getpos; int30_a1"
alias int30_a1 "jpeg i30_c0m0a 90; wait 600; echo INT30_LATER; getpos; jpeg i30_later 90; int30_a2"
alias int30_a2 "wait 2700; echo INT30_RIDE; getpos; jpeg i30_ride 90; wait 60; int30_q"
alias int30_q "mtl_mem; echo INT30_DONE; wait 60; quit"
int30_m
'''


# A pipeline that writes no colour cannot go into tometal's local archive (it is compiled again, in the background,
# next launch); lane bms-metal-stutter's cold runs log 6 to 9 of these.
LEFT_OUT = r"\[tometal\] pipeline left out of archive .*expecting 'fragment' stage"
NO_USER_LIST = r'Could not load program cache file glshaders\.cfg'


def problems(text, user_list):
    # Blue Shift does not mount bms_maps.vpk, so the engine's startup background01 fails on every platform.
    found = set(re.findall(
        r'.*(?:map load failed: (?!background01 )|GL_INVALID|GL error 0x[1-9a-f]|Could not link|'
        r'Invalid shader linkage|Could not load program cache|shader library .* unusable|failed assertion|'
        r'\[tometal\].*(?:fail|error)).*', text))
    # A first launch has no Blue Shift user shader list (Metal never writes one).
    return sorted(l for l in found if not re.search(LEFT_OUT, l) and not identity.zero_failures_only(l)
                  and not (not user_list and re.search(NO_USER_LIST, l)))


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    root, user = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
    t, out, wrap = root / 't', root / 'evidence/blueshift-metal', root / 'wrap-blueshift'
    if t.exists() or out.exists():
        sys.exit('%s or %s exists' % (t, out))
    game, mod = t / 'game', t / 'game/bshift'
    subprocess.run(['cp', '-c', '-R', str(identity.source(root).parent), str(t)], check=True)
    probe.private_identity(game)
    steam = game / 'bin/libsteam_api.dylib'
    steam.unlink()
    shutil.copy2(STUB, steam)
    video = (user.parent / 'bshift/cfg/videoconfig_mac.cfg').read_text()
    (mod / 'cfg/videoconfig_mac.cfg').write_text(re.sub(r'("ScreenWindowed"\s+)"\d"', r'\g<1>"1"', video))
    assert re.search(r'"ScreenWindowed"\s+"1"', (mod / 'cfg/videoconfig_mac.cfg').read_text())
    shutil.copyfile(user / 'cfg/renderer_mac.cfg', game / 'bms/cfg/renderer_mac.cfg')
    assert (game / 'bms/cfg/renderer_mac.cfg').read_text().startswith('renderer metal')
    cache = Path(subprocess.run(['getconf', 'DARWIN_USER_CACHE_DIR'], capture_output=True, text=True).stdout.strip())
    cache /= probe.test_identifier(game).decode()
    assert not cache.exists(), cache
    (mod / 'cfg/int30bs.cfg').write_text(CFG)
    probe.private_copy(mod / 'cfg/skill_manifest.cfg', 'int30_hook\n')
    out.mkdir(parents=True)
    (wrap / 'bms').mkdir(parents=True)
    (wrap / 'bms_osx').write_text(
        '#!%s\nshift 2\nunset DYLD_FRAMEWORK_PATH QT_QPA_PLATFORM_PLUGIN_PATH QT_PLUGIN_PATH QML2_IMPORT_PATH\n'
        'cd \'%s\' || exit 99\nexec %s ./play_blueshift.sh -game \'%s\' "$@"\n' % (BASH, game, BASH, mod))
    (wrap / 'bms_osx').chmod(0o755)
    command = [str(probe.LAUNCH), str(wrap), '+engine_no_focus_sleep', '0', '+exec', 'int30bs',
               '-port', '28970', '+clientport', '28971']
    (out / 'command.json').write_text(json.dumps(dict(command=command, wrapper=(wrap / 'bms_osx').read_text()),
                                                 indent=1))
    pids, windows, libraries, load = set(), [], set(), []
    with open(out / 'stdout.log', 'wb') as stream, open(out / 'frontwatch.log', 'w') as front:
        watcher = subprocess.Popen([str(root / 'tools/frontpid'), '1300'], stdout=front)
        started = time.time()
        process = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT, start_new_session=True)
        looked = 0
        while process.poll() is None:
            if time.time() - started > 1200:
                os.killpg(process.pid, signal.SIGKILL)
                break
            load.append(os.getloadavg()[0])
            log = mod / 'console.log'
            text = log.read_text(errors='replace') if log.exists() else ''
            stage = ('INT30_MENU' in text) + ('INT30_C0M0A' in text)
            if stage > looked:          # at the menu, then on the map
                looked = stage
                for pid in subprocess.run(['pgrep', '-f', '^%s/bms_osx ' % game], capture_output=True,
                                          text=True).stdout.split():
                    pids.add(int(pid))
                    windows += subprocess.run([str(PLAY / 'nofocus/winlist'), pid], capture_output=True,
                                              text=True).stdout.splitlines()
                    files = subprocess.run(['lsof', '-p', pid, '-Fn'], capture_output=True, text=True).stdout
                    libraries.update(re.findall(
                        r'^n(.*/(?:libnofocus|libsteam_api|libtogl|shaderapidx9|shaderapimetal|libtometal|client)\.dylib)$', files, re.M))
            time.sleep(0.5)
        status = process.wait()
        watcher.terminate()
        watcher.wait()
    text = (mod / 'console.log').read_text(errors='replace') if (mod / 'console.log').exists() else ''
    (out / 'console-bshift.log').write_text(text)
    for shot in sorted((mod / 'screenshots').glob('i30_*.jpg')):
        shutil.copy2(shot, out / shot.name)
    stdout = (out / 'stdout.log').read_text(errors='replace')
    reports = []
    if status != 0:
        time.sleep(20)
    for pid in pids:
        reports += probe.crash_reports(started - 5, pid)
    bad = problems(text + stdout, (mod / 'glshaders.cfg').exists())
    visible = [w for w in windows if ' onscreen 1 ' in w and not re.search(r' alpha 0 ', w)]
    result = dict(
        exit=status, seconds=round(time.time() - started, 1), pids=sorted(pids),
        identifier=probe.test_identifier(game).decode(),
        markers=[m for m in ('INT30_MENU', 'INT30_C0M0A', 'INT30_LATER', 'INT30_RIDE', 'INT30_DONE') if m in text],
        map_ran=bool(re.search(r'INT30_C0M0A[\s\S]*?map\s*:\s*bs_c0m0a at:', text)),
        shots=sorted(f.name for f in out.glob('*.jpg')), libraries=sorted(libraries), visible_windows=visible,
        windows_seen=len(windows), problems=bad, crash_reports=[os.path.basename(r) for r in reports],
        frontmost=[l for l in (out / 'frontwatch.log').read_text().splitlines()
                   if l.split()[1:2] and int(l.split()[1]) in pids],
        suppressed=re.findall(r'.*\[nofocus\] suppressed.*', stdout),
        shader_lists=sorted(set(re.findall(r'Loaded program cache file ".{1,40}?", total.{1,80}?linked: \d+',
                                           text + stdout))),
        load_median=load and round(sorted(load)[len(load) // 2], 1),
        renderer=sorted(set(re.findall(r'^Renderer: .*$', stdout, re.M))),
        metal_cache_created=cache.exists(),
        tometal=sorted(set(re.findall(r'\[tometal\] (pre-built .*|pipeline recipes: .*|\d+ shaders created .*)', stdout))),
        session=re.findall(r'\[tometal\] (session: shader translation.*)', stdout + text)[-1:])
    compiled = [int(n) for l in result['session'] for n in re.findall(r'shaders \d+ from the shipped libraries, (\d+) compiled here', l)]
    result['compiled_at_runtime'] = compiled[-1] if compiled else None
    result['passed'] = bool(status == 0 and len(result['markers']) == 5 and result['map_ran'] and pids
                            and result['compiled_at_runtime'] == 0
                            and any(f.endswith('libnofocus.dylib') for f in libraries) and windows
                            and not visible and not bad and not reports and not result['frontmost']
                            and not result['suppressed']
                            and result['renderer'] == ['Renderer: Metal (saved setting)']
                            and any(f.endswith('shaderapimetal.dylib') for f in libraries)
                            and not any(f.endswith('shaderapidx9.dylib') for f in libraries))
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))
    sys.exit(0 if result['passed'] else 1)


if __name__ == '__main__':
    main()
