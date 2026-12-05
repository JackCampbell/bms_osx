#!/usr/bin/env python3
"""Lane bms-r13-soundhitch: explosions (and gunfire) on one of the user's saves, sound on but muted.

usage: boom.py <stage> <out-dir> <save> [--booms N] [--gap S] [--kind boom|barrel|mix] [--fire S] [--sample S]
               [--evict] [--flush] [--capture] [--mutecheck] [-- extra launch args, e.g. -gl]

Runs the stage through the lane's launch-sound.sh: launch.sh (invisible, unfocused, offline Steam stand-in, app 480)
without -nosound, with BMS_AUDIO_MUTE=1, which sets the AudioQueue's volume to 0 (nothing reaches the speakers) while
the real mixer runs at the device's rate. --capture also writes the mix to <out>/mix.wav (BMS_AUDIO_CAPTURE); in
int39's engine that capture writes and flushes the file from the main thread, which stalls the sound segment on the
busy USB disk, so timing runs go without it. --mutecheck: stop unless the engine logs "output muted".

After the save loads: sv_cheats, god, notarget, a look down at the floor in front, then --booms explosions --gap
seconds apart (default 6 x 4 s): env_explosion (boom), an explosive oil drum broken by ent_fire (barrel), or
alternating (mix). Then --fire seconds of +attack (gunfire). --evict drops the stage's own sound files from the file
cache (evict.py) after the load, before the first explosion; --flush does that and snd_async_flush (the engine's
loaded sound data) before every explosion, so each one's sounds load cold. --sample S runs `sample` (1 ms) for S seconds from 1 s
before the first explosion.

Settings as the user plays: 1920x1200 window, mat_antialias 8, mat_queue_mode 2, vsync off. host_hitch_ms 40 (the
engine's [frame] hitch lines), snd_async_spew_blocking 2 (a line for every forced wait on an async sound read).
stdout goes to /dev/null (bms-r12-playhitch: its flushes stall on the USB disk). summary.py writes summary.txt.
"""
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
LANE = Path('/Volumes/Expansion/mac-ports/blackmesa-work/bms-r13-soundhitch')
LAUNCH = LANE / 'launch-sound.sh'
FRONTWATCH = '/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/frontwatch'
BLOCK_TIMEOUT = 60.0
LOADWAIT = 400.0

argv = sys.argv[1:]
extra = []
if '--' in argv:
    extra = argv[argv.index('--') + 1:]
    argv = argv[:argv.index('--')]
opts = {'--booms': '6', '--gap': '4', '--kind': 'boom', '--fire': '0', '--sample': '0'}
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
stage, out, save = Path(pos[0]).resolve(), Path(pos[1]).resolve(), pos[2]
out.mkdir(parents=True, exist_ok=True)
assert str(out).startswith(str(LANE))

exe = (stage / 'bms_osx').read_bytes()
m = re.search(rb'<string>(com\.crowbarcollective\.[a-z0-9]+)</string>', exe)
bundle = m.group(1).decode() if m else ''
if not bundle.startswith('com.crowbarcollective.sh'):
    sys.exit(f'stage {stage} has bundle id {bundle!r}: build it with stage.py')
if subprocess.run(['pgrep', '-f', f'{stage}/bms_osx'], capture_output=True).stdout.strip():
    sys.exit(f'a game of {stage} is still running')
notes = [f'bundle id {bundle}', f'save {save}; opts {opts}; flags {sorted(flags)}; extra {extra}']
saves, orig = stage / 'bms' / 'save', stage / 'bms' / 'save.sh-orig'
if not orig.exists():
    shutil.copytree(saves, orig)
shutil.rmtree(saves, ignore_errors=True)
shutil.copytree(orig, saves)

