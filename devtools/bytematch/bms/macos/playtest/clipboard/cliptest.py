#!/usr/bin/env python3
"""Lane bms-r13-clipboard: copy and paste in the QML developer console, driven in an invisible background game.

usage: cliptest.py build                                  build libprivpb.dylib and pbtool into the lane's tools/
       cliptest.py stage <src game folder> <stage>        clone a private stage (no saves, private bundle id)
       cliptest.py run <stage> <cmd|ctrl> <out dir>       one run; result in <out dir>/result.json
       cliptest.py remove <stage>                         delete the stage and its private Metal cache

The game runs through the branch's playtest/launch.sh with the offline Steam stub and libprivpb.dylib, which sends every
clipboard the game opens to a private pasteboard named com.bmsr13clip.<nonce>; the user's general pasteboard is never
written (its changeCount is recorded before and after). Keys are SDL events injected with -testinput.
  paste:    private pasteboard = "echo CLIPPASTE_<nonce>"; Mod+V, Enter      -> console prints CLIPPASTE_<nonce>
  copy in:  Mod+A, Backspace, type "echo_CLIPCOPY_<nonce>", Mod+A, Mod+C     -> pasteboard = that text
  copy out: click the output pane, Mod+A, Mod+C                             -> pasteboard holds the output lines
  control:  type "CLIPCTL_<nonce>", Enter                                   -> 'Unknown command' for it
Mod is the Command key (cmd) or the Control key (ctrl).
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
WORK = Path('/Volumes/Expansion/mac-ports/blackmesa-work')
LANE = WORK / 'bms-r13-clipboard'
LAUNCH = HERE.parent / 'launch.sh'
PRIVPB = LANE / 'tools/libprivpb.dylib'
PBTOOL = LANE / 'tools/pbtool'
RETAIL_IDENTIFIER = 'com.crowbarcollective.blackmesa'
PRIVATE_IDENTIFIER = re.compile(r'com\.crowbarcollective\.par[0-9a-f]{6}')
STEAM_LOG = Path.home() / 'Library/Application Support/Steam/logs/gameprocess_log.txt'

# SDL2 scancode, keycode, KMOD bit
KEYS = {'cmd': (227, 0x40000000 | 227, 0x0400), 'ctrl': (224, 0x40000000 | 224, 0x0040)}
A, C, V, BACKSPACE, RETURN = (4, 97), (6, 99), (25, 118), (42, 8), (40, 13)


def run(*a, **k):
    return subprocess.run([str(x) for x in a], capture_output=True, text=True, **k)


# ---------------------------------------------------------------- stage

def private_identifier(stage):
    return 'com.crowbarcollective.par' + hashlib.sha256(str(stage).encode()).hexdigest()[:6]


def embedded_identifier(binary):
    out = run('codesign', '-dv', binary).stderr
    return next((l.split('=', 1)[1] for l in out.splitlines() if l.startswith('Identifier=')), '')


def metal_cache(identifier):
    return Path(run('getconf', 'DARWIN_USER_CACHE_DIR').stdout.strip()) / identifier


def make_stage(src, stage):
    if stage.exists():
        sys.exit(f'{stage} exists')
    stage.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(['cp', '-c', '-R', str(src), str(stage)], check=True)
    # No user saves in a test stage.
    for p in (stage / 'bms/save').glob('*'):
        p.unlink() if p.is_file() or p.is_symlink() else shutil.rmtree(p)
    launcher = stage / 'bms_osx'
    identifier = private_identifier(stage)
    assert PRIVATE_IDENTIFIER.fullmatch(identifier) and len(identifier) == len(RETAIL_IDENTIFIER)
    entitlements = run('codesign', '-d', '--entitlements', '-', '--xml', launcher).stdout
    data = launcher.read_bytes()
    if RETAIL_IDENTIFIER.encode() not in data:
        sys.exit('no retail identifier to replace')
    plist = stage.parent / (stage.name + '-entitlements.plist')
    plist.write_text(entitlements)
    launcher.unlink()
    launcher.write_bytes(data.replace(RETAIL_IDENTIFIER.encode(), identifier.encode()))
    launcher.chmod(0o755)
    cmd = ['codesign', '--force', '--sign', '-', '--options', 'runtime', '--identifier', identifier]
    if entitlements.strip():
        cmd += ['--entitlements', str(plist)]
    subprocess.run(cmd + [str(launcher)], check=True, capture_output=True)
    plist.unlink()
    assert embedded_identifier(launcher) == identifier and RETAIL_IDENTIFIER.encode() not in launcher.read_bytes()
    print(stage, identifier)


def remove_stage(stage):
    identifier = embedded_identifier(stage / 'bms_osx')
    if PRIVATE_IDENTIFIER.fullmatch(identifier):
        shutil.rmtree(metal_cache(identifier), ignore_errors=True)
    shutil.rmtree(stage)


def private_copy(path, text):
    """Replace a stage file (it may be a symlink into the depot) with a private one."""
    if path.is_symlink() or path.exists():
        path.unlink()
    path.write_text(text)


# ---------------------------------------------------------------- cfg

def key(down, k, mod):
    return f'testinput key {int(down)} {k[0]} {k[1]} {mod}'


def chord(m, k):
    """Modifier down, key down/up, modifier up."""
    sc, kc, bit = KEYS[m]
    return [key(1, (sc, kc), bit), 'wait 4', key(1, k, bit), 'wait 4', key(0, k, bit), 'wait 4', key(0, (sc, kc), 0), 'wait 8']


def tap(k):
    return [key(1, k, 0), 'wait 4', key(0, k, 0), 'wait 8']


def cfg(m, nonce):
    steps = ['showconsole', 'wait 120', 'testinput focus 1', 'wait 20', 'echo CLIPTEST_BEGIN']
    # control: typed text and Enter reach the input line ("Unknown command" names it)
    steps += ['clipctl', 'wait 20'] + tap(RETURN) + ['wait 40']
    # paste: the input line starts empty
    steps += chord(m, V) + ['wait 20'] + tap(RETURN) + ['wait 60', 'echo CLIPTEST_PASTE_DONE']
    # copy from the input line
    steps += chord(m, A) + tap(BACKSPACE) + ['cliptype', 'wait 20']
    steps += chord(m, A) + chord(m, C) + ['wait 30', 'echo CLIPTEST_COPYIN_DONE', 'wait 200']
    # copy from the output pane: click into it, select all, copy
    steps += ['testinput motion 640 90 0 0', 'wait 10', 'testinput button 1 1 640 90', 'wait 6', 'testinput button 0 1 640 90', 'wait 20']
    steps += chord(m, A) + chord(m, C) + ['wait 30', 'echo CLIPTEST_COPYOUT_DONE', 'wait 200', 'echo CLIPTEST_END', 'quit']
    # One alias per step keeps every line short; the hook runs once, on the menu's background map.
    # One token: an alias body can't hold quotes.
    lines = ['alias cliptest_none ""', f'alias cliptype "testinput text echo_CLIPCOPY_{nonce}"',
             f'alias clipctl "testinput text CLIPCTL_{nonce}"']
    for i, s in enumerate(steps):
        lines.append(f'alias ct{i} "{s.replace(chr(34), chr(39))}; ct{i + 1}"')
    lines.append(f'alias ct{len(steps)} ""')
    lines.append('alias cliptest_hook "alias cliptest_hook cliptest_none; wait 300; ct0"')
    return '\n'.join(lines) + '\n'


# ---------------------------------------------------------------- run

def pb(*a):
    r = run(PBTOOL, *a)
    return r.stdout if r.returncode == 0 else None


class GeneralWatch:
    """Polls the general pasteboard's changeCount (never its contents) and notes when it moves."""
    def __init__(self):
        self.t0, self.last, self.moves = time.time(), (pb('generalcount') or '').strip(), []

    def poll(self, phase):
        now = (pb('generalcount') or '').strip()
        if now != self.last:
            self.moves.append(f'{time.time() - self.t0:.1f}s {self.last}->{now} during {phase}')
            self.last = now


