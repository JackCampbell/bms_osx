#!/usr/bin/env python3
"""ConVar / ConCommand registrations, retail against our objects (cvdiff.py for modules the
datatables dump doesn't cover): name, default, flags, help, min/max and callback per name, read from
the arguments stored before each ConVar / ConCommand constructor call in both binaries.

usage: cvscan.py -m <togl|shaderapidx9|dbg|dx9> <obj dir> ... [--all]
Prints names retail registers and we don't, names only we register, and per-name field differences
(--all also prints the ones that agree). Retail strings come from GOT-relative operands, ours from
the objects' relocations, so both sides go through the same argument tracking.
"""
import sys, os, re, glob, struct, argparse
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
import capstone
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rdis import Mod, LIB

CS = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
CS.detail = True

# argument slot (esp offset) -> field, per constructor overload
FIELDS = {
    'ConVar': {4: 'name', 8: 'default', 12: 'flags', 16: 'help', 20: 'bmin', 24: 'min', 28: 'bmax',
               32: 'max'},
    'ConCommand': {4: 'name', 8: 'callback', 12: 'help', 16: 'flags', 20: 'completion'},
}
COUNT = {'_ZN6ConVarC1EPKcS1_i': 3, '_ZN6ConVarC1EPKcS1_iS1_': 4, '_ZN6ConVarC1EPKcS1_iS1_bfbf': 8,
         '_ZN6ConVarC1EPKcS1_iS1_PFvP7IConVarS1_fE': 4, '_ZN6ConVarC1EPKcS1_iS1_bfbfPFvP7IConVarS1_fE': 8,
         '_ZN6ConVarC1EPKcS1_iS1_bfbfbfbfPFvP7IConVarS1_fE': 8}


def kind(sym):
    if not sym:
        return None
    s = sym.replace('C2E', 'C1E')
    if s.startswith('_ZN6ConVarC1E'):
        return 'ConVar', COUNT.get(s, 8), s.endswith('fE')
    if s.startswith('_ZN10ConCommandC1E'):
        return 'ConCommand', 5, False
    return None


def scan(code, base, resolve_mem, resolve_call, out):
    """Track register / outgoing-slot contents through simple moves and record constructor calls."""
    reg, slot, frame = {}, {}, {}
    for i in CS.disasm(code, base):
        ops = i.op_str
        mf = re.match(r'dword ptr \[ebp - (0x[0-9a-f]+|\d+)\], (\w+)$', ops)
        if i.mnemonic in ('mov', 'movss') and mf:
            frame[mf.group(1)] = reg.get(mf.group(2))
            continue
        mf = re.match(r'(\w+), dword ptr \[ebp - (0x[0-9a-f]+|\d+)\]$', ops)
        if i.mnemonic in ('mov', 'movss') and mf:
            reg[mf.group(1)] = frame.get(mf.group(2))
            continue
        m = re.match(r'(\w+), (dword ptr )?\[(\w+)(?: ([+-]) (0x[0-9a-f]+|\d+))?\]$', ops)
        if i.mnemonic == 'lea' and m and m.group(3) != 'esp' and m.group(3) != 'ebp':
            reg[m.group(1)] = resolve_mem(i, m, lea=True)
            continue
        if i.mnemonic in ('mov', 'movss') and m and m.group(3) not in ('esp', 'ebp'):
            reg[m.group(1)] = resolve_mem(i, m, lea=False, size=4)
            continue
        m5 = re.match(r'(xmm\d), (xmm\d)$', ops)
        if i.mnemonic in ('xorps', 'pxor') and m5 and m5.group(1) == m5.group(2):
            reg[m5.group(1)] = ('imm', 0)
            continue
        m2 = re.match(r'(\w+), (0x[0-9a-f]+|\d+)$', ops)
        if i.mnemonic == 'mov' and m2:
            reg[m2.group(1)] = ('imm', int(m2.group(2), 0))
            continue
        m3 = re.match(r'(?:dword|byte) ptr \[esp(?: \+ (0x[0-9a-f]+|\d+))?\], (\w+)$', ops)
        if i.mnemonic in ('mov', 'movss', 'movd') and m3:
            off = int(m3.group(1) or '0', 0)
            v = m3.group(2)
            if re.match(r'(0x[0-9a-f]+|\d+)$', v):
                slot[off] = ('imm', int(v, 0))
            else:
                slot[off] = reg.get(v, ('reg', v))
            continue
        m4 = re.match(r'(\w+), (\w+)$', ops)
        if i.mnemonic == 'mov' and m4 and m4.group(2) in reg:
            reg[m4.group(1)] = reg[m4.group(2)]
            continue
        if i.mnemonic == 'xor' and m4 and m4.group(1) == m4.group(2):
            reg[m4.group(1)] = ('imm', 0)
            continue
        if i.mnemonic == 'call':
            k = kind(resolve_call(i))
            if k:
                cls, n, cb = k
                rec = {'kind': cls}
                for off, f in FIELDS[cls].items():
                    if off // 4 <= n:
                        rec[f] = slot.get(off)
                if cls == 'ConVar' and cb:
                    rec['callback'] = slot.get(4 + 4 * n)
                out.append(rec)
            slot = {}
            for r in ('eax', 'ecx', 'edx'):
                reg.pop(r, None)


