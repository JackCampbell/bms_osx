#!/usr/bin/env python3
"""variants.py TU FILE_MARKER_START FILE_MARKER_END SYMBOL < variants (separated by lines '----')
Replace the text between two marker strings (inclusive of start, exclusive of end) in game/server/bms/TU.cpp
by each variant, compile, report the symbol's size/status; restores the original at the end unless one is exact
(then keeps the first variant where every line matching SYMBOL is exact)."""
import os, re, subprocess, sys
W=os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', '..'))
tu, start, end, sym = sys.argv[1:5]
p=f'{W}/game/server/bms/{tu}.cpp'
orig=open(p).read()
i=orig.index(start); j=orig.index(end, i)
vs=sys.stdin.read().split('\n----\n')
keep=None
for n,v in enumerate(vs):
    open(p,'w').write(orig[:i]+v.rstrip('\n')+'\n'+orig[j:])
    subprocess.run(['bash',f'{W}/devtools/bytematch/bms/cb-npc1/cc.sh',f'game/server/bms/{tu}.cpp'],cwd=W,env=dict(os.environ,CTR=os.environ.get('CTR', 'bms-cb-npc1-r2'),JOBS='1'),capture_output=True)
    out=subprocess.run(['python3',f'{W}/devtools/bytematch/bms/cb-npc1/tumatch.py','--tu',tu+'.cpp','--list'],cwd=W,capture_output=True,text=True).stdout
    line=[l for l in out.split('\n') if re.search(sym,l)]
    nd=''
    if os.environ.get('FDSYM') and line:
        fd=subprocess.run(['python3',f'{W}/devtools/bytematch/bms/cb-npc1/fd.py',f'{W}/game/server/obj_npc1/{tu}.o',os.environ['FDSYM'],'0'],cwd=W,capture_output=True,text=True).stdout
        nd=' diff-lines=%d' % sum(1 for l in fd.split('\n') if l[:1] in '+-' and not l.startswith(('+++','---')))
    print(n, '\n  '.join(l.strip() for l in line)+nd if line else 'NOT FOUND (compile error?)', flush=True)
    if line and all(' exact ' in l for l in line) and keep is None: keep=n
open(p,'w').write(orig[:i]+vs[keep].rstrip('\n')+'\n'+orig[j:] if keep is not None else orig)
if keep != len(vs)-1:
    subprocess.run(['bash',f'{W}/devtools/bytematch/bms/cb-npc1/cc.sh',f'game/server/bms/{tu}.cpp'],cwd=W,env=dict(os.environ,CTR=os.environ.get('CTR', 'bms-cb-npc1-r2'),JOBS='1'),capture_output=True)
print('kept', keep)
