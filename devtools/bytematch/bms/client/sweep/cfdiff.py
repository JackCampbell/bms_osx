#!/usr/bin/env python3
"""fdiff.py against retail client.so (sweep.py's cached image and .r3c map).

usage: cfdiff.py <obj.o> <symbol-regex> [-C context] [--full]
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
fdiff.retail_image = lambda: im
fdiff.main()
