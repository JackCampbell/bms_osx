#!/usr/bin/env python3
"""Cfg-driven background checks of one slice of a Black Mesa stage (Intel builds: Rosetta or an Intel Mac).

usage: intel_probe.py <arch> <source game> <scenario> [...]

Each scenario is one game run through playtest/launch.sh (no focus, muted, windowed, offline
Steam stub, app 480) in a private APFS clone of <source game> whose bms_osx carries a private bundle identifier.
BMS runs cfg/skill_manifest.cfg on every map load; the clone's copy runs the alias `ip_hook`, which the scenario
cfg defines (integration 14's probe). Results: <lane>/evidence/<arch>-<scenario>/.
"""
import hashlib
import json
import os
import re
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

# INTEL_LANE: results, the test stage and tools/ (universal no-focus shim and Steam stub, from make_kit.sh).
LANE = Path(os.environ.get('INTEL_LANE', '/Volumes/Expansion/mac-ports/blackmesa-work/bms-intel-revive'))
LAUNCH = Path(os.environ.get('INTEL_LAUNCH', Path(__file__).resolve().parents[1] / 'playtest/launch.sh'))
FRONTWATCH = Path(os.environ.get('INTEL_FRONTWATCH', '/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/frontwatch'))
RETAIL_IDENTIFIER = 'com.crowbarcollective.blackmesa'
ENV = dict(BMS_STEAMSTUB='1', BMS_STEAMSTUB_DIR=str(LANE / 'tools/steamstub'),
           BMS_NOFOCUS=str(LANE / 'tools/nofocus/libnofocus.dylib'))


def shot(name):
    return ['jpeg %s 90' % name, 'echo IP_SHOT %s' % name, 'wait 40']


def scenario(name):
    if name == 'menu':
        # The menu's background map load runs the hook.
        return dict(map=None, shots=1, steps=[['wait 400', 'echo IP_READY menu'] + shot('menu')])
    if name == 'menu-metal':
        # -metal on Intel: the launcher must log why and run OpenGL.
        return dict(map=None, shots=1, extra=['-metal'], steps=[['wait 400', 'echo IP_READY menu'] + shot('menu_metal')])
    if name == 'saveload':
        return dict(map='bm_c1a0a', shots=2, steps=[
            ['wait 450', 'gameui_hide', 'echo IP_READY bm_c1a0a', 'getpos'] + shot('c1a0a_before'),
            ['save ip_c1a0a', 'wait 120', 'alias ip_hook ip_second', 'echo IP_LOAD_REQUEST', 'load ip_c1a0a']],
            second=[['wait 350', 'gameui_hide', 'echo IP_RESTORED', 'getpos'] + shot('c1a0a_after')])
    if name == 'transition':
        # The map's own trigger_changelevel (bm_c1a0a -> bm_c1a0b, with its landmark), the input the tram's
        # arrival sends. The arrival hook empties ip_stay; it runs only if the level did not change.
        # The trigger refuses while the player is outside its transition volume (the tram's end). ip_stay records
        # that and makes the same landmark transition the trigger asks the engine for (changelevel2 with its
        # landmark: the level is saved and the player carried over).
        return dict(map='bm_c1a0a', shots=3, aliases=[
            'alias ip_nochange "echo IP_NO_CHANGE; developer 0; changelevel2 bm_c1a0b bm_c1a0a_bm_c1a0b_lm"',
            'alias ip_cleared "echo IP_STAY_CLEARED"', 'alias ip_stay ip_nochange'], steps=[
            ['wait 450', 'gameui_hide', 'echo IP_READY bm_c1a0a'] + shot('transition_a'),
            # Where the lift ride ends: above its last path_track (Lift_01_p22, -1328 1920 -232.5), inside the
            # trigger_transition volume (*166). Then the ChangeLevel input that path_track sends.
            ['setpos_exact -1328 1920 -200', 'wait 120', 'getpos'] + shot('transition_lift'),
            ['find_ent trigger_changelevel', 'developer 2', 'alias ip_hook ip_second', 'echo IP_CHANGE',
             'ent_fire bm_c1a0a_bm_c1a0b ChangeLevel', 'wait 1500', 'ip_stay']],
            second=[['alias ip_stay ip_cleared', 'developer 0', 'wait 450', 'gameui_hide', 'echo IP_ARRIVED',
                     'status', 'getpos'] + shot('transition_b')])
    sys.exit('unknown scenario %s' % name)


def write_cfgs(cfg, spec):
    lines = ['con_timestamp 1'] + spec.get('aliases', [])

    def chain(prefix, steps, tail):
        for k, step in enumerate(steps):
            following = ['%s%d' % (prefix, k + 1)] if k + 1 < len(steps) else tail
            line = 'alias %s%d "%s"' % (prefix, k, '; '.join(step + following))
            assert len(line) <= 480, line
            lines.append(line)

    done = ['ip_done']
    lines.append('alias ip_done "echo IP_DONE; wait 20; quit"')
    second = spec.get('second')
    chain('ip_a', spec['steps'], [] if second else done)
    if second:
        chain('ip_b', second, done)
        lines.append('alias ip_second "alias ip_hook ip_idle; ip_b0"')
    lines.append('alias ip_idle "echo IP_HOOK_IDLE"')
    lines.append('alias ip_first "alias ip_hook ip_idle; sv_cheats 1; notarget; god; fps_max 90; ip_a0"')
    lines.append('alias ip_hook ip_first')
    (cfg / 'ip_def.cfg').write_text('\n'.join(lines) + '\n')


