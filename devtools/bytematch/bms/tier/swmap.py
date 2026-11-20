#!/usr/bin/env python3
"""Recover the input -> return-value table of a retail switch compiled as a compare tree
(int argument in edx/eax from [ebp+8], constant results in eax/al), by interpreting the code
for each probe value.  usage: swmap.py <retail.so> <addr> <size> <probe values...|range:a-b>
"""
import re
import sys

from capstone import CS_ARCH_X86, CS_MODE_32, Cs
from elftools.elf.elffile import ELFFile

so, start, size = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3])
elf = ELFFile(open(so, 'rb'))
data = open(so, 'rb').read()
code = None
for s in elf.iter_sections():
    if s['sh_addr'] <= start < s['sh_addr'] + s['sh_size']:
        o = s['sh_offset'] + start - s['sh_addr']
        code = data[o:o + size]
md = Cs(CS_ARCH_X86, CS_MODE_32)
ins = {i.address: i for i in md.disasm(code, start)}
order = sorted(ins)


def run(v):
    regs = {'edx': v, 'eax': None, 'ecx': None}
    flags = None
    pc = start
    for _ in range(2000):
        i = ins[pc]
        m, op = i.mnemonic, i.op_str
        nxt = order[order.index(pc) + 1] if order.index(pc) + 1 < len(order) else None
        if m == 'mov' and op.endswith('dword ptr [ebp + 8]'):
            regs[op.split(',')[0]] = v
        elif m == 'mov' and re.fullmatch(r'(e[acd]x|al|cl), (0x[0-9a-f]+|\d+)', op):
            r, k = op.split(', ')
            k = int(k, 0)
            if r == 'al':
                regs['eax'] = ((regs['eax'] or 0) & ~0xff) | k
            elif r == 'cl':
                regs['ecx'] = ((regs['ecx'] or 0) & ~0xff) | k
            else:
                regs[r] = k
        elif m == 'cmp':
            r, k = op.split(', ')
            k = int(k, 0)
            a = regs[r]
            a = a - (1 << 32) if a >= 1 << 31 else a
            k = k - (1 << 32) if k >= 1 << 31 else k
            flags = (a, k)
        elif m == 'sub' and re.fullmatch(r'e[acd]x, (0x[0-9a-f]+|\d+)', op):
            r, k = op.split(', ')
            regs[r] = (regs[r] - int(k, 0)) & 0xffffffff
        elif m.startswith('j'):
            t = int(op, 16) if op.startswith('0x') else None
            a, k = flags if flags else (0, 0)
            ua, uk = a & 0xffffffff, k & 0xffffffff
            take = {'jmp': True, 'je': a == k, 'jne': a != k, 'jg': a > k, 'jge': a >= k, 'jl': a < k,
                    'jle': a <= k, 'ja': ua > uk, 'jae': ua >= uk, 'jb': ua < uk, 'jbe': ua <= uk}.get(m)
            if take is None:
                return 'unsupported %s %s' % (m, op)
            if take:
                pc = t
                continue
        elif m in ('ret', 'retn'):
            return regs['eax']
        elif m in ('push', 'pop', 'nop', 'lea') or (m == 'mov' and op == 'ebp, esp'):
            pass
        elif m == 'call':
            return 'call %s' % op
        else:
            return 'unsupported %s %s' % (m, op)
        pc = nxt
    return 'loop'


vals = []
for a in sys.argv[4:]:
    if a.startswith('range:'):
        lo, hi = a[6:].split('-')
        vals += range(int(lo, 0), int(hi, 0) + 1)
    else:
        vals.append(int(a, 0))
for v in vals:
    r = run(v)
    print('%#x\t%s' % (v, hex(r) if isinstance(r, int) else r))
