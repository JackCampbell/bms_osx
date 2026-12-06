#!/usr/bin/env python3
"""Lane bms-r13-loadcrash: load a save from the menu while in a map, as BlackMesaUI does (ui_leaveserver "load <save>").

usage: run.py <stage> <out-dir> [--save bms-107] [--cold] [--lldb]

Runs the stage (stage.py: private bundle id, APFS clones of the user's saves) through playtest/nofocus/launch.sh
(invisible, never focused, -nosound, offline Steam stand-in, app 480), driven by a cfg the game polls (cfg/lcctl.cfg,
as in bms-r13-savehitch's run.py). Loads <save> from the menu, plays 20 s, opens the menu, then runs
`ui_leaveserver lc_load` (lc_load = "load <save>") and waits for the map to load again.
--cold: refuse while the user's game runs; evict the stage's own save clones (evict.py) just before the reload.
--lldb: attach lldb (never launch under it) after the first load; on a crash it writes all thread stacks to
<out>/lldb.txt. Writes <out>/run.txt and <out>/console.log.
"""
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
LANE = Path('/Volumes/Expansion/mac-ports/blackmesa-work/bms-r13-loadcrash')
LAUNCH = '/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/launch.sh'
FRONTWATCH = '/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/frontwatch'
USER_GAME = '^/Volumes/.*/mac-game/game/bms_osx'

argv = sys.argv[1:]
opts = {'--save': 'bms-107'}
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
if not bundle.startswith('com.crowbarcollective.lc'):
    sys.exit(f'stage {stage} has bundle id {bundle!r}: build it with stage.py')
if subprocess.run(['pgrep', '-f', f'{stage}/bms_osx'], capture_output=True).stdout.strip():
    sys.exit(f'a game of {stage} is still running')


def user_game():
    return bool(subprocess.run(['pgrep', '-f', USER_GAME], capture_output=True).stdout.strip())


cold = '--cold' in flags
if cold and user_game():
    sys.exit("the user's game is running: no cold run now")
notes = [f'bundle id {bundle}', f'opts {opts}; flags {sorted(flags)}']

cfg = stage / 'bms' / 'cfg'
ctl = cfg / 'lcctl.cfg'
ctl.write_text('\n')
(cfg / 'lcrun.cfg').write_text('\n'.join([
    'con_timestamp 1', 'engine_no_focus_sleep 0', 'host_hitch_ms 40', f'alias lc_load "load {opts["--save"]}"',
    'alias lc_tick "wait 20; exec lcctl; lc_tick"', 'alias lc_gate_1 lc_body_1',
    'alias lc_kick "alias lc_kick; wait 5; lc_tick"', 'lc_kick',
]) + '\n')
hook = cfg / 'skill_manifest.cfg'
if hook.is_symlink():
    text0 = hook.read_text(errors='replace')
    hook.unlink()
    hook.write_text(text0)
base = '\n'.join(l for l in hook.read_text(errors='replace').splitlines() if 'lc_' not in l and 'LC_' not in l)
hook.write_text(base.rstrip() + '\necho LC_MAPLOADED\nlc_kick\n')
log = stage / 'bms' / 'console.log'
log.unlink(missing_ok=True)
env = dict(os.environ, BMS_STEAMSTUB='1', SDL_AUDIODRIVER='dummy')
watch = subprocess.Popen([FRONTWATCH, '1800'], stdout=open(out / 'frontmost.txt', 'w'), stderr=subprocess.STDOUT)
cmd = [LAUNCH, str(stage), '+exec', 'lcrun']
t0 = time.time()
p = subprocess.Popen(cmd, stdout=subprocess.DEVNULL, stderr=open(out / 'stderr.log', 'w'), start_new_session=True,
                     env=env)
dbg = None
seq = 0
timeline = []


def note(what):
    timeline.append(f'{time.time() - t0:7.1f}s {what}')


def text():
    try:
        return log.read_text(errors='replace')
    except OSError:
        return ''


def alive():
    # lldb becomes the game's tracer once attached, so don't trust wait() alone
    if dbg is None and p.poll() is not None:
        return False
    return subprocess.run(['kill', '-0', str(p.pid)], capture_output=True).returncode == 0


def wait_for(marker, timeout, count=1):
    end = time.time() + timeout
    while time.time() < end and alive():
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
    mark = f'LC_CTL_{seq}'
    defn = (f'alias lc_body_{seq} "alias lc_gate_{seq}; alias lc_gate_{seq + 1} lc_body_{seq + 1}; echo {mark}; '
            + '; '.join(commands) + '"')
    write_atomic(ctl, defn + f'\nlc_gate_{seq}\n')
    ok = wait_for(mark, timeout)
    write_atomic(ctl, '\n')
    return ok


try:
    wait_for('LC_MAPLOADED', 600)
    note('menu')
    send('echo LC_MENU', timeout=900)
    time.sleep(15)
    n0 = text().count('LC_MAPLOADED')
    send('lc_load')
    note('first load ' + str(wait_for('LC_MAPLOADED', 600, n0 + 1)))
    send('gameui_hide', 'hideconsole')
    if '--lldb' in flags:
        dbg = subprocess.Popen(['/usr/bin/lldb', '--batch', '-p', str(p.pid),
                                '-o', 'process handle SIGPIPE SIGUSR1 SIGUSR2 -n false -p true -s false',
                                '-o', 'continue', '-k', 'thread backtrace all', '-k', 'register read',
                                '-k', 'process kill'],
                               stdout=open(out / 'lldb.txt', 'w'), stderr=subprocess.STDOUT, start_new_session=True)
        time.sleep(10)
        note('lldb attached' if dbg.poll() is None else f'lldb exited {dbg.returncode}')
    time.sleep(20)
    send('gameui_activate')
    time.sleep(5)
    if cold:
        if user_game():
            note("the user's game started: reload stays warm")
        else:
            r = subprocess.run([sys.executable, '-I', str(HERE / 'evict.py'), 'evict', str(stage)],
                               capture_output=True, text=True)
            note('evict: ' + (r.stdout.strip() + r.stderr.strip())[-200:])
    n0 = text().count('LC_MAPLOADED')
    note('ui_leaveserver lc_load')
    t1 = time.time()
    send('echo LC_RELOAD', 'ui_leaveserver lc_load')
    ok = wait_for('LC_MAPLOADED', 300, n0 + 1)
    note(f'reload {ok} after {time.time() - t1:.1f} s; alive {alive()}')
    if ok:
        time.sleep(15)
        send('echo LC_DONE', 'quit')
        end = time.time() + 60
        while alive() and time.time() < end:
            time.sleep(1)
        if alive():
            note('no exit: terminating')
            os.kill(p.pid, 15)
finally:
    if dbg is not None:
        try:
            dbg.wait(60)
        except subprocess.TimeoutExpired:
            note('lldb still attached: killed')
            os.killpg(dbg.pid, 9)
            time.sleep(2)
    if alive():
        os.kill(p.pid, 9)
    watch.terminate()
    ctl.write_text('\n')
note(f'exit {p.poll()}; game alive {alive()}')
shutil.copy2(log, out / 'console.log') if log.exists() else None
t = text()
keep = [l for l in t.splitlines() if 'ui_leaveserver' in l or re.search(r'\] hitch [0-9]{4,}', l)]
(out / 'run.txt').write_text(' '.join(cmd) + '\n' + '\n'.join(notes + timeline + keep) + '\n')
print((out / 'run.txt').read_text())
