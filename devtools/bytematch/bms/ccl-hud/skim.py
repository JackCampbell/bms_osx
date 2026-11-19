#!/usr/bin/env python3
"""Print a TU's decompile without the boilerplate every vgui/HUD class has (panel map getters,
thunks, destructors, Ghidra warnings, blank lines).

usage: skim.py <link> [min_size]
"""
import json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
G = '/Volumes/Expansion/mac-ports/blackmesa-work/ccl-hud/dec'
m = json.load(open(os.path.join(HERE, '..', 'manifest-client', 'client.manifest.json')))
link = int(sys.argv[1])
mn = int(sys.argv[2]) if len(sys.argv) > 2 else 0
size = {int(f[0], 16): f[1] for t in m['tus'] if t['link_index'] == link for f in t['functions']}
BOIL = re.compile(r'__cxa_guard_acquire|FindOrAddPanelAnimationMap\(&"[^"]*"\);\n  return;|~Panel|non-virtual thunk')
for chunk in open(f'{G}/{link}.c').read().split('// ==== ')[1:]:
    a = int(re.match(r'0x[0-9a-f]+', chunk).group(0), 16)
    body = '\n'.join(l for l in chunk.split('\n') if l.strip() and 'WARNING' not in l)
    if size.get(a, 0) < mn or (size.get(a, 0) < 200 and BOIL.search(body)):
        print(f'// ---- 0x{a:x} ({size.get(a)}) boilerplate')
        continue
    print(f'// ==== {body}')
