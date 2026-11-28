#!/usr/bin/env python3
"""Menu shader warm-up, first map load and the cold bm_c2a5a walk, with Apple's Metal cache kept or not
(lane bms-r11-metalcache; integration 20's menu_probe.py with --keep-cache, --launch and --env added).

usage: menu_probe.py <lane-dir> <label> <cache-letter> [--keep-cache] [--launch L] [--mode MODE] ...
--keep-cache: the lane's private bundle identifier com.crowbarcollective.r11mcach<letter> may already
have a Metal cache (an earlier run's) and the cache is left in place afterwards; its file list with
sizes before and after the run goes to driver-cache-before.txt / driver-cache.txt. Without it the
cache must not exist and is deleted afterwards, as in integration 20. --launch: a copy of
playtest/nofocus/launch.sh (the lane's adds its Metal interposer next to libnofocus).
Lane bms-r9-bgthrottle's probe: a private stage with an empty user shader cache and an embedded
bundle identifier that has no Apple Metal cache yet, run through playtest/nofocus/launch.sh with
mat_queue_mode 2, VSync off and -random_invariant. Every output line is stamped with the seconds
since launch.

modes:
  full       long menu stay (the 30 s window is measured from its first present), load bm_c2a5a,
             walk the fixed outdoor route. As in lane bms-r9-menuwarm's runs, no frame is captured
             on the menu (integration 19 took one, which costs a menu frame)
  load       about 35 s on the menu, load bm_c2a5a, quit
  mapchange  load maps while the worker is running, return to the menu so it restarts, change level
  resize     three windowed mat_setvideomode round trips while the worker is running, then quit
  quit       quit while the worker is running
  warm       15000 ticks (several minutes) on the menu (the whole warm-up list), then quit
shader modes: default, fallback (-gl_nobgcompile), preload (-preloadglshaders).

Load diagnostics: the share of the content depot in the file cache before launch, at the map
request and at level initialization, the files the load brought into the cache, and per-second disk
throughput of the content disk (iostat.txt). --evict-at-menu drops the content depot from the file
cache once the menu is up (filecache.py). --stacks attaches lldb 6 s and 20 s after a map request
that is still loading and records every thread's backtrace and the open content files (this stops
the game while lldb works, so such a run's load time is not a measurement). The mapchange mode
lists the game's threads in the first map and on the second menu visit. The stage and the Metal
cache this run created are deleted. Results: <int20-dir>/evidence/<label>/; summarise with
menu_metrics.py.
"""
import argparse
import json
import os
import pty
import re
import selectors
import shutil
import subprocess
import threading
import time
import tty
from pathlib import Path

import filecache
import probe

COORDS = [('1837.83 -3589.51 3712', '20 0 0'), ('1810.78 -3582.26 3056', '0 90 0'),
          ('1312 8000 1472', '0 270 0'), ('10240 2032 -2386', '0 180 0')]
CONTENT_DISK = 'disk6'
RESIZES = [(1600, 900), (1280, 720)] * 3
HOOK = ['alias r9_hook r9_idle',
        '// probe.make_stage runs int20_hook after the skill manifest on every map load.',
        'alias int20_hook r9_hook']


def menu_begin(wait, following):
    return ('alias r9_menu0 "gameui_activate; hideconsole; fps_max 30; echo R9_MENU_BEGIN; wait %d; %s"'
            % (wait, following))