def wait_for(log, marker, game, deadline, watch=None):
    while time.time() < deadline and game.poll() is None:
        if watch:
            watch.poll(marker)
        if log.is_file() and marker in log.read_text(errors='replace'):
            return True
        time.sleep(0.25)
    return log.is_file() and marker in log.read_text(errors='replace')


def run_test(stage, m, out):
    stage, out = stage.resolve(), out.resolve()
    identifier = embedded_identifier(stage / 'bms_osx')
    assert PRIVATE_IDENTIFIER.fullmatch(identifier), identifier
    nonce = os.urandom(4).hex()
    name = f'com.bmsr13clip.{nonce}'
    cfgdir = stage / 'bms/cfg'
    (cfgdir / 'cliptest.cfg').write_text(cfg(m, nonce))
    manifest = cfgdir / 'skill_manifest.cfg'
    original = manifest.read_text(errors='replace') if manifest.exists() else ''
    if 'cliptest_hook' not in original:
        private_copy(manifest, original.rstrip('\n') + '\ncliptest_hook\n')
    log = stage / 'bms/console.log'
    if log.exists():
        log.unlink()
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    general_before = pb('generalcount')
    seeded = f'echo CLIPPASTE_{nonce}'
    assert run(PBTOOL, 'set', name, seeded).returncode == 0
    env = dict(os.environ, BMS_STEAMSTUB='1', BMS_EXTRA_INSERT_LIBRARIES=str(PRIVPB), BMS_TEST_PASTEBOARD=name)
    env.pop('BMS_WAIT_FOR_USER_GAME', None)
    command = [LAUNCH, stage, '-testinput', '+sv_allow_wait_command', '1', '+engine_no_focus_sleep', '0',
               '+con_enable', '1', '+exec', 'cliptest']
    (out / 'command.txt').write_text(' '.join(map(str, command)) + f'\nBMS_TEST_PASTEBOARD={name}\n')
    steam_before = STEAM_LOG.stat().st_size if STEAM_LOG.exists() else 0
    load = os.getloadavg()[0]
    result = dict(mode=m, nonce=nonce, pasteboard=name, identifier=identifier, load=round(load, 1))
    with open(out / 'stdout.log', 'wb') as stream:
        game = subprocess.Popen([str(c) for c in command], stdout=stream, stderr=subprocess.STDOUT,
                                start_new_session=True, env=env)
        try:
            deadline = time.time() + 420
            watch = GeneralWatch()
            result['begin'] = wait_for(log, 'CLIPTEST_BEGIN', game, deadline, watch)
            result['paste_marker'] = wait_for(log, 'CLIPTEST_PASTE_DONE', game, deadline, watch)
            result['copy_in_marker'] = wait_for(log, 'CLIPTEST_COPYIN_DONE', game, deadline, watch)
            result['pasteboard_after_copy_in'] = pb('get', name) if game.poll() is None else 'game exited'
            result['copy_out_marker'] = wait_for(log, 'CLIPTEST_COPYOUT_DONE', game, deadline, watch)
            result['pasteboard_after_copy_out'] = pb('get', name) if game.poll() is None else 'game exited'
            wait_for(log, 'never printed', game, deadline, watch)
            code = game.wait(timeout=max(5, deadline - time.time()))
            result['general_moves'] = watch.moves
        except subprocess.TimeoutExpired:
            game.kill()
            code = f'timeout {game.wait()}'
    result['exit'] = code
    console = log.read_text(errors='replace') if log.is_file() else ''
    if log.is_file():
        shutil.copy2(log, out / 'console.log')
    # The engine echoes the pasted command's argument on a line of its own; "> echo ..." is the console's own copy.
    result['control_typed_and_entered'] = f'CLIPCTL_{nonce}' in console.replace('"', ' ')
    result['paste_ran'] = bool(re.search(rf'^CLIPPASTE_{nonce}\s*$', console, re.M))
    result['paste_input_line'] = re.findall(rf'^> .*CLIPPASTE.*$', console, re.M)
    copied_in = result['pasteboard_after_copy_in'] or ''
    copied_out = result['pasteboard_after_copy_out'] or ''
    result['copy_in_ok'] = copied_in.strip() == f'echo_CLIPCOPY_{nonce}'
    result['copy_out_ok'] = f'CLIPPASTE_{nonce}' in copied_out and copied_out != copied_in
    if isinstance(result['pasteboard_after_copy_out'], str) and len(copied_out) > 400:
        result['pasteboard_after_copy_out'] = copied_out[:200] + ' ... ' + copied_out[-200:]
    result['general_changecount'] = [general_before and general_before.strip(), (pb('generalcount') or '').strip()]
    result['general_untouched'] = result['general_changecount'][0] == result['general_changecount'][1]
    stdout = (out / 'stdout.log').read_text(errors='replace')
    result['privpb'] = sorted(set(re.findall(r'^\[privpb\].*$', stdout, re.M)))
    result['game_wrote_general'] = 'GENERAL PASTEBOARD WRITTEN' in stdout
    result['nofocus_suppressed'] = re.findall(r'.*\[nofocus\] suppressed.*', stdout)
    steam = STEAM_LOG.read_bytes()[steam_before:].decode(errors='replace') if STEAM_LOG.exists() else ''
    result['steam_attach_lines'] = [l for l in steam.splitlines() if 'adding PID' in l]
    run(PBTOOL, 'release', name)
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))


