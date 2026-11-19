#!/usr/bin/env python3
"""Shorten Ghidra decompiles: collapse ConVar GetFloat/GetInt idioms and network-var change tracking.
usage: dec.py TU REGEX | decclean.py
"""
import re, sys


def block_end(lines, i):
    """index of the line closing the brace block opened on line i (and its else-chain)."""
    d = 0
    j = i
    while j < len(lines):
        d += lines[j].count('{') - lines[j].count('}')
        if d == 0 and j > i or (d == 0 and '{' in lines[i] and lines[j].strip().endswith('}') and j > i):
            nxt = lines[j + 1].strip() if j + 1 < len(lines) else ''
            if lines[j].strip().startswith('}') and nxt.startswith('else'):
                j += 1
                continue
            if lines[j].strip() == '} else {' or lines[j].strip().startswith('} else'):
                j += 1
                continue
            return j
        j += 1
    return j


CV = re.compile(r'if \(\(undefined1 \*\)(?:(\w+)\._28_4_|(\w+)) == (\w+)\) \{')


def main():
    lines = [l for l in sys.stdin.read().split('\n') if l.strip() and 'WARNING' not in l
             and not re.match(r'\s+(undefined\d*|float|int|char|uint|bool|longdouble|ushort|byte|code)\s+\*?\*?\w+(\s*\[\d+\])?;$', l)]
    out = []
    i = 0
    while i < len(lines):
        l = lines[i]
        m = CV.search(l)
        if m:
            cv = m.group(3)
            j = block_end(lines, i)
            body = '\n'.join(lines[i:j + 1])
            v = re.search(r'(\w+) = .*?' + re.escape(cv) + r'\._(44|48)_4_', body)
            kind = 'GetInt' if (v and v.group(2) == '48') or '+ 0x30))' in body else 'GetFloat'
            var = v.group(1) if v else '?'
            ind = re.match(r'\s*', l).group(0)
            out.append('%s%s = %s.%s();' % (ind, var, cv, kind))
            i = j + 1
            continue
        if re.search(r"\(param_1 \+ 0x5c\) == '\\0'\) \{", l) or re.search(r"\(char\)param_1\[0x17\] == '\\0'\) \{", l):
            j = block_end(lines, i)
            ind = re.match(r'\s*', l).group(0)
            out.append(ind + '/* NetworkStateChanged */')
            i = j + 1
            continue
        out.append(l)
        i += 1
    print('\n'.join(out))


if __name__ == '__main__':
    main()
