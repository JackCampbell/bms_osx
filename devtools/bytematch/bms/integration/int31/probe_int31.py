#!/usr/bin/env python3
"""int23/probe.py's targeted scenarios on integration 31's game, with i31 bundle identifiers.

usage: probe_int31.py <int31-dir> <scenario> [...]
saveload waits 1500 more frames before its first dump, as integration 27 did (bm_c1a1a's opening still moves
the player when a run reaches int23's sample point). With --stage-prefix metal- the stage gets a saved
renderer choice of Metal (bms/cfg/renderer_mac.cfg); any other prefix runs the default, OpenGL.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / 'int23'))
sys.dont_write_bytecode = True
import probe  # noqa: E402
import identity  # noqa: E402

original = probe.scenario
make = probe.make_stage


def scenario(name):
    spec = original(name)
    if name == 'saveload':
        spec['parts'][0].insert(1, ['wait 1500'])
    return spec


def make_stage(source, stage):
    make(identity.source(source.parents[1]), stage)
    if stage.name.startswith('metal-'):
        (stage / 'bms/cfg/renderer_mac.cfg').write_text('renderer metal\n')


probe.scenario = scenario
probe.make_stage = make_stage
probe.main()
