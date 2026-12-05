#!/usr/bin/env python3
"""Lane bms-r13-loadtime: one timed run: a save load, then the level change bm_c2a5c -> bm_c2a5d.

usage: run.py <stage> <out-dir> [--save bms-091] [--cold] [--trace] [--menu] [--after S] [--prefetch 0|1] [--threads N]
              [-- extra launch args, e.g. -gl]

Runs the stage (stage.py) through playtest/nofocus/launch.sh (invisible, never focused, -nosound, offline Steam
stand-in, app 480). Steps, each driven by a cfg the game polls (cfg/ltctl.cfg) or by the map-load hook
(skill_manifest.cfg):
  1. at the menu, `load <save>` (the user's save in bm_c2a5c);
  2. --after seconds of play (default 30), a jpeg of the arrival pose;
  3. `changelevel2 bm_c2a5d c2a5c_c2a5d_landmark` (what the map's trigger_changelevel runs);
  4. --after seconds of play, a jpeg, quit.
Each step execs a marker cfg (lt_t0_<n> before the command, lt_t1_<n> from the map-load hook, lt_t2_<n> ten frames
later), so with --trace (BMS_IO_TRACE, vpklib/vpkprefetch_osx.cpp) the trace's opens time each load to the ms.
--cold: refuse while the user's game (any intNN/mac-game) runs; evict the stage's content clones (evict.py) first.
Settings: host_hitch_ms 40 ([frame] hitch lines), con_timestamp 1, mat_vsync 0, engine_no_focus_sleep 0.
stdout goes to /dev/null (bms-r12-playhitch: its flushes stall on the USB disk). Writes <out>/run.txt.
"""
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
LANE = Path('/Volumes/Expansion/mac-ports/blackmesa-work/bms-r13-loadtime')
LAUNCH = '/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/launch.sh'
FRONTWATCH = '/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/frontwatch'
USER_GAME = 'mac-game/game/bms_osx'  # the user's game from any integration folder (int39, int40, ...)
BLOCK_TIMEOUT = 400.0  # menu frames can take seconds each while Metal pipelines load on a busy machine
LOAD_TIMEOUT = 400.0

argv = sys.argv[1:]
extra = []
if '--' in argv:
    extra = argv[argv.index('--') + 1:]
    argv = argv[:argv.index('--')]
opts = {'--save': 'bms-091', '--after': '30', '--prefetch': '1', '--threads': ''}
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
exe = (stage / 'bms_osx').read_bytes()
m = re.search(rb'<string>(com\.crowbarcollective\.[a-z0-9]+)</string>', exe)
bundle = m.group(1).decode() if m else ''
if not bundle.startswith('com.crowbarcollective.lt'):
    sys.exit(f'stage {stage} has bundle id {bundle!r}: build it with stage.py')
if subprocess.run(['pgrep', '-f', f'{stage}/bms_osx'], capture_output=True).stdout.strip():
    sys.exit(f'a game of {stage} is still running')
notes = [f'bundle id {bundle}', f'opts {opts}; flags {sorted(flags)}; extra {extra}']
if '--cold' in flags:
    if subprocess.run(['pgrep', '-f', USER_GAME], capture_output=True).stdout.strip():
        sys.exit('the user\'s game is running: no cold run now')
    r = subprocess.run([sys.executable, '-I', str(HERE / 'evict.py'), 'evict', str(stage)], capture_output=True,
                       text=True, check=True)
    notes.append(r.stdout.strip())
r = subprocess.run([sys.executable, '-I', str(HERE / 'evict.py'), 'resident', str(stage)], capture_output=True,
                   text=True, check=True)
notes.append('before: ' + r.stdout.strip())

cfg = stage / 'bms' / 'cfg'
ctl = cfg / 'ltctl.cfg'
ctl.write_text('\n')
for n in range(1, 4):
    for k in range(3):
        (cfg / f'lt_t{k}_{n}.cfg').write_text(f'echo LT_T{k}_{n}\n')
(cfg / 'ltrun.cfg').write_text('\n'.join([
    'con_timestamp 1', 'engine_no_focus_sleep 0', 'mat_vsync 0', 'host_hitch_ms 40',
    'alias lt_tick "wait 20; exec ltctl; lt_tick"', 'alias lt_gate_1 lt_body_1',
    'alias lt_noarm "echo LT_NOARM"', 'alias lt_arrive lt_noarm', 'alias lt_kick "alias lt_kick; wait 5; lt_tick"',
    'lt_kick',
]) + '\n')
hook = cfg / 'skill_manifest.cfg'
if hook.is_symlink():
    text = hook.read_text(errors='replace')
    hook.unlink()
    hook.write_text(text)
base = '\n'.join(l for l in hook.read_text(errors='replace').splitlines() if 'lt_' not in l and 'LT_' not in l)
hook.write_text(base.rstrip() + '\necho LT_MAPLOADED\nlt_arrive\nlt_kick\n')
log = stage / 'bms' / 'console.log'
log.unlink(missing_ok=True)
for j in (stage / 'bms').glob('lt_*.jpg'):
    j.unlink()
