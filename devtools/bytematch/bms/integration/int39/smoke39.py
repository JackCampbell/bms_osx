#!/usr/bin/env python3
"""Integration 39 smoke runs (lane bms-int-39): one invisible background game per run on a private stage, driven by
cfg files and, for the menu checks, by the settings lane's TEST-ONLY UI hook (settingscrash/uihook.inc).
Adapted from devtools/bytematch/bms/macos/playtest/settingscrash/stage.py.

usage: smoke39.py snap                                   read-only snapshot of the user's settings + newest save
       smoke39.py make <name> [--ui <dylib>] [--gl]      stage <int39>/smoke/stages/s-<name> from int39/pristine/game
       smoke39.py ui <name> <dylib>                      swap the stage's BlackMesaUI.dylib (hook build), keep its cache
       smoke39.py run <name> [--hook] [extra args]       start the game detached (stdout in the stage's stdout.log)
       smoke39.py con <name> "<cmds>"                    run console commands through the stage's r13poll.cfg
       smoke39.py wait <name> [timeout]                  wait for the game to exit; prints the exit and check lines
       smoke39.py rm <name>                              remove the stage and its private Metal cache

The stage: private bundle identifier com.crowbarcollective.i39xxxxxx (same length as the retail one, re-signed with the
launcher's own entitlements), ScreenWindowed 1, the snapshot's config.cfg / videoconfig_mac.cfg / renderer_mac.cfg and
save, the offline Steam stand-in (launch.sh, app 480). After the save loads, r13_hook opens the pause menu
(gameui_activate), echoes R13_MENU and then execs r13poll.cfg every 30 command-buffer runs (con).
"""
import hashlib, os, re, shutil, subprocess, sys, time
from pathlib import Path

W = Path('/Volumes/Expansion/mac-ports/blackmesa-work')
LANE = W / 'int39/smoke'
SOURCE = W / 'int39/pristine/game'
USER = W / 'int38/mac-game/game'          # the user's play folder: read only
SNAP = LANE / 'user'
SAVE = (SNAP / 'save.txt').read_text().strip() if (SNAP / 'save.txt').exists() else None   # set by snap: the newest save
LAUNCH = W / 'playtest/nofocus/launch.sh'
RETAIL = b'com.crowbarcollective.blackmesa'
CFGS = ('config.cfg', 'videoconfig_mac.cfg', 'renderer_mac.cfg')


def ident(stage):
    i = 'com.crowbarcollective.i39' + hashlib.sha1(str(stage).encode()).hexdigest()[:6]
    assert len(i) == len(RETAIL)
    return i


def cache_dir(stage):
    root = subprocess.run(['getconf', 'DARWIN_USER_CACHE_DIR'], capture_output=True, text=True, check=True).stdout.strip()
    return Path(root) / ident(stage)


def snap():
    global SAVE
    if SAVE is None:
        SAVE = max((USER / 'bms/save').glob('bms-*.sav'), key=lambda q: q.stat().st_mtime).stem
        SNAP.mkdir(parents=True, exist_ok=True)
        (SNAP / 'save.txt').write_text(SAVE + '\n')
    (SNAP / 'cfg').mkdir(parents=True, exist_ok=True)
    (SNAP / 'save').mkdir(exist_ok=True)
    for f in CFGS:
        shutil.copy2(USER / 'bms/cfg' / f, SNAP / 'cfg' / f)
    for f in (SAVE + '.sav', SAVE + '.tga'):
        shutil.copy2(USER / 'bms/save' / f, SNAP / 'save' / f)
    for p in sorted(SNAP.rglob('*')):
        if p.is_file():
            print(hashlib.sha1(p.read_bytes()).hexdigest(), p.relative_to(SNAP))


def make(stage, ui, gl):
    assert not stage.exists(), stage
    stage.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(['cp', '-c', '-R', str(SOURCE), str(stage)], check=True)
    exe = stage / 'bms_osx'
    ent = subprocess.run(['codesign', '-d', '--entitlements', '-', '--xml', str(exe)], capture_output=True, check=True).stdout
    data = exe.read_bytes()
    assert RETAIL in data
    exe.unlink()
    exe.write_bytes(data.replace(RETAIL, ident(stage).encode()))
    exe.chmod(0o755)
    plist = W / 'int39/tmp' / ('ent-%s.plist' % stage.name)
    plist.write_bytes(ent)
    cmd = ['codesign', '--force', '--sign', '-', '--options', 'runtime', '--identifier', ident(stage)]
    if ent.strip():
        cmd += ['--entitlements', str(plist)]
    subprocess.run(cmd + [str(exe)], check=True, capture_output=True)
    out = subprocess.run(['codesign', '-dv', str(exe)], capture_output=True, text=True).stderr
    assert ('Identifier=' + ident(stage)) in out and RETAIL not in exe.read_bytes(), out
    bms = stage / 'bms'
    for junk in ('screenshots', 'save', 'console.log', 'demoheader.tmp'):
        p = bms / junk
        if p.is_dir():
            shutil.rmtree(p)
        elif p.exists():
            p.unlink()
    (bms / 'save').mkdir()
    for f in (SNAP / 'save').iterdir():
        shutil.copy2(f, bms / 'save' / f.name)
    for f in CFGS:
        target = bms / 'cfg' / f
        if target.exists() or target.is_symlink():
            target.unlink()
        if f == 'renderer_mac.cfg' and gl:
            continue
        shutil.copy2(SNAP / 'cfg' / f, target)
    video = bms / 'cfg/videoconfig_mac.cfg'
    video.write_text(re.sub(r'("ScreenWindowed"\s+)"\d"', r'\g<1>"1"', video.read_text(errors='surrogateescape')),
                     errors='surrogateescape')
    assert 'cl_cloud_settings' not in (bms / 'cfg/config.cfg').read_text(errors='replace')
    manifest = bms / 'cfg/skill_manifest.cfg'          # a link into the read-only depot: replace with a private copy
    text = manifest.read_text()
    manifest.unlink()
    manifest.write_text(text.rstrip('\n') + '\nr13_hook\n')
    (bms / 'cfg/r13.cfg').write_text('alias r13_none ""\nalias r13_hook "alias r13_hook r13_none; wait 400; gameui_activate; echo R13_MENU; r13_poll"\n'
                                  'alias r13_poll "exec r13poll; wait 30; r13_poll"\n')
    (bms / 'cfg/r13poll.cfg').write_text('')
    if ui:
        swap_ui(stage, ui)
    shutil.rmtree(cache_dir(stage), ignore_errors=True)
    print(stage, ident(stage))


