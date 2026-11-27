"""bms-r9-perf's fixed-camera and walk probe (see lane-bms-r9-perf.md) for integration 16, with
bms-r9-stalls' walk markers so walk_metrics.py can count frames over 50 ms (add -gl_trace_frames).

usage: perf_probe.py <map> <label> [--local] [--walk] [--cold] [--stage GAME] [-gl_trace_frames ...]
Writes <int16>/evidence/<label>/. --local uses the stage under the path in <int16>/local-root.
The staged factory shader list stays in place unless --cold removes it or --warmup replaces it;
the user shader cache (glshaders.cfg) always starts empty. Summarise with perf_analyze.py.
"""
import argparse
from pathlib import Path
import shutil
import subprocess
import time

root = Path('/Volumes/Expansion/mac-ports/blackmesa-work/int16')
launch = root.parent / 'playtest/nofocus/launch.sh'
ap = argparse.ArgumentParser()
ap.add_argument('map')
ap.add_argument('label')
ap.add_argument('--mode', type=int, default=2)
ap.add_argument('--local', action='store_true')
ap.add_argument('--stage', type=Path)
ap.add_argument('--skip-bench', action='store_true')
ap.add_argument('--xctrace', action='store_true')
ap.add_argument('--sample', action='store_true')
ap.add_argument('--togl', type=Path)
ap.add_argument('--shaderapi', type=Path)
ap.add_argument('--warmup', type=Path)
ap.add_argument('--walk', action='store_true')
ap.add_argument('--cold', action='store_true')
ap.add_argument('--profile', action='store_true')
ap.add_argument('extra', nargs='*')
args, extra = ap.parse_known_intermixed_args()
args.extra.extend(extra)
stage = args.stage or (Path((root / 'local-root').read_text().strip()) if args.local else root) / 'game'
bms = stage / 'bms'
cfg = bms / 'cfg'
out = root / 'evidence' / args.label
out.mkdir(parents=True)
local_out = Path((root / 'local-root').read_text().strip()) / 'runs' / args.label
local_out.mkdir(parents=True)
for source, target in [(args.togl, stage / 'bin/libtogl.dylib'), (args.shaderapi, stage / 'bin/shaderapidx9.dylib'), (args.warmup, bms / 'glbaseshaders_osx.cfg')]:
    if source:
        target.unlink(missing_ok=True)
        shutil.copy2(source, target)
if args.cold:
    (bms / 'glbaseshaders_osx.cfg').unlink(missing_ok=True)
for name in ('console.log', 'glshaders.cfg'):
    (bms / name).unlink(missing_ok=True)
manifest = cfg / 'skill_manifest.cfg'
if manifest.is_symlink():
    original = manifest.read_text()
    manifest.unlink()
    manifest.write_text(original.rstrip() + '\nr9_hook\n')
coords = {
    'bm_c2a5a': [('1837.83 -3589.51 3712', '20 0 0'), ('1810.78 -3582.26 3056', '0 90 0'), ('1312 8000 1472', '0 270 0'), ('10240 2032 -2386', '0 180 0')],
    'bm_c4a3a': [('2360 4664 -2848', '4 90 0'), ('1592 4744 -2949', '0 0 0'), ('3930.57 3950.7 -2880', '2 145 0'), ('640 -2624 288', '0 0 0')],
}[args.map]
steps = [['wait 320', 'gameui_hide', 'noclip', 'ai_disable', 'ent_fire env_fade Kill'],
         [f'setpos_exact {coords[0][0]}', f'setang {coords[0][1]}', 'wait 160', 'getpos',
          f'jpeg {args.label} 90', 'wait 60']]
if not args.skip_bench:
    steps += [['echo R9_STEADY_START', 'bench_start r9', 'wait 650', 'bench_end', 'echo R9_STEADY_END']]
if args.walk:
    steps += [['echo R9_SAMPLE_START', 'wait 240', 'echo R9_WALK_START', 'wait 40']]
    for i, (pos, ang) in enumerate(coords[1:] + coords[:1], 1):
        steps += [[f'echo R9_WALK_STOP_{i}', f'setpos_exact {pos}', f'setang {ang}', 'wait 100',
                   '+forward', 'wait 60', '-forward', 'wait 30']]
    steps += [['echo R9_WALK_END']]
if args.profile:
    steps += [[f'setpos_exact {coords[0][0]}', f'setang {coords[0][1]}', 'wait 90'],
              ['echo R9_PROFILE_START', 'vprof_on', 'wait 3600', 'vprof_generate_report', 'wait 4', 'vprof_off', 'echo R9_PROFILE_END']]
steps += [['echo R9_DONE', 'wait 15', 'quit']]
lines = ['alias r9_idle ""', 'alias r9_hook "alias r9_hook r9_idle; sv_cheats 1; notarget; god; hideconsole; fps_max 0; mat_vsync 0; r9_0"']
for i, commands in enumerate(steps):
    commands = commands + ([f'r9_{i+1}'] if i + 1 < len(steps) else [])
    lines.append(f'alias r9_{i} "' + '; '.join(commands) + '"')
(out / 'run.cfg').write_text('\n'.join(lines) + '\n')
shutil.copy2(out / 'run.cfg', cfg / 'r9_perf.cfg')
cmd = [str(launch), str(stage), '-port', '28660', '+clientport', '28661', '+engine_no_focus_sleep', '0', '+exec', 'r9_perf', '+mat_queue_mode', str(args.mode), *args.extra, '+map', args.map]
watch = None
with (local_out / 'stdout.log').open('w') as log, (local_out / 'frontwatch.log').open('w') as front:
    watcher = subprocess.Popen([str(launch.with_name('frontwatch')), '630'], stdout=front)
    game = subprocess.Popen(cmd, stdout=log, stderr=subprocess.STDOUT)
    print(f'{args.label} pid {game.pid}', flush=True)
    try:
        start = time.monotonic()
        while game.poll() is None and time.monotonic() - start < 600:
            if (args.xctrace or args.sample) and watch is None and (bms / 'console.log').exists() and 'R9_PROFILE_START' in (bms / 'console.log').read_text(errors='replace'):
                watch_cmd = ['sample', str(game.pid), '2', '20', '-file', str(local_out / 'sample.txt')] if args.sample else ['xcrun', 'xctrace', 'record', '--template', 'Time Profiler', '--attach', str(game.pid), '--no-prompt', '--time-limit', '3s', '--output', str(local_out / 'cpu.trace')]
                watch = subprocess.Popen(watch_cmd, stdout=log, stderr=log)
                watch_started = time.monotonic()
            if watch and watch.poll() is None and time.monotonic() - watch_started > 100:
                watch.terminate()
            time.sleep(.3)
        if game.poll() is None:
            game.terminate()
        try:
            status = game.wait(timeout=7)
        except subprocess.TimeoutExpired:
            game.kill()
            status = game.wait()
        if watch and watch.poll() is None:
            try:
                watch.wait(timeout=100)
            except subprocess.TimeoutExpired:
                watch.terminate()
        print(f'exit {status} after {time.monotonic()-start:.1f}s')
    finally:
        for proc in (watch, game, watcher):
            if proc and proc.poll() is None:
                proc.kill()
                proc.wait()
for src in (bms / 'console.log', bms / 'glshaders.cfg', bms / 'screenshots' / (args.label + '.jpg')):
    if src.is_file():
        shutil.copy2(src, out)

for src in local_out.iterdir():
    if src.is_file():
        shutil.copy2(src, out)
    else:
        shutil.copytree(src, out / src.name)