def norm(rec):
    """Field values as comparable text."""
    o = {}
    for f, v in rec.items():
        if f == 'kind' or v is None:
            o[f] = v
            continue
        t, x = v
        if f in ('min', 'max') and t in ('imm', 'mem4'):
            x = round(struct.unpack('<f', struct.pack('<I', x & 0xffffffff))[0], 6)
            o[f] = x
        elif f in ('bmin', 'bmax') and t == 'imm':
            o[f] = x & 0xff
        elif f == 'flags' and t == 'imm':
            o[f] = hex(x)
        elif t == 'str':
            o[f] = x
        elif t == 'sym':
            o[f] = 'sym:' + x
        elif t == 'imm':
            o[f] = x
        else:
            o[f] = f'?{t}'
    return o


def retail(lib):
    M = Mod(lib)
    out = []
    text = M.elf.get_section_by_name('.text')

    def rmem(i, m, lea, size=4):
        if m.group(3) != 'ebx':
            return None
        d = int(m.group(5) or '0', 0) * (1 if m.group(4) != '-' else -1)
        t = (M.got + d) & 0xffffffff
        if lea:
            b = M.read(t, 1024)
            if t not in M.names and b'\0' in b and all(32 <= c < 127 or c in (9, 10) for c in b[:b.index(b'\0')]):
                return ('str', b[:b.index(b'\0')].decode())
            if t in M.names:
                return ('sym', M.names[t])
            return ('addr', t)
        b = M.read(t, 4)
        return ('mem4', struct.unpack('<I', b)[0]) if len(b) == 4 else None

    def rcall(i):
        if not i.op_str.startswith('0x'):
            return None
        t = int(i.op_str, 16)
        return M.names.get(t) or M.plt.get(t & ~15)

    for ad, size in sorted(M.fde.items()):
        if text['sh_addr'] <= ad < text['sh_addr'] + text['sh_size']:
            scan(M.read(ad, size), ad, rmem, rcall, out)
    return out


def ours(dirs):
    out = []
    for d in dirs:
        for f in sorted(glob.glob(os.path.join(d, '*.o'))):
            e = ELFFile(open(f, 'rb'))
            st = e.get_section_by_name('.symtab')
            for sec in e.iter_sections():
                if not (sec['sh_flags'] & 4) or sec['sh_type'] != 'SHT_PROGBITS':
                    continue
                rel = e.get_section_by_name('.rel' + sec.name)
                R = {}
                if rel:
                    for r in rel.iter_relocations():
                        R[r['r_offset']] = st.get_symbol(r['r_info_sym'])
                data = sec.data()

                def target(sym, add):
                    if sym['st_info']['type'] in ('STT_SECTION', 'STT_NOTYPE') and sym['st_shndx'] != 'SHN_UNDEF':
                        s2 = e.get_section(sym['st_shndx'])
                        add += sym['st_value']
                        b = s2.data()[add:]
                        if s2.name.startswith('.rodata') and b'\0' in b:
                            return ('str', b[:b.index(b'\0')].decode('latin-1')), s2, add
                        return ('addr', (s2.name, add)), s2, add
                    if sym['st_shndx'] != 'SHN_UNDEF' and sym['st_info']['type'] == 'STT_OBJECT':
                        return ('sym', sym.name), e.get_section(sym['st_shndx']), sym['st_value'] + add
                    return ('sym', sym.name), None, add

                def rmem(i, m, lea, size=4):
                    # displacement is the last 4 bytes of the instruction for these forms
                    off = i.address + i.size - 4
                    if off not in R:
                        return None
                    add = struct.unpack('<i', data[off:off + 4])[0]
                    v, s2, a2 = target(R[off], add)
                    if lea:
                        return v
                    if s2 is not None and s2['sh_type'] == 'SHT_PROGBITS':
                        return ('mem4', struct.unpack('<I', s2.data()[a2:a2 + 4])[0])
                    return None

                def rcall(i):
                    s = R.get(i.address + 1)
                    return s.name if s is not None else None

                scan(data, 0, rmem, rcall, out)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('-m', required=True, choices=LIB)
    ap.add_argument('objdirs', nargs='+')
    ap.add_argument('--all', action='store_true')
    a = ap.parse_args()
    R = {}
    for r in map(norm, retail(LIB[a.m])):
        R.setdefault(r.get('name'), []).append(r)
    O = {}
    for r in map(norm, ours(a.objdirs)):
        O.setdefault(r.get('name'), []).append(r)
    print(f'# retail {sum(map(len, R.values()))} registrations, ours {sum(map(len, O.values()))}')
    for n in sorted(set(R) | set(O), key=str):
        if n not in O:
            print(f'retail only: {R[n]}')
        elif n not in R:
            print(f'ours only:   {O[n]}')
        else:
            r, o = R[n][0], O[n][0]
            diff = [f'{f}: {o.get(f)!r} -> {r.get(f)!r}' for f in sorted(set(r) | set(o))
                    if f != 'callback' and r.get(f) != o.get(f)]
            if diff or a.all:
                print(f'{n}: ' + ('; '.join(diff) if diff else 'same'))


if __name__ == '__main__':
    main()
