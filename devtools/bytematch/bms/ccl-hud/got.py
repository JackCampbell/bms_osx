#!/usr/bin/env python3
"""Resolve client.so GOT slots: got.py -0x2c [...] (ebx-relative offsets) or 0xADDR (slot address).
Prints the dynamic relocation: symbol for GLOB_DAT, else the target address and the functions
(high-confidence map names) that load the same slot."""
import bisect, re, struct, subprocess, sys
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

R = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so'
MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map.r3g'
GOT = 0xc28ff4
e = ELFFile(open(R, 'rb'))
rel = {}
for s in e.iter_sections():
    if isinstance(s, RelocationSection) and s['sh_type'] == 'SHT_REL':
        st = e.get_section(s['sh_link'])
        for r in s.iter_relocations():
            nm = st.get_symbol(r['r_info_sym']).name if r['r_info_sym'] else ''
            rel[r['r_offset']] = (r['r_info_type'], nm)
segs = [(s['sh_addr'], s.data()) for s in e.iter_sections() if s['sh_addr'] and s['sh_type'] != 'SHT_NOBITS']
t = e.get_section_by_name('.text')
d, base = t.data(), t['sh_addr']
rows = [l.rstrip('\n').split('\t') for l in open(MAP) if not l.startswith('#') and l.strip()]
fs = sorted((int(r[0], 16), r[1], float(r[3]) if len(r) > 3 and r[3] else 1.0) for r in rows)
addrs = [f[0] for f in fs]
for a in sys.argv[1:]:
    v = int(a, 16) if not a.startswith('-') else -int(a[1:], 16)
    slot = GOT + v if abs(v) < 0x100000 else v
    typ, nm = rel.get(slot, (None, ''))
    word = next((struct.unpack_from('<I', dd, slot - b)[0] for b, dd in segs if b <= slot < b + len(dd)), None)
    users = []
    disp = struct.pack('<i', slot - GOT)
    for m in re.finditer(re.escape(disp), d):
        i = bisect.bisect_right(addrs, base + m.start()) - 1
        if fs[i][2] >= 0.95:
            users.append(fs[i][1])
    dem = subprocess.run(['c++filt'], input='\n'.join(sorted(set(users))[:8]), capture_output=True, text=True).stdout.strip()
    print(f'{a}: slot 0x{slot:x} rel type {typ} sym {nm!r} value 0x{word or 0:x}; {len(users)} named users')
    for x in dem.split('\n'):
        print('    ', x)
