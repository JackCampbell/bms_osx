#!/usr/bin/env python3
"""Integration 30: lane bms-metal-firstload's Blue Shift chapter 0 route on the saved Metal choice: no shader may be
compiled at runtime.

usage: blueshift_route.py <int30-dir> <user bms folder (read)>
A private stage <int30-dir>/s-bs-route (identity.py: empty Metal cache) with the user's settings and saved renderer
choice, and the user's Blue Shift video settings (windowed), runs macos/metal/stutterwalk.py as the lane recorded the
route: bshift, `+map bs_c0m0a` with cheats, a 30 s walk, mtl_mem, quit. Results: <int30-dir>/evidence/blueshift-route/.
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
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    root, user = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
    stage, out = root / 's-bs-route', root / 'evidence/blueshift-route'
    seed.clone(identity.source(root), stage)
    seed.user_data(stage, user, 'saved')
    video = (user.parent / 'bshift/cfg/videoconfig_mac.cfg').read_text()
    target = stage / 'bshift/cfg/videoconfig_mac.cfg'
    target.write_text(re.sub(r'("ScreenWindowed"\s+)"\d"', r'\g<1>"1"', video))
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    cache = seed.metal_cache(stage)
    assert not cache.exists(), cache
    env = dict(os.environ, BMS_STEAMSTUB='1', STUT_GAMEDIR='bshift', STUT_MAP='bs_c0m0a', STUT_MAPWALK='30',
               STUT_LOADWAIT='900', STUT_BLOCK_TIMEOUT='240', TMPDIR=str(root / 'tmp'))
    with open(out / 'driver.log', 'w') as log:
        subprocess.run([sys.executable, '-I', str(METAL / 'stutterwalk.py'), str(stage), str(out), '--cold'],
                       env=env, stdout=log, stderr=subprocess.STDOUT, timeout=2400)
    both = ''.join((out / n).read_text(errors='replace') for n in ('stdout.log', 'stderr.log', 'console.log'))
    run = (out / 'run.txt').read_text()
    session = re.findall(r'\[tometal\] (session: shader translation.*)', both)[-1:]
    compiled = [int(v) for l in session for v in re.findall(r'(\d+) compiled here', l)]
    code = re.search(r'exit (-?\d+) after (\d+)s', run)
    result = dict(
        renderer=sorted(set(re.findall(r'^Renderer: .*$', both, re.M))), exit=code and int(code[1]),
        seconds=code and int(code[2]), session=session, compiled_at_runtime=compiled[-1] if compiled else None,
        map_prebuild=sorted(set(re.findall(r'\[tometal\] (map bs_.*)', both))),
        map_ran='bs_c0m0a loaded: True' in run, suppressed=re.findall(r'.*\[nofocus\] suppressed.*', both),
        frontmost=re.findall(r'^\S+\s+bms_osx.*$', (out / 'frontmost.txt').read_text(errors='replace'), re.M),
        run_notes=run.splitlines()[1:], identifier=probe.test_identifier(stage).decode())
    result['passed'] = bool(result['exit'] == 0 and result['map_ran'] and result['compiled_at_runtime'] == 0
                            and result['renderer'] == ['Renderer: Metal (saved setting)']
                            and not result['suppressed'] and not result['frontmost'])
    (out / 'result.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(result, indent=1))
    sys.exit(0 if result['passed'] else 1)


if __name__ == '__main__':
    main()
