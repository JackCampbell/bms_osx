#!/usr/bin/env python3
"""Diff the named references (call targets, GOT/GOTOFF symbols, strings) of one function, ours vs retail,
in order. Ours from the object's relocations, retail from rdis.py's annotations. Local labels (.LC*) are
resolved to their string contents when they are strings.
usage: refdiff.py <obj.o> <mangled-symbol> [rdis-output-file]"""
import difflib, os, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
obj, sym = sys.argv[1], sys.argv[2]
LLVM = '/opt/homebrew/opt/llvm/bin/'
dis = subprocess.run([LLVM + 'llvm-objdump', '-dr', '--no-show-raw-insn', f'--disassemble-symbols={sym}', obj],
                     capture_output=True, text=True).stdout
strs = {}
from elftools.elf.elffile import ELFFile
e = ELFFile(open(obj, 'rb'))
for s in e.get_section_by_name('.symtab').iter_symbols():
    if s.name.startswith('.LC') and s['st_shndx'] not in ('SHN_UNDEF', 'SHN_ABS'):
        sec = e.get_section(s['st_shndx'])
        if sec.name.startswith('.rodata.str'):
            d = sec.data()[s['st_value']:]
            strs[s.name] = "'" + d[:d.index(b'\0')].decode('latin-1') + "'"
ours = []
for m in re.finditer(r'R_386_(\w+)\s+(\S+)', dis):
    kind, name = m.groups()
    name = re.sub(r'[-+]0x[0-9a-f]+$', '', name)
    if name == '_GLOBAL_OFFSET_TABLE_' or name.startswith('__x86.get_pc_thunk'):
        continue
    ours.append(strs.get(name, name))
rf = sys.argv[3] if len(sys.argv) > 3 else None
rtext = open(rf).read() if rf else subprocess.run([sys.executable, os.path.join(HERE, 'rdis.py'), '--max', '5000', '^' + re.escape(sym) + '$'],
                                                    capture_output=True, text=True).stdout
ret = []
for l in rtext.splitlines():
    m = re.search(r";\s+(.*?)\s*$", l)
    if not m:
        continue
    r = m.group(1)
    if r.startswith('__x86.get_pc_thunk'):
        continue
    r = re.sub(r'@(plt|GOT)$', '', r)
    r = re.sub(r'\+0x[0-9a-f]+$', '', r)
    ret.append(r)
norm = lambda x: x.strip("'").replace('\\\\', '\\') if x.startswith("'") else x
sm = difflib.SequenceMatcher(a=[norm(x) for x in ours], b=[norm(x) for x in ret], autojunk=False)
for op, i1, i2, j1, j2 in sm.get_opcodes():
    if op == 'equal':
        continue
    for k in range(i1, i2):
        print(f"  - ours   {ours[k]}")
    for k in range(j1, j2):
        print(f"  + retail {ret[k]}")
    print('  --')
