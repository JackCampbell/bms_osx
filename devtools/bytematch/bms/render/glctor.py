#!/usr/bin/env python3
"""Per-entry view of COpenGLEntryPoints' constructor, ours vs retail: for every GL entry point the
member offset it is stored to, the m_bHave_* flag offset it is looked up with, bRequired, and
whether VoidFnPtrLookup_GlMgr was inlined (I) or called (C). Differences in the flag or the
required argument change GCC's per-call-site inlining decisions.

usage: glctor.py togl/obj_r/glentrypoints.o
"""
import sys, os, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rdis import Mod
RB = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'linux')
sys.path.insert(0, RB)
from fnmatch_named import obj_functions
import capstone

SYM = '_ZN18COpenGLEntryPointsC2Ev'


def entries(code, base=0):
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    ins = list(cs.disasm(code, base))
    out, regs, cur, req8, seen_fprintf = [], {}, None, None, False
    for k, i in enumerate(ins):
        m = re.match(r'dword ptr \[esp \+ 8\], (\d+)$', i.op_str)
        if i.mnemonic == 'mov' and m:
            req8 = int(m.group(1))
        if i.mnemonic == 'call' and not i.op_str.startswith('dword ptr [ebx'):
            seen_fprintf = True
        m = re.match(r'(e\w\w), \[esi \+ (0x[0-9a-f]+|\d+)\]$', i.op_str)
        if i.mnemonic == 'lea' and m:
            regs[m.group(1)] = int(m.group(2), 0)
        m = re.match(r'byte ptr \[esi \+ (0x[0-9a-f]+|\d+)\], 0$', i.op_str)
        if i.mnemonic == 'cmp' and m:
            cur = dict(kind='I', flag=int(m.group(1), 0), req=None, ins=k)
        if i.mnemonic == 'mov' and i.op_str.startswith('dword ptr [esp + 4], e') and cur is None:
            cur = dict(kind='C', flag=regs.get(i.op_str.split(', ')[1]), req=req8)
        m = re.match(r'dword ptr \[esi \+ (0x[0-9a-f]+|\d+)\], e\w\w$', i.op_str)
        if i.mnemonic == 'mov' and m and cur is not None:
            cur['store'] = int(m.group(1), 0)
            if cur['kind'] == 'I':
                # inlined: required lookups keep the "Could not find required" branch (je on okay)
                cur['req'] = req8
            out.append(cur)
            cur = None
    return out


def main():
    M = Mod('libtogl')
    ad = next(a for a, n in M.names.items() if n in (SYM, SYM.replace('C2Ev', 'C1Ev')))
    r = entries(M.read(ad, M.sizes[ad]), ad)
    o = next(f for f in obj_functions(sys.argv[1]) if f['name'] == SYM)
    ours = entries(o['code'])
    rs = {e['store']: e for e in r}
    os_ = {e['store']: e for e in ours}
    print(f"retail {len(r)} entries ({sum(e['kind'] == 'I' for e in r)} inlined), "
          f"ours {len(ours)} ({sum(e['kind'] == 'I' for e in ours)} inlined)")
    for off in sorted(set(rs) | set(os_)):
        a, b = rs.get(off, {}), os_.get(off, {})
        diff = (a.get('flag'), a.get('req')) != (b.get('flag'), b.get('req'))
        print(f"{'*' if diff else ' '} {off:#06x} retail {a.get('kind', '-')} flag={a.get('flag')} req={a.get('req')}"
              f" | ours {b.get('kind', '-')} flag={b.get('flag')} req={b.get('req')}")


if __name__ == '__main__':
    main()
