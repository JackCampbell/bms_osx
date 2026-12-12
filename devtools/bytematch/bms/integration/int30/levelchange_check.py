#!/usr/bin/env python3
"""Integration 30: the level change bm_c2a1a -> bm_c2a1b from the user's own autosave, the way a player makes it.

usage: levelchange_check.py <int30-dir> <user bms folder (read)> <gl|metal> <button|driver>
The map's only trigger_changelevel to bm_c2a1b ignores touch (spawnflags 2): the lift's func_button (brush model 186,
at 827 998 304) fires it, closing the lift doors and sending ChangeLevel a second later. A private stage with the
user's saves and settings (metal: their saved renderer choice; gl: no choice saved) loads the autosave and:
  button  notes where the save puts the player (getpos, health); puts the player in front of the button (cheats only
          for that move, god so nothing kills them on the way), looks at it, presses +use and releases it. Passes
          when the engine changes level by itself, bm_c2a1b runs, and the player walks there.
  driver  lane bms-metal-fix3's refused runs, replayed: its first command block (sv_cheats 1, god) was lost, so
          setpos_exact did nothing and the player stayed where they were. Without sv_cheats: setpos_exact to the
          route's end, then ent_fire ChangeLevel twice. Then, with cheats, the real button. Records what each prints
          (a refused trigger stays latched until the map is loaded again, as in the retail code), then loads the
          autosave again and presses the button: that must change level.
The game is driven by a cfg only (skill_manifest.cfg runs a hook on every map load). Results:
<int30-dir>/evidence/levelchange/<renderer>-<mode>/.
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
import identity  # noqa: E402
import seed  # noqa: E402

# In front of the button, which faces -y: the eye (z + 64) a little above it, one unit over the floor (world brushes:
# z 256). A spot in solid makes setpos_exact switch noclip on, and Black Mesa takes no +use while airborne.
SPOT = 'setpos_exact 827 956 257'
AIM = 'setang 21 90 0'
LEFT_OUT = r"\[tometal\] pipeline left out of archive .*expecting 'fragment' stage.*"


def chain(prefix, steps):
    lines = []
    for k, step in enumerate(steps):
        following = ['%s%d' % (prefix, k + 1)] if k + 1 < len(steps) else []
        line = 'alias %s%d "%s"' % (prefix, k, '; '.join(step + following))
        assert len(line) <= 480, line
        lines.append(line)
    return lines


def say(tag):
    return ['echo I30_%s' % tag, 'status', 'getpos', 'ent_dump !player', 'wait 60']


def press(tag):
    """Move in front of the button and press +use. The map load that follows runs the arrival hook, which empties
    i30_stay_<tag>; that alias runs only when the level did not change."""
    return [['sv_cheats 1', 'wait 20', 'god', 'wait 20', 'gameui_hide', 'hideconsole'],
            ['wait 60', SPOT, 'wait 200', AIM, 'wait 100'],
            say('AT_BUTTON_' + tag) + ['jpeg i30_button_%s 92' % tag, 'wait 60'],
            ['developer 2', 'wait 10'],
            ['alias i30_hook i30_arrive', 'echo I30_PRESS_%s' % tag, '+use', 'wait 15', '-use', 'wait 200', 'developer 0'],
            ['wait 1500', 'i30_stay_%s' % tag]]


def script(mode):
    arrive = [['wait 600', 'sv_cheats 1', 'wait 20', 'god', 'gameui_hide', 'hideconsole'],
              ['wait 100'] + say('ARRIVED') + ['jpeg i30_arrived 92', 'wait 60'],
              ['wait 900'] + say('LATER') + ['jpeg i30_later 92', 'wait 60'],
              ['+back', '+jump', 'wait 40', '-jump', 'wait 60', '-back'] + say('MOVED'),
              ['mtl_mem', 'echo I30_DONE', 'wait 30', 'quit']]
    first = [['wait 600', 'gameui_hide', 'hideconsole', 'wait 100'],
             say('SAVE_SPOT') + ['jpeg i30_save 92', 'wait 60']]
    stay_a = [['echo I30_NO_CHANGE_A'] + say('STAYED_A')]
    if mode == 'button':
        first += press('A')
        stay_a += [['echo I30_DONE', 'wait 30', 'quit']]
    else:
        first += [['echo I30_NOCHEATS', 'setpos_exact 768 800 80', 'wait 100'] + say('AFTER_SETPOS'),
                  ['echo I30_FIRE_1', 'ent_fire c2a1a_c2a1b_changelevel ChangeLevel', 'wait 200'] + say('FIRED_1'),
                  ['echo I30_FIRE_2', 'ent_fire c2a1a_c2a1b_changelevel ChangeLevel', 'wait 200'] + say('FIRED_2')]
        first += press('A')
        # The latched trigger changes nothing: load the autosave again and press the button on the fresh map.
        stay_a += [['alias i30_hook i30_reload', 'load autosave'], ['wait 3000', 'i30_noreload']]
    reload_ = [['wait 600', 'gameui_hide', 'hideconsole']] + press('B')
    stay_b = [['echo I30_NO_CHANGE_B'] + say('STAYED_B') + ['echo I30_DONE', 'wait 30', 'quit']]
    lines = ['con_timestamp 1', 'engine_no_focus_sleep 0', 'sv_allow_wait_command 1', 'fps_max 90',
             'alias i30_idle "echo I30_HOOK_IDLE"']
    for prefix, steps in (('i30_f', first), ('i30_r', reload_), ('i30_a', arrive), ('i30_x', stay_a),
                          ('i30_y', stay_b)):
        lines += chain(prefix, steps)
    # A hook runs once; skill_manifest.cfg runs three times per map load.
    lines += ['alias i30_stay_A i30_x0', 'alias i30_stay_B i30_y0',
              'alias i30_noreload "echo I30_FAIL_RELOAD; wait 30; quit"',
              'alias i30_first "alias i30_hook i30_idle; i30_f0"',
              'alias i30_reload "alias i30_hook i30_idle; alias i30_noreload echo; i30_r0"',
              'alias i30_arrive "alias i30_hook i30_idle; alias i30_stay_A echo; alias i30_stay_B echo; i30_a0"',
              'alias i30_hook i30_first']
    return '\n'.join(lines) + '\n'


def state(text, tag):
    match = re.search(r': I30_%s(?!\w)' % tag, text)
    if not match:
        return None
    tail = re.split(r': I30_', text[match.end():])[0]
    pos = re.search(r'setpos ([-\d.]+) ([-\d.]+) ([-\d.]+);', tail)
    health = re.search(r'\bhealth: (-?\d+)', tail)
    mapname = re.search(r'map\s*:\s*(\w+) at:', tail)
    return dict(map=mapname and mapname[1], pos=pos and [float(v) for v in pos.groups()],
                health=health and int(health[1]))


def main():
    if len(sys.argv) != 5 or sys.argv[3] not in ('gl', 'metal') or sys.argv[4] not in ('button', 'driver'):
        sys.exit(__doc__)
    root, user = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
    renderer, mode = sys.argv[3], sys.argv[4]
    name = '%s-%s' % (renderer, mode)
    stage, out = root / ('s-lc-' + name), root / 'evidence/levelchange' / name
    (root / 'tmp').mkdir(exist_ok=True)
    seed.clone(identity.source(root), stage)
    seed.user_data(stage, user, 'saved' if renderer == 'metal' else None, saves=True)
    out.mkdir(parents=True)
    bms = stage / 'bms'
    if renderer == 'metal':
        assert not seed.metal_cache(stage).exists()
    autosave = bms / 'save/autosave.sav'
    original = (autosave.stat().st_size, int(autosave.stat().st_mtime))
    probe.private_copy(bms / 'cfg/skill_manifest.cfg', 'i30_hook\n')
    (bms / 'cfg/i30_lc.cfg').write_text(script(mode))
    shutil.copy2(bms / 'cfg/i30_lc.cfg', out)
    (bms / 'cfg/i30_boot.cfg').write_text('alias i30_hook ""\nexec i30_lc\n')
    shutil.rmtree(bms / 'screenshots', ignore_errors=True)
    (bms / 'console.log').unlink(missing_ok=True)
    port = 29300 + 2 * (('gl', 'metal').index(renderer) * 2 + ('button', 'driver').index(mode))
    command = [str(probe.LAUNCH), str(stage), '-port', str(port), '+clientport', str(port + 1),
               '+con_timestamp', '1', '+exec', 'i30_boot', '+load', 'autosave']
    (out / 'command.json').write_text(json.dumps(command, indent=1))
    load = [os.getloadavg()[0]]
    with open(out / 'stdout.log', 'wb') as stream, open(out / 'frontwatch.log', 'w') as front:
        watcher = subprocess.Popen([str(root / 'tools/frontpid'), '1900'], stdout=front)
        started = time.time()
        game = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT, start_new_session=True,
                                env=dict(os.environ, BMS_STEAMSTUB='1', TMPDIR=str(root / 'tmp')))
        try:
            status = game.wait(timeout=1800)
        except subprocess.TimeoutExpired:
            os.killpg(game.pid, signal.SIGKILL)
            game.wait()
            status = 'timeout'
        finally:
            watcher.kill()
            watcher.wait()
    load.append(os.getloadavg()[0])
    log = bms / 'console.log'
    text = log.read_text(errors='replace') if log.is_file() else ''
    (out / 'console.log').write_text(text)
    stdout = (out / 'stdout.log').read_text(errors='replace')
    both = stdout + text
    for jpg in (bms / 'screenshots').glob('i30_*.jpg'):
        shutil.copy2(jpg, out / jpg.name)
    if status != 0:
        time.sleep(20)
    tags = ['SAVE_SPOT', 'AFTER_SETPOS', 'FIRED_1', 'FIRED_2', 'AT_BUTTON_A', 'STAYED_A', 'AT_BUTTON_B', 'STAYED_B',
            'ARRIVED', 'LATER', 'MOVED']
    ordered = [m for m in re.findall(
        r'(I30_(?:SAVE_SPOT|NOCHEATS|FIRE_\d|PRESS_\w|NO_CHANGE_\w|ARRIVED|LATER|MOVED|DONE|FAIL_RELOAD)\b'
        r'|---- Host_Changelevel ----|Player isn\'t in [^\n]*|Loading game from save/\S+|godmode \w+'
        r'|Can\'t use cheat[^\n]*|player died[^\n]*)', text) if m]
    result = dict(
        renderer=sorted(set(re.findall(r'^Renderer: .*$', stdout, re.M))), mode=mode, exit=status,
        seconds=round(time.time() - started, 1), autosave=dict(size=original[0], mtime=time.strftime(
            '%Y-%m-%d %H:%M:%S', time.localtime(original[1]))),
        states={t: state(text, t) for t in tags if state(text, t)}, events=ordered,
        shots=sorted(f.name for f in out.glob('*.jpg')),
        problems=sorted({l for l in re.findall(
            r'.*(?:Host_Error|GL_INVALID|GL error 0x[1-9a-f]|failed assertion|\[tometal\].*(?:fail|error)).*', both, re.I)
            if not re.search(LEFT_OUT, l) and not identity.zero_failures_only(l)})[:20],
        suppressed=re.findall(r'.*\[nofocus\] suppressed.*', stdout),
        frontmost=[l for l in (out / 'frontwatch.log').read_text().splitlines()
                   if l.split()[1:2] == [str(game.pid)]],
        crash_reports=probe.crash_reports(started - 5, game.pid), load=[round(v, 1) for v in load],
        identifier=probe.test_identifier(stage).decode())
    expected = 'Renderer: %s' % ('Metal (saved setting)' if renderer == 'metal' else 'OpenGL (default)')
    states = result['states']
    pressed = 'A' if mode == 'button' else 'B'
    arrived = bool(states.get('MOVED') and states['MOVED']['map'] == 'bm_c2a1b' and states.get('LATER')
                   and states['MOVED']['pos'] != states['LATER']['pos'])
    after = text.split('I30_PRESS_%s' % pressed, 1)[-1] if 'I30_PRESS_%s' % pressed in text else ''
    changed = '---- Host_Changelevel ----' in after
    noclip = 'noclip ON' in text
    ok = (status == 0 and result['renderer'] == [expected] and changed and arrived and not result['problems'] and not noclip
          and not result['suppressed'] and not result['frontmost'] and not result['crash_reports'])
    result.update(changed_level_by_button=changed, walked_on_c2a1b=arrived, noclip=noclip, passed=bool(ok))
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))
    sys.exit(0 if ok else 1)


if __name__ == '__main__':
    main()
