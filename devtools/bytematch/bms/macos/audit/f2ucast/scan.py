#!/usr/bin/env python3
"""scan.py <builddir> <out.tsv>: clang-query every TU in compile_commands.json for float->unsigned/narrow casts."""
import json, re, subprocess, sys, os
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
b = Path(sys.argv[1]); out = Path(sys.argv[2]); q = Path(__file__).with_name('f2u.query')
files = sorted({x['file'] for x in json.load(open(b / 'compile_commands.json'))})
pat = re.compile(r'^(\S+?):(\d+):(\d+): note: "(\w+)" binds here')
def one(f):
    r = subprocess.run(['/opt/homebrew/opt/llvm/bin/clang-query', '-p', str(b), '--extra-arg=-w', '-f', str(q), f],
                       cwd=b, capture_output=True, text=True, errors='replace')
    res = []; lines = r.stdout.splitlines()
    for i, l in enumerate(lines):
        m = pat.match(l)
        if m:
            p = os.path.normpath(os.path.join(b, m[1])); code = lines[i+1].split('|', 1)[-1].strip() if i+1 < len(lines) else ''
            res.append((p, int(m[2]), int(m[3]), m[4], code))
    return f, res, ('fatal error' in r.stderr) or r.returncode != 0
seen = {}; errs = []
with ThreadPoolExecutor(int(os.environ.get('J', '8'))) as ex:
    for f, res, bad in ex.map(one, files):
        if bad: errs.append(f)
        for p, ln, col, kind, code in res: seen.setdefault((p, ln, col, kind), [code, 0, f])[1] += 1
with out.open('w') as o:
    for (p, ln, col, kind), (code, n, f) in sorted(seen.items()):
        o.write(f'{p}\t{ln}\t{col}\t{kind}\t{n}\t{code}\n')
print(len(files), 'TUs,', len(seen), 'sites,', len(errs), 'TUs with errors'); print('\n'.join(errs[:20]))
