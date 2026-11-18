#!/usr/bin/env python3
"""Disassemble retail functions by (demangled or mangled) name regex.

usage: rdis.py <retail.so> <regex> [max_funcs]
Relative call/jump targets are annotated with the retail symbol they land in.
"""
import sys, re, bisect, subprocess
import capstone
sys.path.insert(0, __import__('os').path.join(__import__('os').path.dirname(__file__), '..', 'linux'))
from fnmatch_named import load_retail, retail_bytes


def demangle(names):
    out = subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'], input='\n'.join(names),
                         capture_output=True, text=True).stdout.split('\n')
    return dict(zip(names, out))


def main():
    R = load_retail(sys.argv[1])
    pat = re.compile(sys.argv[2])
    lim = int(sys.argv[3]) if len(sys.argv) > 3 else 5
    names = list(R['names'])
    dm = demangle(names)
    starts = sorted((a, s, n) for n in names for a, s in R['names'][n])
    keys = [a for a, _, _ in starts]

    def where(t):
        i = bisect.bisect_right(keys, t) - 1
        if i >= 0 and starts[i][0] <= t < starts[i][0] + starts[i][1]:
            a, _, n = starts[i]
            return dm.get(n, n) + (f"+{t - a:#x}" if t != a else '')
        return None

    from elftools.elf.elffile import ELFFile
    with open(sys.argv[1], 'rb') as f:
        e = ELFFile(f)
        got = e.get_section_by_name('.got.plt')['sh_addr']
        ro = e.get_section_by_name('.rodata')
        ro_addr, ro_data = ro['sh_addr'], ro.data()

    def gotoff(ins):
        m = re.search(r'\[ebx ([+-]) (0x[0-9a-f]+|\d+)\]', ins.op_str)
        if not m:
            return ''
        a = got + (1 if m.group(1) == '+' else -1) * int(m.group(2), 0)
        if ro_addr <= a < ro_addr + len(ro_data):
            s = ro_data[a - ro_addr:a - ro_addr + 80].split(b'\0')[0]
            if s and all(32 <= c < 127 for c in s):
                return f'   ; "{s.decode()}"'
        w = where(a)
        return f'   ; {w}' if w else ''

    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    shown = 0
    for n in names:
        d = dm.get(n, n)
        if not (pat.search(d) or pat.search(n)):
            continue
        for addr, size in R['names'][n]:
            print(f"== {d}  [{n}] @{addr:#x} size {size}")
            for ins in cs.disasm(retail_bytes(R, addr, size), addr):
                note = ''
                if ins.mnemonic.startswith(('call', 'j')) and ins.op_str.startswith('0x'):
                    w = where(int(ins.op_str, 16))
                    if w and not w.startswith(d):
                        note = f"   ; {w}"
                elif 'ebx' in ins.op_str:
                    note = gotoff(ins)
                print(f"  {ins.address:8x}  {ins.mnemonic:6} {ins.op_str}{note}")
            shown += 1
        if shown >= lim:
            break


if __name__ == '__main__':
    main()
