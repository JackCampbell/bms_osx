#!/usr/bin/env python3
"""Wrap server-only members of a shared file in #ifndef CLIENT_DLL (server text stays the same;
check with srvtext.sh), and optionally add a client include block.

usage: srvguard.py FILE [--include HEADER ...] NAME ...
  NAME   a member function: its in-class declaration/definition and any out-of-line
         Class::NAME definition are wrapped (from the declaration line to the matching brace
         or the terminating ';'), unless the line before is already '#ifndef CLIENT_DLL'.
  --include HEADER  added in an '#ifdef CLIENT_DLL' block after the first '#ifndef CLIENT_DLL'
         include block (or after the last #include before memdbgon.h).
"""
import re, sys


def block_end(lines, i):
    depth = 0
    seen = False
    for j in range(i, len(lines)):
        code = re.sub(r'//.*', '', lines[j])
        for ch in code:
            if ch == '{':
                depth += 1
                seen = True
            elif ch == '}':
                depth -= 1
        if not seen and code.rstrip().endswith(';'):
            return j
        if seen and depth == 0:
            return j
    raise SystemExit('unbalanced braces after line %d' % (i + 1))


def main():
    args = sys.argv[1:]
    path = args.pop(0)
    includes, names = [], []
    while args:
        a = args.pop(0)
        if a == '--include':
            includes.append(args.pop(0))
        else:
            names.append(a)
    lines = open(path).read().split('\n')
    for name in names:
        pat = re.compile(r'(^\s+(virtual\s+)?[\w:<>\*&\s]+\b%s\s*\()|(^[\w:<>\*&\s]+::%s\s*\()' % (name, name))
        i = 0
        while i < len(lines):
            if pat.search(lines[i]) and not lines[i].lstrip().startswith(('//', 'return', 'BaseClass')):
                if i > 0 and lines[i - 1].strip() == '#ifndef CLIENT_DLL':
                    i += 1
                    continue
                j = block_end(lines, i)
                lines[j + 1:j + 1] = ['#endif']
                lines[i:i] = ['#ifndef CLIENT_DLL']
                i = j + 3
            else:
                i += 1
    if includes:
        at = None
        for k, l in enumerate(lines):
            if l.strip() == '#ifndef CLIENT_DLL' and k + 1 < len(lines) and lines[k + 1].startswith('#include'):
                at = next(m for m in range(k, len(lines)) if lines[m].strip() == '#endif') + 1
                break
        if at is None:
            at = max(k for k, l in enumerate(lines) if l.startswith('#include') and 'memdbgon' not in l) + 1
        lines[at:at] = ['#ifdef CLIENT_DLL'] + ['#include "%s"' % h for h in includes] + ['#endif']
    open(path, 'w').write('\n'.join(lines))


if __name__ == '__main__':
    main()
