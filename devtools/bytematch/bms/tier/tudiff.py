#!/usr/bin/env python3
"""Retail functions in a TU's manifest range that the object never defines, and the reverse.

usage: tudiff.py <manifest.json> <tu path as in the manifest> <obj.o>
Uses the manifest-engine 'ranges' of the TU (main and startup). Clone numbers are ignored. A
retail-only function is code the TU keeps out of line in retail but that we inline completely (or
never emit); object-only W functions are COMDAT copies the linker took from another TU, or functions
retail inlined completely.
"""
import json, re, subprocess, sys

NM = '/opt/homebrew/opt/llvm/bin/llvm-nm'
CF = '/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'
num = re.compile(r'\.(part|isra|constprop)\.\d+')
m = json.load(open(sys.argv[1]))
obj = next(o for o in m['objects'] if o['path'] == sys.argv[2])
ranges = [(int(a, 16), int(b, 16)) for a, b in obj['ranges'].values()]


def syms(path):
    out = []
    for line in subprocess.run([NM, '-S', '--defined-only', path], capture_output=True, text=True).stdout.splitlines():
        f = line.split()
        if len(f) == 4 and f[2] in 'tTW' and not f[3].startswith(('.L', '__x86.get_pc_thunk')):
            out.append((int(f[0], 16), int(f[1], 16), f[2], f[3]))
    return out


rs = [x for x in syms(m['srv']) if any(a <= x[0] < b for a, b in ranges)]
os_ = syms(sys.argv[3])
allr = {num.sub(r'.\1', n) for _, _, _, n in syms(m['srv'])}
ours = {num.sub(r'.\1', n) for _, _, _, n in os_}
mine = {num.sub(r'.\1', n) for _, _, _, n in rs}
ronly = [(a, s, n) for a, s, _, n in rs if num.sub(r'.\1', n) not in ours]
oonly = [(s, t, n) for _, s, t, n in os_ if num.sub(r'.\1', n) not in mine]
names = [n for _, _, n in ronly] + [n for _, _, n in oonly]
d = dict(zip(names, subprocess.run([CF], input='\n'.join(names), capture_output=True, text=True).stdout.splitlines()))
print(f'{sys.argv[2]}: retail {len(rs)} functions in {obj["ranges"]}, object {len(os_)}')
print(f'-- retail only ({len(ronly)})')
for a, s, n in ronly:
    print(f'  {a:#x} {s:6d} {d[n][:150]}')
gone = [(s, t, n) for s, t, n in oonly if num.sub(r'.\1', n) not in allr]
print(f'-- object only, not anywhere in retail ({len(gone)})')
for s, t, n in gone:
    print(f'  {t} {s:6d} {d[n][:150]}')