def write_cfg(path, mode):
    lines = ['alias r9_idle ""']
    if mode == 'full':
        steps = [['wait 320', 'gameui_hide', 'noclip', 'ai_disable', 'ent_fire env_fade Kill'],
                 ['setpos_exact %s' % COORDS[0][0], 'setang %s' % COORDS[0][1], 'wait 160', 'getpos',
                  'jpeg r9_outdoor 90', 'wait 60'],
                 ['echo R9_STEADY_START', 'bench_start r9', 'wait 650', 'bench_end', 'echo R9_STEADY_END'],
                 ['echo R9_WALK_START', 'wait 40']]
        for pos, ang in COORDS[1:] + COORDS[:1]:
            steps.append(['setpos_exact %s' % pos, 'setang %s' % ang, 'wait 100', '+forward', 'wait 60',
                          '-forward', 'wait 30'])
        steps.append(['echo R9_WALK_END', 'wait 15', 'quit'])
        lines += [menu_begin(120, 'r9_menu1'),
                  'alias r9_menu1 "wait 3200; echo R9_MAP_REQUEST; fps_max 0; '
                  'alias r9_hook r9_start_walk; map bm_c2a5a"',
                  'alias r9_start_walk "alias r9_hook r9_idle; sv_cheats 1; notarget; god; hideconsole; fps_max 0; '
                  'mat_vsync 0; r9_0"'] + HOOK
        for i, commands in enumerate(steps):
            if i + 1 < len(steps):
                commands = commands + ['r9_%d' % (i + 1)]
            lines.append('alias r9_%d "%s"' % (i, '; '.join(commands)))
    elif mode == 'load':
        lines += [menu_begin(120, 'r9_menu1'),
                  'alias r9_menu1 "jpeg r9_menu 90; wait 960; echo R9_MAP_REQUEST; fps_max 0; '
                  'alias r9_hook r9_arrive; map bm_c2a5a"',
                  'alias r9_arrive "alias r9_hook r9_idle; hideconsole; wait 300; echo R9_LOAD_READY; getpos; '
                  'status; jpeg r9_outdoor 90; wait 30; quit"'] + HOOK
    elif mode == 'mapchange':
        lines += [menu_begin(45, 'r9_m1'),
                  'alias r9_m1 "echo BGC_MAP1_REQUEST; fps_max 60; alias r9_hook r9_in1; map bm_c1a0a"',
                  'alias r9_in1 "alias r9_hook r9_idle; hideconsole; wait 300; echo BGC_IN_MAP1; status; r9_w1"',
                  'alias r9_w1 "wait 420; jpeg r9_map1 90; wait 30; disconnect; wait 30; r9_menu2"',
                  'alias r9_menu2 "gameui_activate; hideconsole; fps_max 30; echo BGC_MENU2; wait 90; r9_m2"',
                  'alias r9_m2 "echo BGC_MAP2_REQUEST; fps_max 60; alias r9_hook r9_in2; map bm_c1a1a"',
                  'alias r9_in2 "alias r9_hook r9_idle; hideconsole; wait 300; echo BGC_IN_MAP2; status; r9_w2"',
                  'alias r9_w2 "wait 60; echo BGC_MAP3_REQUEST; alias r9_hook r9_in3; changelevel bm_c1a1b"',
                  'alias r9_in3 "alias r9_hook r9_idle; hideconsole; wait 300; echo BGC_IN_MAP3; status; r9_w3"',
                  'alias r9_w3 "jpeg r9_map3 90; wait 30; disconnect; wait 30; r9_menu3"',
                  'alias r9_menu3 "gameui_activate; hideconsole; fps_max 30; echo BGC_MENU3; wait 60; '
                  'echo BGC_QUIT; quit"'] + HOOK
    elif mode == 'resize':
        lines += [menu_begin(45, 'r9_s0'), 'alias int20_hook ""']
        for i, (width, height) in enumerate(RESIZES):
            following = ['r9_s%d' % (i + 1)] if i + 1 < len(RESIZES) else ['r9_done']
            lines.append('alias r9_s%d "%s"' % (i, '; '.join(
                ['echo BGC_TO_%d' % i, 'mat_setvideomode %d %d 1 0' % (width, height), 'echo BGC_AT_%d' % i,
                 'wait 45', 'jpeg r9_resize_%d 90' % i, 'wait 15'] + following)))
        lines.append('alias r9_done "mat_queue_mode; echo BGC_RESIZED; wait 30; echo BGC_QUIT; quit"')
    elif mode == 'warmshort':
        lines += [menu_begin(2500, 'r9_action'), 'alias r9_action "echo BGC_QUIT; quit"', 'alias int20_hook ""']
    elif mode == 'warm':
        # Lane bms-r11-warmvariants: stay on the menu while the whole list is warmed (15000 ticks), then quit.
        lines += [menu_begin(15000, 'r9_action'), 'alias r9_action "echo BGC_QUIT; quit"', 'alias int20_hook ""']
    elif mode == 'quit':
        lines += [menu_begin(45, 'r9_action'), 'alias r9_action "echo BGC_QUIT; quit"', 'alias int20_hook ""']
    for line in lines:
        assert len(line) < 480, line
    path.write_text('\n'.join(lines) + '\n')


