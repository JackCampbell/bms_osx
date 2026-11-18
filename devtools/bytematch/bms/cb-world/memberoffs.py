#!/usr/bin/env python3
"""Member offsets of a class and its bases as our build lays them out, for reading decompiler output.

usage: memberoffs.py <class> <include> <out.txt> <header:class> [...]
Collects data-member names declared in each <header:class> body (regex, best effort), compiles
one probe TU with cc.sh that stores __builtin_offsetof(<class>, member) for every name that
resolves, and writes "0xOFFSET name" lines sorted by offset.
"""
import os
import re
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
OBJ = 'game/server/obj_cbw/tmp'


def members(hdr, cls):
    s = open(os.path.join(TREE, hdr), errors='replace').read()
    m = re.search(r'\n(class|struct)\s+%s\b[^;{]*\{' % re.escape(cls), s)
    if not m:
        return []
    depth, i = 1, m.end()
    while depth and i < len(s):
        depth += {'{': 1, '}': -1}.get(s[i], 0)
        i += 1
    body = s[m.end():i]
    out = []
    for l in body.split('\n'):
        l = l.split('//')[0].strip()
        n = re.match(r'CNetwork\w+\(\s*(?:[^,()]+(?:<[^>]*>)?,\s*)?(\w+)', l)
        if n:
            out.append(n.group(1))
            continue
        if not l.endswith(';') or '(' in l or l.startswith(('typedef', 'friend', 'using', 'return', 'static', 'enum', 'class', 'struct', 'DECLARE', '#')):
            continue
        n = re.search(r'([A-Za-z_]\w*)\s*(\[[^\]]*\])*\s*(:\s*\d+)?\s*;$', l)
        if n:
            out.append(n.group(1))
    return out


def probe(cls, inc, names):
    src = ['#include "cbase.h"', '#include "%s"' % inc, 'extern const int g_o[];', 'const int g_o[] = {']
    src += ['(int)__builtin_offsetof( %s, %s ),' % (cls, n) for n in names]
    src.append('};')
    os.makedirs(os.path.join(TREE, OBJ), exist_ok=True)
    open(os.path.join(TREE, OBJ, 'mo.cpp'), 'w').write('\n'.join(src) + '\n')
    env = dict(os.environ, OBJ=OBJ, ERRLINES='400', JOBS='1',
               XFLAGS='-Dprivate=public -Dprotected=public -Wno-invalid-offsetof')
    r = subprocess.run([os.path.join(HERE, 'cc.sh'), OBJ + '/mo.cpp'], env=env, capture_output=True, text=True)
    return r.stdout


def main():
    cls, inc, out = sys.argv[1:4]
    names = []
    for hc in sys.argv[4:]:
        h, c = hc.split(':')
        names += [n for n in members(h, c) if n not in names]
    names = [n for n in names if not n.isupper()]
    while True:
        err = probe(cls, inc, names)
        bad = set()
        for l in err.split('\n'):
            m = re.search(r'mo\.cpp:(\d+):', l)
            if m and 'error' in l:
                bad.add(int(m.group(1)) - 5)
        if not bad:
            break
        names = [n for i, n in enumerate(names) if i not in bad]
    o = os.path.join(TREE, OBJ, 'mo.bin')
    subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-objcopy', '-O', 'binary', '--only-section=.rodata',
                    os.path.join(TREE, OBJ, 'mo.o'), o], check=True)
    b = open(o, 'rb').read()
    v = struct.unpack('<%di' % len(names), b[:4 * len(names)])
    open(out, 'w').write(''.join('0x%x %s\n' % r for r in sorted(zip(v, names))))
    print(len(names), 'members')


if __name__ == '__main__':
    main()
