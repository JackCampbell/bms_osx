#!/usr/bin/env python3
"""Print every call in a retail function with its stack arguments resolved where possible.

usage: calltrace.py <retail.so> <function regex>
Tracks string addresses (PIC GOT-relative lea), immediates, and values cached in registers or
[ebp-x] slots, so a static initializer's ConVar(...) calls read like source.
"""
import sys, os, re, struct, subprocess
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'linux'))
from fnmatch_named import load_retail, retail_bytes
from elftools.elf.elffile import ELFFile
import capstone


def main():
    R = load_retail(sys.argv[1])
    e = ELFFile(open(sys.argv[1], 'rb'))
    got = e.get_section_by_name('.got.plt')['sh_addr']
    secs = [(s['sh_addr'], s.data()) for s in e.iter_sections() if s['sh_addr'] and s['sh_type'] == 'SHT_PROGBITS']

    def read(a, n):
        for b, d in secs:
            if b <= a < b + len(d):
                return d[a - b:a - b + n]
        return None

    def cstr(a):
        d = read(a, 200)
        if not d:
            return None
        s = d.split(b'\0')[0]
        return s.decode('latin1') if s and all(32 <= c < 127 or c in (9, 10) for c in s) else None

    names = list(R['names'])
    dm = dict(zip(names, subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'], input='\n'.join(names),
                                        capture_output=True, text=True).stdout.split('\n')))
    byaddr = {}
    for n in names:
        for a, s in R['names'][n]:
            byaddr.setdefault(a, dm[n])
    pat = re.compile(sys.argv[2])
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    for n in names:
        if not (pat.search(dm[n]) or pat.search(n)):
            continue
        for addr, size in R['names'][n][:1]:
            print(f"== {dm[n]}")
            regs, slots, args = {}, {}, {}

            def val(x):
                x = x.strip()
                if x in regs:
                    return regs[x]
                m = re.match(r'dword ptr \[ebp - (0x[0-9a-f]+)\]', x)
                if m:
                    return slots.get(m.group(1))
                if re.match(r'^(0x[0-9a-f]+|\d+)$', x):
                    v = int(x, 0)
                    f = struct.unpack('<f', struct.pack('<I', v & 0xffffffff))[0]
                    if v > 0x1000000 and abs(f) < 1e7 and f == f:
                        return f"{v:#x}(={f:g}f)"
                    return v
                return None

            for ins in cs.disasm(retail_bytes(R, addr, size), addr):
                op, a = ins.mnemonic, ins.op_str
                if op == 'lea':
                    dst, src = [t.strip() for t in a.split(',', 1)]
                    m = re.match(r'\[ebx ([+-]) (0x[0-9a-f]+|\d+)\]', src)
                    if m:
                        t = got + (1 if m.group(1) == '+' else -1) * int(m.group(2), 0)
                        s = cstr(t)
                        regs[dst] = repr(s) if s is not None else (byaddr.get(t) or f"&{t:#x}")
                    else:
                        regs.pop(dst, None)
                    continue
                if op == 'mov' and ',' in a:
                    dst, src = [t.strip() for t in a.split(',', 1)]
                    v = val(src)
                    m = re.match(r'dword ptr \[esp(?: \+ (0x[0-9a-f]+|\d+))?\]', dst)
                    if m:
                        args[int(m.group(1) or '0', 0)] = v
                        continue
                    m = re.match(r'dword ptr \[ebp - (0x[0-9a-f]+)\]', dst)
                    if m:
                        slots[m.group(1)] = v
                        continue
                    if re.match(r'^e[a-d]x$|^e[sd]i$', dst):
                        regs[dst] = v
                    continue
                if op == 'call':
                    tgt = None
                    if a.startswith('0x'):
                        tgt = byaddr.get(int(a, 16), a)
                    else:
                        tgt = a
                    shown = ', '.join(f"{args.get(k)}" for k in sorted(args))
                    print(f"  {ins.address:x} {tgt}( {shown} )")
                    args = {}
                    regs.pop('eax', None)


if __name__ == '__main__':
    main()
