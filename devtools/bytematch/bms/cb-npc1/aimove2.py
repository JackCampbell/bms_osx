#!/usr/bin/env python3
"""aimove2.py TU...: try placing the single AI_BEGIN_CUSTOM_NPC..AI_END_CUSTOM_NPC() block right after the
first END_DATADESC(); keep only if the TU's exact function count (then bytes) improves."""
import os, re, subprocess, sys
W=os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', '..'))
def score(tu):
    subprocess.run(['bash',f'{W}/devtools/bytematch/bms/cb-npc1/cc.sh',f'game/server/bms/{tu}.cpp'],cwd=W,env=dict(os.environ,CTR=os.environ.get('CTR', 'bms-cb-npc1-r2'),JOBS='1'),capture_output=True)
    out=subprocess.run(['python3',f'{W}/devtools/bytematch/bms/cb-npc1/tumatch.py','--tu',tu+'.cpp','--list'],cwd=W,capture_output=True,text=True).stdout
    m=re.search(r'all (\d+)/\d+ fns \S+ (\d+)/',out)
    g=[l for l in out.split('\n') if '_GLOBAL__sub_I' in l]
    return (int(m.group(1)),int(m.group(2))) if m else (-1,-1), (g[0].split()[3] if g else '?')
for tu in sys.argv[1:]:
    p=f'{W}/game/server/bms/{tu}.cpp'
    s=open(p).read()
    if s.count('AI_BEGIN_CUSTOM_NPC')!=1 or 'END_DATADESC()' not in s:
        print(tu,'skip',flush=True); continue
    k=s.index('AI_BEGIN_CUSTOM_NPC'); e=s.index('AI_END_CUSTOM_NPC()',k)+len('AI_END_CUSTOM_NPC()')
    block=s[k:e]
    rest=s[:k]+s[e:]
    d=rest.index('END_DATADESC()')+len('END_DATADESC()\n')
    new=rest[:d]+'\n'+block+'\n'+rest[d:]
    base,gb=score(tu)
    open(p,'w').write(new)
    after,ga=score(tu)
    keep=after>base
    if not keep:
        open(p,'w').write(s); score(tu)
    print(f'{tu}: {base} {gb} -> {after} {ga} {"KEEP" if keep else "revert"}',flush=True)
