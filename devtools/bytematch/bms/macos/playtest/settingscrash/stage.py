#!/usr/bin/env python3
"""Lane bms-r13-settingscrash: private test stage + background game for the settings-menu crash.

usage: stage.py make <name> [--ui <BlackMesaUI.dylib>]   clone int37/mac-game/game (read only) into stages/s-<name>
       stage.py run <name> [extra launch args]            start the game detached (invisible, offline Steam stand-in)
       stage.py rm <name>                                 remove the stage and its private Metal cache

The stage: private bundle identifier com.crowbarcollective.r13xxxxxx (same length as the retail one, re-signed with the
launcher's own entitlements), ScreenWindowed 1, only the save bms-087, the user's config.cfg / videoconfig_mac.cfg as
copied. The run loads bms-087, opens the pause menu (gameui_activate) and leaves the UI to tools/uihook.inc commands
written to <stage>/uicmd.txt.
"""
import hashlib, os, re, shutil, subprocess, sys
from pathlib import Path

W = Path('/Volumes/Expansion/mac-ports/blackmesa-work')
LANE = W / 'bms-r13-settingscrash'
SOURCE = W / 'int37/mac-game/game'
LAUNCH = W / 'playtest/nofocus/launch.sh'
RETAIL = b'com.crowbarcollective.blackmesa'


def ident(stage):
    i = 'com.crowbarcollective.r13' + hashlib.sha1(str(stage).encode()).hexdigest()[:6]
    assert len(i) == len(RETAIL)
    return i


def cache_dir(stage):
    root = subprocess.run(['getconf', 'DARWIN_USER_CACHE_DIR'], capture_output=True, text=True, check=True).stdout.strip()
    return Path(root) / ident(stage)


def make(stage, ui):
    assert not stage.exists(), stage
    stage.parent.mkdir(exist_ok=True)
    subprocess.run(['cp', '-c', '-R', str(SOURCE), str(stage)], check=True)
    # Private identifier, re-signed with the launcher's own entitlements (as parity/capture.py does).
    exe = stage / 'bms_osx'
    ent = subprocess.run(['codesign', '-d', '--entitlements', '-', '--xml', str(exe)], capture_output=True, check=True).stdout
    data = exe.read_bytes()
    assert RETAIL in data
    exe.unlink()
    exe.write_bytes(data.replace(RETAIL, ident(stage).encode()))
    exe.chmod(0o755)
    plist = LANE / 'tmp' / ('ent-%s.plist' % stage.name)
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
    for f in ('bms-087.sav', 'bms-087.tga'):
        shutil.copy2(SOURCE / 'bms/save' / f, bms / 'save' / f)
    video = bms / 'cfg/videoconfig_mac.cfg'
    text = video.read_text(errors='surrogateescape')
    text = re.sub(r'("ScreenWindowed"\s+)"\d"', r'\g<1>"1"', text)
    video.unlink()
    video.write_text(text, errors='surrogateescape')
    assert 'cl_cloud_settings' not in (bms / 'cfg/config.cfg').read_text(errors='replace')
    # Private skill_manifest.cfg (the stage's is a link into the read-only depot): after each map load,
    # run r13_hook once: open the pause menu, where the UI hook (uicmd.txt) takes over.
    manifest = bms / 'cfg/skill_manifest.cfg'
    text = manifest.read_text()
    manifest.unlink()
    manifest.write_text(text.rstrip('\n') + '\nr13_hook\n')
    (bms / 'cfg/r13.cfg').write_text('alias r13_none ""\nalias r13_hook "alias r13_hook r13_none; wait 400; gameui_activate; echo R13_MENU; r13_poll"\n'
                                  'alias r13_poll "exec r13poll; wait 30; r13_poll"\n')
    (bms / 'cfg/r13poll.cfg').write_text('')
    if ui:
        target = stage / 'bin/BlackMesaUI.dylib'
        target.unlink()
        shutil.copy2(ui, target)
    shutil.rmtree(cache_dir(stage), ignore_errors=True)
    print(stage, ident(stage))


def run(stage, extra):
    exe = (stage / 'bms_osx').read_bytes()
    assert ident(stage).encode() in exe and RETAIL not in exe
    assert 'cl_cloud_settings' not in (stage / 'bms/cfg/config.cfg').read_text(errors='replace')
    for p in (stage / 'uicmd.txt', stage / 'uicmd.txt.taken', stage / 'bms/console.log'):
        p.unlink(missing_ok=True)
    env = dict(os.environ, BMS_STEAMSTUB='1', BMS_UI_TESTCMD=str(stage / 'uicmd.txt'))
    command = [str(LAUNCH), str(stage), '+sv_allow_wait_command', '1', '+exec', 'r13', '+load', 'bms-087'] + extra
    log = open(stage / 'stdout.log', 'wb')
    p = subprocess.Popen(command, stdout=log, stderr=subprocess.STDOUT, env=env, start_new_session=True)
    (stage / 'game.pid').write_text(str(p.pid))
    print('pid', p.pid)


def rm(stage):
    shutil.rmtree(cache_dir(stage), ignore_errors=True)
    shutil.rmtree(stage, ignore_errors=True)


if __name__ == '__main__':
    what, name = sys.argv[1], sys.argv[2]
    stage = LANE / 'stages' / ('s-' + name)
    if what == 'make':
        ui = sys.argv[sys.argv.index('--ui') + 1] if '--ui' in sys.argv else None
        make(stage, ui)
    elif what == 'run':
        run(stage, sys.argv[3:])
    elif what == 'rm':
        rm(stage)
