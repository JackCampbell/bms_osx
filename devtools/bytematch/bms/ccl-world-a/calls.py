#!/usr/bin/env python3
"""Call-sequence diff of one compiled function against its retail counterpart.

usage: calls.py <link> <mangled-symbol-regex> <0xaddr>

Direct calls print the target (ours: relocation symbol; retail: client name map, or sub_ADDR),
indirect calls 'vcall +off'. The diff (ours '-', retail '+') survives block reordering better
than an instruction diff while the source order of calls is similar.
"""
import csv, difflib, os, re, subprocess, sys

import lane
from lane import fm

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '../../../..'))
OBJDUMP = '/opt/homebrew/opt/llvm/bin/llvm-objdump'
MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map.r3f'


def ours(obj, rx):
    out = subprocess.run([OBJDUMP, '-dr', '--no-show-raw-insn', '-M', 'intel', '--demangle', obj],
                         capture_output=True, text=True).stdout
    mangled = subprocess.run([OBJDUMP, '-dr', '--no-show-raw-insn', '-M', 'intel', obj],
                             capture_output=True, text=True).stdout.splitlines()
    seq, on = [], False
    for i, l in enumerate(mangled):
        m = re.match(r'^[0-9a-f]+ <(.*)>:$', l)
        if m:
            on = bool(re.search(rx, m.group(1)))
            continue
        if not on:
            continue
        if re.search(r'\tcall\s', l):
            t = l.split('\tcall', 1)[1].strip()
            if 'ptr' in t:
                mm = re.search(r'([+-] 0x[0-9a-f]+|[+-] \d+)\]', t)
                seq.append('vcall ' + (mm.group(1).replace(' ', '') if mm else '+0'))
            else:
                seq.append('call ?')
        m = re.search(r'R_386_(PLT32|PC32)\s+(\S+)', l)
        if m and seq and seq[-1] == 'call ?':
            name = subprocess.run(['c++filt', m.group(2)], capture_output=True, text=True).stdout.strip()
            seq[-1] = 'call ' + re.sub(r'\(.*', '', name)
    return seq


def plt_names():
    from elftools.elf.elffile import ELFFile
    f = ELFFile(open(lane.RETAIL, 'rb'))
    dynsym = f.get_section_by_name('.dynsym')
    slots = {r['r_offset']: dynsym.get_symbol(r['r_info_sym']).name
             for r in f.get_section_by_name('.rel.plt').iter_relocations()}
    got = f.get_section_by_name('.got.plt')['sh_addr']
    plt = f.get_section_by_name('.plt')
    out, data = {}, plt.data()
    for off in range(16, len(data), 16):
        # jmp dword ptr [ebx + disp32]
        if data[off:off + 2] == b'\xff\xa3':
            disp = int.from_bytes(data[off + 2:off + 6], 'little')
            out[plt['sh_addr'] + off] = slots.get(got + disp, '?')
    return out


def lane_names():
    # names of lane functions already covered (metric JSON written by build.sh METRIC_JSON=...)
    out = {}
    j = os.path.join(TREE, 'game/client/obj_ccl/metric.json')
    if os.path.exists(j):
        import json
        items = list(json.load(open(j))['covered'].items())
        dem = subprocess.run(['c++filt'], input='\n'.join(n for a, (o, n) in items), capture_output=True,
                             text=True).stdout.splitlines()
        for (a, _), d in zip(items, dem):
            out[int(a, 16)] = d
    return out


def map_names():
    # round-3 map: ADDR NAME SIZE CONFIDENCE METHOD EVIDENCE, tab separated, mangled names
    rows = [l.split('\t', 2)[:2] for l in open(MAP) if l.startswith('0x')]
    dem = subprocess.run(['c++filt'], input='\n'.join(n for a, n in rows), capture_output=True,
                         text=True).stdout.splitlines()
    return {int(a, 16): d for (a, _), d in zip(rows, dem)}


def retail(addr):
    names = map_names()
    names.update(lane_names())
    names.update(plt_names())
    names = {k: re.sub(r'\(.*', '', v) for k, v in names.items()}
    R = fm.load_retail(lane.RETAIL)
    size = next(f['size'] for t in lane.lane_tus() for f in t['fns'] if f['addr'] == addr)
    seq = []
    for ins in fm._cs_plain.disasm(fm.retail_bytes(R, addr, size), addr):
        if ins.mnemonic != 'call':
            continue
        if 'ptr' in ins.op_str:
            mm = re.search(r'([+-] 0x[0-9a-f]+|[+-] \d+)\]', ins.op_str)
            seq.append('vcall ' + (mm.group(1).replace(' ', '') if mm else '+0'))
        elif ins.op_str.startswith('0x'):
            t = int(ins.op_str, 16)
            seq.append('call ' + names.get(t, 'sub_%x' % t))
        else:
            seq.append('call ?')
    return seq


def main():
    link, rx, a = sys.argv[1], sys.argv[2], int(sys.argv[3], 16)
    path = next(l.split()[1] for l in open(os.path.join(HERE, 'paths.txt'))
                if l.strip() and not l.startswith('#') and l.split()[0] == link)
    obj = os.path.join(TREE, 'game/client/obj_ccl', os.path.splitext(os.path.basename(path))[0] + '.o')
    o, r = ours(obj, rx), retail(a)
    print(f'ours {len(o)} calls, retail {len(r)} calls')
    if os.environ.get('SIDE'):
        sm = difflib.SequenceMatcher(None, o, r, autojunk=False)
        for op, i1, i2, j1, j2 in sm.get_opcodes():
            for k in range(max(i2 - i1, j2 - j1)):
                lo = o[i1 + k] if i1 + k < i2 else ''
                ro = r[j1 + k] if j1 + k < j2 else ''
                print(f'{" " if op == "equal" else "*"} {lo[:60]:60} | {ro[:60]}')
        return
    for l in difflib.unified_diff(o, r, 'ours', 'retail', n=2, lineterm=''):
        print(l)


if __name__ == '__main__':
    main()
