#!/usr/bin/env python3
"""Menu first frame, first map load, shader warm-up and the cold bm_c2a5a walk (integration 18).

usage: menu_probe.py <int18-dir> <label> <cache-letter> [--source GAME]
Lane bms-r9-stalls2's probe: a private stage with an empty user shader cache and an embedded bundle
identifier that has no Apple Metal cache yet, run through playtest/nofocus/launch.sh with
mat_queue_mode 2, VSync off and -random_invariant. The cfg idles on the menu, loads bm_c2a5a and
walks the fixed outdoor route. Every output line is stamped with the seconds since launch.
Before and after the run it lists other games, compilers and containers (busy.json). The stage and
the Metal cache this run created are deleted. Results: <int18-dir>/evidence/<label>/; summarise
with menu_metrics.py.
"""
import argparse
import json
import os
import pty
import re
import selectors
import shutil
import subprocess
import time
import tty
from pathlib import Path

import probe

COORDS = [('1837.83 -3589.51 3712', '20 0 0'), ('1810.78 -3582.26 3056', '0 90 0'),
          ('1312 8000 1472', '0 270 0'), ('10240 2032 -2386', '0 180 0')]


def write_cfg(path):
    steps = [['wait 320', 'gameui_hide', 'noclip', 'ai_disable', 'ent_fire env_fade Kill'],
             ['setpos_exact %s' % COORDS[0][0], 'setang %s' % COORDS[0][1], 'wait 160', 'getpos',
              'jpeg r9_outdoor 90', 'wait 60'],
             ['echo R9_STEADY_START', 'bench_start r9', 'wait 650', 'bench_end', 'echo R9_STEADY_END'],
             ['echo R9_WALK_START', 'wait 40']]
    for pos, ang in COORDS[1:] + COORDS[:1]:
        steps.append(['setpos_exact %s' % pos, 'setang %s' % ang, 'wait 100', '+forward', 'wait 60',
                      '-forward', 'wait 30'])
    steps.append(['echo R9_WALK_END', 'wait 15', 'quit'])
    lines = ['alias r9_idle ""',
             'alias r9_menu0 "gameui_activate; hideconsole; fps_max 30; echo R9_MENU_BEGIN; wait 120; r9_menu1"',
             'alias r9_menu1 "jpeg r9_menu 90; wait 720; echo R9_MAP_REQUEST; fps_max 0; '
             'alias r9_hook r9_start_walk; map bm_c2a5a"',
             'alias r9_start_walk "alias r9_hook r9_idle; sv_cheats 1; notarget; god; hideconsole; fps_max 0; '
             'mat_vsync 0; r9_0"',
             'alias r9_hook r9_idle',
             '// probe.make_stage runs int18_hook after the skill manifest on every map load.',
             'alias int18_hook r9_hook']
    for i, commands in enumerate(steps):
        if i + 1 < len(steps):
            commands = commands + ['r9_%d' % (i + 1)]
        lines.append('alias r9_%d "%s"' % (i, '; '.join(commands)))
    path.write_text('\n'.join(lines) + '\n')


