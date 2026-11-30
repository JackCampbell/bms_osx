#!/usr/bin/env python3
"""Integration 33: lane bms-metal-firstload's cold route on the user's newest save, on the saved Metal choice, at the
user's settings (8x MSAA) in a 1920x1200 window.

usage: metal_route.py <int33-dir> <user bms folder (read)> <run-name> [--vsync user|1] [--keep] [--size WxH]
                      [--baseline <bin dir (read)>] [-- launch args]
--baseline swaps the stage's libtometal and shipped pipeline lists for another build's (integration 31's staged bin,
for an A/B pair run back to back; the shader libraries are identical).
--size: the window mode set at start (launch.sh's own -w 1280 -h 720 comes first on the command line).
A private stage <int33-dir>/s-<run-name> (identity.py: empty Metal cache) with the user's saves, settings
(ScreenWindowed 1), shader list and saved renderer choice runs macos/metal/stutterwalk.py --cold as the lane ran it:
8 s segments on bm_c2a1a, the level change, 30 s on bm_c2a1b. No launch flag chooses the renderer.
--vsync user (default) keeps the user's saved mat_vsync; --vsync 1 forces it on, as integration 29 and the lanes did.
Checks (the integration 31 and 32 briefs):
- the hitch gate: no play frame over 100 ms from a pipeline build (tometal's hitch lines: without the frame's pipeline
  builds, compile waits and budgeted waits it would have been 100 ms or less; every play frame over 100 ms that held
  any such work is listed);
- skipped views come back within a few frames: per target, the longest run of consecutive rendered frames with skipped
  draws (GL_SKIPTARGETS) is at most VIEW_FRAMES frames or VIEW_MS ms; the counts of skipped-draw frames are reported;
- frames shown / frames rendered per walk (walkstats.py, shownbands.py) near 1 with vsync on;
- god mode on, no save reload, the level change loaded, no shader compiled at runtime;
- draws skipped into the backbuffer (any phase) are counted, and the recipes the run built that the shipped lists
  lack are counted by sample count; the backbuffer must be the user's MSAA at the asked size.
Results: <int33-dir>/evidence/route/<run-name>/ (mtlpipelines.bin included: the pipelines this run built).
The stage is removed afterwards unless --keep.
"""
import glob
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path[:0] = [str(HERE), str(HERE.parent / 'int23')]
import probe  # noqa: E402
import identity  # noqa: E402
import seed  # noqa: E402

METAL = HERE.parents[1] / 'macos/metal'
sys.path.insert(0, str(METAL))
import stutterstats  # noqa: E402

PY = [sys.executable, '-I']
# "Skipped views come back within a few frames": at most this many consecutive rendered frames with skips into one
# target, or (with vsync off, where a frame is a few ms) this long.
VIEW_FRAMES, VIEW_MS = 5, 100
LEFT_OUT = r"\[tometal\] pipeline left out of archive .*expecting 'fragment' stage.*"


def renamed(source, target, pairs):
    """A copy of a log with the walk's phase markers renamed to walkstats.py's."""
    out = []
    for line in source.read_text(errors='replace').splitlines():
        bare = re.sub(r'^\d\d/\d\d/\d{4} - \d\d:\d\d:\d\d: ', '', line)
        words = bare.split()
        if words and not bare.startswith('alias') and 'echo' not in bare:
            for mark, name in pairs:
                if words[0] == mark:
                    line = name
        out.append(line)
    target.write_text('\n'.join(out) + '\n')