cfg = stage / 'bms' / 'cfg'
ctl = cfg / 'shctl.cfg'
ctl.write_text('\n')
(cfg / 'shrun.cfg').write_text('\n'.join([
    'con_timestamp 1', 'engine_no_focus_sleep 0', 'snd_mute_losefocus 0', 'mat_vsync 0', 'mtl_hitch_ms 50',
    'host_hitch_ms 40', 'snd_async_spew_blocking 2', 'mat_queue_mode 2', 'mat_antialias 8',
    'mat_setvideomode 1920 1200 1 0',
    'alias sh_tick "wait 20; exec shctl; sh_tick"', 'alias sh_gate_1 sh_body_1',
    'alias sh_kick "alias sh_kick; wait 300; sh_tick"',
]) + '\n')
hook = cfg / 'skill_manifest.cfg'
if hook.is_symlink():
    text = hook.read_text(errors='replace')
    hook.unlink()
    hook.write_text(text)
base = '\n'.join(l for l in hook.read_text(errors='replace').splitlines() if 'sh_' not in l and 'SH_' not in l)
hook.write_text(base.rstrip() + '\necho SH_MAPLOADED\nsh_kick\n')
log = stage / 'bms' / 'console.log'
log.unlink(missing_ok=True)
mix = out / 'mix.wav'
mix.unlink(missing_ok=True)
env = dict(os.environ, BMS_AUDIO_MUTE='1', BMS_STEAMSTUB='1')
env.pop('BMS_AUDIO_CAPTURE', None)
if '--capture' in flags:
    env['BMS_AUDIO_CAPTURE'] = str(mix)
watch = subprocess.Popen([FRONTWATCH, '1800'], stdout=open(out / 'frontmost.txt', 'w'), stderr=subprocess.STDOUT)
cmd = [str(LAUNCH), str(stage)] + extra + ['+exec', 'shrun', '+load', save]
load0 = os.getloadavg()
others0 = subprocess.run(['pgrep', '-fl', 'bms_osx|hl2_osx'], capture_output=True, text=True).stdout.strip().splitlines()
t0 = time.time()
p = subprocess.Popen(cmd, stdout=subprocess.DEVNULL, stderr=open(out / 'stderr.log', 'w'), start_new_session=True,
                     env=env)
seq = 0
timeline = []
sampler = None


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
        time.sleep(0.1)
    return False


def write_atomic(path, body):
    tmp = path.with_name(path.name + '.tmp')
    tmp.write_text(body)
    os.replace(tmp, path)


def send(*commands, timeout=BLOCK_TIMEOUT):
    global seq
    seq += 1
    mark = f'SH_CTL_{seq}'
    body = '; '.join(commands)
    defn = f'alias sh_body_{seq} "alias sh_gate_{seq}; alias sh_gate_{seq + 1} sh_body_{seq + 1}; {body}; echo {mark}"'
    write_atomic(ctl, defn + f'\nsh_gate_{seq}\n')
    ok = wait_for(mark, timeout)
    if not ok and p.poll() is None:
        note(f'block {seq} did not run: sent again')
        write_atomic(ctl, defn + f'\nalias sh_gate_{seq} sh_body_{seq}\nsh_gate_{seq}\n')
        ok = wait_for(mark, 30)
    write_atomic(ctl, '\n')
    return ok


def god_on():
    for _ in range(4):
        states = re.findall(r'godmode (ON|OFF)', text())
        if states and states[-1] == 'ON':
            return True
        send('god')
        end = time.time() + 30
        while time.time() < end and p.poll() is None and len(re.findall(r'godmode (ON|OFF)', text())) <= len(states):
            time.sleep(0.5)
    return re.findall(r'godmode (ON|OFF)', text())[-1:] == ['ON']


