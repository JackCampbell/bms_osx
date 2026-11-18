#!/usr/bin/env python3
"""Print data members and offsets of a struct/class from an object's DWARF.

usage: members.py <obj.o> <ClassName>
"""
import sys, re, subprocess
out = subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-dwarfdump', '--name=' + sys.argv[2], '--show-children', sys.argv[1]],
                     capture_output=True, text=True).stdout
blocks = out.split('\n\n')
best = None
for i, b in enumerate(out.split('DW_TAG_class_type') + []):
    pass
cur = None
depth0 = None
for line in out.splitlines():
    m = re.match(r'^0x[0-9a-f]+:(\s+)DW_TAG_(\w+)', line)
    if m:
        ind = len(m.group(1)); tag = m.group(2)
        if tag in ('class_type', 'structure_type') and depth0 is None:
            depth0 = ind; cur = {}
            continue
        if depth0 is not None and ind <= depth0:
            if tag in ('class_type', 'structure_type') and cur and cur.get('n', 0) > 0:
                break
            depth0 = ind if tag in ('class_type', 'structure_type') else None
            cur = {} if depth0 is not None else None
            continue
        if cur is not None:
            cur['tag'] = tag if ind == depth0 + 2 else None
            cur['name'] = cur['type'] = cur['off'] = None
        continue
    if cur is None or cur.get('tag') not in ('member', 'inheritance'):
        continue
    m = re.search(r'DW_AT_name\s+\("([^"]*)"\)', line)
    if m: cur['name'] = m.group(1)
    m = re.search(r'DW_AT_type\s+\(0x[0-9a-f]+ "([^"]*)"\)', line)
    if m: cur['type'] = m.group(1)
    m = re.search(r'DW_AT_data_member_location\s+\((0x[0-9a-f]+)\)', line)
    if m:
        cur['n'] = cur.get('n', 0) + 1
        print(f"  {int(m.group(1), 16):#8x}  {cur['tag'][:4]}  {cur.get('type') or '':40.40} {cur.get('name') or ''}")
