#!/usr/bin/env python3
"""Call-target sequence of one function, ours (.o relocations) vs retail GameUI.so (PLT names, internal
targets named through the round-3 map), as a difflib diff (ours '-', retail '+'). Indirect calls print
'vcall [off]'. If the calls agree, the rest of a miss is block layout or registers.

usage: gbm_calls.py <obj.o> <mangled symbol> <retail addr> [--all]
"""
import difflib, re, subprocess, sys

OBJDUMP = '/opt/homebrew/opt/llvm/bin/llvm-objdump'
SO = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/GameUI.so'
MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/GameUI.lnx.retail.map.r3e'
obj, sym, addr = sys.argv[1], sys.argv[2], int(sys.argv[3], 16)
show_all = '--all' in sys.argv

INDEX = '/Volumes/Storage/sco/bms-survey/gameui-basemod-scratch/index.txt'  # every function in the range
names, sizes = {}, {}
for l in open(INDEX):
    f = l.split()
    sizes[int(f[0], 16)] = int(f[1])
for l in open(MAP):
    if l.startswith('#'):
        continue
    f = l.split()
    names[int(f[0], 16)] = f[1]
    sizes[int(f[0], 16)] = int(f[2])


def norm_name(n):
    n = re.sub(r'@plt$', '', n)
    n = re.sub(r'\.(part|isra|constprop)\.\d+', r'.\1', n)
    return n


def vcall(t):
    if '%ebp)' in t:
        return 'vcall *stack'
    mm = re.search(r'(0x[0-9a-f]+)?\(%(\w+)\)', t)
    return 'vcall [%s]' % (mm.group(1) or '0x0') if mm else 'vcall ' + t


def ours():
    st = subprocess.run([OBJDUMP, '-t', obj], capture_output=True, text=True).stdout.splitlines()
    ent = next(l.split() for l in st if l.split() and l.split()[-1] == sym and ' F ' in l)
    val, sec, size = int(ent[0], 16), ent[3], int(ent[4], 16)
    lines = subprocess.run([OBJDUMP, '-dr', '--no-show-raw-insn', '-j', sec, f'--start-address={val}',
                            f'--stop-address={val + size}', obj], capture_output=True, text=True).stdout.splitlines()
    out = []
    for l in lines:
        m = re.search(r'R_386_(PLT32|PC32)\s+(\S+)', l)
        if m and out and out[-1] == 'call ?':
            out[-1] = 'call ' + norm_name(m.group(2))
            continue
        m = re.search(r'\tcalll?\s+(.*)$', l)
        if not m:
            continue
        t = m.group(1).strip()
        out.append(vcall(t) if t.startswith('*') else 'call ?')
    return out


def retail():
    size = sizes.get(addr) or 0x4000
    lines = subprocess.run([OBJDUMP, '-d', '--no-show-raw-insn', f'--start-address={addr}',
                            f'--stop-address={addr + size}', SO], capture_output=True, text=True).stdout.splitlines()
    out = []
    for l in lines:
        m = re.search(r'\tcalll?\s+(.*)$', l)
        if not m:
            continue
        t = m.group(1).strip()
        if t.startswith('*'):
            out.append(vcall(t))
            continue
        mm = re.match(r'(0x)?([0-9a-f]+)\s*(<([^>]+)>)?', t)
        tgt = int(mm.group(2), 16)
        n = mm.group(4) or ''
        if '@plt' in n:
            out.append('call ' + norm_name(n))
        else:
            out.append('call ' + norm_name(names.get(tgt, hex(tgt))))
    return out


o = [x for x in ours() if 'get_pc_thunk' not in x]
r = [x for x in retail() if 'get_pc_thunk' not in x]
print(f'-- calls: ours {len(o)}, retail {len(r)}')
for l in difflib.unified_diff(o, r, 'ours', 'retail', n=1 if not show_all else 10000, lineterm=''):
    if l.startswith(('---', '+++')):
        continue
    print(l)
