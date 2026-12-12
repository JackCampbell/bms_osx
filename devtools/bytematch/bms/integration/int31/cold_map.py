#!/usr/bin/env python3
"""Integration 31: lane bms-metal-required's cold map run (metal/required/run.sh) on the staged game.

usage: cold_map.py <int31-dir> <user bms folder (read)> <run-name> <map> [-- extra launch args]
A private stage <int31-dir>/s-<run-name> (identity.py: empty Metal cache, no tometal caches) with the user's saves,
settings (ScreenWindowed 1), shader list and saved renderer choice runs macos/metal/stutterwalk.py in map mode as the
lane did: `+map`, a 40 s walk, vsync on, --cold -metal -mtl_noshippedshaders (every shader and pipeline compiled in this
session). metal/required/analyze.py reads the result. Results: <int31-dir>/evidence/cold/<run-name>/.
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
sys.path.insert(0, str(HERE.parent / 'int23'))
import probe  # noqa: E402
import identity  # noqa: E402
import seed  # noqa: E402

METAL = HERE.parents[1] / 'macos/metal'


def main():
    argv, extra = sys.argv[1:], []
    if '--' in argv:
        argv, extra = argv[:argv.index('--')], argv[argv.index('--') + 1:]
    if len(argv) != 4:
        sys.exit(__doc__)
    root, user, name, mapname = Path(argv[0]).resolve(), Path(argv[1]).resolve(), argv[2], argv[3]
    stage, out = root / ('s-' + name), root / 'evidence/cold' / name
    seed.clone(identity.source(root), stage)
    seed.user_data(stage, user, 'saved', saves=True)
    out.mkdir(parents=True)
    cache = seed.metal_cache(stage)
    assert not cache.exists(), cache
    env = dict(os.environ, BMS_STEAMSTUB='1', STUT_MAP=mapname, STUT_MAPWALK='40', STUT_BLOCK_TIMEOUT='15',
               STUT_LOADWAIT='900', STUT_VSYNC='1', TMPDIR=str(root / 'tmp'))
    with open(out / 'driver.log', 'w') as log:
        subprocess.run([sys.executable, '-I', str(METAL / 'stutterwalk.py'), str(stage), str(out), '--cold', '--menu',
                        '10', '--', '-metal', '-mtl_noshippedshaders'] + extra, env=env, stdout=log,
                       stderr=subprocess.STDOUT, timeout=3600)
    analysis = subprocess.run([sys.executable, '-I', str(METAL / 'required/analyze.py'), str(out)],
                              capture_output=True, text=True)
    (out / 'analysis.txt').write_text(analysis.stdout + analysis.stderr)
    print(analysis.stdout + analysis.stderr)
    both = ''.join((out / n).read_text(errors='replace') for n in ('stdout.log', 'stderr.log', 'console.log'))
    run = (out / 'run.txt').read_text()
    result = dict(
        run=name, map=mapname, run_notes=run.splitlines(),
        renderer=sorted(set(re.findall(r'^.*?(Renderer: .*)$', both, re.M))),
        shipped=sorted(set(re.findall(r'\[tometal\] (.*shipped.*)', both)))[:6],
        session=sorted(set(re.findall(r'\[tometal\] (session: .*)', both))),
        suppressed=re.findall(r'.*\[nofocus\] suppressed.*', both),
        frontmost=re.findall(r'^\S+\s+bms_osx.*$', (out / 'frontmost.txt').read_text(errors='replace'), re.M),
        problems=sorted({l for l in re.findall(
            r'.*(?:Host_Error|GL_INVALID|failed assertion|\[tometal\].*(?:fail|error)).*', both, re.I)
            if not identity.zero_failures_only(l) and 'left out of archive' not in l})[:20],
        identifier=probe.test_identifier(stage).decode())
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))
    shutil.rmtree(stage)
    shutil.rmtree(cache, ignore_errors=True)


if __name__ == '__main__':
    main()