def build():
    PRIVPB.parent.mkdir(parents=True, exist_ok=True)
    for out, src, extra in ((PRIVPB, 'privpb.m', ['-dynamiclib', '-framework', 'ApplicationServices']), (PBTOOL, 'pbtool.m', [])):
        out.unlink(missing_ok=True)   # a new file: macOS kills a signed binary that was overwritten in place
        subprocess.run(['xcrun', 'clang', '-arch', 'arm64', '-fobjc-arc', '-O2', '-Wall', '-framework', 'AppKit', *extra,
                        '-o', str(out), str(HERE / src)], check=True)
        subprocess.run(['codesign', '-f', '-s', '-', str(out)], check=True, capture_output=True)
        print(out)


def main():
    if sys.argv[1:] == ['build']:
        build()
    elif len(sys.argv) >= 2 and sys.argv[1] == 'stage' and len(sys.argv) == 4:
        make_stage(Path(sys.argv[2]), Path(sys.argv[3]).resolve())
    elif len(sys.argv) == 5 and sys.argv[1] == 'run' and sys.argv[3] in KEYS:
        run_test(Path(sys.argv[2]), sys.argv[3], Path(sys.argv[4]))
    elif len(sys.argv) == 3 and sys.argv[1] == 'remove':
        remove_stage(Path(sys.argv[2]).resolve())
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
