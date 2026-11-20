#!/usr/bin/env python3
"""Restore the original line numbers of a file's unchanged lines after edits that add or remove lines.
usage: linefix.py [--rev REV] [--min N] <file> [...]
  Compares each file with its text at REV (default HEAD) and inserts `#line <orig>` before every unchanged
  block (at least N lines, default 3) whose line number moved, so Assert/__LINE__ constants keep their
  original values. Existing `#line` directives in the file are dropped and recomputed."""
import argparse, difflib, re, subprocess

ap = argparse.ArgumentParser()
ap.add_argument('files', nargs='+')
ap.add_argument('--rev', default='HEAD')
ap.add_argument('--min', type=int, default=3)
a = ap.parse_args()

LINE = re.compile(r'^#line \d+\s*$')

for path in a.files:
    old = subprocess.run(['git', 'show', f'{a.rev}:./{path}'], capture_output=True, text=True,
                         encoding='latin-1').stdout.split('\n')
    old_nodir = []
    num = 1
    for l in old:
        if LINE.match(l):
            num = int(l.split()[1])
            continue
        old_nodir.append((num, l))
        num += 1
    new = [l for l in open(path, encoding='latin-1').read().split('\n') if not LINE.match(l)]
    sm = difflib.SequenceMatcher(None, [l for _, l in old_nodir], new, autojunk=False)
    out = []
    cur = 1  # line number the compiler assigns to the next emitted line
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal' and i2 - i1 >= a.min:
            want = old_nodir[i1][0]
            prev = out[-1] if out else ''
            if want != cur and not prev.endswith('\\'):
                out.append(f'#line {want}')
                cur = want
            for k in range(j1, j2):
                if k > j1 and old_nodir[i1 + k - j1][0] != cur:
                    out.append(f'#line {old_nodir[i1 + k - j1][0]}')
                    cur = old_nodir[i1 + k - j1][0]
                out.append(new[k])
                cur += 1
        else:
            for k in range(j1, j2):
                out.append(new[k])
                cur += 1
    open(path, 'w', encoding='latin-1').write('\n'.join(out))
    print(path, sum(1 for l in out if LINE.match(l)), '#line directives')
