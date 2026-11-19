#!/usr/bin/env python3
"""Check #line values in a shared file: strip CLIENT_DLL blocks, apply #line, and compare each
kept line's effective number with the server owner's copy. usage: linecheck.py <ours> <theirs>"""
import difflib, re, sys
ours = open(sys.argv[1]).read().split('\n'); theirs = open(sys.argv[2]).read().split('\n')
kept = []; stack = []; eff = 1
for l in ours:
    s = l.strip(); m = re.match(r'#\s*(ifdef|ifndef|if|else|elif|endif)\b(.*)', s)
    active = all(stack)
    if s.startswith('#line '):
        eff = int(s.split()[1]); continue
    if m:
        d, rest = m.group(1), m.group(2).strip()
        if d in ('ifdef', 'ifndef', 'if'):
            if rest in ('CLIENT_DLL', 'defined( CLIENT_DLL )', 'defined(CLIENT_DLL)'):
                stack.append((d != 'ifndef') is False and True or (d == 'ifndef'))
                # ifdef CLIENT_DLL -> inactive on server; ifndef -> active
                stack[-1] = (d == 'ifndef'); eff += 1; continue
            stack.append(None)
        elif d == 'else':
            if stack and stack[-1] is not None: stack[-1] = not stack[-1]; eff += 1; continue
        elif d == 'endif':
            top = stack.pop() if stack else None
            if top is not None: eff += 1; continue
    if all(x is not False for x in stack):
        kept.append((eff, l))
    eff += 1
sm = difflib.SequenceMatcher(None, [t for _, t in kept], theirs, autojunk=False)
last = None
for a, b, n in sm.get_matching_blocks():
    for k in range(n):
        off = (b + k + 1) - kept[a + k][0]
        if off != last:
            print(f'eff {kept[a+k][0]:5d} -> theirs {b+k+1:5d}  offset {off:+d}  {kept[a+k][1][:60]!r}')
            last = off
