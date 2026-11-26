#!/usr/bin/env python3
"""Run linux/wholefile.py on every linked module of a report.py run.

usage: wholefile_all.py <report.json> <dir for patched copies> [result.json]

Prints the modules whose linked file is byte-identical to retail (as built, or after wholefile.py's
24-byte build-id/debuglink patch), then the differing byte count of every other module.
"""
import json, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
LINUX = os.path.normpath(os.path.join(HERE, '..', '..', 'linux'))
sys.path.insert(0, LINUX)
import plan  # noqa: E402
import report  # noqa: E402
import wholefile  # noqa: E402

rep, outdir = json.load(open(sys.argv[1])), sys.argv[2]
os.makedirs(outdir, exist_ok=True)
res = []
for m in plan.read_modules(os.path.join(LINUX, 'modules.tsv')):
    lo = rep['layouts'].get(m['id'])
    retail = os.path.join(report.RETAIL, m['retail'])
    if not lo or not os.path.exists(retail):
        res.append(dict(id=m['id'], status='not linked' if not lo else 'no retail file'))
        continue
    ours, out = lo['ours'], os.path.join(outdir, m['id'])
    raw = open(ours, 'rb').read()
    ref = open(retail, 'rb').read()
    subprocess.run([sys.executable, os.path.join(LINUX, 'wholefile.py'), ours, retail, '-o', out],
                   stdout=open(out + '.txt', 'w'), stderr=subprocess.STDOUT)
    patched = open(out, 'rb').read()
    status = 'identical as built' if raw == ref else 'identical after patch' if patched == ref else 'differs'
    res.append(dict(id=m['id'], status=status, size=len(patched), retail_size=len(ref),
                    diff=wholefile.ndiff(patched, ref)))
same = [r for r in res if r['status'].startswith('identical')]
print('%d of %d modules identical to retail:' % (len(same), len(res)))
for r in same:
    print('  %-24s %s (%d bytes)' % (r['id'], r['status'], r['size']))
print('others (differing bytes by file offset, size ours/retail):')
for r in sorted((r for r in res if r not in same), key=lambda r: r.get('diff', 0)):
    if 'diff' in r:
        print('  %-24s %9d  %d/%d' % (r['id'], r['diff'], r['size'], r['retail_size']))
    else:
        print('  %-24s %s' % (r['id'], r['status']))
if len(sys.argv) > 3:
    json.dump(res, open(sys.argv[3], 'w'), indent=1)
