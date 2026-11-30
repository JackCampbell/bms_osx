#!/usr/bin/env python3
"""A repeatable OpenGL against Metal benchmark: one demo recorded from the user's save, played with timedemo.

usage: bench.py <work dir> <user bms folder (read)> stage <name>
       bench.py <work dir> <user bms folder (read)> record <stage name> <demo> [--seconds 40]
       bench.py <work dir> <user bms folder (read)> play <stage name> <gl|metal> <demo> <run name>
                [--size 1920x1200] [--runs 2] [--profile SECS] [--template NAME] [-- extra launch args]
stage   clones the staged game (BENCH_SOURCE) into <work dir>/s-<name> (private bundle id, int31's identity.py) with the
        user's saves, settings (windowed) and shader list.
record  `+load <newest save>`, then a scripted walk at fps_max 60 recorded into <demo>.dem; copies it to <work dir>/demos.
play    `timedemo_runcount <runs>; timedemoquit <demo>` at the main menu with mat_vsync 0, fps_max 0 and the backbuffer
        at --size; per run the engine's own result line, and from -gl_trace_frames the frame-time distribution of each
        run. --profile attaches an xctrace template (--template, default Time Profiler) for SECS during the last run
        (<out>/time.trace).
report  <run name>: reads a finished run again.
passlog <stage name> <demo> <run name>: one frame's draw list and some frames' pass breaks, from the console log.
deps    <stage name> <gl|metal> <demo> <run name>: timedemo as `play`, with mtl_debug 2 (pass breaks and the textures
        that caused them) switched on for a few frames at a few points of the demo.
Games run through playtest/nofocus/launch.sh only. Results: <work dir>/ev/<run name>/.
"""
import json
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
BMS = HERE.parents[2]
sys.dont_write_bytecode = True
sys.path.insert(0, str(BMS / 'integration/int23'))
sys.path.insert(0, str(BMS / 'integration/int31'))
import probe  # noqa: E402
import identity  # noqa: E402
import seed  # noqa: E402

LAUNCH = str(probe.LAUNCH)
# The game folder stages are cloned from (integration 31's staged game); only read.
SOURCE = Path(os.environ.get('BENCH_SOURCE', '/Volumes/Expansion/mac-ports/blackmesa-work/int31/staging-game/game'))


def option(argv, name, default):
    if name in argv:
        at = argv.index(name)
        value = argv[at + 1]
        del argv[at:at + 2]
        return value
    return default


def hook(stage, line):
    path = stage / 'bms/cfg/skill_manifest.cfg'
    text = path.read_text(errors='replace')
    if path.is_symlink():
        path.unlink()
    text = '\n'.join(l for l in text.splitlines() if 'bench_' not in l)
    path.write_text(text.rstrip() + '\n' + (line + '\n' if line else ''))


def env():
    return dict(os.environ, BMS_STEAMSTUB='1')


