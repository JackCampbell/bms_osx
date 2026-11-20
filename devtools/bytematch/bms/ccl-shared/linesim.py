#!/usr/bin/env python3
"""Check that edits to a shared file keep the server build's line numbers.

usage: linesim.py OLD.cpp NEW.cpp [MACRO ...]
Simulates #ifdef/#ifndef/#if defined()/#else/#elif/#endif for the given defined macros
(default: GAME_DLL; CLIENT_DLL undefined) plus #line, and compares the (line number, text)
of every active non-directive line. Conditions on other macros count as true.
"""
import re, sys


def active_lines(path, defined):
    out, stack, line = [], [], 1
    for raw in open(path, encoding='latin-1').read().split('\n'):
        s = raw.strip()
        on = all(st[0] for st in stack)
        m = re.match(r'#\s*(ifdef|ifndef|if|elif|else|endif|line)\b\s*(.*)', s)
        if m:
            d, arg = m.groups()
            if d in ('ifdef', 'ifndef', 'if'):
                name = arg.split()[0] if arg else ''
                if d == 'if':
                    dm = re.match(r'!?\s*defined\s*\(?\s*(\w+)', arg)
                    val = (dm.group(1) in defined) != arg.lstrip().startswith('!') if dm else True
                else:
                    val = (name in defined) == (d == 'ifdef')
                stack.append([val, val])
            elif d == 'elif':
                top = stack[-1]
                top[0] = not top[1]
                top[1] = top[1] or top[0]
            elif d == 'else':
                top = stack[-1]
                top[0] = not top[1]
                top[1] = True
            elif d == 'endif':
                stack.pop()
            elif d == 'line' and on:
                line = int(arg.split()[0])
                continue
            line += 1
            continue
        if on:
            out.append((line, raw))
        line += 1
    return out


def main():
    old, new = sys.argv[1], sys.argv[2]
    defined = set(sys.argv[3:]) or {'GAME_DLL'}
    a, b = active_lines(old, defined), active_lines(new, defined)
    if a == b:
        print(f'same: {len(a)} active lines')
        return
    import difflib
    for l in list(difflib.unified_diff([f'{n}: {t}' for n, t in a], [f'{n}: {t}' for n, t in b], lineterm='', n=1))[:60]:
        print(l)
    sys.exit(1)


if __name__ == '__main__':
    main()
