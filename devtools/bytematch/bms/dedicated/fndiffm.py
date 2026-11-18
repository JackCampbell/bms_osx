#!/usr/bin/env python3
"""fndiff.py for stripped retail modules: names come from a symbol-port map (ADDR NAME SIZE).

usage: fndiffm.py <retail.so> <map> <obj.o> <symbol-regex> [max_lines]
"""
import sys, os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'linux'))
import fnmatch_named as fm
import fndiff

retail, mapfile = sys.argv[1], sys.argv[2]
_load = fm.load_retail


def load_with_map(path):
    R = _load(path)
    for line in open(mapfile):
        if line.startswith('0x'):
            a, n, s = line.split()[:3]
            v = (int(a, 16), int(s))
            if v not in R['names'][n]:
                R['names'][n].append(v)
    return R


fndiff.load_retail = load_with_map
sys.argv = [sys.argv[0], retail] + sys.argv[3:]
fndiff.main()
