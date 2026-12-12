#!/usr/bin/env python3
"""Integration 29: lane bms-metal-firstload's cold route on the user's newest save, on the saved Metal choice.

usage: metal_route.py <int29-dir> <user bms folder (read)> <run-name>
A private stage <int29-dir>/s-<run-name> (identity.py: empty Metal cache) with the user's saves, settings, shader list
and saved renderer choice runs macos/metal/stutterwalk.py --cold, as the lane ran it: 8 s segments on bm_c2a1a, the
level change, 30 s on bm_c2a1b. No launch flag chooses the renderer. Reported against the lane's numbers:
- shader translation off the loading thread: the "N worker threads" line, the session line's "on the creating thread"
  count, and the shader time tometal's hitch lines put on the loading thread (lane: 9-11 ms cold);
- shaders compiled at runtime (session line; lane: 0);
- frames that left out draws per phase (lane, after: 0 on bm_c2a1a, 2 frames / 2 draws after the level change);
- frames shown / frames rendered per walk (walkstats.py, shownbands.py).
Results: <int29-dir>/evidence/route/<run-name>/.
"""
import glob
import json
import os
import re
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

METAL = HERE.parents[1] / 'macos/metal'
sys.path.insert(0, str(METAL))
import stutterstats  # noqa: E402

PY = [sys.executable, '-I']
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


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    root, user, name = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve(), sys.argv[3]
    stage = root / ('s-' + name)
    out = root / 'evidence/route' / name
    seed.clone(identity.source(root), stage)
    seed.user_data(stage, user, 'saved', saves=True)
    out.mkdir(parents=True)
    cache = seed.metal_cache(stage)
    assert not cache.exists(), cache
    assert not (stage / 'bms/mtlshadercache.bin').exists() and not (stage / 'bms/mtlpipelines').exists()
    newest = max((stage / 'bms/save').glob('*.sav'), key=lambda f: f.stat().st_mtime)
    started = time.time()
    env = dict(os.environ, STUT_SEGMENT='8', STUT_WALK2='30', STUT_SAVE=newest.stem, BMS_STEAMSTUB='1',
               STUT_BLOCK_TIMEOUT='240', STUT_LOADWAIT='900', STUT_ENDWAIT='22', TMPDIR=str(root / 'tmp'))
    command = PY + [str(METAL / 'stutterwalk.py'), str(stage), str(out), '--cold']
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
    session = re.findall(r'\[tometal\] (session: .*)', console + stdout)[-1:]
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
    code = re.search(r'exit (-?\d+) after (\d+)s', run)
    game_pids = re.findall(r'^\S+\s+bms_osx.*$', (out / 'frontmost.txt').read_text(errors='replace'), re.M)
    result = dict(
        run=name, renderer=sorted(set(re.findall(r'^Renderer: .*$', both, re.M))),
        save=newest.name, exit=code and int(code[1]), seconds=code and int(code[2]),
        start_s=round(phases['start']['end'] - phases['start']['start'], 1) if 'start' in phases else None,
        phases={p: dict(frames=d['frames'], worst_ms=round(d['worst']), over100=d['over100'], over50=d['over50'])
                for p, d in phases.items()},
        skipped_draw_frames={p: dict(frames=v[0], draws=v[1]) for p, v in skipped.items()},
        # The startup lines are printed before console.log opens (stderr).
        worker_lines=sorted(set(re.findall(
            r'\[tometal\] (shader translation: \d+ worker threads|shader translation cache: .*)', console + both))),
        loading_thread_shader_ms=round(sum(created), 1), loading_thread_hitch_values=created,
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
            if not re.search(LEFT_OUT, l) and ' (0 failed; ' not in l and ' 0 failed command buffers' not in l})[:20],
        suppressed=re.findall(r'.*\[nofocus\] suppressed.*', both), frontmost=game_pids,
        god=re.findall(r'godmode (ON|OFF)', console), save_loads=console.count('Loading game from save/'),
        transition_loaded='bm_c2a1b loaded: True' in run, blocks_resent=re.findall(r'block \d+ did not run: sent again', run),
        run_notes=run.splitlines()[1:], identifier=probe.test_identifier(stage).decode(),
        crash_reports=[os.path.basename(p) for p in glob.glob(str(probe.REPORTS / 'bms_osx-*.ips'))
                       if os.path.getmtime(p) > started - 5 and str(stage) in Path(p).read_text(errors='replace')])
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))
    print(bands)


if __name__ == '__main__':
    main()
