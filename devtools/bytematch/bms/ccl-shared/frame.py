#!/usr/bin/env python3
"""Frame offsets (ebp - X) of one function's locals in our object, from its DWARF.

usage: frame.py OBJ.o SUBSTRING_OF_LINKAGE_NAME
Assumes the i386 GCC frame base DW_OP_call_frame_cfa (CFA = ebp + 8).
"""
import re, subprocess, sys

obj, want = sys.argv[1], sys.argv[2]
txt = subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-dwarfdump', '--debug-info', obj],
                     capture_output=True, text=True).stdout
lines = txt.splitlines()
# Locate the concrete subprogram (has DW_AT_low_pc) whose specification/linkage matches.
out, depth0, inside, cur = [], None, False, {}
for i, l in enumerate(lines):
    m = re.match(r'^0x[0-9a-f]+:(\s+)DW_TAG_(\w+)', l)
    if m:
        d = len(m.group(1))
        if inside and d <= depth0:
            inside = False
        if cur.get('tag') in ('variable', 'formal_parameter') and cur.get('off') is not None and cur.get('in'):
            out.append((cur['off'], cur.get('name', '?'), cur.get('type', '')))
        cur = {'tag': m.group(2), 'in': inside}
        if m.group(2) == 'subprogram':
            cur['depth'] = d
        continue
    if cur.get('tag') == 'subprogram' and want in l and ('linkage_name' in l or 'specification' in l):
        blk = '\n'.join(lines[i - 8:i + 8])
        if 'DW_AT_low_pc' in blk or 'DW_AT_frame_base' in blk:
            inside, depth0 = True, cur['depth']
    n = re.search(r'DW_AT_name\s+\("([^"]+)"\)', l)
    if n:
        cur['name'] = n.group(1)
    t = re.search(r'DW_AT_type\s+\(0x[0-9a-f]+ "([^"]+)"\)', l)
    if t:
        cur['type'] = t.group(1)
    f = re.search(r'DW_OP_fbreg (-?\d+)', l)
    if f and 'DW_AT_location' in l:
        cur['off'] = int(f.group(1))
for off, name, typ in sorted(set(out)):
    print(f'ebp-{-off - 8:#x}' if off < -8 else f'arg {off}', name, typ)