def swap_ui(stage, ui):
    target = stage / 'bin/BlackMesaUI.dylib'
    target.unlink()
    shutil.copy2(ui, target)


def run(stage, hook, extra):
    exe = (stage / 'bms_osx').read_bytes()
    assert ident(stage).encode() in exe and RETAIL not in exe
    assert 'cl_cloud_settings' not in (stage / 'bms/cfg/config.cfg').read_text(errors='replace')
    for p in (stage / 'uicmd.txt', stage / 'uicmd.txt.taken', stage / 'bms/console.log'):
        p.unlink(missing_ok=True)
    (stage / 'bms/cfg/r13poll.cfg').write_text('')
    env = dict(os.environ, BMS_STEAMSTUB='1')
    if hook:
        env.update(BMS_UI_TESTCMD=str(stage / 'uicmd.txt'), BMS_UI_TESTCMD_TIMER='1')
    command = [str(LAUNCH), str(stage), '+sv_allow_wait_command', '1', '+exec', 'r13', '+load', SAVE] + extra
    log = open(stage / 'stdout.log', 'wb')
    p = subprocess.Popen(command, stdout=log, stderr=subprocess.STDOUT, env=env, start_new_session=True)
    (stage / 'game.pid').write_text(str(p.pid))
    (stage / 'started').write_text('%.3f %s\n' % (time.time(), ' '.join(command)))
    print('pid', p.pid, 'load', os.getloadavg()[0])


def con(stage, cmds):
    tag = 'R13C%d' % (time.time() * 1000 % 100000000)
    poll = stage / 'bms/cfg/r13poll.cfg'
    poll.write_text('%s; echo %s\n' % (cmds, tag))
    log = stage / 'stdout.log'
    for _ in range(120):
        if ('\n' + tag) in log.read_text(errors='replace'):
            break
        time.sleep(0.25)
    poll.write_text('')
    print(('ran: ' if ('\n' + tag) in log.read_text(errors='replace') else 'NOT RUN: ') + cmds)


def alive(pid):
    try:
        os.kill(pid, 0)
        return True
    except OSError:
        return False


def wait(stage, timeout):
    pid = int((stage / 'game.pid').read_text())
    deadline = time.time() + timeout
    while alive(pid) and time.time() < deadline:
        r = subprocess.run(['ps', '-o', 'stat=', '-p', str(pid)], capture_output=True, text=True).stdout.strip()
        if r.startswith('Z'):
            break
        time.sleep(1)
    print('alive' if alive(pid) and not subprocess.run(['ps', '-o', 'stat=', '-p', str(pid)], capture_output=True,
                                                       text=True).stdout.strip().startswith('Z') else 'exited')
    text = (stage / 'stdout.log').read_text(errors='replace')
    keys = ('Renderer:', 'rebuilt (', 'left out of', 'could not be written', 'failed its check', 'pre-built ',
            'session: shader translation', 'Segmentation', 'crash', 'Assert', '[nofocus] suppressed', 'R13_MENU',
            'Changing resolutions', 'OpenGL', 'Host_WriteConfiguration', 'shaders translated', 'shader libraries',
            'shader translation cache', 'MSL compile', 'pipelines pre-built')
    for line in text.splitlines():
        if any(k in line for k in keys):
            print(line[:300])


def rm(stage):
    shutil.rmtree(cache_dir(stage), ignore_errors=True)
    shutil.rmtree(stage, ignore_errors=True)


if __name__ == '__main__':
    what = sys.argv[1]
    if what == 'snap':
        snap()
        sys.exit(0)
    name = sys.argv[2]
    stage = LANE / 'stages' / ('s-' + name)
    if what == 'make':
        ui = sys.argv[sys.argv.index('--ui') + 1] if '--ui' in sys.argv else None
        make(stage, ui, '--gl' in sys.argv)
    elif what == 'ui':
        swap_ui(stage, sys.argv[3])
    elif what == 'run':
        rest = sys.argv[3:]
        hook = '--hook' in rest
        run(stage, hook, [a for a in rest if a != '--hook'])
    elif what == 'con':
        con(stage, sys.argv[3])
    elif what == 'wait':
        wait(stage, float(sys.argv[3]) if len(sys.argv) > 3 else 600)
    elif what == 'rm':
        rm(stage)