for sub in ('screenshots',):
    shutil.rmtree(stage / 'bms' / sub, ignore_errors=True)
env = dict(os.environ, BMS_STEAMSTUB='1', SDL_AUDIODRIVER='dummy', BMS_PREFETCH=opts['--prefetch'])
if opts['--threads']:
    env['BMS_PREFETCH_THREADS'] = opts['--threads']
if '--trace' in flags:
    env['BMS_IO_TRACE'] = str(out / 'io.trace')
watch = subprocess.Popen([FRONTWATCH, '1800'], stdout=open(out / 'frontmost.txt', 'w'), stderr=subprocess.STDOUT)
cmd = [LAUNCH, str(stage)] + extra + ['+exec', 'ltrun']
load0 = os.getloadavg()
others0 = subprocess.run(['pgrep', '-fl', 'bms_osx|hl2_osx'], capture_output=True, text=True).stdout.strip().splitlines()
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


def send(*commands, timeout=BLOCK_TIMEOUT):
    global seq
    seq += 1
    mark = f'LT_CTL_{seq}'
    body = '; '.join(commands)
    defn = f'alias lt_body_{seq} "alias lt_gate_{seq}; alias lt_gate_{seq + 1} lt_body_{seq + 1}; echo {mark}; {body}"'
    write_atomic(ctl, defn + f'\nlt_gate_{seq}\n')
    ok = wait_for(mark, timeout)
    write_atomic(ctl, '\n')
    return ok


def load_step(n, *commands):
    """Run commands that load a map; the hook marks the end of the load (lt_t1_n) and ten frames later (lt_t2_n)."""
    count = text().count('LT_MAPLOADED')
    # The alias text would need nested quotes inside the ctl body's alias; it goes in its own cfg instead.
    (cfg / f'lt_arm_{n}.cfg').write_text(f'alias lt_arrive "exec lt_t1_{n}; wait 10; exec lt_t2_{n}; alias lt_arrive lt_noarm"\n')
    note(f'step {n}: {commands}')
    if not send(f'exec lt_arm_{n}', f'exec lt_t0_{n}', *commands):
        note(f'step {n}: block not run')
        return False
    ok = wait_for('LT_MAPLOADED', LOAD_TIMEOUT, count + 1) and wait_for(f'LT_T2_{n}', 120)
    note(f'step {n}: loaded {ok}')
    return ok


def play(tag, seconds):
    end = time.time() + seconds
    while time.time() < end and p.poll() is None:
        time.sleep(0.5)
    send(f'jpeg lt_{tag} 92', 'wait 30')
    note(f'jpeg {tag}')


try:
    if not wait_for('LT_MAPLOADED', 400) and p.poll() is None:
        note('no menu map load seen; continuing')
    note('menu')
    if not send('echo LT_MENU', timeout=900):
        note('the menu never ran a command block')
    # The menu map keeps creating Metal pipelines for a while (seconds each on a busy machine); start the timed loads
    # once no new pipeline line has appeared for 15 s (at most 300 s), so the loads time loading, not the menu.
    end = time.time() + 300
    last, since = -1, time.time()
    while time.time() < end and p.poll() is None:
        n = text().count('[tometal] pipeline')
        if n != last:
            last, since = n, time.time()
        elif time.time() - since >= 15:
            break
        time.sleep(1)
    note('menu settled')
    after = float(opts['--after'])
    if load_step(1, f'load {opts["--save"]}'):
        send('gameui_hide', 'hideconsole')
        play('c2a5c', after)
        if load_step(2, 'changelevel2 bm_c2a5d c2a5c_c2a5d_landmark'):
            send('gameui_hide', 'hideconsole')
            play('c2a5d', after)
            if '--menu' in flags:
                # the pause menu twice (its save list reads the saves: lt_t0_3..lt_t1_3, then lt_t1_3..lt_t2_3)
                send('exec lt_t0_3', 'gameui_activate')
                time.sleep(8)
                send('gameui_hide', 'wait 30', 'exec lt_t1_3', 'gameui_activate')
                time.sleep(8)
                send('gameui_hide', 'wait 30', 'exec lt_t2_3')
                note('menu twice')
    send('echo LT_DONE', 'quit')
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
r = subprocess.run([sys.executable, '-I', str(HERE / 'evict.py'), 'resident', str(stage)], capture_output=True,
                   text=True, check=True)
notes.append('after: ' + r.stdout.strip())
shutil.copy2(log, out / 'console.log') if log.exists() else None
for j in (stage / 'bms').rglob('lt_*.jpg'):
    shutil.copy2(j, out / j.name)
others = [l for l in others0 if str(stage) not in l]
notes.append(f'machine load at start {load0[0]:.1f} {load0[1]:.1f} {load0[2]:.1f}; at end {os.getloadavg()[0]:.1f}; '
             f'other games at start: {len(others)} ({"; ".join(others)})')
(out / 'run.txt').write_text(' '.join(cmd) + '\n' + '\n'.join(notes + timeline) + '\n')
print((out / 'run.txt').read_text())