def record(work, stage, demo, seconds):
    bms = stage / 'bms'
    save = max((bms / 'save').glob('*.sav'), key=lambda f: f.stat().st_mtime).stem
    steps = ['gameui_hide', 'record %s' % demo]
    # `wait` counts command-buffer passes, several per tick here: about 450 a second at fps_max 60 (the first
    # recording, 2,160 waits, came to 4.8 s). Walk, turn left and right, jump now and then.
    for k in range(max(1, seconds // 6)):
        steps += ['+forward', 'wait 960', '+right' if k % 2 else '+left', 'wait 240', '-right', '-left', 'wait 600',
                  '+jump', 'wait 80', '-jump', 'wait 400', '-forward', '+left', 'wait 420', '-left']
    steps += ['stop', 'echo BENCH_RECORDED', 'wait 120', 'quit']
    lines = ['sv_cheats 1', 'god', 'notarget', 'fps_max 60', 'engine_no_focus_sleep 0']
    chunks, current = [], []
    for step in steps:
        if current and len('; '.join(current + [step])) > 380:
            chunks.append(current)
            current = []
        current.append(step)
    chunks.append(current)
    cfg = ['alias bench_%d "%s"' % (k, '; '.join(c + (['bench_%d' % (k + 1)] if k + 1 < len(chunks) else [])))
           for k, c in enumerate(chunks)]
    # Once, 300 frames after the first map-load hook: nothing may run during the save's restore.
    cfg += ['alias bench_kick "alias bench_kick; wait 300; %s; wait 60; bench_0"' % '; '.join(lines)]
    (bms / 'cfg/bench_rec.cfg').write_text('\n'.join(cfg) + '\n')
    hook(stage, 'bench_kick')
    out = work / 'ev' / ('record-' + demo)
    out.mkdir(parents=True)
    with open(out / 'stdout.log', 'wb') as log:
        subprocess.run([LAUNCH, str(stage), '-metal', '+exec', 'bench_rec', '+load', save], stdout=log,
                       stderr=subprocess.STDOUT, env=env(), timeout=1200)
    hook(stage, '')
    shutil.copy2(bms / 'console.log', out / 'console.log')
    (work / 'demos').mkdir(exist_ok=True)
    shutil.copy2(bms / (demo + '.dem'), work / 'demos' / (demo + '.dem'))
    text = (out / 'console.log').read_text(errors='replace')
    print('save', save, 'recorded', 'BENCH_RECORDED' in text, (work / 'demos' / (demo + '.dem')).stat().st_size, 'bytes')
    print('\n'.join(re.findall(r'.*(?:godmode|Recording|Completed demo|BENCH_).*', text)[-6:]))


# mtl_stats' per-second line.
STATS = re.compile(r'(?P<fps>[\d.]+) fps: (?P<draws>\d+) draws, (?P<passes>\d+) passes, (?P<clears>\d+) clears per frame.*?'
                   r'(?P<fence_waits>[\d.]+) fence waits per frame \([\d.]+ in mid-pass, (?P<restarts>[\d.]+) pass restarts'
                   r'(?:, (?P<learned>[\d.]+) learned at a pass start)?.*?(?P<copies>[\d.]+) restarts to sample a copy of a target; '
                   r'GPU (?P<gpu_ms>[\d.]+) ms per frame; waiting for a free frame (?P<frame_wait_ms>[\d.]+) ms'
                   r'(?:.*?attachments per frame: (?P<load_mb>[\d.]+) MB loaded, (?P<store_mb>[\d.]+) MB stored, '
                   r'(?P<resolve_mb>[\d.]+) MB resolved, (?P<empty_passes>[\d.]+) passes with no draw or clear \((?P<empty_mb>[\d.]+) MB)?')


def percentile(values, q):
    return values[min(len(values) - 1, int(q * len(values)))]


def distribution(frames):
    gaps = sorted((b - a) * 1000 for a, b in zip(frames, frames[1:]))
    if not gaps:
        return None
    total = frames[-1] - frames[0]
    return dict(frames=len(gaps), seconds=round(total, 2), fps=round(len(gaps) / total, 1),
                median_ms=round(percentile(gaps, .5), 2), p90_ms=round(percentile(gaps, .9), 2),
                p99_ms=round(percentile(gaps, .99), 2), p999_ms=round(percentile(gaps, .999), 2),
                max_ms=round(gaps[-1], 1), over_16=sum(g > 16.7 for g in gaps), over_50=sum(g > 50 for g in gaps),
                over_100=sum(g > 100 for g in gaps))


def play(work, stage, renderer, demo, name, size, runs, profile, template, extra):
    bms = stage / 'bms'
    shutil.copy2(work / 'demos' / (demo + '.dem'), bms / (demo + '.dem'))
    hook(stage, '')
    wide, tall = size.split('x')
    (bms / 'cfg/bench_play.cfg').write_text('\n'.join([
        'con_timestamp 0', 'engine_no_focus_sleep 0', 'mat_vsync 0', 'fps_max 0', 'mtl_stats 1', 'mtl_hitch_ms 50',
        'mat_setvideomode %s %s 1 0' % (wide, tall),
        'alias bench_go "wait 600; timedemo_runcount %d; timedemoquit %s"' % (runs, demo), 'bench_go']) + '\n')
    out = work / 'ev' / name
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    log = bms / 'console.log'
    log.unlink(missing_ok=True)
    command = [LAUNCH, str(stage), '-' + renderer, '-gl_trace_frames', '+mat_vsync', '0'] + extra + ['+exec', 'bench_play']
    load0 = os.getloadavg()
    started = time.time()
    tracer = None
    with open(out / 'stdout.log', 'wb') as stream:
        game = subprocess.Popen(command, stdout=stream, stderr=subprocess.STDOUT, env=env(), start_new_session=True)
        try:
            while game.poll() is None and time.time() - started < 1800:
                text = log.read_text(errors='replace') if log.exists() else ''
                tail = text.split('Playing demo')[-1]
                drawn = [int(d) >= 100 for d in re.findall(r' fps: (\d+) draws', tail)]
                # In the last run, two whole seconds after it renders the demo's scene again (the first line after a
                # run's start covers the load).
                if (profile and tracer is None and text.count('Playing demo') == runs
                        and len(drawn) >= 3 and all(drawn[-2:])):
                    tracer = subprocess.Popen(
                        ['xcrun', 'xctrace', 'record', '--template', template] +
                        sum((['--instrument', i] for i in os.environ.get('BENCH_INSTRUMENTS', '').split(',') if i), []) +
                        ['--attach', str(game.pid),
                         '--time-limit', '%ds' % profile, '--output', str(out / 'time.trace')],
                        stdout=open(out / 'xctrace.log', 'w'), stderr=subprocess.STDOUT)
                time.sleep(0.5)
        finally:
            if game.poll() is None:
                game.kill()
            code = game.wait()
            if tracer:
                tracer.wait(timeout=600)
    console = log.read_text(errors='replace') if log.exists() else ''
    (out / 'console.log').write_text(console)
    (out / 'run.json').write_text(json.dumps(dict(run=name, renderer=renderer, demo=demo, size=size, exit=code,
                                                  extra=extra, load=[round(v, 1) for v in load0],
                                                  load_end=round(os.getloadavg()[0], 1)), indent=1))
    report(out)


def report(out):
    run = json.loads((out / 'run.json').read_text())
    console = (out / 'console.log').read_text(errors='replace')
    stdout = (out / 'stdout.log').read_text(errors='replace')
    # The engine prints its result line at the end of each run; the run's frames are the presents of the last
    # `frames` frames before that line.
    results, presents, seconds = [], [], []
    for line in stdout.splitlines():
        s = STATS.search(line)
        if s:
            seconds.append({k: float(v or 0) for k, v in s.groupdict().items()})
        # The game's threads share stdout: another line can follow on the same one.
        m = re.match(r'GL_PRESENT (\d+\.\d{6})', line)
        if m:
            presents.append(float(m[1]))
            continue
        m = re.search(r'(\d+) frames ([\d.]+) seconds\s+([\d.]+) fps \(\s*([\d.]+) ms/f\)\s+([\d.]+) fps variability', line)
        if m:
            count = int(m[1])
            # tometal's per-second lines of this run, without the first (the demo's map load).
            own = [x for x in seconds if x['draws'] >= 100]		# gameplay seconds, not the map load's
            results.append(dict(engine=dict(frames=count, seconds=float(m[2]), fps=float(m[3]), ms=float(m[4])),
                                frames=distribution(presents[-count - 1:]),
                                metal={k: round(sorted(x[k] for x in own)[len(own) // 2], 2) for k in own[0]} if own else None))
            seconds = []
    result = dict(run, results=results,
                  renderer_lines=sorted(set(re.findall(r'^Renderer: .*$', stdout + console, re.M))),
                  mode=re.findall(r'.*(?:backbuffer \d+x\d+|Setting video mode|backbuffer).*', stdout + console)[-3:],
                  session=re.findall(r'\[tometal\] (session: .*)', stdout + console)[-3:],
                  suppressed=re.findall(r'.*\[nofocus\] suppressed.*', stdout))
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))


def passlog(work, stage, demo, name, size, extra):
    """One frame's draws (mtl_log_frame) and a few frames' pass breaks (mtl_debug 1) during demo playback."""
    bms = stage / 'bms'
    shutil.copy2(work / 'demos' / (demo + '.dem'), bms / (demo + '.dem'))
    hook(stage, '')
    wide, tall = size.split('x')
    (bms / 'cfg/bench_play.cfg').write_text('\n'.join([
        'con_timestamp 0', 'engine_no_focus_sleep 0', 'mat_vsync 0', 'fps_max 60',
        'mat_setvideomode %s %s 1 0' % (wide, tall),
        'alias bench_f "mtl_log_frame 1; wait 1200"',
        'alias bench_end "bench_f; bench_f; bench_f; mtl_debug 2; wait 30; mtl_debug 0; bench_f; bench_f; bench_f; quit"',
        'alias bench_go "wait 600; playdemo %s; wait 11000; bench_end"' % demo, 'bench_go']) + '\n')
    out = work / 'ev' / name
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    (bms / 'console.log').unlink(missing_ok=True)
    with open(out / 'stdout.log', 'wb') as stream:
        subprocess.run([LAUNCH, str(stage), '-metal', '+exec', 'bench_play'] + extra, stdout=stream,
                       stderr=subprocess.STDOUT, env=env(), timeout=900)
    shutil.copy2(bms / 'console.log', out / 'console.log')
    text = (out / 'console.log').read_text(errors='replace')
    print(len(text.splitlines()), 'console lines')


def deps(work, stage, demo, name, size, extra):
    """The passes restarted for a dependency wait (mtl_log_deps) in the second of two timedemo runs: per pass target and
    texture, restarts per frame."""
    bms = stage / 'bms'
    shutil.copy2(work / 'demos' / (demo + '.dem'), bms / (demo + '.dem'))
    hook(stage, '')
    wide, tall = size.split('x')
    (bms / 'cfg/bench_play.cfg').write_text('\n'.join([
        'con_timestamp 0', 'engine_no_focus_sleep 0', 'mat_vsync 0', 'fps_max 0', 'mtl_stats 1', 'mtl_log_deps 30000',
        'mat_setvideomode %s %s 1 0' % (wide, tall),
        'alias bench_go "wait 600; timedemo_runcount 2; timedemoquit %s"' % demo, 'bench_go']) + '\n')
    out = work / 'ev' / name
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    (bms / 'console.log').unlink(missing_ok=True)
    load0 = os.getloadavg()
    with open(out / 'stdout.log', 'wb') as stream:
        subprocess.run([LAUNCH, str(stage), '-metal', '+mat_vsync', '0'] + extra + ['+exec', 'bench_play'],
                       stdout=stream, stderr=subprocess.STDOUT, env=env(), timeout=900)
    shutil.copy2(bms / 'console.log', out / 'console.log')
    text = (out / 'stdout.log').read_text(errors='replace').split('Playing demo')[-1]
    frames = [int(f) for f in re.findall(r'dependency: frame (\d+)', text)]
    span = (max(frames) - min(frames) + 1) if frames else 1
    counts = {}
    for m in re.finditer(r"dependency: frame \d+ pass '([^']*)' \(enc \d+\) draw (\d+) samples s(\d+),? ('[^']*'|the UI snapshot)", text):
        key = (m[1], m[4], 's' + m[3])
        counts[key] = counts.get(key, 0) + 1
    print('load', [round(v, 1) for v in load0], 'restarts logged', len(frames), 'over', span, 'frames')
    for k, c in sorted(counts.items(), key=lambda x: -x[1])[:30]:
        print('%6.2f per frame  pass %s samples %s %s' % (c / span, *k))


def main():
    argv, extra = sys.argv[1:], []
    if '--' in argv:
        argv, extra = argv[:argv.index('--')], argv[argv.index('--') + 1:]
    size = option(argv, '--size', '1920x1200')
    runs = int(option(argv, '--runs', '2'))
    seconds = int(option(argv, '--seconds', '40'))
    profile = int(option(argv, '--profile', '0'))
    template = option(argv, '--template', 'Time Profiler')
    if len(argv) == 4 and argv[2] == 'report':
        report(Path(argv[0]).resolve() / 'ev' / argv[3])
        return
    if len(argv) < 4:
        sys.exit(__doc__)
    work, user, action = Path(argv[0]).resolve(), Path(argv[1]).resolve(), argv[2]
    stage = work / ('s-' + argv[3])
    if action == 'stage':
        seed.clone(SOURCE, stage)
        seed.user_data(stage, user, None, saves=True)
        print(stage, probe.test_identifier(stage).decode())
    elif action == 'record':
        record(work, stage, argv[4], seconds)
    elif action == 'deps':
        deps(work, stage, argv[4], argv[5], size, extra)
    elif action == 'passlog':
        passlog(work, stage, argv[4], argv[5], size, extra)
    elif action == 'play':
        play(work, stage, argv[4], argv[5], argv[6], size, runs, profile, template, extra)
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
