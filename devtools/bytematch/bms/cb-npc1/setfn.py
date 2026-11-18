#!/usr/bin/env python3
"""Replace function bodies in a .cpp from a spec on stdin.

usage: setfn.py FILE < spec
spec:  '@@ <function header prefix>' lines, each followed by the new body (from '{' to '}').
       '@+ <text>' lines are inserted verbatim after the last #include (helpers, defines).
"""
import re, sys


def main():
    path = sys.argv[1]
    s = open(path).read()
    spec = sys.stdin.read()
    for blk in re.split(r'^@(?=[@+] )', spec, flags=re.M)[1:]:
        kind, rest = blk[0], blk[2:]
        if kind == '+':
            i = s.rfind('#include')
            j = s.index('\n', i) + 1
            s = s[:j] + rest.rstrip('\n') + '\n' + s[j:]
            continue
        head, body = rest.split('\n', 1)
        head = head.strip()
        i = s.find('\n' + head)
        if i < 0:
            print('not found: ' + head, file=sys.stderr)
            continue
        j = s.index('{', i)
        d, k = 0, j
        while True:
            if s[k] == '{':
                d += 1
            elif s[k] == '}':
                d -= 1
                if d == 0:
                    break
            k += 1
        s = s[:j] + body.strip('\n') + s[k + 1:]
    open(path, 'w').write(s)


if __name__ == '__main__':
    main()
