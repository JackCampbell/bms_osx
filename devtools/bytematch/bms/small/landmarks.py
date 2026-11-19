#!/usr/bin/env python3
"""Block-layout landmarks of one function, ours (.o) and retail (.so) side by side: the sequence
of calls, string literals, GOT data and named globals in address order, each with its offset
from the function start. Shows where GCC placed blocks differently even when every instruction
differs in register choice. Float constants are left out on both sides.

usage: landmarks.py <ours.o> <retail.so> <mangled_name>
"""
import difflib
import re
import struct
import subprocess
import sys

from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
from elftools.elf.sections import SymbolTableSection

HERE = __file__.rsplit('/', 1)[0]
CXXFILT = '/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'


def demangle(names):
    names = list(names)
    out = subprocess.run([CXXFILT], input='\n'.join(names), capture_output=True, text=True).stdout
    return dict(zip(names, out.split('\n')))


def ours_marks(path, name):
    f = open(path, 'rb')
    e = ELFFile(f)
    symtab = e.get_section_by_name('.symtab')
    syms = list(symtab.iter_symbols())
    fn = next(s for s in syms if s.name == name)
    tsec = e.get_section(fn['st_shndx'])
    start, size = fn['st_value'], fn['st_size']
    data = tsec.data()
    bysec = {}
    for s in syms:
        if s['st_info']['type'] in ('STT_OBJECT', 'STT_FUNC', 'STT_NOTYPE') and s.name and \
                isinstance(s['st_shndx'], int):
            bysec.setdefault(s['st_shndx'], []).append(s)
    rel = next(r for r in e.iter_sections() if isinstance(r, RelocationSection)
               and r['sh_info'] == fn['st_shndx'])
    raw = []
    for r in rel.iter_relocations():
        off = r['r_offset']
        if not start <= off < start + size:
            continue
        rtype = r['r_info_type']
        if rtype == 10:  # R_386_GOTPC
            continue
        s = syms[r['r_info_sym']]
        addend = struct.unpack('<i', data[off:off + 4])[0]
        if rtype in (2, 4):  # PC32/PLT32
            addend += 4
        label = s.name
        if s['st_info']['type'] == 'STT_SECTION' or s.name.startswith('.L'):
            sec = e.get_section(s['st_shndx'])
            secname = sec.name
            target = s['st_value'] + addend
            if secname.startswith('.rodata.cst') or (s.name.startswith('.LC') and
                                                     not secname.startswith('.rodata.str')):
                continue
            if secname.startswith('.rodata.str'):
                label = 'str'
            elif secname.startswith('.text'):
                continue
            else:
                cand = [x for x in bysec.get(s['st_shndx'], []) if x['st_value'] <= target
                        < x['st_value'] + max(x['st_size'], 1)]
                label = cand[0].name if cand else secname
        raw.append((off - start, label))
    dm = demangle(set(x[1] for x in raw))
    return [(o, short(dm.get(l, l))) for o, l in raw]


def retail_marks(path, name):
    out = subprocess.run([sys.executable, HERE + '/rdis.py', path, '^' + re.escape(name) + '$'],
                         capture_output=True, text=True).stdout
    marks = []
    start = None
    for l in out.split('\n'):
        m = re.match(r'\s+([0-9a-f]+)\s+(\w+)\s+(.*?)(?:;\s*(.*))?$', l)
        if not m:
            continue
        addr = int(m.group(1), 16)
        if start is None:
            start = addr
        note = m.group(4)
        if not note or note.startswith('"" (or data)') or note.startswith('.rodata'):
            continue
        if note.startswith("'") or note.startswith('"'):
            note = 'str'
        note = note.replace('GOT->', '').replace('@plt', '')
        marks.append((addr - start, short(note)))
    return marks


def short(s):
    s = re.sub(r'\((?:[^()]|\([^()]*\))*\)', '', s).strip()
    s = re.sub(r'\s*(volatile|const)$', '', s)
    s = s.replace('CStudioRenderContext::R_StudioBuildMeshGroup', 'BMG')
    s = re.sub(r'[-+]0x[0-9a-f]+$|-\d+$', '', s.strip())
    return s[:60]


def main():
    ours, retail, name = sys.argv[1:4]
    a, b = ours_marks(ours, name), retail_marks(retail, name)
    sm = difflib.SequenceMatcher(a=[x[1] for x in a], b=[x[1] for x in b], autojunk=False)
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        n = max(i2 - i1, j2 - j1)
        for k in range(n):
            l = a[i1 + k] if i1 + k < i2 else None
            r = b[j1 + k] if j1 + k < j2 else None
            mark = ' ' if tag == 'equal' else '!'
            print('%s %6s %-45s %6s %s' % (mark, '%#x' % l[0] if l else '', l[1] if l else '',
                                           '%#x' % r[0] if r else '', r[1] if r else ''))


if __name__ == '__main__':
    main()
