#!/usr/bin/env python3
"""Integration 33: lane bms-r12-flicker's deterministic fast turn (8x MSAA, 1920x1200, flashlight on, 100 ms game
frames) on the staged game. The client is integration 32's (flicker fix); what changed is libtometal, so the run is
compared with the same stage with integration 32's libtometal and shipped lists, with OpenGL, and with earlier frames.

usage: flicker_check.py <int33-dir> <integration 32 staged bin (read)>
A stage <int33-dir>/s-flk-base is a clone of the staged game (identity.source) with integration 32's libtometal.
parity/capture.sh runs metal/flicker's scene fast_aa8 on each, in its own private clones (bundle ids
com.crowbarcollective.par*), with the offline Steam stand-in. metal/flicker/bestmatch.py then matches each jpeg of A
with B's closest and reports the share of the view black in A and lit in B:
  false black in the new build = black in int33, lit in a reference (expected: noise, under 1 %);
  the detector's check = black in integration 32's old-client frames (the bug), lit in int33 (integration 32: 4.9 %).
Results: <int33-dir>/evidence/flicker/.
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
BEFORE = Path('/Volumes/Expansion/mac-ports/blackmesa-work/int32/evidence/flicker')
LIBRARY = ('libtometal.dylib', 'tometal_pipelines.bin', 'tometal_maprecipes.bin', 'tometal_shipped.json')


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
    for name in LIBRARY:
        (base / 'bin' / name).unlink()
        shutil.copy2(old / name, base / 'bin' / name)
    runs = {}
    for name, stage, renderer in (('int32lib-metal', base, '-metal'), ('int33-metal', identity.source(root), '-metal'),
                                  ('int33-gl', identity.source(root), '-gl')):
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
    new, gl, ref = shot['int33-metal'], shot['int33-gl'], shot['int32lib-metal']
    result = dict(runs=runs, compare={
        "metal: black in int33, lit with int32's library": match(new, ref, out, 'new-vs-int32lib'),
        "metal: black with int32's library, lit in int33": match(ref, new, out, 'int32lib-vs-new'),
        'int33: black on Metal, lit on GL': match(new, gl, out, 'new-mtl-vs-gl'),
        'int33: black on GL, lit on Metal': match(gl, new, out, 'new-gl-vs-mtl'),
        "metal: black in int33, lit in integration 32's frames": match(new, BEFORE / 'int32-metal/fast_aa8', out,
                                                                    'mtl-new-vs-int32run'),
        "metal: black in int33, lit in the lane's fixed build": match(new, FINAL, out, 'mtl-new-vs-lane'),
        'detector check, metal: black in the old client (the bug), lit in int33': match(
            BEFORE / 'int31-metal/fast_aa8', new, out, 'bug-vs-new'),
    })
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))
    shutil.rmtree(base)


if __name__ == '__main__':
    main()
