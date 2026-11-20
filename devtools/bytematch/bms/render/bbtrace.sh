#!/bin/bash
# GCC bb-reorder trace, round and frequency of the blocks holding given source lines, from one.sh with
# DUMP="-g -fdump-rtl-bbro-details". usage: TU=<tu> FN="<function name substring>" bbtrace.sh <line[-line]> ...
cd "$(dirname "$0")/../../../.."
L=devtools/bytematch/bms/linux
F=obj_logs/one/${TU:-lightmapped_4wayblend_dx9_helper}.cpp.226r.bbro
S=$(rg -n "^;; Function .*${FN:-void DrawLightmapped}" $F | head -1 | cut -d: -f1); E=$(awk -v s=$S 'NR>s && /^;; Function /{print NR; exit}' $F)
sed -n "${S},${E}p" $F > obj_logs/one/draw.bbro
python3 - "$@" <<'PY'
import re,sys
L=open('obj_logs/one/draw.bbro').read().split('\n')
freq={}; trace={}; pos={}
for l in L:
    m=re.match(r'Trace (\d+) \(round (\d+)\):(.*)',l)
    if m:
        for mm in re.finditer(r'(\d+) \[(\d+)\]',m.group(3)): freq[int(mm.group(1))]=int(mm.group(2)); trace[int(mm.group(1))]=(int(m.group(1)),int(m.group(2)))
    m=re.match(r'\s+(\d+) bb (\d+)\s+\[(\d+)\]',l)
    if m and int(m.group(1)) not in pos: pos[int(m.group(1))]=(int(m.group(2)),int(m.group(3)))
cur=None; lines={}
for l in L:
    m=re.search(r'\(note \d+ \d+ \d+ (\d+) \[bb (\d+)\] NOTE_INSN_BASIC_BLOCK\)',l)
    if m: cur=int(m.group(2)); lines.setdefault(cur,set())
    ml=re.search(r'\.cpp:(\d+) ',l)
    if ml and cur is not None: lines[cur].add(int(ml.group(1)))
want=set()
for a in sys.argv[1:]:
    x,_,y=a.partition('-'); want|=set(range(int(x),int(y or x)+1))
for b in sorted(lines):
    if lines[b]&want:
        old,f=pos.get(b,(None,None))
        print('new',b,'old',old,'freq',f,'trace',trace.get(old),sorted(lines[b])[:6])
PY
