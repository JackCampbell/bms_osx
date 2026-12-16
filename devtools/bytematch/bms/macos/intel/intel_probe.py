#!/usr/bin/env python3
"""Cfg-driven background checks of one slice of a Black Mesa stage (Intel builds: Rosetta or an Intel Mac).

usage: intel_probe.py <arch> <source game> <scenario> [...]     scenarios: see scenario(), e.g. menu-gl bm-metal bs-emu

Each scenario is one game run through playtest/launch.sh (no focus, muted, windowed, offline
Steam stub, app 480) in a private APFS clone of <source game> whose bms_osx carries a private bundle identifier.
BMS runs cfg/skill_manifest.cfg on every map load; the clone's copy runs the alias `ip_hook`, which the scenario
cfg defines (integration 14's probe); Blue Shift's likewise in the stage's bshift folder. Results:
<lane>/evidence/<arch>-<scenario>/ (frames, console and stdout logs, result.json with the renderer and tometal's device
line).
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


METAL = ['-metal']
# -mtl_emulate_nonapple: tometal takes the paths of Intel and AMD GPUs on an Apple GPU (tometal/DESIGN.md).
EMULATE = ['-metal', '-mtl_emulate_nonapple']


def scenario(name):
    """A scenario: <route>[-gl|-metal|-emu]. Routes: menu, bm (the menu, then bm_c1a0a), bs (Blue Shift's bs_c0m0a,
    needs the stage's bshift folder), saveload (bm_c1a0a: save, load, the frame after the restore)."""
    route, _, renderer = name.partition('-')
    extra = {'': [], 'gl': ['-gl'], 'metal': METAL, 'emu': EMULATE}.get(renderer)
    if extra is None:
        sys.exit('unknown renderer in %s' % name)
    spec = dict(extra=extra, metal=bool(extra) and extra != ['-gl'])
    if route == 'menu':
        # The menu's background map load runs the hook.
        spec.update(map=None, shots=1, steps=[['wait 600', 'echo IP_READY menu'] + shot('menu')])
    elif route == 'bm':
        spec.update(map=None, shots=3, steps=[
            ['wait 600', 'echo IP_READY menu'] + shot('menu') + ['alias ip_hook ip_second', 'map bm_c1a0a']],
            second=[['wait 900', 'gameui_hide', 'echo IP_READY bm_c1a0a'] + shot('c1a0a_1') + ['wait 900'] + shot('c1a0a_2')])
    elif route == 'bs':
        spec.update(map='bs_c0m0a', game='bshift', shots=2, steps=[
            ['wait 900', 'gameui_hide', 'echo IP_READY bs_c0m0a'] + shot('bs_1') + ['wait 900'] + shot('bs_2')])
    elif route == 'saveload':
        spec.update(map='bm_c1a0a', shots=2, steps=[
            ['wait 450', 'gameui_hide', 'echo IP_READY bm_c1a0a', 'getpos'] + shot('c1a0a_before'),
            ['save ip_c1a0a', 'wait 120', 'alias ip_hook ip_second', 'echo IP_LOAD_REQUEST', 'load ip_c1a0a']],
            second=[['wait 350', 'gameui_hide', 'echo IP_RESTORED', 'getpos'] + shot('c1a0a_after')])
    else:
        sys.exit('unknown scenario %s' % name)
    return spec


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
    lines.append('alias ip_first "alias ip_hook ip_idle; volume 0; fps_max 90; ip_a0"')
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
    for game in ('bms', 'bshift'):
        # A real file in the stage (the source's is a link into the install, or a clone): the install is only read.
        manifest = stage / game / 'cfg/skill_manifest.cfg'
        if manifest.exists() and 'ip_hook' not in manifest.read_text(errors='replace'):
            text = manifest.read_text(errors='replace')
            manifest.unlink()
            manifest.write_text(text.rstrip() + '\nip_hook\n')
    return private_identifier(stage, stage.parent / (stage.name + '-scratch'))


def run(arch, stage, name):
    spec = scenario(name)
    out = LANE / 'evidence' / ('%s-%s' % (arch, name))
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    game = stage / spec.get('game', 'bms')
    if not (game / 'gameinfo.txt').is_file():
        print('SKIP %-7s %-10s no %s folder in the stage' % (arch, name, game.name), flush=True)
        return dict(arch=arch, scenario=name, passed=True, skipped=True)
    cfg = game / 'cfg'
    write_cfgs(cfg, spec)
    shutil.copy2(cfg / 'ip_def.cfg', out)
    shots = game / 'screenshots'
    shutil.rmtree(shots, ignore_errors=True)
    log = game / 'console.log'
    log.unlink(missing_ok=True)
    args = [str(LAUNCH), str(stage), '+engine_no_focus_sleep', '0', '+con_timestamp', '1', '+exec', 'ip_def']
    args += spec['extra']
    if spec['map']:
        args += ['+echo', 'IP_BEFORE_MAP', '+map', spec['map']]
    env = dict(os.environ, **ENV, BMS_ARCH=arch, BMS_GAME=str(game))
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
    for save in (game / 'save').glob('ip_*.sav'):
        shutil.copy2(save, out / save.name)
    for frame in frames:
        shutil.copy2(frame, out / frame.name)
    text = log.read_text(errors='replace') if log.exists() else ''
    (out / 'console.log').write_text(text)
    stdout = (out / 'stdout.log').read_text(errors='replace')
    focus = [l for l in (out / 'focus.log').read_text().splitlines()[1:]
             if re.search(r'bms_osx|Black Mesa', l, re.I)]
    slice_line = next((l for l in stdout.splitlines() if 'Renderer:' in l), '')
    device = next((l for l in stdout.splitlines() if 'tometal' in l and ' device ' in l), '')
    renderer_ok = ('Renderer: Metal' in slice_line) == spec['metal']
    result = dict(arch=arch, scenario=name, exit=status, seconds=round(seconds, 1), frames=len(frames),
                  expected_frames=spec['shots'], done='IP_DONE' in text, renderer=slice_line.strip(),
                  device=device.strip(), focus_events=focus,
                  passed=bool('IP_DONE' in text and status == 0 and len(frames) >= spec['shots'] and not focus
                              and renderer_ok))
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print('%-4s %-7s %-12s exit=%-7s %6.1fs frames=%d/%d %s %s' % ('PASS' if result['passed'] else 'FAIL', arch, name,
          status, seconds, len(frames), spec['shots'], slice_line.strip(), device.strip()), flush=True)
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
