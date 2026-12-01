#!/usr/bin/env python3
"""hitchphase.py <run dir>...: walk-phase hitches (tometal hitch lines >= 50 ms) while the bulk of siblings was building
and after it (lane bms-r12-prebuild)."""
import re,sys
for r in sys.argv[1:]:
    t=0; sibend=None; walk=None; end=None; hs=[]
    for l in open(f'{r}/stdout.log',errors='replace'):
        m=re.match(r'GL_PRESENT ([\d.]+)',l)
        if m: t=float(m.group(1)); continue
        if l.startswith('STUT_WALK1'): walk=t
        if l.startswith('STUT_END'): end=t
        mm=re.search(r'pipeline siblings: (\d+) built',l)
        if mm and int(mm.group(1))>=5000 and sibend is None: sibend=t
        m=re.match(r'\[tometal\] hitch ([\d.]+) ms',l)
        if m and walk and end is None: hs.append((t,float(m.group(1))))
    if not walk or not end: print(r,'no walk'); continue
    if sibend and sibend>walk:
        a=min(sibend,end)-walk; b=end-min(sibend,end)
        na=sum(1 for h in hs if h[0]<sibend); nb=len(hs)-na
        print(f'{r:22} walk {end-walk:.0f}s; siblings building for {a:.0f}s of it: {na} hitches ({na/a:.2f}/s); after: {nb} in {b:.0f}s ({(nb/b if b>1 else 0):.2f}/s)')
    else:
        print(f'{r:22} walk {end-walk:.0f}s; siblings {"done before the walk" if sibend else "none"}: {len(hs)} hitches ({len(hs)/(end-walk):.2f}/s)')
