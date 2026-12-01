#!/usr/bin/env python3
"""Integration 34: metal/profile/bench.py (lane bms-metal-speed's timedemo) with integration 34's private bundle
identifiers (identity.py: i34*) and integration 33's stage seeding. Same arguments as bench.py; BENCH_SOURCE names the
staged game.
"""
import runpy
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path[:0] = [str(HERE), str(HERE.parent / 'int33'), str(HERE.parent / 'int23')]
import probe  # noqa: E402,F401
import identity  # noqa: E402,F401  (bench.py's own `import identity` and `import seed` find these)
import seed  # noqa: E402,F401

runpy.run_path(str(HERE.parents[1] / 'macos/metal/profile/bench.py'), run_name='__main__')
