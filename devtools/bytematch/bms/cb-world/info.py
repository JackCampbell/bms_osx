#!/usr/bin/env python3
"""Everything known about one lane TU, for writing its source.

usage: info.py [--all-slots] [--class C ...] <TU-substring>
Prints the manifest's functions (address order = emission order), then for every class with
a method in the TU (or given with --class): bases, factory sizeof and the vtable slots this
class defines (slots whose implementation differs from the primary base's, plus appended
slots), then the datatables lane's retail-order C++ for the file.
"""
import argparse
import collections
import json
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
BMS = os.path.join(HERE, '..')
MANIFEST = os.path.join(BMS, 'manifest-server', 'server.manifest.json')
VTABLES = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail/server_srv.json'
DT = '/Volumes/Storage/sco/bms-survey/datatables-scratch/server_srv.json'
CPP = os.path.join(BMS, 'datatables', 'cpp', 'server_srv')


def cls_of(dem):
    m = re.match(r'(?:non-virtual thunk to |virtual thunk to )?((?:[\w:<>, *&]+?::)?[\w~]+)::[~\w]+(?:\(|$)', dem or '')
    if not m:
        return None
    return m.group(1)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--all-slots', action='store_true')
    ap.add_argument('--class', dest='classes', action='append', default=[])
    ap.add_argument('--no-funcs', action='store_true')
    ap.add_argument('--dis', nargs='?', const='', default=None,
                    help='retail disassembly of the TU functions (non-COMDAT, or matching REGEX)')
    ap.add_argument('--skip', default=r'GetDataDescMap|GetBaseMap|DataMapInit|ServerClassInit|GetServerClass|YouForgot|~|CEntityFactory|_GLOBAL__sub_I|NetworkStateChanged|__tcf_|::GetSendTable|::GetDataDesc|SendProxy_|DataDescInit',
                    help='with --dis: skip functions matching REGEX (boilerplate)')
    ap.add_argument('tu')
    a = ap.parse_args()
    d = json.load(open(MANIFEST))
    ff = d['function_fields']
    tus = [t for t in d['tus'] if a.tu in t['file']]
    vt = json.load(open(VTABLES))['classes']
    sizes = collections.defaultdict(set)
    try:
        dt = json.load(open(DT))
        for f in dt['factories']:
            sizes[f['cls']].add(f['size'])
    except Exception:
        pass
    for t in tus:
        print(f"== {t['link_index']} {t['file']} {t['n_functions']} fns {t['bytes']} bytes  classes={t['classes']}")
        classes = list(a.classes)
        for row in t['functions']:
            f = dict(zip(ff, row))
            if not a.no_funcs:
                sd = f" sdk={f['sdk_def']}" if f['sdk_def'] else ''
                print(f"  {f['srv']:#x} {f['size']:6} {f['kind']:8} {f['phase']:5} {f['dem']}{sd}")
            c = cls_of(f['dem'])
            if c and c in vt and c not in classes:
                classes.append(c)
        for c in classes:
            v = vt.get(c)
            if not v:
                print(f"-- {c}: no vtable; sizeof {sorted(sizes.get(c, []))}")
                continue
            print(f"-- {c}: bases {v['bases']} sizeof {sorted(sizes.get(c, []))}")
            for ti, tab in enumerate(v['tables']):
                base = v['bases'][0][0] if v['bases'] else None
                bslots = []
                if base and base in vt and ti < len(vt[base]['tables']):
                    bslots = vt[base]['tables'][ti]['slots']
                print(f"   table {ti} offset_to_top {tab['offset_to_top']} slots {len(tab['slots'])} (base {len(bslots)})")
                for i, s in enumerate(tab['slots']):
                    if a.all_slots or i >= len(bslots) or bslots[i] != s:
                        print(f"     [{i:3}] {s}{'  (new)' if i >= len(bslots) else ''}")
        base = os.path.basename(t['file'])
        p = os.path.join(CPP, base)
        if os.path.exists(p):
            print(f"-- datatables {base}:")
            print(open(p).read())
        if a.dis is not None:
            dis(t, ff, a.dis, a.skip)


_IM = None


def dis(t, ff, pat, skip=None):
    global _IM
    import sys
    import capstone
    sys.path.insert(0, os.path.join(BMS, 'server'))
    import rdis
    if _IM is None:
        _IM = rdis.Image(rdis.SO)
    im = _IM
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    cs.detail = True
    rx = re.compile(pat) if pat else None
    for row in t['functions']:
        f = dict(zip(ff, row))
        if rx and not rx.search(f['dem']):
            continue
        if not rx and f['kind'] == 'comdat':
            continue
        if skip and not rx and re.search(skip, f['dem']):
            continue
        addr, size = f['srv'], f['size']
        print(f"== {f['dem']}  [{f['name']}] @{addr:#x} size {size}")
        for ins in cs.disasm(im.bytes_at(addr, size), addr):
            note = ''
            if ins.group(capstone.CS_GRP_CALL) or ins.group(capstone.CS_GRP_JUMP):
                op = ins.operands[0] if ins.operands else None
                if op is not None and op.type == capstone.x86.X86_OP_IMM and not (addr <= op.imm < addr + size):
                    note = im.name_at(op.imm) or ''
            else:
                X = capstone.x86
                for op in ins.operands:
                    if op.type != X.X86_OP_MEM or op.mem.index != 0 or op.mem.base in (0, X.X86_REG_EBP, X.X86_REG_ESP):
                        continue
                    disp = op.mem.disp
                    if op.mem.base == X.X86_REG_EBX or disp < -0x100 or disp > 0x10000:
                        tt = (im.got + disp) & 0xffffffff
                        note = im.gotent.get(tt) or im.name_at(tt) or ''
            if ins.mnemonic == 'nop' or (ins.mnemonic == 'lea' and ins.op_str in ('esi, [esi]', 'edi, [edi]', 'esi, [esi + eiz]', 'edi, [edi + eiz]')):
                continue
            print(f'  {ins.address:6x} {ins.mnemonic:6} {ins.op_str:40} {("; " + note) if note else ""}')


if __name__ == '__main__':
    main()
