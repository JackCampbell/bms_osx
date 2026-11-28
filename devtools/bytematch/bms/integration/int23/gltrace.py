#!/usr/bin/env python3
"""GL errors through a map load, traced call by call and read as a pending flag (integration 23).

usage: gltrace.py <int23-dir> <label> <source GAME> <map> [--evidence DIR]
One background game through playtest/nofocus/launch.sh in a private stage with an empty user shader
cache. It idles on the menu, loads the map (dm_ maps as an eight-slot LAN listen server), renders it
and quits. While it is still on the menu, lldb loads gltrace_hook.cpp at a ToGL present, which
reads the pending flag and then wraps every entry of ToGL's table with glGetError before and after.
Results go to <int23-dir>/evidence/gltrace-<label>/.
"""
import argparse
import json
import re
import subprocess
import sys
import time
from pathlib import Path

import probe

REPO = probe.HERE.parents[4]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    parser.add_argument('label')
    parser.add_argument('source', type=Path)
    parser.add_argument('map')
    parser.add_argument('--menu-ticks', type=int, default=900, help='`wait` count on the menu before the map')
    parser.add_argument('--flag', action='append', default=[], help='extra engine argument')
    args = parser.parse_args()
    root = args.root.resolve()
    stage = root / 'gltrace' / args.label / 'game'
    stage.parent.mkdir(parents=True)
    probe.make_stage(args.source, stage)
    out = root / 'evidence' / ('gltrace-%s' % args.label)
    out.mkdir(parents=True)
    scratch = root / 'tmp'
    scratch.mkdir(exist_ok=True)
    library = scratch / ('gltrace_hook-%s.dylib' % args.label)
    subprocess.run(['clang++', '-std=c++17', '-dynamiclib', '-arch', 'arm64', '-O1', '-DOSX',
                    '-I%s' % (REPO / 'public'), str(probe.HERE / 'gltrace_hook.cpp'), '-framework', 'OpenGL',
                    '-o', str(library)], check=True)
    subprocess.run(['codesign', '--force', '--sign', '-', str(library)], check=True, capture_output=True)
    bms = stage / 'bms'
    for name in ('console.log', 'glshaders.cfg'):
        (bms / name).unlink(missing_ok=True)
    server = 'maxplayers 8; sv_lan 1; ' if args.map.startswith('dm_') else ''
    (bms / 'cfg/int23_gt.cfg').write_text('\n'.join([
        'con_timestamp 1',
        'alias gt_idle ""',
        'alias gt_hook gt_idle',
        'alias gt_menu0 "gameui_activate; hideconsole; fps_max 60; echo GT_MENU; wait %d; gt_menu1"' % args.menu_ticks,
        'alias gt_menu1 "echo GT_MAP_REQUEST; %salias gt_hook gt_map0; map %s"' % (server, args.map),
        'alias gt_map0 "alias gt_hook gt_idle; gameui_hide; hideconsole; wait 600; echo GT_AFTER_LOAD; status; '
        'getpos; gt_map1"',
        'alias gt_map1 "jpeg gltrace_map 90; wait 900; echo GT_DONE; status; wait 30; quit"',
        '// probe.make_stage runs int23_hook after the skill manifest on every map load.',
        'alias int23_hook gt_hook', 'gt_menu0']) + '\n')
    command = [str(probe.LAUNCH), str(stage), '-port', '28720', '+clientport', '28721', '-console', '-hideconsole',
               '-random_invariant', '+engine_no_focus_sleep', '0', '+mat_queue_mode', '2', '+mat_vsync', '0',
               '+exec', 'int23_gt', *args.flag]
    (out / 'command.json').write_text(json.dumps(command, indent=1))
    with open(out / 'stdout.log', 'wb') as stream, open(out / 'frontwatch.log', 'w') as front:
        watcher = subprocess.Popen([str(root / 'tools/frontpid'), '900'], stdout=front)
        started = time.time()
        game = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT,
                                env=dict(__import__('os').environ, TMPDIR=str(scratch)))
        try:
            # Attach only to the game started here, once the launcher script has become it.
            for _ in range(200):
                comm = subprocess.run(['ps', '-o', 'comm=', '-p', str(game.pid)], capture_output=True, text=True).stdout
                if comm.strip().endswith('bms_osx'):
                    break
                time.sleep(0.05)
            script = out / 'lldb.cmds'
            script.write_text('\n'.join([
                'settings set target.process.stop-on-exec false',
                'settings set target.preload-symbols false',
                'process attach --pid %d' % game.pid,
                'process handle SIGUSR1 SIGUSR2 SIGPIPE SIGXFSZ -n false -p true -s false',
                'breakpoint set -o true -s libtogl.dylib -n GLMContext::Present',
                'continue',
                'expr -- (void *)dlopen("%s", 2)' % library,
                'expr -- ((int (*)(void *))dlsym((void *)-2, "r9_gltrace_install"))(*(void **)&gGL)',
                'process detach', 'quit']) + '\n')
            with open(out / 'lldb.log', 'wb') as log:
                subprocess.run(['lldb', '--no-lldbinit', '--batch', '-s', str(script)], stdout=log,
                               stderr=subprocess.STDOUT, timeout=240)
            # The engine appends each console line to the file at once, unlike its buffered stdout.
            at_install = (bms / 'console.log').read_text(errors='replace') if (bms / 'console.log').is_file() else ''
            status = game.wait(timeout=420 + args.menu_ticks // 10)
        finally:
            for process in (game, watcher):
                if process.poll() is None:
                    process.kill()
                    process.wait()
    console = (bms / 'console.log').read_text(errors='replace')
    (out / 'console.log').write_text(console)
    for jpg in (bms / 'screenshots').glob('gltrace_*.jpg'):
        (out / jpg.name).write_bytes(jpg.read_bytes())
    stdout = (out / 'stdout.log').read_text(errors='replace')
    ready = console.split('GT_AFTER_LOAD', 1)[-1] if 'GT_AFTER_LOAD' in console else ''
    errors = re.findall(r'R9_GLTRACE error (.*)', stdout)
    counts = re.findall(r'R9_GLTRACE (?:end )?calls (\d+) errors (\d+)', stdout)
    result = dict(
        label=args.label, source=str(args.source), map=args.map, exit=status,
        seconds=round(time.time() - started, 1),
        installed=re.findall(r'R9_GLTRACE installed (\d+)', stdout),
        installed_before_map_request='GT_MAP_REQUEST' not in at_install and 'GT_MAP_REQUEST' in console,
        pending_at_install=re.findall(r'R9_GLTRACE pending at install (0x[0-9a-f]+)', stdout),
        errors=len(errors), error_lines=errors[:40], call_counts=counts[-1:],
        map_ready=bool(re.search(r'map\s*:\s*%s at:' % re.escape(args.map), ready)),
        done='GT_DONE' in console,
        gl_error_lines=sorted(set(re.findall(r'.*(?:GL error 0x[1-9a-f]|GL ERROR|GL_INVALID).*', stdout))),
        suppressed=re.findall(r'.*\[nofocus\] suppressed.*', stdout),
        frontmost=[l for l in (out / 'frontwatch.log').read_text().splitlines()
                   if l.split()[1:2] == [str(game.pid)]],
        jpeg=probe.jpeg_size(out / 'gltrace_map.jpg') if (out / 'gltrace_map.jpg').is_file() else None,
        crash_reports=probe.crash_reports(started - 5, game.pid) if status else [])
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    library.unlink()
    import shutil
    shutil.rmtree(stage.parent)
    print(json.dumps(result, indent=1))
    ok = (result['installed'] and result['installed_before_map_request'] and not errors
          and result['pending_at_install'] == ['0x0'] and result['map_ready'] and result['done']
          and not result['suppressed'] and not result['frontmost'])
    sys.exit(0 if ok else 1)


if __name__ == '__main__':
    main()