def busy():
    """Processes of other games, builds, test runners and containers, with their CPU share."""
    rows = subprocess.run(['ps', '-Ao', 'pid=,%cpu=,comm='], capture_output=True, text=True).stdout.splitlines()
    kinds = re.compile(r'bms_osx|srcds|clang|cc1|ld$|ninja|cmake|waf|lldb|qemu|xcodebuild|docker|wine|hl2', re.I)
    found = [r.strip() for r in rows if kinds.search(r.split(None, 2)[-1].rsplit('/', 1)[-1])]
    hot = [r.strip() for r in rows if float(r.split()[1]) >= 20]
    docker = subprocess.run(['docker', 'ps', '--format', '{{.Names}} {{.Status}}'], capture_output=True, text=True)
    return dict(load=os.getloadavg(), processes=found, over_20_percent_cpu=hot,
                containers=docker.stdout.split('\n')[:-1])


def cache_listing(cache):
    return ''.join('%10d %s\n' % (p.stat().st_size, p.relative_to(cache))
                   for p in sorted(cache.rglob('*')) if p.is_file()) if cache.exists() else ''


def pageins():
    text = subprocess.run(['vm_stat'], capture_output=True, text=True).stdout
    return int(re.search(r'Pageins:\s+(\d+)', text)[1])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    parser.add_argument('label')
    parser.add_argument('cache_letter')
    parser.add_argument('--source', type=Path)
    parser.add_argument('--mode', choices=('full', 'load', 'mapchange', 'resize', 'quit', 'warm', 'warmshort'), default='full')
    parser.add_argument('--shader-mode', choices=('default', 'fallback', 'preload'), default='default')
    parser.add_argument('--evict-at-menu', action='store_true')
    parser.add_argument('--stacks', action='store_true')
    parser.add_argument('--flag', action='append', default=[])
    parser.add_argument('--keep-cache', action='store_true')
    parser.add_argument('--limit', type=int, default=700, help='seconds before the run is killed')
    parser.add_argument('--launch', type=Path, default=probe.LAUNCH)
    parser.add_argument('--env', action='append', default=[], help='NAME=VALUE for the game process')
    parser.add_argument('--id-prefix', default='com.crowbarcollective.r11mcach',
                        help='private bundle identifier without its last letter (same length as the original)')
    args = parser.parse_args()
    assert re.fullmatch('[a-z]', args.cache_letter)
    root = args.root.resolve()
    stage = root / 'menu' / args.label / 'game'
    stage.parent.mkdir(parents=True)
    out = root / 'evidence' / args.label
    out.mkdir(parents=True)
    # Apple keys the per-application Metal cache on the identifier embedded in the executable.
    original = b'com.crowbarcollective.blackmesa'
    identifier = args.id_prefix + args.cache_letter
    assert len(identifier) == len(original)
    cache = Path(subprocess.check_output(['getconf', 'DARWIN_USER_CACHE_DIR'], text=True).strip()) / identifier
    assert args.keep_cache or not cache.exists(), cache
    (out / 'driver-cache-before.txt').write_text(cache_listing(cache))
    probe.make_stage(args.source or Path('/Volumes/Expansion/mac-ports/blackmesa-work/int21/mac-game/game'), stage)
    exe = stage / 'bms_osx'
    data = exe.read_bytes()
    assert original in data
    exe.write_bytes(data.replace(original, identifier.encode()))
    subprocess.run(['codesign', '--force', '--sign', '-', '--options', 'runtime', '--entitlements',
                    str(probe.HERE / 'test-entitlements.plist'), str(exe)], check=True, capture_output=True)
    bms = stage / 'bms'
    for name in ('console.log', 'glshaders.cfg'):
        (bms / name).unlink(missing_ok=True)
    write_cfg(bms / 'cfg/int20_menu.cfg', args.mode)
    shutil.copy2(bms / 'cfg/int20_menu.cfg', out / 'run.cfg')
    command = [str(args.launch), str(stage), '-port', '28742', '+clientport', '28743', '-gl_trace_frames',
               '-gl_trace_shader_links', '-gl_trace_bgcompile', '+engine_no_focus_sleep', '0',
               '+mat_queue_mode', '2', '+mat_vsync', '0', '+exec', 'int20_menu', '-console', '-hideconsole',
               '-random_invariant', '+r9_menu0', '+developer', '1']
    if args.mode == 'resize':
        command += ['+mat_hidpi', '0']
    if args.shader_mode == 'fallback':
        command += ['-gl_nobgcompile']
    elif args.shader_mode == 'preload':
        command += ['-preloadglshaders']
    command += args.flag
    (out / 'command.json').write_text(json.dumps(command, indent=1))
    scratch = root / 'tmp'
    scratch.mkdir(exist_ok=True)
    diagnostics = dict(content_before_launch=filecache.resident(), pageins_before=pageins(), stacks=[])
    per_file = {}
    read_fd, write_fd = pty.openpty()
    tty.setraw(write_fd)
    before = busy()
    helpers = []
    with (out / 'frontwatch.log').open('w') as front, (out / 'stdout.log').open('wb') as log, \
            (out / 'iostat.txt').open('w') as disk:
        watcher = subprocess.Popen([probe.LAUNCH.with_name('frontwatch'), str(args.limit + 10)], stdout=front)
        start = time.monotonic()
        iostat = subprocess.Popen(['iostat', '-d', '-w', '1', CONTENT_DISK], stdout=subprocess.PIPE, text=True)

        def record():
            for row in iostat.stdout:
                disk.write('%9.3f %s' % (time.monotonic() - start, row))

        recorder = threading.Thread(target=record)
        recorder.start()
        process = subprocess.Popen(command, stdout=write_fd, stderr=write_fd,
                                   env=dict(os.environ, TMPDIR=str(scratch), **dict(e.split('=', 1) for e in args.env)))
        os.close(write_fd)
        selector = selectors.DefaultSelector()
        selector.register(read_fd, selectors.EVENT_READ)
        pending = b''
        due = []  # (monotonic time, name, lldb command) of the backtraces still to take

        def take_stacks(name, command):
            began = time.monotonic()
            opened = subprocess.run(['lsof', '-p', str(process.pid)], capture_output=True, text=True).stdout
            result = subprocess.run(
                ['lldb', '--no-lldbinit', '--batch',
                 '-o', 'settings set target.preload-symbols false',
                 '-o', 'settings set symbols.load-on-demand true',
                 '-o', 'settings set target.process.stop-on-exec false',
                 '-o', 'process attach --pid %d' % process.pid, '-o', command, '-o', 'process detach',
                 '-o', 'quit'], capture_output=True, text=True, timeout=150)
            (out / ('stacks-%s.txt' % name)).write_text(result.stdout + result.stderr + '\nOPEN CONTENT FILES\n' +
                ''.join(l + '\n' for l in opened.splitlines() if 'blackmesa-depot' in l))
            diagnostics['stacks'].append(dict(name=name, at_s=round(began - start, 3),
                                              attached_seconds=round(time.monotonic() - began, 1)))

        def residency(name):
            files = per_file.setdefault(name, {})
            diagnostics[name] = dict(filecache.resident(per_file=files), at_s=round(time.monotonic() - start, 3),
                                     pageins=pageins())

        def background(function):
            thread = threading.Thread(target=function)
            thread.start()
            return thread

        threads = []
        try:
            while time.monotonic() - start < args.limit:
                now = time.monotonic()
                for item in [d for d in due if d[0] <= now]:
                    due.remove(item)
                    threads.append(background(lambda item=item: take_stacks(item[1], item[2])))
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
                stamp = time.monotonic() - start
                prefix = ('%9.3f ' % stamp).encode()
                for line in lines:
                    line = re.sub(rb'(Steam\s*ID:\s*)[0-9]+', rb'\1[redacted]', line)
                    log.write(prefix + line + b'\n')
                    if b'R9_MENU_BEGIN' in line and args.evict_at_menu and 'evicted' not in diagnostics:
                        def drop():
                            began = time.monotonic()
                            filecache.evict()
                            diagnostics['evicted'] = dict(filecache.resident(),
                                                          started_s=round(began - start, 3),
                                                          finished_s=round(time.monotonic() - start, 3))
                        diagnostics['evicted'] = None
                        threads.append(background(drop))
                    if b'R9_MAP_REQUEST' in line:
                        if args.stacks:
                            due = [(time.monotonic() + 6, 'load-6s', 'thread backtrace all'),
                                   (time.monotonic() + 20, 'load-20s', 'thread backtrace all')]
                        threads.append(background(lambda: residency('content_at_map_request')))
                    if b'CNewPostProcess::LevelInitPostEntity' in line and 'level_init_s' not in diagnostics:
                        diagnostics['level_init_s'] = round(stamp, 3)
                        due = [d for d in due if not d[1].startswith('load')]
                        if args.mode in ('full', 'load'):
                            threads.append(background(lambda: residency('content_at_level_init')))
                    if b'BGC_IN_MAP1' in line:
                        due.append((time.monotonic(), 'in-map1', 'thread list'))
                    if b'BGC_MENU2' in line:
                        due.append((time.monotonic() + 1, 'menu2', 'thread list'))
        finally:
            try:
                process.wait(timeout=20)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait()
            for helper in helpers:
                try:
                    helper.wait(timeout=120)
                except subprocess.TimeoutExpired:
                    helper.kill()
                    helper.wait()
            for thread in threads:
                thread.join()
            iostat.kill()
            iostat.wait()
            recorder.join()
            watcher.terminate()
            watcher.wait()
            log.write(('%9.3f exit %s\n' % (time.monotonic() - start, process.returncode)).encode())
    after = busy()
    for name in ['console.log', 'glshaders.cfg'] + ['screenshots/' + p.name
                                                    for p in sorted((bms / 'screenshots').glob('r9_*.jpg'))]:
        if (bms / name).is_file():
            shutil.copy2(bms / name, out)
    if (stage / 'shaderdump.txt').is_file():  # -dumpallshaders
        shutil.copy2(stage / 'shaderdump.txt', out)
    sizes = {p.stem: probe.jpeg_size(p) for p in sorted(out.glob('r9_*.jpg'))}
    (out / 'driver-cache.txt').write_text(cache_listing(cache))
    if cache.exists() and not args.keep_cache:
        shutil.rmtree(cache)
    shutil.rmtree(stage.parent)
    fronted = [l for l in (out / 'frontwatch.log').read_text().splitlines()
               if re.search(r'bms_osx|black mesa', l, re.I)]
    suppressed = [l for l in (out / 'stdout.log').read_text(errors='replace').splitlines()
                  if '[nofocus] suppressed' in l]
    if 'content_at_map_request' in per_file and 'content_at_level_init' in per_file:
        first, last = per_file['content_at_map_request'], per_file['content_at_level_init']
        gained = sorted(((last[f] - first.get(f, 0), f) for f in last if last[f] > first.get(f, 0)), reverse=True)
        diagnostics['load_brought_into_cache'] = dict(bytes=sum(g for g, _ in gained), files=len(gained),
                                                      largest=[[f, g] for g, f in gained[:25]])
    reports = probe.crash_reports(time.time() - (time.monotonic() - start) - 5, process.pid) \
        if process.returncode else []
    (out / 'diagnostics.json').write_text(json.dumps(diagnostics, indent=1))
    (out / 'busy.json').write_text(json.dumps(dict(before=before, after=after, exit=process.returncode,
                                                   frontmost=fronted, suppressed=suppressed,
                                                   crash_reports=reports, jpeg_sizes=sizes), indent=1))
    print('%s exit %s after %.1f s, frontmost %d, suppressed %d, metal cache files %d' % (
        args.label, process.returncode, time.monotonic() - start, len(fronted), len(suppressed),
        len((out / 'driver-cache.txt').read_text().splitlines())))
    raise SystemExit(process.returncode or bool(fronted or suppressed))


if __name__ == '__main__':
    main()
