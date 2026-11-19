#!/usr/bin/env python3
"""List forward branches that gas 2.22 relaxation treats as backward (stale target).

usage: jumprelax.py [--all] [--func REGEX] <file.s> [gas]

Runs a gas 2.22 built with gas-2.22-relax-trace.patch (default: $GAS_TRACE or
/Volumes/Expansion/mac-ports/blackmesa-work/headers-r2/binutils/bin/as-2.22-trace-macos,
which matches the amd64 scout image's `as`; build the patch on a 32-bit host
for the i386 image's) with GAS_RELAX_NEG=1 and prints, per branch, the function,
target label, the branch's offset in its frag (bytes since the previous
relaxable branch, alignment or obstack chunk break), the most negative `aim`
seen in any relaxation iteration and whether gas promoted the branch to rel32
because of it. A branch is promoted when that `aim` is below -128 (rel8 reach);
the margin column is how many more bytes of earlier growth in that iteration
would flip a short one, or how many fewer would keep a promoted one short.
Default output: promoted branches and near misses (margin <= 48).
"""
import bisect
import os
import re
import subprocess
import sys

DEFAULT_GAS = '/Volumes/Expansion/mac-ports/blackmesa-work/headers-r2/binutils/bin/as-2.22-trace-macos'


def functions(path):
    lines, names = [], []
    typed = set()
    with open(path, errors='replace') as f:
        for n, l in enumerate(f, 1):
            m = re.match(r'\s+\.type\s+([^,]+),\s*@function', l)
            if m:
                typed.add(m.group(1))
                continue
            m = re.match(r'([^\s:]+):', l)
            if m and m.group(1) in typed:
                lines.append(n)
                names.append(m.group(1))
    return lines, names


def main():
    args = sys.argv[1:]
    show_all = '--all' in args
    args = [a for a in args if a != '--all']
    func_re = None
    if '--func' in args:
        i = args.index('--func')
        func_re = re.compile(args[i + 1])
        del args[i:i + 2]
    if not args:
        sys.exit(__doc__)
    src = args[0]
    gas = args[1] if len(args) > 1 else os.environ.get('GAS_TRACE', DEFAULT_GAS)
    env = dict(os.environ, GAS_RELAX_NEG='1')
    p = subprocess.run([gas, '--32', '-o', os.devnull, src], env=env,
                       stderr=subprocess.PIPE, stdout=subprocess.DEVNULL, text=True)
    per = {}
    for l in p.stderr.splitlines():
        if not l.startswith('NEG '):
            continue
        d = dict(kv.split('=', 1) for kv in l.split()[1:])
        key = (int(d['line']), d['sym'])
        e = per.setdefault(key, {'fix': int(d['fix']), 'aim': 0, 'promoted': False, 'seg': d['seg']})
        e['aim'] = min(e['aim'], int(d['aim']))
        if d['state'] == 'PROMOTED':
            e['promoted'] = True
    flines, fnames = functions(src)
    rows = []
    for (line, sym), e in per.items():
        k = bisect.bisect_right(flines, line) - 1
        fn = fnames[k] if k >= 0 else '?'
        if func_re and not func_re.search(fn):
            continue
        margin = e['aim'] + 129 if not e['promoted'] else -(e['aim'] + 129)
        if not (show_all or func_re) and not e['promoted'] and margin > 48:
            continue
        rows.append((fn, line, sym, e))
    rows.sort(key=lambda r: r[1])
    print('%-8s %-6s %-10s %5s %6s  %s' % ('state', 'margin', 'label', 'frag', 'aim', 'function (frag start line)'))
    for fn, line, sym, e in rows:
        margin = e['aim'] + 129
        print('%-8s %6d %-10s %5d %6d  %s (%s:%d)' % (
            'rel32' if e['promoted'] else 'rel8', abs(margin), sym, e['fix'], e['aim'], fn, e['seg'], line))


if __name__ == '__main__':
    main()