def busy():
    """Processes of other games, builds, test runners and containers, with their CPU share."""
    rows = subprocess.run(['ps', '-Ao', 'pid=,%cpu=,comm='], capture_output=True, text=True).stdout.splitlines()
    kinds = re.compile(r'bms_osx|srcds|clang|cc1|ld$|ninja|cmake|waf|lldb|qemu|xcodebuild|docker|wine|hl2', re.I)
    found = [r.strip() for r in rows if kinds.search(r.split(None, 2)[-1].rsplit('/', 1)[-1])]
    docker = subprocess.run(['docker', 'ps', '--format', '{{.Names}} {{.Status}}'], capture_output=True, text=True)
    return dict(load=os.getloadavg(), processes=found, containers=docker.stdout.split('\n')[:-1])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    parser.add_argument('label')
    parser.add_argument('cache_letter')
    parser.add_argument('--source', type=Path)
    args = parser.parse_args()
    assert re.fullmatch('[a-z]', args.cache_letter)
    root = args.root.resolve()
    stage = root / 'menu' / args.label / 'game'
    stage.parent.mkdir(parents=True)
    out = root / 'evidence' / args.label
    out.mkdir(parents=True)
    # Apple keys the per-application Metal cache on the identifier embedded in the executable.
    original = b'com.crowbarcollective.blackmesa'
    identifier = 'com.crowbarcollective.int18run' + args.cache_letter
    assert len(identifier) == len(original)
    cache = Path(subprocess.check_output(['getconf', 'DARWIN_USER_CACHE_DIR'], text=True).strip()) / identifier
    assert not cache.exists(), cache
    probe.make_stage(args.source or root / 'mac-game/game', stage)
    exe = stage / 'bms_osx'
    data = exe.read_bytes()
    assert original in data
    exe.write_bytes(data.replace(original, identifier.encode()))
    subprocess.run(['codesign', '--force', '--sign', '-', '--options', 'runtime', '--entitlements',
                    str(probe.HERE / 'test-entitlements.plist'), str(exe)], check=True, capture_output=True)
    bms = stage / 'bms'
    for name in ('console.log', 'glshaders.cfg'):
        (bms / name).unlink(missing_ok=True)
    write_cfg(bms / 'cfg/int18_menu.cfg')
    shutil.copy2(bms / 'cfg/int18_menu.cfg', out / 'run.cfg')
    command = [str(probe.LAUNCH), str(stage), '-port', '28742', '+clientport', '28743', '-gl_trace_frames',
               '-gl_trace_shader_links', '+engine_no_focus_sleep', '0', '+mat_queue_mode', '2',
               '+mat_vsync', '0', '+exec', 'int18_menu', '-console', '-hideconsole', '-random_invariant',
               '+r9_menu0']
    (out / 'command.json').write_text(json.dumps(command, indent=1))
    scratch = root / 'tmp'
    scratch.mkdir(exist_ok=True)
    read_fd, write_fd = pty.openpty()
    tty.setraw(write_fd)
    before = busy()
    with (out / 'frontwatch.log').open('w') as front, (out / 'stdout.log').open('wb') as log:
        watcher = subprocess.Popen([probe.LAUNCH.with_name('frontwatch'), '710'], stdout=front)
        start = time.monotonic()
        process = subprocess.Popen(command, stdout=write_fd, stderr=write_fd,
                                   env=dict(os.environ, TMPDIR=str(scratch)))
        os.close(write_fd)
        selector = selectors.DefaultSelector()
        selector.register(read_fd, selectors.EVENT_READ)
        pending = b''
        try:
            while time.monotonic() - start < 700:
                if not selector.select(0.2):
                    log.flush()
                    continue
                try:
                    chunk = os.read(read_fd, 65536)
                except OSError:
                    break
                if not chunk:
                    break
                lines = (pending + chunk).split(b'\n')
                pending = lines.pop()
                prefix = ('%9.3f ' % (time.monotonic() - start)).encode()
                for line in lines:
                    line = re.sub(rb'(Steam\s*ID:\s*)[0-9]+', rb'\1[redacted]', line)
                    log.write(prefix + line + b'\n')
        finally:
            try:
                process.wait(timeout=20)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait()
            watcher.terminate()
            watcher.wait()
            log.write(('%9.3f exit %s\n' % (time.monotonic() - start, process.returncode)).encode())
    after = busy()
    for name in ('console.log', 'glshaders.cfg', 'screenshots/r9_menu.jpg', 'screenshots/r9_outdoor.jpg'):
        if (bms / name).is_file():
            shutil.copy2(bms / name, out)
    (out / 'driver-cache.txt').write_text('\n'.join(
        str(p.relative_to(cache)) for p in cache.rglob('*') if p.is_file()))
    if cache.exists():
        shutil.rmtree(cache)
    shutil.rmtree(stage.parent)
    fronted = [l for l in (out / 'frontwatch.log').read_text().splitlines()
               if re.search(r'bms_osx|black mesa', l, re.I)]
    suppressed = [l for l in (out / 'stdout.log').read_text(errors='replace').splitlines()
                  if '[nofocus] suppressed' in l]
    (out / 'busy.json').write_text(json.dumps(dict(before=before, after=after, exit=process.returncode,
                                                   frontmost=fronted, suppressed=suppressed), indent=1))
    print('%s exit %s after %.1f s, frontmost %d, suppressed %d, metal cache files %d' % (
        args.label, process.returncode, time.monotonic() - start, len(fronted), len(suppressed),
        len((out / 'driver-cache.txt').read_text().split())))
    raise SystemExit(process.returncode or bool(fronted or suppressed))


if __name__ == '__main__':
    main()
