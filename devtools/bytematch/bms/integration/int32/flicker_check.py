#!/usr/bin/env python3
"""Integration 32: lane bms-r12-flicker's deterministic fast turn (8x MSAA, 1920x1200, flashlight on, 100 ms game
frames) on the staged game, against the same stage with integration 31's client, on Metal and OpenGL, back to back.

usage: flicker_check.py <int32-dir> <integration 31 staged game folder (read)>
A stage <int32-dir>/s-flk-base is a clone of the staged game (identity.source) whose bms/bin/client.dylib is
integration 31's (the only difference: the flicker fix is client code). parity/capture.sh runs metal/flicker's
scene fast_aa8 on both, in its own private clones (bundle ids com.crowbarcollective.par*), with the offline Steam
stand-in. metal/flicker/bestmatch.py then matches each jpeg with the other run's closest and reports the share of
the view black in one and lit in the other:
  false black in the new build = black in int32, lit in int31 (expected: noise, under 1 %);
  the fixed bug = black in int31, lit in int32 (the lane: up to 7.4 %, 5 of 16 frames over 1 %).
Results: <int32-dir>/evidence/flicker/.
"""
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path[:0] = [str(HERE), str(HERE.parent / 'int23')]
import identity  # noqa: E402  (BMS_STEAMSTUB=1)

METAL = HERE.parents[1] / 'macos/metal'
CAPTURE = HERE.parents[1] / 'macos/parity/capture.sh'
SCENES = METAL / 'flicker/scenes/fast_aa8.json'
PYTHON = '/Volumes/Expansion/mac-ports/blackmesa-work/bms-metal-parity/venv/bin/python'
FINAL = Path('/Volumes/Expansion/mac-ports/blackmesa-work/bms-r12-flicker/hz/fast-final-mtl/fast_aa8')


def match(a, b, out, name):
    run = subprocess.run([PYTHON, '-I', str(METAL / 'flicker/bestmatch.py'), str(a), str(b), '--sheet',
                          str(out / (name + '.png'))], capture_output=True, text=True, check=True)
    (out / (name + '.txt')).write_text(run.stdout)
    # One row per frame of A (the summary line that follows them is not a frame).
    rows = [float(v) for v in re.findall(r'^\s*\d+ ~\s*\d+.*black-in-A\s+([\d.]+)', run.stdout, re.M)]
    mean = re.search(r'mean best diff ([\d.]+)', run.stdout)
    return dict(worst_black=max(rows), over_1pct=sum(v > 1 for v in rows), frames=len(rows),
                mean_diff=float(mean[1]))


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    root, old = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
    out = root / 'evidence/flicker'
    out.mkdir(parents=True, exist_ok=True)
    base = root / 's-flk-base'
    if base.exists():
        sys.exit('%s exists' % base)
    subprocess.run(['cp', '-c', '-R', str(identity.source(root)), str(base)], check=True)
    (base / 'bms/bin/client.dylib').unlink()
    shutil.copy2(old / 'bms/bin/client.dylib', base / 'bms/bin/client.dylib')
    runs = {}
    for name, stage, renderer in (('int31-metal', base, '-metal'), ('int32-metal', identity.source(root), '-metal'),
                                  ('int31-gl', base, '-gl'), ('int32-gl', identity.source(root), '-gl')):
        target = out / name
        load = os.getloadavg()
        with open(out / (name + '.log'), 'w') as log:
            code = subprocess.run(['sh', str(CAPTURE), str(stage), str(target), '--scene-file', str(SCENES), '--',
                                   renderer, '-mtl_test_capture_asplayed'], stdout=log, stderr=subprocess.STDOUT,
                                  timeout=1800).returncode
        stats = json.loads((target / 'stats.json').read_text())['scenes']['fast_aa8']
        text = (target / 'fast_aa8/console.log').read_text(errors='replace') if (target / 'fast_aa8/console.log').is_file() else ''
        runs[name] = dict(exit=code, status=stats['status'], reason=stats.get('reason'),
                          jpegs=len(list((target / 'fast_aa8').glob('*.jpg'))),
                          renderer=sorted(set(re.findall(r'^.*(Renderer: .*)$', text + (target / 'fast_aa8/stdout.log').read_text(errors='replace'), re.M))),
                          load=[round(load[0], 1), round(os.getloadavg()[0], 1)])
        print(name, runs[name], flush=True)
    shot = {name: out / name / 'fast_aa8' for name in runs}
    result = dict(runs=runs, compare={
        'metal: black in int32, lit in int31': match(shot['int32-metal'], shot['int31-metal'], out, 'mtl-new-vs-old'),
        'metal: black in int31, lit in int32': match(shot['int31-metal'], shot['int32-metal'], out, 'mtl-old-vs-new'),
        'gl: black in int32, lit in int31': match(shot['int32-gl'], shot['int31-gl'], out, 'gl-new-vs-old'),
        'gl: black in int31, lit in int32': match(shot['int31-gl'], shot['int32-gl'], out, 'gl-old-vs-new'),
        'int32: black on Metal, lit on GL': match(shot['int32-metal'], shot['int32-gl'], out, 'new-mtl-vs-gl'),
        'int32: black on GL, lit on Metal': match(shot['int32-gl'], shot['int32-metal'], out, 'new-gl-vs-mtl'),
        "metal: black in int32, lit in the lane's fixed build": match(shot['int32-metal'], FINAL, out, 'mtl-new-vs-lane'),
    })
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))
    shutil.rmtree(base)


if __name__ == '__main__':
    main()
