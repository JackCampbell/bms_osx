#!/usr/bin/env python3
"""Function-level transplant of definitions from a reference source file into ours.

usage: fnxplant.py list <ours.cpp> <ref.cpp>
           lists top-level function definitions whose bodies differ (whitespace-insensitive)
       fnxplant.py apply <ours.cpp> <ref.cpp> <Qualified::name> [...]
           replaces our definitions of the named functions with the reference ones, in place.
           A name matches every overload; the first matching definition in each file pairs up
           with the first in the other, and so on.

Definitions are found as a line at column 0 containing 'Qualified::name(' (not a comment or
preprocessor line) followed by a body in braces; the definition ends at the matching brace.
"""
import re
import sys


def read(p):
    return open(p, 'rb').read().decode('latin-1').replace('\r', '')


def defs(src):
    out = []
    lines = src.split('\n')
    pos = [0]
    for l in lines:
        pos.append(pos[-1] + len(l) + 1)
    pat = re.compile(r'([A-Za-z_]\w*(?:<[^>]*>)?::~?[A-Za-z_]\w*|[A-Za-z_]\w*::operator\s*\S+?)\s*\(')
    i = 0
    while i < len(lines):
        l = lines[i]
        if l[:1].strip() and not l.startswith(('#', '//', '/*', '}', '{', ' ', '\t')):
            m = pat.search(l)
            if m and ';' not in l.split(m.group(0))[0]:
                start = pos[i]
                j = src.find('{', start)
                semi = src.find(';', start)
                if j < 0 or (0 <= semi < j and '(' not in src[semi:j]):
                    i += 1
                    continue
                depth, k = 0, j
                while k < len(src):
                    c = src[k]
                    if c == '{':
                        depth += 1
                    elif c == '}':
                        depth -= 1
                        if depth == 0:
                            break
                    k += 1
                end = k + 1
                out.append((m.group(1).replace(' ', ''), start, end))
                i += 1
                while i < len(lines) and pos[i] < end:
                    i += 1
                continue
        i += 1
    return out


def norm(s):
    return re.sub(r'\s+', '', re.sub(r'//[^\n]*', '', s))


def main():
    cmd, ours, ref = sys.argv[1:4]
    a, b = read(ours), read(ref)
    da, db = defs(a), defs(b)
    if cmd == 'list':
        bymap = {}
        for n, s, e in db:
            bymap.setdefault(n, []).append(b[s:e])
        seen = {}
        for n, s, e in da:
            k = seen.get(n, 0)
            seen[n] = k + 1
            r = bymap.get(n, [])
            if k < len(r) and norm(r[k]) != norm(a[s:e]):
                print(n)
        return
    names = set(sys.argv[4:])
    refs = {}
    for n, s, e in db:
        refs.setdefault(n, []).append(b[s:e])
    seen = {}
    out, last = [], 0
    for n, s, e in da:
        k = seen.get(n, 0)
        seen[n] = k + 1
        if n in names and k < len(refs.get(n, [])):
            out.append(a[last:s])
            out.append(refs[n][k])
            last = e
    out.append(a[last:])
    open(ours, 'w', encoding='latin-1').write(''.join(out))


if __name__ == '__main__':
    main()
