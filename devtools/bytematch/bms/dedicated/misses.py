#!/usr/bin/env python3
"""List non-exact retail functions of selected components from a ded_report.py JSON.

usage: misses.py <report.json> [fnmatch.json] [component,...]
"""
import sys, json, subprocess

rep = json.load(open(sys.argv[1]))
cls = {}
if len(sys.argv) > 2 and sys.argv[2].endswith('.json'):
    cls = {r['name']: r['cls'] for r in json.load(open(sys.argv[2]))}
    comps = sys.argv[3].split(',') if len(sys.argv) > 3 else None
else:
    comps = sys.argv[2].split(',') if len(sys.argv) > 2 else None
comps = comps or ['dedicated', 'filesystem', 'valve_crypto']
rows = sorted((r for r in rep['rows'] if r['comp'] in comps and r['status'] not in ('exact', 'exact_bytes')),
              key=lambda r: (r['obj'] or '', -r['size']))
dem = subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'], input='\n'.join(r['name'] for r in rows),
                     capture_output=True, text=True).stdout.split('\n')
for r, d in zip(rows, dem):
    print(f"{r['comp']:12} {r['obj'] or '-':20} {r['addr']:#8x} {r['size']:6} {r['status']:7} "
          f"{str(cls.get(r['name'])):22} {d[:110]}")
print(f"{len(rows)} functions, {sum(r['size'] for r in rows)} bytes")