try:
    # The engine's line proves the muted AudioQueue path is the one in use (no OpenAL fallback, no -nosound).
    # int39's engine prints it only with --capture; this lane's prints "AudioQueue output muted" too.
    if '--capture' in flags or '--mutecheck' in flags:
        if not wait_for('output muted', 120):
            note('no "output muted" line within 120 s: stopped')
            raise SystemExit
    ok = wait_for('SH_MAPLOADED', LOADWAIT)
    note(f'{save} loaded: {ok}')
    if not ok:
        raise SystemExit
    time.sleep(3)
    ok = False
    for _ in range(4):
        if send('sv_cheats 1', 'gameui_hide'):
            ok = True
            break
    if not ok or not god_on():
        note('sv_cheats or god did not take: stopped')
        raise SystemExit
    send('notarget', 'getpos', 'cl_pitchdown 89', 'setang 40 0 0' if '--keepyaw' not in flags else 'echo keepyaw')
    if '--evict' in flags:
        r = subprocess.run([sys.executable, '-I', str(HERE / 'evict.py'), 'evict', str(stage)], capture_output=True,
                           text=True)
        note('evict: ' + (r.stdout + r.stderr).strip())
    time.sleep(4)
    nb, gap = int(opts['--booms']), float(opts['--gap'])
    if float(opts['--sample']) > 0:
        sampler = subprocess.Popen(['sample', str(p.pid), opts['--sample'], '1', '-mayDie', '-file',
                                    str(out / 'samples.txt')], stdout=subprocess.DEVNULL, stderr=open(out / 'sample.log', 'w'))
        note(f"sampling {opts['--sample']} s")
        time.sleep(1)
    for k in range(nb):
        kind = opts['--kind'] if opts['--kind'] != 'mix' else ('boom', 'barrel')[k % 2]
        if '--flush' in flags:
            # every explosion cold: drop the engine's loaded sound data and the stage's sound files from the file cache
            send('snd_async_flush')
            subprocess.run([sys.executable, '-I', str(HERE / 'evict.py'), 'evict', str(stage)], capture_output=True)
            time.sleep(0.5)
        if kind == 'boom':
            send(f'echo SH_BOOM_{k}_boom', 'ent_create env_explosion targetname shboom iMagnitude 100',
                 'ent_fire shboom explode')
        else:
            send(f'echo SH_BOOM_{k}_barrel',
                 'ent_create prop_physics targetname shbarrel model models/props_c17/oildrum001_explosive.mdl',
                 'wait 10', 'ent_fire shbarrel break')
        note(f'boom {k} ({kind})')
        time.sleep(gap)
    if float(opts['--fire']) > 0:
        send('echo SH_FIRE', 'impulse 101', '+attack')
        note('fire')
        time.sleep(float(opts['--fire']))
        send('-attack', 'echo SH_FIREEND')
    send('echo SH_END')
    note('quit')
    send('quit', timeout=30)
    end = time.time() + 120
    while p.poll() is None and time.time() < end:
        time.sleep(1)
finally:
    if p.poll() is None:
        note('no quit within 120 s: killed')
        p.kill()
    rc = p.wait()
    watch.terminate()
    if sampler is not None:
        try:
            sampler.wait(timeout=300)	# symbolicating the game takes a while; killing it loses the file
        except subprocess.TimeoutExpired:
            sampler.kill()
    hook.write_text(base.rstrip() + '\n')
    ctl.unlink(missing_ok=True)
    (cfg / 'shrun.cfg').unlink(missing_ok=True)
    if log.exists():
        log.replace(out / 'console.log')
    others = [l for l in others0 if str(stage) not in l]
    notes.append(f'load at start {load0[0]:.1f} {load0[1]:.1f} {load0[2]:.1f}; at end {os.getloadavg()[0]:.1f}; '
                 f'other games at start: {len(others)} ({"; ".join(o[:110] for o in others)})')
    (out / 'run.txt').write_text(' '.join(cmd) + f'\nexit {rc} after {time.time() - t0:.0f}s\n' + '\n'.join(notes)
                                 + '\n' + '\n'.join(timeline) + '\n')
    st = subprocess.run([sys.executable, '-I', str(HERE / 'summary.py'), str(out)], capture_output=True, text=True)
    (out / 'summary.txt').write_text(st.stdout + st.stderr)
    print((out / 'run.txt').read_text() + st.stdout + st.stderr, end='')
