#!/usr/bin/env python3
"""Side-by-side diff of one compiled function (any section, COMDATs included) against a retail GameUI
address, with addresses, branch targets, GOT offsets and immediates of PIC setup normalised.

usage: gbm_diff.py <obj.o> <symbol> <retail addr> [--so PATH] [--all]
"""
import argparse, difflib, re, subprocess

OBJDUMP = '/opt/homebrew/opt/llvm/bin/llvm-objdump'
ap = argparse.ArgumentParser()
ap.add_argument('obj')
ap.add_argument('sym')
ap.add_argument('addr')
ap.add_argument('--so', default='/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/GameUI.so')
ap.add_argument('--all', action='store_true')
a = ap.parse_args()


def norm(lines):
    out = []
    for l in lines:
        m = re.match(r'\s*[0-9a-f]+:\s+(.*)', l)
        if not m:
            continue
        ins = m.group(1).split('#')[0].strip()
        ins = re.sub(r'<[^>]*>', '', ins)
        ins = re.sub(r'\b(call|j[a-z]+)l?\s+0x[0-9a-f]+', r'\1 T', ins)
        ins = re.sub(r'(-?0x[0-9a-f]+)?\(%ebx\)', 'X(%ebx)', ins)
        ins = re.sub(r'addl\s+\$0x[0-9a-f]+, %ebx', 'addl $G, %ebx', ins)
        out.append(ins.strip())
    return out


symtab = subprocess.run([OBJDUMP, '-t', a.obj], capture_output=True, text=True).stdout.splitlines()
ent = next(l.split() for l in symtab if l.split() and l.split()[-1] == a.sym and ' F ' in l)
val, sec, size = int(ent[0], 16), ent[3], int(ent[4], 16)
ours = subprocess.run([OBJDUMP, '-d', '--no-show-raw-insn', '-j', sec, f'--start-address={val}',
                       f'--stop-address={val + size}', a.obj], capture_output=True, text=True).stdout.splitlines()
ours = norm(ours)
while ours and ours[-1] in ('nop', 'leal (%esi), %esi', 'leal (%esi,%eiz), %esi', 'leal (%edi,%eiz), %edi'):
    ours.pop()
start = int(a.addr, 16)
ret = subprocess.run([OBJDUMP, '-d', '--no-show-raw-insn', f'--start-address={start}',
                      f'--stop-address={start + 4 * len(ours) + 64}', a.so], capture_output=True, text=True).stdout.splitlines()
ret = norm(ret)[:len(ours) + 8]
n = 0
for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, ours, ret, autojunk=False).get_opcodes():
    if tag == 'equal' and not a.all:
        continue
    for k in range(max(i2 - i1, j2 - j1)):
        o = ours[i1 + k] if i1 + k < i2 else ''
        r = ret[j1 + k] if j1 + k < j2 else ''
        print(f'{i1 + k:4d} {"=" if tag == "equal" else "|"} {o:45s} {r}')
        n += 1
print(f'-- {len(ours)} ours, differing lines {n}')
