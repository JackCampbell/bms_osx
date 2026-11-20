#!/usr/bin/env python3
"""Tally struct-offset differences between our and retail code: for every non-exact named function in a
fnmatch_named.py result, align the two instruction streams (opcode shapes with displacements masked)
and count, per displacement in our code, which displacement retail uses at the same place. Stack
(ebp/esp) operands are skipped. A layout shift shows as a run of our offsets that map to offset+N.

usage: offmap.py <result.json> <retail.so> <obj dir>... [--map retail.map] [--obj regex] [--fn regex]
                 [--min N] [--all]
"""
import sys, re, json, argparse, collections, difflib, os
from elftools.elf.elffile import ELFFile
import capstone

CS = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
CS.detail = True
MEM = re.compile(r'\[([a-z]{3})(?: \+ ([a-z]{3})(?:\*\d)?)?(?: ([+-]) (0x[0-9a-f]+|\d+))?\]')


def segs(path):
    out = []
    with open(path, 'rb') as f:
        e = ELFFile(f)
        for s in e.iter_sections():
            if s['sh_type'] == 'SHT_PROGBITS' and s['sh_flags'] & 0x4 and s['sh_addr']:
                out.append((s['sh_addr'], s.data()))
    return out


def obj_funcs(path):
    out = {}
    with open(path, 'rb') as f:
        e = ELFFile(f)
        st = e.get_section_by_name('.symtab')
        for s in st.iter_symbols():
            if s['st_info']['type'] == 'STT_FUNC' and s['st_size'] and isinstance(s['st_shndx'], int):
                d = e.get_section(s['st_shndx']).data()
                out[s.name] = d[s['st_value']:s['st_value'] + s['st_size']]
    return out


def insns(code, base=0):
    res = []
    for i in CS.disasm(code, base):
        ops = i.op_str
        mems = []
        for m in MEM.finditer(ops):
            b, idx, sg, d = m.groups()
            if b in ('ebp', 'esp') or b is None:
                continue
            v = int(d, 0) if d else 0
            if sg == '-':
                v = -v
            mems.append((b, v))
        shape = i.mnemonic + ' ' + MEM.sub(lambda m: '[' + (m.group(1) or '') + (('+' + m.group(2)) if m.group(2) else '') + '+D]', ops)
        shape = re.sub(r'0x[0-9a-f]+', 'K', shape)
        res.append((shape, mems))
    return res


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('json')
    ap.add_argument('retail')
    ap.add_argument('objdirs', nargs='+')
    ap.add_argument('--map')
    ap.add_argument('--obj')
    ap.add_argument('--fn')
    ap.add_argument('--min', type=int, default=2)
    ap.add_argument('--all', action='store_true', help='also list offsets that map to themselves')
    a = ap.parse_args()
    S = segs(a.retail)
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from rank import retail_funcs
    RF = retail_funcs(a.retail, a.map)

    def rbytes(addr, size):
        for b, d in S:
            if b <= addr and addr + size <= b + len(d):
                return d[addr - b:addr - b + size]
    rows = [r for r in json.load(open(a.json)) if r['status'] == 'named_diff' and r.get('retail')]
    if a.obj:
        rows = [r for r in rows if re.search(a.obj, r['obj'])]
    if a.fn:
        rows = [r for r in rows if re.search(a.fn, r['name'])]
    objs = {}
    tally = collections.defaultdict(collections.Counter)
    where = collections.defaultdict(set)
    for r in rows:
        if r['obj'] not in objs:
            p = next((os.path.join(d, r['obj']) for d in a.objdirs if os.path.exists(os.path.join(d, r['obj']))), None)
            objs[r['obj']] = obj_funcs(p) if p else {}
        ours = objs[r['obj']].get(r['name'])
        if ours is None:
            continue
        addr = int(r['retail'], 16)
        if addr not in RF:
            continue
        rb = rbytes(addr, RF[addr][1])
        if rb is None:
            continue
        A = insns(ours)
        B = insns(rb)
        sm = difflib.SequenceMatcher(None, [x[0] for x in A], [x[0] for x in B], autojunk=False)
        for tag, i1, i2, j1, j2 in sm.get_opcodes():
            if tag != 'equal':
                continue
            for k in range(i2 - i1):
                ma, mb = A[i1 + k][1], B[j1 + k][1]
                for (ba, va), (bb, vb) in zip(ma, mb):
                    tally[va][vb] += 1
                    if va != vb:
                        where[(va, vb)].add(r['name'])
    for va in sorted(tally):
        c = tally[va]
        tot = sum(c.values())
        if tot < a.min:
            continue
        top = c.most_common(4)
        if not a.all and top[0][0] == va and len(top) == 1:
            continue
        desc = ', '.join(f"{vb:#x}{'' if vb == va else f' ({vb - va:+#x})'} x{n}" for vb, n in top)
        print(f"{va:#7x}  n={tot:4}  -> {desc}")


if __name__ == '__main__':
    main()
