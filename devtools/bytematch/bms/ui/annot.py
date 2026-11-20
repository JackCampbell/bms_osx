#!/usr/bin/env python3
"""Annotated disassembly of a stripped retail i386 .so: resolves %ebx (GOT)-relative operands to
string literals, float constants, GOT symbols and vtables, and call targets to map names.

usage: annot.py <module> <start> [<end>|+size] [--so PATH]
       annot.py <module> --func NAME_REGEX      (all map entries matching, by demangled name)

<module> is the symbol-port name (inputsystem, GameUI2, ...). Names come from
<module>.lnx.csv (demangled) and vtables from the layouts lane's retail/<module>.json.
"""
import sys, os, re, csv, json, struct, argparse, subprocess, bisect
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import r3names

MAPS = os.environ.get('MAPS', '/Volumes/Storage/sco/bms-survey/symbols/out/26713286')
BIN = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin'
LAYOUTS = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail'
OBJDUMP = '/opt/homebrew/opt/llvm/bin/llvm-objdump'


class Image:
    def __init__(self, path, module):
        self.path = path
        self.f = open(path, 'rb')
        self.elf = ELFFile(self.f)
        self.secs = [(s['sh_addr'], s['sh_addr'] + s['sh_size'], s.name, s) for s in self.elf.iter_sections()
                     if s['sh_addr']]
        self.got = self.elf.get_section_by_name('.got.plt')['sh_addr']
        self.relocs = {}
        for s in self.elf.iter_sections():
            if isinstance(s, RelocationSection):
                symtab = self.elf.get_section(s['sh_link'])
                for r in s.iter_relocations():
                    name = None
                    if r['r_info_sym']:
                        name = symtab.get_symbol(r['r_info_sym']).name
                    self.relocs[r['r_offset']] = name
        self.names = {}
        self.starts = []
        p = os.path.join(MAPS, module + '.lnx.csv')
        if os.path.exists(p):
            for r in csv.DictReader(open(p)):
                a = int(r['address'], 16)
                self.names[a] = (r['demangled'] or r['hint_name'] or '', int(r['size'] or 0),
                                 r['confidence'])
        self.names.update(r3names.load(module))
        for s in self.elf.get_section_by_name('.dynsym').iter_symbols():
            if s['st_value'] and s['st_info']['type'] == 'STT_FUNC':
                self.names.setdefault(s['st_value'], (s.name, s['st_size'], 'dynsym'))
        plt = self.elf.get_section_by_name('.plt')
        relplt = self.elf.get_section_by_name('.rel.plt')
        if plt and relplt:
            symtab = self.elf.get_section(relplt['sh_link'])
            for i, r in enumerate(relplt.iter_relocations()):
                name = symtab.get_symbol(r['r_info_sym']).name
                self.names.setdefault(plt['sh_addr'] + 16 * (i + 1), (name + '@plt', 16, 'plt'))
        self.starts = sorted(self.names)
        self.vtables = {}
        p = os.path.join(LAYOUTS, module + '.json')
        if os.path.exists(p):
            for cls, v in json.load(open(p))['classes'].items():
                if v.get('vtable'):
                    va = int(v['vtable'], 16)
                    self.vtables[va] = cls
                    off = va + 8
                    for t in v['tables']:
                        self.vtables[off] = f'vtable {cls}' + (f' (+{t["offset_to_top"]})' if t['offset_to_top'] else '')
                        off += 4 * (len(t['addrs']) + 2)
                if v.get('typeinfo'):
                    self.vtables[int(v['typeinfo'], 16)] = f'typeinfo {cls}'

    def sec(self, va):
        for a, b, n, s in self.secs:
            if a <= va < b:
                return n, s
        return None, None

    def read(self, va, n):
        name, s = self.sec(va)
        if not s or s['sh_type'] == 'SHT_NOBITS':
            return None
        self.f.seek(s['sh_offset'] + va - s['sh_addr'])
        return self.f.read(n)

    def cstr(self, va):
        b = self.read(va, 256)
        if not b:
            return None
        e = b.find(b'\0')
        if e < 0:
            e = len(b)
        s = b[:e]
        if len(s) == 0 or any(c < 9 or (13 < c < 32) or c > 126 for c in s):
            return None
        return s.decode()

    def label(self, va):
        if va in self.vtables:
            return self.vtables[va]
        if va in self.names:
            return self.names[va][0] or f'sub_{va:x}'
        name, _ = self.sec(va)
        if name == '.rodata':
            s = self.cstr(va)
            if s is not None:
                return json.dumps(s)
        i = bisect.bisect_right(self.starts, va) - 1
        if i >= 0 and name == '.text':
            a = self.starts[i]
            return f'{self.names[a][0] or "sub_%x" % a}+{va - a:#x}'
        return f'{name}:{va:#x}'

    def func_name(self, a):
        n = self.names.get(a)
        return (n[0] or f'sub_{a:x}') if n else f'sub_{a:x}'


