#!/usr/bin/env python3
"""int23/probe.py's targeted scenarios on integration 27's game, with i27 bundle identifiers.

usage: probe_int27.py <int27-dir> <scenario> [...]
saveload waits 1500 more frames before its first dump: bm_c1a1a's opening still moves the player
when a run reaches int23's sample point (integration 24's 600 frames were not enough in one run
here), so the position saved a moment later differs from the one sampled.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / 'int23'))
sys.dont_write_bytecode = True
import probe  # noqa: E402
import identity  # noqa: E402,F401

original = probe.scenario


def scenario(name):
    spec = original(name)
    if name == 'saveload':
        spec['parts'][0].insert(1, ['wait 1500'])
    return spec


probe.scenario = scenario
probe.main()
