#!/usr/bin/env python3
"""Control-flow skeleton of a compiled function and its retail counterpart: every call (named),
jump and return with its offset from the function start, so block order can be compared.

usage: skel.py <link> <mangled-symbol-regex> <0xaddr> <out-prefix>   (writes <prefix>.ours/.retail)
"""
import os, re, sys

import calls
import lane
from lane import fm


def skel_lines(code, base, relocs=None, names=None):
    out = []
    for ins in fm._cs_plain.disasm(code, base):
        m = ins.mnemonic
        if m == 'call' or m.startswith('j') or m == 'ret':
            off = ins.address - base
            op = ins.op_str
            if m == 'call' and relocs is not None and off + 1 in relocs:
                op = relocs[off + 1]
            elif m == 'call' and names is not None and op.startswith('0x'):
                op = names.get(int(op, 16), op)
            elif m.startswith('j') and op.startswith('0x'):
                op = '+%#x' % (int(op, 16) - base)
            out.append('%5x %-5s %s' % (off, m, re.sub(r'\(.*', '', op)[:70]))
    return out


def main():
    link, rx, a, prefix = sys.argv[1], sys.argv[2], int(sys.argv[3], 16), sys.argv[4]
    path = next(l.split()[1] for l in open(os.path.join(calls.HERE, 'paths.txt'))
                if l.strip() and not l.startswith('#') and l.split()[0] == link)
    obj = os.path.join(calls.TREE, 'game/client/obj_ccl', os.path.splitext(os.path.basename(path))[0] + '.o')
    fn = next(f for f in fm.obj_functions(obj) if re.search(rx, f['name']))
    # relocation names at call operands, from objdump -dr
    out = calls.subprocess.run([calls.OBJDUMP, '-dr', '--no-show-raw-insn',
                                '--disassemble-symbols=' + fn['name'], obj],
                               capture_output=True, text=True).stdout
    relocs = {}
    for l in out.splitlines():
        m = re.match(r'\s+([0-9a-f]+):\s+R_386_(PLT32|PC32)\s+(.*)', l)
        if m:
            relocs[int(m.group(1), 16)] = calls.subprocess.run(['c++filt', m.group(3).strip()], capture_output=True, text=True).stdout.strip()
    start = min((int(m.group(1), 16) for m in re.finditer(r'^\s*([0-9a-f]+):\s+\S', out, re.M) if 'R_386' not in m.group(0)), default=0)
    relocs = {k - start: v for k, v in relocs.items()}
    open(prefix + '.ours', 'w').write('\n'.join(skel_lines(fn['code'], 0, relocs)) + '\n')
    names = {}
    for row in calls.csv.reader(open(calls.CSV)):
        if row and row[0].startswith('0x') and row[3]:
            names[int(row[0], 16)] = row[3]
    names.update(calls.lane_names())
    names.update(calls.plt_names())
    R = fm.load_retail(lane.RETAIL)
    size = next(f['size'] for t in lane.lane_tus() for f in t['fns'] if f['addr'] == a)
    open(prefix + '.retail', 'w').write('\n'.join(skel_lines(fm.retail_bytes(R, a, size), a, None, names)) + '\n')


if __name__ == '__main__':
    main()
