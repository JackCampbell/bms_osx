#!/usr/bin/env python3
"""Which well-named retail client.so functions use a GOT-relative global (file address), to name it.

usage: gotuse.py 0xADDR [...] [--min 0.95]
"""
import bisect, re, struct, subprocess, sys
from elftools.elf.elffile import ELFFile

R = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so'
MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map.r3f'
GOT = 0xc28ff4

e = ELFFile(open(R, 'rb'))
t = e.get_section_by_name('.text')
d, base = t.data(), t['sh_addr']
rows = [l.rstrip('\n').split('\t') for l in open(MAP) if not l.startswith('#') and l.strip()]
fs = sorted((int(r[0], 16), r[1], float(r[3]) if len(r) > 3 and r[3] else 1.0) for r in rows)
addrs = [f[0] for f in fs]
mn = float(sys.argv[sys.argv.index('--min') + 1]) if '--min' in sys.argv else 0.95
for a in [x for x in sys.argv[1:] if x.startswith('0x')]:
    tgt = int(a, 16)
    out = []
    for m in re.finditer(re.escape(struct.pack('<i', tgt - GOT)), d):
        i = bisect.bisect_right(addrs, base + m.start()) - 1
        if fs[i][2] >= mn:
            out.append(fs[i][1])
    dem = subprocess.run(['c++filt'], input='\n'.join(sorted(set(out))), capture_output=True, text=True).stdout.split('\n')
    print(f'{a}: {len(out)} uses in named functions')
    for x in dem[:12]:
        print('   ', x)