def play_frames(stdout_path):
    """Per play phase (walk1, walk2), from the -gl_trace_frames stdout:
    - every rendered frame over 100 ms that held pipeline work (tometal's hitch line: pipeline builds, waits for shader
      compiles, budgeted waits). "from_pipelines": without that work the frame would have been 100 ms or less;
    - per target with skipped draws (GL_SKIPTARGETS: name and why): the rendered frames with skips, and the longest run
      of consecutive rendered frames with them, in frames and ms (how soon the view came back).
    """
    marks = dict(stutterstats.PHASES)
    phase, frame, times = 'start', 0, []
    slow, targets = [], {}
    for line in stdout_path.read_text(errors='replace').splitlines():
        if line.startswith('GL_PRESENT '):
            frame += 1
            times.append(float(line.split()[1]))
            continue
        if line.startswith('GL_SKIPTARGETS '):
            for item in line.split()[2:]:
                name, why, draws = item.rsplit(':', 2)
                if phase in ('walk1', 'walk2'):
                    targets.setdefault((phase, name, why), []).append((len(times) - 1, int(draws)))
            continue
        m = re.search(r'\[tometal\] hitch ([\d.]+) ms: (\d+) pipeline builds ([\d.]+) ms \(shader compile waits '
                      r'([\d.]+) ms\)(?:, (\d+) budgeted pipeline waits ([\d.]+) ms)?', line)
        if m:
            ms, builds, build_ms, compile_ms, waits, wait_ms = (float(v or 0) for v in m.groups())
            if phase in ('walk1', 'walk2') and ms > 100 and (builds or waits or compile_ms):
                work = build_ms + wait_ms + compile_ms
                slow.append(dict(phase=phase, frame_ms=ms, builds=int(builds), build_ms=build_ms, waits=int(waits),
                                 wait_ms=wait_ms, compile_wait_ms=compile_ms, from_pipelines=ms - work <= 100))
            continue
        words = line.split()
        if words and not line.startswith('alias') and 'echo' not in line:
            for mark, name in marks.items():
                if mark in words:
                    phase = name
    views = []
    for (ph, name, why), found in sorted(targets.items()):
        index = sorted({i for i, _ in found})
        best = (1, index[0])
        run, start = 1, index[0]
        for a, b in zip(index, index[1:]):
            run, start = (run + 1, start) if b == a + 1 else (1, b)
            if run > best[0]:
                best = (run, start)
        # From the present before the run's first frame to the present that ends its last frame.
        first, last = max(best[1] - 1, 0), min(best[1] + best[0] - 1, len(times) - 1)
        views.append(dict(phase=ph, target=name, why=why, frames=len(index), draws=sum(n for _, n in found),
                          longest_frames=best[0], longest_ms=round((times[last] - times[first]) * 1000, 1)))
    return slow, views


def target_skips(stdout_path):
    """Skipped draws by target over the whole run: {phase: {target: [frames, draws]}} from GL_SKIPTARGETS."""
    marks = dict(stutterstats.PHASES)
    phase, found = 'start', {}
    for line in stdout_path.read_text(errors='replace').splitlines():
        if line.startswith('GL_SKIPTARGETS '):
            for item in line.split()[2:]:
                target, _, draws = item.rsplit(':', 2)
                total = found.setdefault(phase, {}).setdefault(target, [0, 0])
                total[0] += 1
                total[1] += int(draws)
            continue
        words = line.split()
        if words and not line.startswith('alias') and 'echo' not in line:
            for mark, label in marks.items():
                if mark in words:
                    phase = label
    return found


def play_build_gaps(stats):
    """Play-phase (walk1, walk2) gaps over 100 ms during which tometal built pipelines: from stutterstats' listing."""
    found, phase, gap = [], None, None
    for line in stats.read_text(errors='replace').splitlines():
        m = re.match(r'\s+(\w+)\s+t=.*?\s([\d.]+) ms', line)
        if m:
            phase, gap = m[1], float(m[2])
            continue
        m = re.search(r'\[tometal\] hitch [\d.]+ ms: (\d+) pipeline builds ([\d.]+) ms', line)
        if m and phase in ('walk1', 'walk2') and int(m[1]) > 0:
            found.append(dict(phase=phase, gap_ms=gap, builds=int(m[1]), build_ms=float(m[2])))
    return found


