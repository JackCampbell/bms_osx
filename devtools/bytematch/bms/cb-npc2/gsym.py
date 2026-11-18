#!/usr/bin/env python3
"""Post-process Ghidra C: name raw addresses (DAT_/UNK_/PTR_/LAB_/FUN_ labels and 0x literals)
with retail symbols, strings or float constants. Ghidra's image base is 0x10000.

usage: gsym.py <in.c>   (rewrites in place)
"""
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from fdiff import retail_image  # noqa: E402

BASE = 0x10000
im = retail_image()


def name(addr):
    a = addr - BASE
    n = im.name_at(a)
    if not n:
        return None
    if n.startswith('.rodata'):
        b = im.bytes_at(a, 4)
        if b:
            f = struct.unpack('<f', b)[0]
            if f == f and 1e-6 < abs(f) < 1e9 or f == 0:
                return f'{n}=#{f:g}'
    return n


def sub_label(m):
    n = name(int(m.group(2), 16))
    return f'{m.group(0)}/*{n}*/' if n else m.group(0)


NSC_START = re.compile(r"^(\s*)if \((?:\*\(char \*\)\((\w+) \+ 0x17\)|\(char\)(\w+)\[0x17\]) == '\\0'\) \{\s*$")


def block_end(lines, i):
    depth = 0
    for j in range(i, len(lines)):
        depth += lines[j].count('{') - lines[j].count('}')
        if depth == 0 and j > i:
            return j
    return len(lines) - 1


def collapse_nsc(text):
    """Fold the inlined CBaseEdict change-accessor sequence into one marker line."""
    lines = text.split('\n')
    out, i = [], 0
    while i < len(lines):
        m = NSC_START.match(lines[i])
        if m:
            end = block_end(lines, i)
            body = '\n'.join(lines[i:end + 1])
            if 'GetChangeAccessor' in body:
                k = end + 1
                if k < len(lines) and lines[k].strip() == 'else {':
                    end = block_end(lines, k)
                    body = '\n'.join(lines[i:end + 1])
                off = re.search(r'!= (0x[0-9a-f]+)\)', body) or re.search(r'\] = (0x[0-9a-f]+);', body)
                out.append(f"{m.group(1)}NetworkStateChanged( {m.group(2) or m.group(3)}, {off.group(1) if off else '?'} );")
                i = end + 1
                continue
        out.append(lines[i])
        i += 1
    return '\n'.join(out)


src = open(sys.argv[1]).read()
src = collapse_nsc(src)
src = src.replace('/* WARNING: Function: __x86.get_pc_thunk.bx replaced with injection: get_pc_thunk_bx */\n', '')
src = src.replace('/* WARNING: Function: __x86.get_pc_thunk.cx replaced with injection: get_pc_thunk_cx */\n', '')
src = re.sub(r'\b(DAT|UNK|PTR_DAT|PTR|LAB|FUN|s_[A-Za-z0-9_]*?)_([0-9a-f]{8})\b', sub_label, src)
open(sys.argv[1], 'w').write(src)
