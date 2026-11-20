#!/usr/bin/env python3
"""Print a switch's case -> block order from our object's jump table and retail's.
usage: jtorder.py <obj.o> <func symbol> <retail .so> <retail func addr> [ncases]
Ours: the first .rodata table referenced by the function (GOTOFF entries); retail: the table at
GOT + disp of the first `jmp *` sequence. Blocks are ranked by address so the two orders compare."""
import sys, re, struct, subprocess
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
obj, sym, so, raddr = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4], 16)
OD = '/opt/homebrew/opt/llvm/bin/llvm-objdump'
e = ELFFile(open(obj, 'rb'))
st = e.get_section_by_name('.symtab')
fs = next(s for s in st.iter_symbols() if s.name == sym)
tsec = e.get_section(fs['st_shndx'])
# the table base is the GOTOFF relocation on the indexed load `mov (...)(%ebx,%reg,4)`
dd = subprocess.run([OD, '-dr', '--no-show-raw-insn', f'--disassemble-symbols={sym}', obj], capture_output=True, text=True).stdout.split('\n')
roff = None
for i, l in enumerate(dd):
    if re.search(r'\(%ebx,%e..,4\)', l):
        m = re.search(r'^\s*([0-9a-f]+):', dd[i + 1])
        roff = int(m.group(1), 16); break
rel = e.get_section_by_name('.rel' + tsec.name)
r = next(r for r in rel.iter_relocations() if r['r_offset'] == roff)
s0 = st.get_symbol(r['r_info_sym'])
base = (s0, struct.unpack('<i', tsec.data()[roff:roff + 4])[0])
ro = e.get_section(base[0]['st_shndx']); off = base[0]['st_value'] + base[1]
rrel = e.get_section_by_name('.rel' + ro.name)
ents = {}
for r in rrel.iter_relocations():
    if r['r_offset'] >= off:
        ents[(r['r_offset'] - off) // 4] = st.get_symbol(r['r_info_sym'])['st_value'] + struct.unpack('<i', ro.data()[r['r_offset']:r['r_offset'] + 4])[0]
n = int(sys.argv[5]) if len(sys.argv) > 5 else max(i for i in ents if i < 512) + 1
ours = [ents.get(i) for i in range(n)]
so_e = ELFFile(open(so, 'rb')); data = open(so, 'rb').read()
dis = subprocess.run([OD, '-d', '--no-show-raw-insn', f'--start-address={raddr}', f'--stop-address={raddr + 0x100}', so], capture_output=True, text=True).stdout
gb = None
for l in dis.split('\n'):
    m = re.search(r'^\s*([0-9a-f]+):\s+addl\s+\$0x([0-9a-f]+), %ebx', l)
    if m and gb is None:
        gb = int(m.group(1), 16) - 0 + 0
    m2 = re.search(r'movl\s+-0x([0-9a-f]+)\(%ebx,%e..,4\)', l)
    if m2: disp = -int(m2.group(1), 16); break
# get_pc_thunk returns the address of the instruction after the call; addl follows it
m = re.search(r'([0-9a-f]+):\s+calll\s+0x[0-9a-f]+ <[^>]*>\n\s*([0-9a-f]+):\s+addl\s+\$0x([0-9a-f]+), %ebx', dis)
gb = int(m.group(2), 16) + int(m.group(3), 16)
tab = gb + disp
ret = [(gb + struct.unpack('<i', data[tab + 4 * i:tab + 4 * i + 4])[0]) & 0xffffffff for i in range(n)]
def rank(v):
    u = sorted(set(x for x in v if x is not None)); return [u.index(x) if x is not None else None for x in v]
ro_, rr = rank(ours), rank(ret)
for i in range(n):
    print(f'{i:3} ours {ro_[i]!s:>4}  retail {rr[i]!s:>4}{"" if ro_[i] == rr[i] else "   *"}')