def annotate(img, start, end):
    out = subprocess.run([OBJDUMP, '-d', '--no-show-raw-insn', f'--start-address={start}',
                          f'--stop-address={end}', img.path], capture_output=True, text=True).stdout
    lines = []
    for ln in out.split('\n')[6:]:
        m = re.match(r'\s*([0-9a-f]+):\s*(.*)', ln)
        if not m:
            continue
        va = int(m.group(1), 16)
        ins = re.sub(r'\s+', ' ', m.group(2)).strip()
        ins = re.sub(r' <[^>]*\+0x[0-9a-f]+>', '', ins)
        if va in img.names:
            n, sz, conf = img.names[va]
            lines.append(f'\n=== {va:#x} {n or "sub_%x" % va} size={sz} conf={conf}')
        notes = []
        for mm in re.finditer(r'(-?0x[0-9a-f]+)\(%ebx\)', ins):
            t = img.got + int(mm.group(1), 16)
            if ins.startswith('leal'):
                notes.append(img.label(t))
            else:
                sec, _ = img.sec(t)
                if sec in ('.got', '.got.plt'):
                    r = img.relocs.get(t, '?')
                    if r is None:
                        v = img.read(t, 4)
                        r = img.label(struct.unpack('<I', v)[0]) if v else '?'
                    notes.append(f'GOT[{r}]')
                elif sec == '.rodata':
                    b = img.read(t, 8)
                    if ins.startswith(('fldl', 'movsd', 'fmull', 'faddl', 'fsubl', 'fdivl', 'fcompl', 'fcoml',
                                       'fsubrl', 'fdivrl', 'mulsd', 'addsd', 'subsd', 'divsd', 'ucomisd',
                                       'comisd')):
                        notes.append(f'{struct.unpack("<d", b)[0]!r}')
                    else:
                        notes.append(f'{struct.unpack("<f", b[:4])[0]!r} / {struct.unpack("<I", b[:4])[0]:#x}')
                else:
                    notes.append(img.label(t))
        mc = re.match(r'call[l]? (0x[0-9a-f]+)', ins)
        if mc:
            t = int(mc.group(1), 16)
            ins = ins.split(' <')[0]
            notes.append(img.func_name(t) if t in img.names else img.label(t))
        mj = re.match(r'(j\w+) (0x[0-9a-f]+)', ins)
        if mj:
            t = int(mj.group(2), 16)
            if t in img.names and not (start <= t < end and t not in img.names):
                notes.append(img.func_name(t))
        mv = re.search(r'call[l]? \*(0x[0-9a-f]+)\(%e\w\w\)', ins)
        if mv:
            notes.append(f'slot {int(mv.group(1), 16) // 4}')
        elif re.search(r'call[l]? \*\(%e\w\w\)', ins):
            notes.append('slot 0')
        lines.append(f'{va:6x}: {ins}' + (f'   ; {" | ".join(notes)}' if notes else ''))
    return '\n'.join(lines)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('module')
    ap.add_argument('start', nargs='?')
    ap.add_argument('end', nargs='?')
    ap.add_argument('--so')
    ap.add_argument('--func')
    a = ap.parse_args()
    so = a.so or os.path.join(BIN, a.module + '.so')
    img = Image(so, a.module)
    if a.func:
        pat = re.compile(a.func)
        for va in img.starts:
            n, sz, _ = img.names[va]
            if pat.search(n) and sz:
                print(annotate(img, va, va + sz))
        return
    s = int(a.start, 0)
    if a.end is None:
        e = s + (img.names.get(s, (0, 0x100))[1] or 0x100)
    elif a.end.startswith('+'):
        e = s + int(a.end[1:], 0)
    else:
        e = int(a.end, 0)
    print(annotate(img, s, e))


if __name__ == '__main__':
    main()
