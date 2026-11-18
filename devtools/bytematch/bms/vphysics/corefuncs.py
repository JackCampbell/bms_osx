#!/usr/bin/env python3
"""List CORE sites in a source file with the enclosing function definition line (the last line
at column 0 that looks like a function header before the site).

usage: corefuncs.py <file> [...]
"""
import sys, re

HEAD = re.compile(r'^[A-Za-z_][^;#]*\b[~A-Za-z_0-9:]+\s*\([^;]*$')
for p in sys.argv[1:]:
    print('==', p)
    head = (0, '')
    for n, line in enumerate(open(p, encoding='latin1'), 1):
        code = line.split('//')[0]
        if HEAD.match(code) and not code.startswith(('if', 'for', 'while', 'return', 'switch', 'else')):
            head = (n, code.strip())
        if re.search(r'\bCORE\b', code) and '#define' not in code:
            print(f'  {n:5}  fn@{head[0]:<5} {head[1][:100]}')
