#!/usr/bin/env python3
"""Sum order of every inlined vector length/normalization in one function, ours or retail.

usage: sumord.py <obj.o> <symbol-regex> [--retail] [--base 0x294]
Tracks xmm registers through subss/movaps/mulss/addss (and stack spills) and prints, at each
rsqrtss/sqrtss, the expression it takes, e.g. ((y*y + x*x) + eps) + z*z. Components are named from
the subtracted member offsets (base, base+4, base+8 = x, y, z; default GetAbsOrigin's 0x294).
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
PY = sys.executable


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    retail = '--retail' in sys.argv
    base = 0x294
    if '--base' in sys.argv:
        base = int(sys.argv[sys.argv.index('--base') + 1], 16)
    cmd = [PY, os.path.join(HERE, 'fr.py'), args[0], args[1], '0', '100000', '--raw'] + (['--retail'] if retail else [])
    lines = subprocess.run(cmd, capture_output=True, text=True).stdout.splitlines()
    comp = {base: 'x', base + 4: 'y', base + 8: 'z'}
    ins = []
    for l in lines:
        m = re.match(r'\s*([0-9a-f]+)\s+(\w+)\s*(.*)', l)
        if m:
            ins.append((m.group(1), m.group(2), m.group(3)))
    index = {int(i[0], 16): n for n, i in enumerate(ins)}
    run(ins, index, 0, len(ins), {}, {}, comp, '')


def run(ins, index, start, limit, reg, stk, comp, via):
    n = start
    steps = 0
    while n < len(ins) and steps < limit:
        off, op, ops = ins[n]
        n += 1
        steps += 1
        o = [s.strip() for s in ops.split(',')] if ops else []
        if op == 'jmp' and not via:
            t = ops.split()[0]
            if re.fullmatch(r'[0-9a-f]+', t) and int(t, 16) in index and any('*' in v for v in reg.values()):
                run(ins, index, index[int(t, 16)], 30, dict(reg), dict(stk), comp, ' (from %s via jmp %s)' % (off, t))
            reg = {}
            continue
        if op == 'jmp' and via:
            return
        if op in ('call',) or op.startswith('j'):
            if op == 'call':
                reg = {}
            continue
        if len(o) != 2:
            continue
        d, s = o
        mm = re.search(r'\+ 0x([0-9a-f]+)\]', s)
        if op == 'subss' and d in reg and mm and int(mm.group(1), 16) in comp:
            reg[d] = comp[int(mm.group(1), 16)]
        elif op == 'movss' and d.startswith('xmm') and mm and int(mm.group(1), 16) in comp:
            reg[d] = comp[int(mm.group(1), 16)] + "'"
        elif op == 'movss' and d.startswith('xmm') and s.startswith('dword ptr [ebp'):
            reg[d] = stk.get(s, '?')
        elif op == 'movss' and d.startswith('dword ptr [ebp') and s in reg:
            stk[d] = reg[s]
        elif op == 'movaps' and d.startswith('xmm') and s.startswith('xmm'):
            reg[d] = reg.get(s, '?')
        elif op == 'mulss' and d.startswith('xmm') and s.startswith('xmm'):
            a, b = reg.get(d, '?'), reg.get(s, '?')
            reg[d] = '%s*%s' % (a, b) if len(a) <= 2 and len(b) <= 2 else '(%s)*(%s)' % (a, b)
        elif op == 'addss' and d.startswith('xmm'):
            b = 'eps' if '1e-10' in s else reg.get(s, '?') if s.startswith('xmm') else 'mem'
            reg[d] = '(%s + %s)' % (reg.get(d, '?'), b)
        elif op in ('rsqrtss', 'sqrtss'):
            print('%5s %-7s %s%s' % (off, op, reg.get(s, '?'), via))
            if via:
                return
            reg[d] = 'r'
        elif d.startswith('xmm'):
            reg[d] = '?'


if __name__ == '__main__':
    main()
