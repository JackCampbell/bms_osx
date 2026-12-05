#!/usr/bin/env python3
"""Lane bms-r13-savehitch: time `autosave` in bm_c2a5e with the user's ~200 saves in the save folder.

usage: run.py <stage> <out-dir> [--save bms-098] [--saves 3] [--gap 25] [--cold] [--trace] [--menu] [--menu-before] [--sound]
              [--io-delay MS] [--play snd1,snd2] [--menu-after S] [--double S] [-- extra launch args]

Runs the stage (stage.py) through playtest/nofocus/launch.sh (invisible, never focused, -nosound, offline Steam
stand-in, app 480); --sound: through launch-sound.sh instead (sound on, AudioQueue volume 0 via BMS_AUDIO_MUTE=1; the run
is killed unless the engine prints "AudioQueue output muted"), driven by a cfg the game polls (cfg/shctl.cfg; bms-r13-loadtime's run.py). Loads <save>, plays
30 s, then runs `autosave` --saves times, --gap seconds apart. --trace: BMS_IO_TRACE=<out>/io.trace (bms-r13-loadtime's
file-open trace). --io-delay: async_simulate_delay MS (each async I/O job sleeps up to MS) from 5 s before each save; --play: `play`
those sounds just before each save (their data loads on the async I/O thread). --double S: a second `autosave` S seconds after each one (the earlier save may still be writing).
--menu-after S: open the pause menu S seconds after each save (while it may still be writing), close it 6 s later.
--menu: open the pause menu 8 s after each save (its save list re-reads the saves); --menu-before: open and close
it just before each save.
--cold: refuse while the user's game runs; evict the stage's own save clones (evict.py) before each autosave.
Settings: host_hitch_ms 40 ([frame] hitch lines), con_timestamp 1. stdout goes to /dev/null. Writes <out>/run.txt.
"""
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
LANE = Path('/Volumes/Expansion/mac-ports/blackmesa-work/bms-r13-savehitch')
LAUNCH = '/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/launch.sh'
FRONTWATCH = '/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/frontwatch'
USER_GAME = 'mac-game/game/bms_osx'

argv = sys.argv[1:]
extra = []
if '--' in argv:
    extra = argv[argv.index('--') + 1:]
    argv = argv[:argv.index('--')]
opts = {'--save': 'bms-098', '--saves': '3', '--gap': '25', '--io-delay': '0', '--play': '', '--menu-after': '', '--double': ''}
flags, pos = set(), []
i = 0
while i < len(argv):
    if argv[i] in opts:
        opts[argv[i]] = argv[i + 1]
        i += 2
    elif argv[i].startswith('--'):
        flags.add(argv[i])
        i += 1
    else:
        pos.append(argv[i])
        i += 1
if len(pos) != 2:
    sys.exit(__doc__)
stage, out = Path(pos[0]).resolve(), Path(pos[1]).resolve()
assert str(stage).startswith(str(LANE / 'stages')) and str(out).startswith(str(LANE)), (stage, out)
out.mkdir(parents=True, exist_ok=True)
m = re.search(rb'<string>(com\.crowbarcollective\.[a-z0-9]+)</string>', (stage / 'bms_osx').read_bytes())
bundle = m.group(1).decode() if m else ''
if not bundle.startswith('com.crowbarcollective.sh'):
    sys.exit(f'stage {stage} has bundle id {bundle!r}: build it with stage.py')
if subprocess.run(['pgrep', '-f', f'{stage}/bms_osx'], capture_output=True).stdout.strip():
    sys.exit(f'a game of {stage} is still running')
cold = '--cold' in flags
if cold and subprocess.run(['pgrep', '-f', USER_GAME], capture_output=True).stdout.strip():
    sys.exit("the user's game is running: no cold run now")
notes = [f'bundle id {bundle}', f'opts {opts}; flags {sorted(flags)}; extra {extra}']

cfg = stage / 'bms' / 'cfg'
ctl = cfg / 'shctl.cfg'
ctl.write_text('\n')
(cfg / 'shrun.cfg').write_text('\n'.join([
    'con_timestamp 1', 'engine_no_focus_sleep 0', 'host_hitch_ms 40',
    'alias sh_tick "wait 20; exec shctl; sh_tick"', 'alias sh_gate_1 sh_body_1',
    'alias sh_kick "alias sh_kick; wait 5; sh_tick"', 'sh_kick',
]) + '\n')
hook = cfg / 'skill_manifest.cfg'
if hook.is_symlink():
    text0 = hook.read_text(errors='replace')
    hook.unlink()
    hook.write_text(text0)
base = '\n'.join(l for l in hook.read_text(errors='replace').splitlines() if 'sh_' not in l and 'SH_' not in l)
hook.write_text(base.rstrip() + '\necho SH_MAPLOADED\nsh_kick\n')
log = stage / 'bms' / 'console.log'
log.unlink(missing_ok=True)
env = dict(os.environ, BMS_STEAMSTUB='1', SDL_AUDIODRIVER='dummy')
if '--trace' in flags:
    env['BMS_IO_TRACE'] = str(out / 'io.trace')
