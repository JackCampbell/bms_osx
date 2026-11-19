#!/usr/bin/env python3
"""Write the normalized disassembly of a compiled function and its retail counterpart to two files
(for diff --minimal / side-by-side tools).

usage: dumpfn.py <obj.o> <symbol-regex> <0xaddr> <out-prefix>      (writes <prefix>.ours, <prefix>.retail)
"""
import re, sys

import lane
from lane import fm

obj, sym, a, out = sys.argv[1:5]
addr = int(a, 16)
R = fm.load_retail(lane.RETAIL)
sizes = {f['addr']: f['size'] for t in lane.lane_tus() for f in t['fns']}
fn = next(f for f in fm.obj_functions(obj) if re.search(sym, f['name']))
rb = fm.retail_bytes(R, addr, sizes.get(addr, fn['size']))
open(out + '.ours', 'w').write('\n'.join(lane.norm(s) for s in lane.dis(fn['code'])) + '\n')
open(out + '.retail', 'w').write('\n'.join(lane.norm(s) for s in lane.dis(rb, addr)) + '\n')
