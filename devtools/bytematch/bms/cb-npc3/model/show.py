#!/usr/bin/env python3
# show.py obj.cpp: for each variant method print its first loop (setup + body) and its comiss lines.
import re, subprocess, sys
src = sys.argv[1]; obj = src[:-4] + '.o'
variants = {}
cur = None
for l in open(src):
    m = re.match(r'// (.*)', l)
    if m: cur = m.group(1)
    m = re.match(r'int CNPC_Nihilanth::(\w+)', l)
    if m and cur: variants[m.group(1)] = cur; cur = None
dis = subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-objdump', '-d', '--no-show-raw-insn', '-M', 'intel', obj],
                     capture_output=True, text=True).stdout
funcs = {}; name = None
for l in dis.splitlines():
    m = re.match(r'[0-9a-f]+ <(_ZN14CNPC_Nihilanth(\d+)(\w+)Ev)>:', l)
    if m: name = m.group(3)[:int(m.group(2))]; funcs[name] = []; continue
    m = re.match(r'[0-9a-f]+ <', l)
    if m and not l.split('<')[1].startswith('.L'): name = None; continue
    if name and re.match(r'\s+[0-9a-f]+:', l): funcs[name].append(l.split(':', 1)[1].strip())
for f, v in variants.items():
    ins = funcs.get(f, [])
    print(f'== {v}  ({f}, {len(ins)} insns)')
    # first loop: from the first 'xor' or 'lea' after the switch jump to the first backward jne
    start = next((i for i, x in enumerate(ins) if 'jmp\teax' in x), 0) + 1
    end = next((i for i in range(start, len(ins)) if ins[i].startswith('jne') and 'cmp' in ins[i - 1] and '0xc' in ins[i - 1]), None)
    if end:
        for x in ins[start:end + 1]:
            if re.search(r'0x192[4-8].*, (0|0x[0-9a-f]+)$|0x1a670\], 0', x) and 'edx' not in x and 'eax +' not in x and 'ecx' not in x:
                continue
            print('   ', x)
    print('   ', ' | '.join(x for x in ins[end or start:] if re.match(r'(comiss|addss|movss\txmm)', x))[:240])
