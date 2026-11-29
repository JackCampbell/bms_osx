#!/usr/bin/env python3
"""Integration 28: lane bms-metal-stutter's walk on the user's newest save, cold, with that lane's numbers.

usage: stutter.py <int28-dir> <user game folder (read)> <run-name> <metal|gl>
metal: the renderer saved in the user's renderer_mac.cfg (no launch flag); gl: -gl over it. A private stage
<int28-dir>/s-<run-name> (a copy of the user's saves, settings and shader list) runs macos/metal/stutterwalk.py
--cold with 8 s segments and a 20 s walk on bm_c2a1b, as the lane's table did. Then, per phase, walkstats.py and
shownbands.py (lane bms-metal-fix2) on copies of the logs with the walk's markers renamed to theirs, and the
lane's batch-table figures. Results: <int28-dir>/evidence/stutter/<run-name>/.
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
PY = [sys.executable, '-I']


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
    if len(sys.argv) != 5 or sys.argv[4] not in ('metal', 'gl'):
        sys.exit(__doc__)
    root, user, name, renderer = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve(), sys.argv[3], sys.argv[4]
    stage = root / ('s-' + name)
    out = root / 'evidence/stutter' / name
    seed.clone(identity.source(root), stage)
    seed.user_data(stage, user, 'saved', saves=True)
    out.mkdir(parents=True)
    cache = seed.metal_cache(stage)
    assert not cache.exists(), cache
    newest = max((stage / 'bms/save').glob('*.sav'), key=lambda f: f.stat().st_mtime)
    started = time.time()
    # 240 s before the driver resends a block: with the drive saturated, 60 s lost the cheat block in one run.
    env = dict(os.environ, STUT_SEGMENT='8', STUT_WALK2='20', STUT_SAVE=newest.stem, BMS_STEAMSTUB='1',
               STUT_BLOCK_TIMEOUT='240', TMPDIR=str(root / 'tmp'))
    command = PY + [str(METAL / 'stutterwalk.py'), str(stage), str(out), '--cold']
    if renderer == 'gl':
        command += ['--', '-gl']
    with open(out / 'driver.log', 'w') as log:
        subprocess.run(command, env=env, stdout=log, stderr=subprocess.STDOUT, timeout=2400)
    stdout = (out / 'stdout.log').read_text(errors='replace')
    run = (out / 'run.txt').read_text()
    stats = json.loads(subprocess.run(PY + [str(METAL / 'stutterstats.py'), str(out / 'stdout.log'), '--json',
                                            '--list', '50'], capture_output=True, text=True, check=True).stdout)
    phases = stats['phases']
    play = [p for p in ('walk1', 'walk2') if p in phases]
    pipeline_gaps = 0
    for phase, _, _, gap, lines, _ in stats['hitches']:
        for line in lines:
            m = re.search(r'hitch [\d.]+ ms: (\d+) pipeline builds ([\d.]+) ms', line)
            if phase in play and m and float(m.group(2)) > 0.4 * gap:
                pipeline_gaps += 1
    hitches = re.findall(r'\[tometal\] hitch ([\d.]+) ms: (\d+) pipeline builds ([\d.]+) ms.*', stdout)
    blocked = [h for h in hitches if int(h[1])]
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
    pids = re.findall(r'^\S+\s+bms_osx.*$', (out / 'frontmost.txt').read_text(errors='replace'), re.M)

    def figure(names, key, fold=max):
        values = [phases[p][key] for p in names if p in phases]
        return fold(values) if values else None

    result = dict(
        run=name, renderer=sorted(set(re.findall(r'^Renderer: .*$', stdout, re.M))),
        save=newest.name, exit=code and int(code[1]), seconds=code and int(code[2]),
        start_s=round(figure(['start'], 'end') - figure(['start'], 'start', min), 1),
        start_worst_ms=round(figure(['start'], 'worst')), play_worst_ms=round(figure(play, 'worst') or 0),
        play_over100=figure(play, 'over100', sum), play_over50=figure(play, 'over50', sum),
        play_frames=figure(play, 'frames', sum), transition_worst_ms=round(figure(['transition'], 'worst') or 0),
        phases_seen=sorted(phases), pipeline_build_gaps_in_play=pipeline_gaps, tometal_hitch_lines=len(hitches),
        hitch_lines_with_render_thread_builds=blocked, walkstats=walk,
        prebuild=sorted(set(re.findall(r'\[tometal\] (pre-built .*|pipeline recipes: .*)', stdout))),
        background_builds=re.findall(r'\[tometal\] (.*(?:background|skipped).*)', stdout)[-2:],
        shader_lines=re.findall(r'\[tometal\] (\d+ shaders created \([^)]*\))', stdout)[-1:],
        problems=sorted(set(re.findall(
            r'.*(?:Host_Error|GL_INVALID|GL error 0x[1-9a-f]|failed assertion|shader library .* unusable'
            r'|\[tometal\].*(?:fail|error)).*', both, re.I)))[:20],
        suppressed=re.findall(r'.*\[nofocus\] suppressed.*', both), frontmost=pids,
        # The route is valid when god mode was on for it, nothing reloaded the save and both maps were walked.
        god=re.findall(r'godmode (ON|OFF)', (out / 'console.log').read_text(errors='replace')),
        save_loads=(out / 'console.log').read_text(errors='replace').count('Loading game from save/'),
        transition_loaded='bm_c2a1b loaded: True' in run,
        blocks_resent=re.findall(r'block \d+ did not run: sent again', run),
        run_notes=run.splitlines()[1:], identifier=probe.test_identifier(stage).decode(),
        crash_reports=[os.path.basename(p) for p in glob.glob(str(probe.REPORTS / 'bms_osx-*.ips'))
                       if os.path.getmtime(p) > started - 5 and str(stage) in Path(p).read_text(errors='replace')])
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))
    print(bands)


if __name__ == '__main__':
    main()
