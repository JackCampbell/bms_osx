#!/usr/bin/env python3
"""Collapse inlined network-var change blocks in a gdec.sh decompile (prints to stdout).

usage: nsc.py <tu.c>   each `if (*(char *)(X + 0x5c) == 0) {...} else {...}` becomes /*NSC*/
"""
import re
import sys

L=open(sys.argv[1]).read().split('\n')
out=[];i=0
while i<len(L):
    l=L[i]
    if re.search(r"if \((\*\(char \*\)\((\w+) \+ 0x5c\)|\w+\[0x5c\]) == '\\0'\) \{",l):
        d=0; j=i
        while True:
            d+=L[j].count('{')-L[j].count('}'); j+=1
            if d==0:
                if j<len(L) and L[j].strip().startswith('else'):
                    d2=0
                    while True:
                        d2+=L[j].count('{')-L[j].count('}'); j+=1
                        if d2==0: break
                break
        out.append(l[:len(l)-len(l.lstrip())]+'/*NSC*/'); i=j; continue
    out.append(l); i+=1
print('\n'.join(out))
