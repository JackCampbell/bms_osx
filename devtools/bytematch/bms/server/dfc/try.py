#!/usr/bin/env python3
"""Substitute a SetDamageForce body into the preprocessed TU, compile in sr2-dfc, match.
usage: try.py NAME VARIANT_FILE [II]   (variant file holds the whole inline definition)"""
import json, os, re, subprocess, sys
D = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.abspath(os.path.join(D, '../..'))
name, var = sys.argv[1], sys.argv[2]
ii = sys.argv[3] if len(sys.argv) > 3 else os.environ.get('II', 'tdi2.ii')
t = open(os.path.join(D, ii)).read()
start = t.index('inline void CTakeDamageInfo::SetDamageForce( const Vector &damageForce )\n{')
end = t.index('\n}\n', start) + 3
body = open(var).read()
pre = ''
if '//PRE\n' in body:
    pre, body = body.split('//PRE\n', 1)
t = t[:start] + body + '\n' + t[end:]
if pre:
    k = t.index('class CTakeDamageInfo\n')
    t = t[:k] + pre + '\n' + t[k:]
out = os.path.join(D, f'v_{name}.ii')
open(out, 'w').write(t)
r = subprocess.run(['docker', 'exec', 'sr2-dfc', 'bash', '-c',
                    f'cd /workspace/src/obj_logs/dfc && g++-4.8 $(cat flags.txt) -c -o v_{name}.o v_{name}.ii'],
                   capture_output=True, text=True)
if r.returncode:
    print(r.stderr[-3000:]); sys.exit(1)
os.remove(out)
py = os.path.join(SRC, 'devtools/bytematch/.venv-bms/bin/python')
so = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
js = os.path.join(D, f'v_{name}.json')
subprocess.run([py, os.path.join(SRC, 'devtools/bytematch/bms/linux/fnmatch_named.py'), '--quiet', '--no-search',
                '--json', js, so, os.path.join(D, f'v_{name}.o')], capture_output=True)
res = json.load(open(js))
ex = sorted(f['name'] for f in res if f['status'] == 'exact')
print(f'{name}: exact {len(ex)}/{len(res)}')
if os.environ.get('V'):
    for f in res:
        print('  ', f['status'], f['size'], f['name'])