def main():
    argv, extra = sys.argv[1:], []
    if '--' in argv:
        argv, extra = argv[:argv.index('--')], argv[argv.index('--') + 1:]
    keep = '--keep' in argv
    argv = [a for a in argv if a != '--keep']
    vsync = 'user'
    if '--vsync' in argv:
        at = argv.index('--vsync')
        vsync = argv[at + 1]
        del argv[at:at + 2]
    baseline = None
    if '--baseline' in argv:
        at = argv.index('--baseline')
        baseline = Path(argv[at + 1]).resolve()
        del argv[at:at + 2]
    size = '1920x1200'
    if '--size' in argv:
        at = argv.index('--size')
        size = argv[at + 1]
        del argv[at:at + 2]
    if len(argv) != 3 or vsync not in ('user', '1'):
        sys.exit(__doc__)
    root, user, name = Path(argv[0]).resolve(), Path(argv[1]).resolve(), argv[2]
    saved_video = (user / 'cfg/videoconfig_mac.cfg').read_text(errors='replace')
    settings = dict(re.findall(r'"(\w+)"\s+"([^"]*)"', saved_video))
    stage = root / ('s-' + name)
    out = root / 'evidence/route' / name
    seed.clone(identity.source(root), stage)
    seed.user_data(stage, user, 'saved', saves=True)
    if baseline:
        for name_ in ('libtometal.dylib', 'tometal_pipelines.bin', 'tometal_maprecipes.bin', 'tometal_shipped.json'):
            (stage / 'bin' / name_).unlink()
            shutil.copy2(baseline / name_, stage / 'bin' / name_)
    out.mkdir(parents=True)
    cache = seed.metal_cache(stage)
    assert not cache.exists(), cache
    assert not (stage / 'bms/mtlshadercache.bin').exists() and not (stage / 'bms/mtlpipelines').exists()
    newest = max((stage / 'bms/save').glob('*.sav'), key=lambda f: f.stat().st_mtime)
    started = time.time()
    env = dict(os.environ, STUT_SEGMENT='8', STUT_WALK2='30', STUT_SAVE=newest.stem, BMS_STEAMSTUB='1',
               STUT_BLOCK_TIMEOUT='240', STUT_LOADWAIT='900', STUT_ENDWAIT='22', TMPDIR=str(root / 'tmp'),
               STUT_VSYNC=settings['mat_vsync'] if vsync == 'user' else '1')
    command = PY + [str(METAL / 'stutterwalk.py'), str(stage), str(out), '--cold']
    wide, tall = size.split('x')
    env['STUT_VIDEOMODE'] = '%s %s' % (wide, tall)
    if extra:
        command += ['--'] + extra
    with open(out / 'driver.log', 'w') as log:
        subprocess.run(command, env=env, stdout=log, stderr=subprocess.STDOUT, timeout=3600)
    stdout = (out / 'stdout.log').read_text(errors='replace')
    console = (out / 'console.log').read_text(errors='replace')
    run = (out / 'run.txt').read_text()
    stats = json.loads(subprocess.run(PY + [str(METAL / 'stutterstats.py'), str(out / 'stdout.log'), '--json',
                                            '--list', '50'], capture_output=True, text=True, check=True).stdout)
    phases = stats['phases']
    _, _, starts = stutterstats.parse(str(out / 'stdout.log'))
    skipped = starts['_skipped']

    # Shader work on the loading (shaderapi's) thread, from tometal's hitch lines, as the lane's loadtable.py counts it.
    created = [float(v) for v in re.findall(r'shaders (?:translated|created) ([\d.]+) ms', console)]
    waits = [float(v) for v in re.findall(r'draws waited for \d+ translations ([\d.]+) ms', console)]
    session = re.findall(r'\[tometal\] (session: shader translation.*)', console + stdout)[-1:]
    numbers = {}
    if session:
        for key, pattern in dict(
                by_workers=r'(\d+) by workers', in_draws=r'(\d+) in draws', on_creating_thread=r'(\d+) on the creating thread',
                from_shipped=r'shaders (\d+) from the shipped libraries', compiled_here=r'(\d+) compiled here',
                frames_left_out=r'(\d+) frames left out draws', draws_left_out=r'frames left out draws \((\d+) draws\)',
                cache_hits=r'cache (\d+) hits', cache_misses=r'(\d+) misses').items():
            found = re.search(pattern, session[0])
            numbers[key] = int(found[1]) if found else None
    walk = {}
    for label, pairs in (('walk1', (('STUT_WALK1', 'WALK_START'), ('STUT_TRANSITION', 'WALK_END'))),
                         ('walk2', (('STUT_WALK2', 'WALK_START'), ('STUT_END', 'WALK_END')))):
        for which in ('stdout', 'console'):
            renamed(out / (which + '.log'), out / ('%s-%s.log' % (label, which)), pairs)
        walk[label] = subprocess.run(PY + [str(METAL / 'walkstats.py'), str(out / (label + '-stdout.log'))],
                                     capture_output=True, text=True).stdout.strip().splitlines()[:1]
    bands = subprocess.run(PY + [str(METAL / 'shownbands.py'), str(out / 'walk1-console.log'),
                                 str(out / 'walk2-console.log')], capture_output=True, text=True).stdout
    (out / 'bands.md').write_text(bands)
    both = stdout + (out / 'stderr.log').read_text(errors='replace')
    build_gaps = play_build_gaps(out / 'stats.txt')
    slow_frames, views = play_frames(out / 'stdout.log')
    hitch_gate = [f for f in slow_frames if f['from_pipelines']]
    presented, shown = stdout.count('GL_PRESENT '), stdout.count('GL_SHOWN ')
    code = re.search(r'exit (-?\d+) after (\d+)s', run)
    game_pids = re.findall(r'^\S+\s+bms_osx.*$', (out / 'frontmost.txt').read_text(errors='replace'), re.M)
    result = dict(
        run=name, baseline=str(baseline or 'staged'), renderer=sorted(set(re.findall(r'^Renderer: .*$', both, re.M))),
        save=newest.name, exit=code and int(code[1]), seconds=code and int(code[2]),
        start_s=round(phases['start']['end'] - phases['start']['start'], 1) if 'start' in phases else None,
        phases={p: dict(frames=d['frames'], worst_ms=round(d['worst']), over100=d['over100'], over50=d['over50'])
                for p, d in phases.items()},
        skipped_draw_frames={p: dict(frames=v[0], draws=v[1]) for p, v in skipped.items()},
        # The startup lines are printed before console.log opens (stderr).
        worker_lines=sorted(set(re.findall(
            r'\[tometal\] (shader translation: \d+ worker threads|shader translation cache: .*)', console + both))),
        loading_thread_shader_ms=round(sum(created), 1), loading_thread_hitch_values=created,
        not_skipped=re.findall(r'\[tometal\] session: (\d+ draws not skipped.*)', console + stdout)[-1:],
        draw_wait_ms=round(sum(waits), 1), session=session, session_numbers=numbers,
        map_prebuild=sorted(set(re.findall(r'\[tometal\] (map .*|per-map pipeline lists.*)', console + stdout))),
        prebuild=sorted(set(re.findall(r'\[tometal\] (pre-built .*|pipeline recipes: .*)', console + stdout))),
        walkstats=walk,
        # Not problems: pipelines without colour output stay out of the local archive (built again next launch, as
        # in every Metal run), and the summaries that count 0 failures.
        left_out_of_archive=len(set(re.findall(LEFT_OUT, both))),
        problems=sorted({l for l in re.findall(
            r'.*(?:Host_Error|GL_INVALID|GL error 0x[1-9a-f]|failed assertion|shader library .* unusable'
            r'|\[tometal\].*(?:fail|error)).*', both, re.I)
            if not re.search(LEFT_OUT, l) and not identity.zero_failures_only(l)})[:20],
        suppressed=re.findall(r'.*\[nofocus\] suppressed.*', both), frontmost=game_pids,
        god=re.findall(r'godmode (ON|OFF)', console), save_loads=console.count('Loading game from save/'),
        transition_loaded='bm_c2a1b loaded: True' in run, blocks_resent=re.findall(r'block \d+ did not run: sent again', run),
        run_notes=run.splitlines()[1:], identifier=probe.test_identifier(stage).decode(),
        crash_reports=[os.path.basename(p) for p in glob.glob(str(probe.REPORTS / 'bms_osx-*.ips'))
                       if os.path.getmtime(p) > started - 5 and str(stage) in Path(p).read_text(errors='replace')])
    in_play = [skipped.get(p, (0, 0)) for p in ('walk1', 'walk2')]
    result.update(
        user_settings={k: settings.get(k) for k in ('ScreenWidth', 'ScreenHeight', 'ScreenWindowed', 'mat_vsync',
                                                     'ScreenMSAA', 'r_waterforcereflectentities', 'r_waterforceexpensive')},
        vsync_used=env['STUT_VSYNC'], launch_args=extra,
        play_skipped_frames=sum(v[0] for v in in_play), play_skipped_draws=sum(v[1] for v in in_play),
        play_frames_over_100ms_with_pipeline_work=slow_frames, play_frames_over_100ms_from_pipelines=hitch_gate,
        play_shown_gaps_over_100ms_with_pipeline_builds=build_gaps, play_skipped_views=views,
        longest_view_gap=max(((v['longest_frames'], v['longest_ms']) for v in views), default=(0, 0)),
        tometal_session=re.findall(r'\[tometal\] (session: (?:\d+ draws built for|budgeted waits).*)', console + stdout)[-2:],
        shown_over_rendered=dict(shown=shown, rendered=presented, ratio=round(shown / max(presented, 1), 4)))
    recipes = stage / 'bms/mtlpipelines.bin'
    if recipes.is_file():
        shutil.copy2(recipes, out / 'mtlpipelines.bin')
        data = recipes.read_bytes()
        record = struct.unpack_from('<III', data)[2]
        result['recipes_recorded'] = (len(data) - 12) // record
        # The pipelines this run built that the shipped lists lack, by sample count (byte 181 of a record).
        counts = {}
        for at in range(12, len(data) - record + 1, record):
            counts[data[at + 181]] = counts.get(data[at + 181], 0) + 1
        result['recipes_recorded_by_samples'] = counts
    skips = target_skips(out / 'stdout.log')
    result['skips_by_phase_and_target'] = skips
    result['backbuffer_skips'] = {p: t['backbuffer'] for p, t in skips.items() if 'backbuffer' in t}
    result['video_modes'] = re.findall(r'Changing resolutions from .*|IDirect3DDevice9::(?:Create|Reset): .*|'
                                       r'MSAA: \d+ samples requested, \d+ in use|'
                                       r'pipeline pre-build: \d+ shipped \d+x MSAA recipes queued', console + both)
    dumps = stage / 'bms/mtlshaders'
    if dumps.is_dir():
        shutil.copytree(dumps, out / 'mtlshaders', dirs_exist_ok=True)
    # The route ran as meant: god mode on throughout, one save load, the level change loaded, a clean quit.
    ran = bool(result['exit'] == 0 and result['transition_loaded'] and result['god'][:1] == ['ON']
               and result['save_loads'] == 1 and result['renderer'] == ['Renderer: Metal (saved setting)']
               and not result['suppressed'] and not result['frontmost'] and not result['crash_reports']
               and not result['problems'])
    want = settings.get('ScreenMSAA')
    right_mode = any(re.search(r'(?:Reset|Create): BackBuf[Ww]idth: %s, BackBuf[Hh]eight: %s, .*Multisample[Tt]ype: %s\b' % (wide, tall, want), l)
                     for l in result['video_modes'])
    result['mode_as_asked'] = right_mode
    ran = ran and right_mode
    result.update(route_ran=ran, passed=bool(
        ran and not hitch_gate and numbers.get('compiled_here') == 0
        and all(v['longest_frames'] <= VIEW_FRAMES or v['longest_ms'] <= VIEW_MS for v in views)))
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))
    print(bands)
    if not keep:
        shutil.rmtree(stage)
        shutil.rmtree(cache, ignore_errors=True)


if __name__ == '__main__':
    main()
