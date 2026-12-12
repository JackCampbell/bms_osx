#!/usr/bin/env python3
"""int23/probe.py's targeted scenarios on integration 33's game, with i33 bundle identifiers.

usage: probe_int33.py <int33-dir> <scenario> [...] [--user <user bms folder (read)>]
saveload waits 1500 more frames before its first dump, as integration 27 did (bm_c1a1a's opening still moves
the player when a run reaches int23's sample point). With --stage-prefix metal- the stage gets a saved
renderer choice of Metal (bms/cfg/renderer_mac.cfg); any other prefix runs the default, OpenGL.
--user gives the stage the player's settings and shader list (seed.py: ScreenWindowed 1) and sets a 1920x1200
window at start, as the integration 33 brief asks (8x MSAA, FXAA, vsync off).
"""
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / 'int23')]
sys.dont_write_bytecode = True
import probe  # noqa: E402
import identity  # noqa: E402
import seed  # noqa: E402

user = None
if '--user' in sys.argv:
    at = sys.argv.index('--user')
    user = Path(sys.argv[at + 1]).resolve()
    del sys.argv[at:at + 2]

original = probe.scenario
make = probe.make_stage


def scenario(name):
    spec = original(name)
    if name == 'saveload':
        spec['parts'][0].insert(1, ['wait 1500'])
    if user:
        # In the cfg, not on the command line: launch.sh's -w 1280 -h 720 win over a +mat_setvideomode there.
        spec['parts'][0].insert(0, ['mat_setvideomode 1920 1200 1 0', 'wait 300'])
    return spec


def make_stage(source, stage):
    make(identity.source(source.parents[1]), stage)
    if user:
        seed.user_data(stage, user, None)
    if stage.name.startswith('metal-'):
        (stage / 'bms/cfg/renderer_mac.cfg').write_text('renderer metal\n')


probe.scenario = scenario
probe.make_stage = make_stage
probe.main()
