#!/usr/bin/env python3
"""Which client TU (manifest) holds retail address(es): where.py 0x3ae900 ..."""
import json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
m = json.load(open(os.path.join(HERE, '../manifest-client/client.manifest.json')))
idx = []
for t in m['tus']:
    for a, s, n, c, e in t['functions']:
        idx.append((int(a, 16), s, t, n))
for q in sys.argv[1:]:
    q = int(q, 16)
    for a, s, t, n in idx:
        if a <= q < a + s:
            print(f"{q:#x} link {t['link_index']} {t.get('suggested_path') or t.get('stub')} ({t['classification']}) fn {a:#x}+{s} {n or ''}")
            break
    else:
        print(f'{q:#x} not placed')