watch = subprocess.Popen([FRONTWATCH, '1800'], stdout=open(out / 'frontmost.txt', 'w'), stderr=subprocess.STDOUT)
cmd = [str(HERE / 'launch-sound.sh') if '--sound' in flags else LAUNCH, str(stage)] + extra + ['+exec', 'shrun']
if '--sound' in flags:
    env['BMS_AUDIO_MUTE'] = '1'
t0 = time.time()
p = subprocess.Popen(cmd, stdout=subprocess.DEVNULL, stderr=open(out / 'stderr.log', 'w'), start_new_session=True,
                     env=env)
seq = 0
timeline = []


def note(what):
    timeline.append(f'{time.time() - t0:7.1f}s {what}')


def text():
    try:
        return log.read_text(errors='replace')
    except OSError:
        return ''


def wait_for(marker, timeout, count=1):
    end = time.time() + timeout
    while time.time() < end and p.poll() is None:
        if text().count(marker) >= count:
            return True
        time.sleep(0.2)
    return False


def write_atomic(path, body):
    tmp = path.with_name(path.name + '.tmp')
    tmp.write_text(body)
    os.replace(tmp, path)


def send(*commands, timeout=600):
    global seq
    seq += 1
    mark = f'SH_CTL_{seq}'
    defn = (f'alias sh_body_{seq} "alias sh_gate_{seq}; alias sh_gate_{seq + 1} sh_body_{seq + 1}; echo {mark}; '
            + '; '.join(commands) + '"')
    write_atomic(ctl, defn + f'\nsh_gate_{seq}\n')
    ok = wait_for(mark, timeout)
    write_atomic(ctl, '\n')
    return ok


try:
    if '--sound' in flags:
        end = time.time() + 600
        while time.time() < end and p.poll() is None and 'AudioQueue output muted' not in text():
            if 'AudioQueue' in text() or 'Failed to create AudioQueue' in text():
                break
            time.sleep(0.1)
        if 'AudioQueue output muted' not in text():
            note('no "AudioQueue output muted" line: killed')
            os.killpg(p.pid, 9)
            raise SystemExit('sound not muted')
    wait_for('SH_MAPLOADED', 600)
    note('menu')
    send('echo SH_MENU', timeout=900)
    time.sleep(20)
    n0 = text().count('SH_MAPLOADED')
    send(f'load {opts["--save"]}')
    note('load ' + str(wait_for('SH_MAPLOADED', 600, n0 + 1)))
    send('gameui_hide', 'hideconsole')
    time.sleep(30)
    for k in range(1, int(opts['--saves']) + 1):
        if cold:
            r = subprocess.run([sys.executable, '-I', str(HERE / 'evict.py'), 'evict', str(stage)],
                               capture_output=True, text=True)
            note(r.stdout.strip() + r.stderr.strip())
        if '--menu-before' in flags:
            # the user's case: pause menu open (its save list), closed, then the switch's autosave
            send(f'echo SH_PREMENU_{k}', 'gameui_activate')
            time.sleep(6)
            send('gameui_hide')
            time.sleep(2)
        if opts['--io-delay'] != '0':
            send(f'async_simulate_delay {opts["--io-delay"]}')
            time.sleep(5)
        pre = [f'play {snd}' for snd in opts['--play'].split(',') if snd]
        note(f'autosave {k}')
        send(*pre, f'echo SH_SAVE_{k}', 'autosave')
        if opts['--double']:
            time.sleep(float(opts['--double']))
            send(f'echo SH_SAVE_{k}b', 'autosave')
        if opts['--menu-after']:
            time.sleep(float(opts['--menu-after']))
            send(f'echo SH_MENU_{k}', 'gameui_activate')
            time.sleep(6)
            send('gameui_hide')
        if opts['--io-delay'] != '0':
            time.sleep(8)
            send('async_simulate_delay 0')
        if '--menu' in flags:
            time.sleep(8)
            send(f'echo SH_MENU_{k}', 'gameui_activate')
            time.sleep(6)
            send('gameui_hide')
            time.sleep(max(0, int(opts['--gap']) - 14))
        else:
            time.sleep(int(opts['--gap']))
    send('echo SH_DONE', 'quit')
    try:
        p.wait(60)
    except subprocess.TimeoutExpired:
        note('no exit: terminating')
        os.killpg(p.pid, 15)
        p.wait(30)
finally:
    if p.poll() is None:
        os.killpg(p.pid, 9)
    watch.terminate()
    ctl.write_text('\n')
note(f'exit {p.returncode}')
shutil.copy2(log, out / 'console.log') if log.exists() else None
(out / 'run.txt').write_text(' '.join(cmd) + '\n' + '\n'.join(notes + timeline) + '\n')
print((out / 'run.txt').read_text())
