#!/usr/bin/env python3
"""Layout order of a switch's case targets, ours vs retail (first jump table in the function).

usage: sworder.py OBJ SYMBOL
Prints each case value with its target offset from the function start, ours and retail, and the
rank of each case in address order, so case bodies laid out in a different order stand out.
"""
import os, re, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'linux'))
import capstone  # noqa: E402
from elftools.elf.elffile import ELFFile  # noqa: E402
from elftools.elf.relocation import RelocationSection  # noqa: E402

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def dispatch(code, base):
    """Return (bias, count, table_disp, ebx_add) from the function's switch prologue."""
    bias = count = disp = ebx_add = None
    for ins in MD.disasm(code[:200], base):
        m = re.match(r'ebx, (0x[0-9a-f]+)$', ins.op_str)
        if ins.mnemonic == 'add' and m and ebx_add is None:
            ebx_add = (ins.address + ins.size, int(m.group(1), 16))
        m = re.match(r'eax, (0x[0-9a-f]+)$', ins.op_str)
        if ins.mnemonic == 'sub' and m:
            bias = int(m.group(1), 16)
        if ins.mnemonic == 'cmp' and m:
            count = int(m.group(1), 16) + 1
        m = re.search(r'\[ebx \+ eax\*4 ([+-]) (0x[0-9a-f]+)\]', ins.op_str)
        if m:
            disp = int(m.group(2), 16) * (1 if m.group(1) == '+' else -1)
            return bias or 0, count, disp, ebx_add, ins.address
    raise SystemExit('no jump table found')


def retail(sym):
    f = ELFFile(open(RETAIL, 'rb'))
    s = [x for x in f.get_section_by_name('.symtab').iter_symbols() if x.name == sym][0]
    a, n = s['st_value'], s['st_size']
    text = f.get_section_by_name('.text')
    off = a - text['sh_addr'] + text['sh_offset']
    fh = open(RETAIL, 'rb'); fh.seek(off); code = fh.read(n)
    bias, count, disp, (ret, add), _ = dispatch(code, a)
    for ins in MD.disasm(code[:64], a):
        if ins.mnemonic == 'call':
            got = ins.address + ins.size + add
            break
    tab = got + disp
    ro = [s for s in f.iter_sections() if s['sh_addr'] <= tab < s['sh_addr'] + s['sh_size']][0]
    fh.seek(tab - ro['sh_addr'] + ro['sh_offset'])
    ents = struct.unpack('<%di' % count, fh.read(4 * count))
    return bias, {bias + i: (got + e) - a for i, e in enumerate(ents)}


def ours(obj, sym):
    f = ELFFile(open(obj, 'rb'))
    st = f.get_section_by_name('.symtab')
    s = [x for x in st.iter_symbols() if x.name == sym][0]
    secidx = s['st_shndx']
    sec = f.get_section(secidx)
    a, n = s['st_value'], s['st_size']
    code = sec.data()[a:a + n]
    bias, count, disp, _, at = dispatch(code, a)
    # the table displacement is relocated against a .rodata section symbol
    ro = None
    for rs in f.iter_sections():
        if isinstance(rs, RelocationSection) and rs['sh_info'] == secidx:
            for r in rs.iter_relocations():
                if at <= r['r_offset'] < at + 8:
                    roidx = st.get_symbol(r['r_info_sym'])['st_shndx']
                    ro = f.get_section(roidx)
    data = ro.data()
    rel = {}
    for rs in f.iter_sections():
        if isinstance(rs, RelocationSection) and rs['sh_info'] == roidx:
            for r in rs.iter_relocations():
                rel[r['r_offset']] = st.get_symbol(r['r_info_sym'])
    res = {}
    for i in range(count):
        o = disp + 4 * i
        addend = struct.unpack_from('<i', data, o)[0]
        tgt = rel[o]['st_value'] + addend
        res[bias + i] = tgt - a
    return bias, res


def main():
    obj, sym = sys.argv[1], sys.argv[2]
    _, r = retail(sym)
    _, o = ours(obj, sym)
    def ranks(d):
        u = sorted(set(d.values()))
        return {k: u.index(v) for k, v in d.items()}
    rr, ro = ranks(r), ranks(o)
    dflt_r = max(r.values(), key=list(r.values()).count)
    for k in sorted(r):
        mark = '' if rr[k] == ro.get(k) else '  <-'
        tag = ' (default)' if r[k] == dflt_r else ''
        print('%4d 0x%02x  ours %6s r%-3s  retail %6s r%-3s%s%s' % (k, k, hex(o.get(k, -1)), ro.get(k), hex(r[k]), rr[k], tag, mark))


if __name__ == '__main__':
    main()
