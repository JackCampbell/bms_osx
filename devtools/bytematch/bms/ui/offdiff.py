#!/usr/bin/env python3
"""Tally displacement/immediate differences between compiled and retail functions.

usage: offdiff.py <retail.so> <obj.o|dir> [...] [--name REGEX] [--all] [--imm] [--per-fn]
                  [--retail-map MAP [--min-conf C]]

For each function whose name matches REGEX and whose mnemonic sequence equals retail's
(same_ops; --all also aligns near/different ones by difflib opcodes), pairs memory
displacements (and with --imm, immediates) of aligned instructions and prints
"ours -> retail" counts. Constant shifts of a run of offsets show inserted fields.
"""
import sys, os, re, argparse, collections, difflib
import capstone
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from fnmatch_named import load_retail, obj_functions, retail_bytes, iter_objs, masked_eq

cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
cs.detail = True


def ins_list(code):
    return list(cs.disasm(code, 0))


def operands(ins, imm):
    out = []
    for op in ins.operands:
        if op.type == capstone.x86.X86_OP_MEM:
            out.append(('m', op.mem.disp))
        elif imm and op.type == capstone.x86.X86_OP_IMM and not (
                ins.group(capstone.CS_GRP_JUMP) or ins.group(capstone.CS_GRP_CALL)):
            out.append(('i', op.imm))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('retail')
    ap.add_argument('objs', nargs='+')
    ap.add_argument('--name', default='.')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--imm', action='store_true')
    ap.add_argument('--per-fn', action='store_true')
    ap.add_argument('--retail-map')
    ap.add_argument('--min-conf', type=float, default=0.0)
    a = ap.parse_args()
    R = load_retail(a.retail, a.retail_map, a.min_conf)
    pat = re.compile(a.name)
    tally = collections.Counter()
    where = collections.defaultdict(set)
    for o in iter_objs(a.objs):
        for fn in obj_functions(o):
            if not pat.search(fn['name']):
                continue
            cands = R['names'].get(fn['name'], [])
            if not cands:
                continue
            addr, size = min(cands, key=lambda c: abs(c[1] - fn['size']))
            rb = retail_bytes(R, addr, size)
            if rb is None or (size == fn['size'] and masked_eq(rb, fn['code'], fn['mask'])):
                continue
            A, B = ins_list(fn['code']), ins_list(rb)
            ma, mb = [i.mnemonic for i in A], [i.mnemonic for i in B]
            pairs = []
            if ma == mb:
                pairs = list(zip(A, B))
            elif a.all:
                sm = difflib.SequenceMatcher(None, ma, mb, autojunk=False)
                for tag, i1, i2, j1, j2 in sm.get_opcodes():
                    if tag == 'equal':
                        pairs += list(zip(A[i1:i2], B[j1:j2]))
            else:
                continue
            local = collections.Counter()
            for x, y in pairs:
                ox, oy = operands(x, a.imm), operands(y, a.imm)
                if len(ox) != len(oy):
                    continue
                for (k1, v1), (k2, v2) in zip(ox, oy):
                    if k1 == k2 and v1 != v2:
                        local[(k1, v1, v2)] += 1
            if a.per_fn and local:
                print(f"{fn['name']}: " + ', '.join(f"{k}{v1:#x}->{v2:#x}" for (k, v1, v2) in sorted(local)))
            for k, c in local.items():
                tally[k] += c
                where[k].add(fn['name'])
    for (k, v1, v2), c in sorted(tally.items(), key=lambda t: (t[0][0], t[0][1])):
        ex = sorted(where[(k, v1, v2)])[:2]
        print(f"{k} {v1:#8x} -> {v2:#8x} ({v2 - v1:+#x}) x{c:<4} fns={len(where[(k, v1, v2)])} {' '.join(ex)}")


if __name__ == '__main__':
    main()
