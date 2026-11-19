#!/bin/bash
# fdiff.py output reduced to real differences: drops '*' lines that differ only in GOT/ebx offsets,
# immediates or jump targets, and prints the rest with context.
# usage: rdiff.sh -m <module> <obj|dir> <symbol regex> [context lines (default 4)]
HERE=$(cd "$(dirname "$0")" && pwd)
PY=$HERE/../../.venv-bms/bin/python
C=${5:-4}
$PY "$HERE/fdiff.py" "$1" "$2" --ctx "$C" "$3" "$4" 2>&1 | $PY -c "
import sys,re
C=int(sys.argv[1])
L=sys.stdin.read().split('\n')
def norm(s): return re.sub(r'\[ebx[^\]]*\]','[ebx]',re.sub(r'0x[0-9a-f]+','N',s)).strip()
keep=set()
for i,l in enumerate(L):
  if l.startswith('=='): keep.add(i)
  if l.startswith('  *'):
    a,_,b=l[3:].partition('|')
    if norm(a)!=norm(b) and not re.match(r'(add ebx|j\w+ )',a.strip()):
      keep.update(range(i-C,i+C+1))
prev=-2
for i in sorted(keep):
  if 0<=i<len(L):
    if i!=prev+1: print('----')
    print(L[i]); prev=i
" "$C"
