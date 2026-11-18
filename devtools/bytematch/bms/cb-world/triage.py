#!/usr/bin/env python3
"""Cross-lane dependencies of each lane TU: which other Crowbar lanes' code its functions call.

usage: triage.py [TU-substring ...]
For every direct call target (and vtable/typeinfo reference via GOTOFF) in the TU's own
functions, the target's TU is looked up in the manifest and mapped to its owner: this lane,
another bms-cb-* lane (from the briefs' file lists), or the framework (bms-server/tier/...).
"""
import collections
import glob
import json
import os
import re
import sys

import capstone

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'server'))
import rdis  # noqa: E402

MANIFEST = os.path.join(HERE, '..', 'manifest-server', 'server.manifest.json')
BRIEFS = '/Volumes/Storage/sco/bms-survey/briefs'
ME = 'world'


def main():
    d = json.load(open(MANIFEST))
    ff = d['function_fields']
    owner = {}
    for p in glob.glob(os.path.join(BRIEFS, 'crowbar-server-*.txt')):
        lane = os.path.basename(p)[len('crowbar-server-'):-4]
        for l in open(p):
            if l.strip():
                owner[l.strip()] = lane
    fn_tu = {}
    for t in d['tus']:
        for r in t['functions']:
            fn_tu[r[0]] = t['file']
    im = rdis.Image(rdis.SO)
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    cs.detail = True
    vt_owner = {}
    for name, (a, _d) in []:
        pass
    mine = [t for t in d['tus'] if owner.get(t['file']) == ME]
    if sys.argv[1:]:
        mine = [t for t in mine if any(s in t['file'] for s in sys.argv[1:])]
    rows = []
    for t in mine:
        deps = collections.defaultdict(set)
        for r in t['functions']:
            f = dict(zip(ff, r))
            if f['kind'] == 'comdat':
                continue
            addr, size = f['srv'], f['size']
            for ins in cs.disasm(im.bytes_at(addr, size), addr):
                tgt = None
                if ins.group(capstone.CS_GRP_CALL) and ins.operands and ins.operands[0].type == capstone.x86.X86_OP_IMM:
                    tgt = ins.operands[0].imm
                if tgt is None or tgt in im.plt:
                    continue
                tu = fn_tu.get(tgt)
                if not tu or tu == t['file']:
                    continue
                lane = owner.get(tu, 'fw')
                if lane in (ME, 'fw'):
                    continue
                deps[lane].add(f"{tu.split('/')[-1]}:{(im.name_at(tgt) or '')[:60]}")
        rows.append((t['bytes'], t['file'], deps))
    for b, f, deps in sorted(rows):
        print(f"{b:7} {f:55} {' '.join(f'{k}={len(v)}' for k, v in sorted(deps.items())) or '-'}")
        if len(sys.argv) > 1:
            for k, v in sorted(deps.items()):
                for x in sorted(v):
                    print(f"          {k}: {x}")


if __name__ == '__main__':
    main()
