#!/usr/bin/env python3
"""Compact ghannot.py output for reading: IMaterialVar calls on params[info.X] become
P.X.Method(...), "if (!IsDefined) Set" pairs fold to one line, 1.0f immediates are spelled out.

usage: ghmin.py in.c > out.c
"""
import re, sys

s = open(sys.argv[1]).read()
s = re.sub(r'\(\*\*\(code \*\*\)\(\*\(int \*\)param_2\[param_\d\[[^\]]+\]/\*(\w+)\*/\] \+ 0x[0-9a-f]+\)\)/\*(\w+)\*/'
           r'\s*\(\(int \*\)param_2\[param_\d\[[^\]]+\]/\*\w+\*/\],?', r'P.\1.\2(', s)
s = re.sub(r'\(int \*\)param_2\[param_\d\[[^\]]+\]/\*(\w+)\*/\]', r'P.\1', s)
s = s.replace('0x3f800000/*1*/', '1.0f')
s = re.sub(r'\n\s+\(', '(', s)
s = re.sub(r'cVar\d+ = (P\.\w+\.IsDefined\(\));\n\s*if \(cVar\d+ == .\\0.\) \{\n\s*(.*?);\n\s*\}',
           r'if (!\1) \2;', s)
s = re.sub(r'iVar(\d+) = (param_\d\[[^\]]+\]/\*\w+\*/);\n\s*if \(iVar\1 != -1\) \{\n\s*piVar(\d+) = \(int \*\)param_2\[iVar\1\];\n'
           r'\s*cVar\d+ = \(\*\*\(code \*\*\)\(\*piVar\3 \+ 0x48\)\)\(piVar\3\);\n\s*if \(cVar\d+ == .\\0.\) \{\n'
           r'\s*piVar\3 = \(int \*\)param_2\[iVar\1\];\s*\(\*\*\(code \*\*\)\(\*piVar\3 \+ (0x1[04])\)\)\(piVar\3,([^)]*)\);\n\s*\}\n\s*\}',
           lambda m: 'Init%sParam( %s, %s );' % ('Float' if m.group(4) == '0x10' else 'Int', m.group(2), m.group(5)), s)
sys.stdout.write(s)
