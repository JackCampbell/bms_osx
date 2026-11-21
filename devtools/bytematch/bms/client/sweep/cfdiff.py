#!/usr/bin/env python3
"""fdiff.py against retail client.so (sweep.py's cached image and .r3f map).

usage: cfdiff.py [--at <mangled>=<addr>:<size>]... <obj.o> <symbol-regex> [-C context] [--full]
  --at compares one of our symbols with a retail address the map leaves unnamed (or names differently).
Env: SWEEP_CACHE (default ~/.cache/bms-client-snap/s9m/obj_logs/sweep, where sweep.py keeps its pickle).
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import fdiff  # noqa: E402
import sweep  # noqa: E402

cache = os.environ.get('SWEEP_CACHE', os.path.expanduser('~/.cache/bms-client-snap/s9m/obj_logs/sweep'))
_, im = sweep.load_retail_all(sweep.DEF_RETAIL, [sweep.DEF_MAP], cache)
while len(sys.argv) > 2 and sys.argv[1] == '--at':
    name, loc = sys.argv[2].split('=')
    addr, size = loc.split(':')
    im.names[name] = (int(addr, 16), int(size, 0))
    del sys.argv[1:3]
fdiff.retail_image = lambda: im
fdiff.main()