def private_identifier(stage, scratch):
    """bms_osx gets a same-length private identifier (macOS keys its per-app Metal and GL caches on it)."""
    launcher = stage / 'bms_osx'
    identifier = 'com.crowbarcollective.ilr' + hashlib.sha256(str(stage).encode()).hexdigest()[:6]
    assert len(identifier) == len(RETAIL_IDENTIFIER)
    data = launcher.read_bytes()
    if identifier.encode() in data:
        return identifier
    if RETAIL_IDENTIFIER.encode() not in data:
        sys.exit('%s: no retail identifier to replace' % launcher)
    entitlements = subprocess.run(['codesign', '-d', '--entitlements', '-', '--xml', str(launcher)],
                                  capture_output=True, check=True).stdout
    scratch.mkdir(parents=True, exist_ok=True)
    plist = scratch / 'entitlements.plist'
    plist.write_bytes(entitlements)
    launcher.unlink()       # a new file: macOS kills a signed binary that was overwritten in place
    launcher.write_bytes(data.replace(RETAIL_IDENTIFIER.encode(), identifier.encode()))
    launcher.chmod(0o755)
    command = ['codesign', '--force', '--sign', '-', '--options', 'runtime', '--identifier', identifier]
    if entitlements.strip():
        command += ['--entitlements', str(plist)]
    subprocess.run(command + [str(launcher)], check=True, capture_output=True)
    if RETAIL_IDENTIFIER.encode() in launcher.read_bytes():
        sys.exit('%s: private identifier did not take' % launcher)
    return identifier


def make_stage(source, stage):
    if not stage.exists():
        subprocess.run(['cp', '-c', '-R', str(source), str(stage)], check=True)
    manifest = stage / 'bms/cfg/skill_manifest.cfg'
    if manifest.is_symlink():
        text = manifest.read_text(errors='replace')
        manifest.unlink()
        manifest.write_text(text.rstrip() + '\nip_hook\n')
    return private_identifier(stage, stage.parent / (stage.name + '-scratch'))


def run(arch, stage, name):
    spec = scenario(name)
    out = LANE / 'evidence' / ('%s-%s' % (arch, name))
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    cfg = stage / 'bms/cfg'
    write_cfgs(cfg, spec)
    shutil.copy2(cfg / 'ip_def.cfg', out)
    shots = stage / 'bms/screenshots'
    shutil.rmtree(shots, ignore_errors=True)
    log = stage / 'bms/console.log'
    log.unlink(missing_ok=True)
    args = [str(LAUNCH), str(stage), '+engine_no_focus_sleep', '0', '+con_timestamp', '1', '+exec', 'ip_def']
    args += spec.get('extra', [])
    if spec['map']:
        args += ['+echo', 'IP_BEFORE_MAP', '+map', spec['map']]
    env = dict(os.environ, **ENV, BMS_ARCH=arch)
    started = time.time()
    with open(out / 'focus.log', 'w') as focus, open(out / 'stdout.log', 'wb') as stream:
        watcher = (subprocess.Popen([str(FRONTWATCH), '900'], stdout=focus, stderr=subprocess.STDOUT)
                   if FRONTWATCH.is_file() else None)
        process = subprocess.Popen(args, stdout=stream, stderr=subprocess.STDOUT, start_new_session=True, env=env)
        status, limit = None, spec.get('timeout', 900)
        try:
            while status is None:
                status = process.poll()
                if status is None and time.time() - started > limit:
                    os.killpg(process.pid, signal.SIGKILL)
                    process.wait()
                    status = 'timeout'
                time.sleep(0.5)
        finally:
            if watcher:
                watcher.terminate()
                watcher.wait()
    seconds = time.time() - started
    frames = sorted(shots.glob('*.jpg')) if shots.is_dir() else []
    for save in (stage / 'bms/save').glob('ip_*.sav'):
        shutil.copy2(save, out / save.name)
    for frame in frames:
        shutil.copy2(frame, out / frame.name)
    text = log.read_text(errors='replace') if log.exists() else ''
    (out / 'console.log').write_text(text)
    stdout = (out / 'stdout.log').read_text(errors='replace')
    focus = [l for l in (out / 'focus.log').read_text().splitlines()[1:]
             if re.search(r'bms_osx|Black Mesa', l, re.I)]
    slice_line = next((l for l in stdout.splitlines() if 'Renderer:' in l), '')
    result = dict(arch=arch, scenario=name, exit=status, seconds=round(seconds, 1), frames=len(frames),
                  expected_frames=spec['shots'], done='IP_DONE' in text, renderer=slice_line.strip(),
                  no_change='IP_NO_CHANGE' in text, focus_events=focus,
                  passed=bool('IP_DONE' in text and status == 0 and len(frames) >= spec['shots'] and not focus))
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print('%-4s %-7s %-10s exit=%-7s %6.1fs frames=%d/%d %s' % ('PASS' if result['passed'] else 'FAIL', arch, name,
          status, seconds, len(frames), spec['shots'], slice_line.strip()), flush=True)
    return result


def main():
    arch, source, names = sys.argv[1], Path(sys.argv[2]).resolve(strict=True), sys.argv[3:]
    stage = LANE / ('test-' + arch)
    print('identifier', make_stage(source, stage), flush=True)
    results = [run(arch, stage, name) for name in names]
    sys.exit(0 if all(r['passed'] for r in results) else 1)


if __name__ == '__main__':
    sys.dont_write_bytecode = True
    main()
