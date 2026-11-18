#!/usr/bin/env python3
"""Generate the BlackMesaUI class skeleton (one header per class) from the retail module's own
.symtab and the layouts lane's vtable extraction.

usage: bmui_skeleton.py <BlackMesaUI.so> <layouts BlackMesaUI.json> <outdir>

Per class: sizeof (from operator new sites), bases, every vtable slot resolved to its symbol,
then the remaining (non-virtual) member functions. Qt signals are recognised by their body
calling QMetaObject::activate (moc-generated); Q_OBJECT by qt_metacall. Return types are not in
Itanium names and are left as "/*ret*/". IProxyExternalUI's slot order comes from the
BlackMesaUIInstance secondary vtable (non-virtual thunks).
"""
import sys, os, re, json, subprocess, collections
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
import capstone


def demangle(names):
    p = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True)
    return p.stdout.split('\n')[:len(names)]


def main():
    so, lj, out = sys.argv[1:4]
    os.makedirs(out, exist_ok=True)
    e = ELFFile(open(so, 'rb'))
    text = e.get_section_by_name('.text')
    tdata, tbase = text.data(), text['sh_addr']
    funcs = {}
    for s in e.get_section_by_name('.symtab').iter_symbols():
        if s['st_info']['type'] == 'STT_FUNC' and s['st_size'] and s['st_shndx'] != 'SHN_UNDEF':
            funcs[s['st_value']] = (s.name, s['st_size'])
    # PLT slot -> imported symbol
    plt = e.get_section_by_name('.plt')
    relplt = e.get_section_by_name('.rel.plt')
    dsym = e.get_section_by_name('.dynsym')
    gotplt = {}
    for r in relplt.iter_relocations():
        gotplt[r['r_offset']] = dsym.get_symbol(r['r_info_sym']).name
    pltmap = {}
    pd, pb = plt.data(), plt['sh_addr']
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    gotplt_base = e.get_section_by_name('.got.plt')['sh_addr']
    for off in range(16, len(pd), 16):
        ins = next(cs.disasm(pd[off:off + 6], pb + off), None)
        if ins and ins.mnemonic == 'jmp' and '[ebx +' in ins.op_str:
            disp = int(ins.op_str.split('+')[1].strip(' ]'), 16)
            pltmap[pb + off] = gotplt.get(gotplt_base + disp)
    activate = {a for a, n in pltmap.items() if n and n.startswith('_ZN11QMetaObject8activate')}

    def calls(addr, size):
        o = addr - tbase
        return {i.operands[0].imm for i in cs.disasm(tdata[o:o + size], addr)
                if i.mnemonic == 'call' and i.op_str.startswith('0x')}
    cs.detail = True

    names = sorted(funcs.items())
    dem = dict(zip([a for a, _ in names], demangle([n for _, (n, _) in names])))
    layout = json.load(open(lj))['classes']
    byclass = collections.defaultdict(list)
    for a, (n, sz) in names:
        d = dem[a]
        head = d.split('(')[0]
        if '::' not in head or d.startswith(('non-virtual thunk', 'Q', 'std::', 'void std::', 'bool std::')):
            continue
        cls = head.rsplit('::', 1)[0]
        byclass[cls].append((a, d, sz))
    files = []
    for cls in sorted(set(byclass) | set(layout)):
        L = layout.get(cls, {})
        tables = L.get('tables', [])
        virt = set()
        lines = [f'// {cls}: skeleton generated from retail BlackMesaUI.so (build 26713286) by',
                 '// devtools/bytematch/bms/ui/bmui_skeleton.py. Return types are unknown (Itanium names omit them).',
                 f'// sizeof {L.get("size", "?")} (operator new), bases: '
                 + ', '.join(f'{b[0]} @{b[1]}' for b in L.get('bases', [])), '']
        qobj = any('qt_metacall' in d for _, d, _ in byclass.get(cls, []))
        bases = ', '.join('public ' + b[0] for b in L.get('bases', []))
        lines.append(f'class {cls}' + (f' : {bases}' if bases else ''))
        lines.append('{')
        if qobj:
            lines.append('\tQ_OBJECT')
        lines.append('public:')
        for ti, t in enumerate(tables):
            lines.append(f'\t// vtable {ti} (offset_to_top {t.get("offset_to_top")}), {len(t["addrs"])} slots')
            for i, x in enumerate(t['addrs']):
                if not x.startswith('0x'):
                    lines.append(f'\t//  [{i}] {x}')
                    continue
                a = int(x, 16)
                d = dem.get(a, f'sub_{a:x} (imported or unnamed)')
                virt.add(a)
                mine = d.split('(')[0].rsplit('::', 1)[0].replace('non-virtual thunk to ', '') == cls
                lines.append(f'\t//  [{i}] {d}' + ('' if mine else '   (inherited)'))
        sig, other = [], []
        for a, d, sz in byclass.get(cls, []):
            meth = d[len(cls) + 2:]
            if meth.startswith(('qt_', 'metaObject', 'staticMetaObject')):
                continue
            tag = ''
            if a in virt:
                tag = 'virtual '
            if any(c in activate for c in calls(a, sz)) and sz < 200:
                sig.append(f'\tvoid {meth};\t// {a:#x} {sz} B')
                continue
            other.append(f'\t{tag}/*ret*/ {meth};\t// {a:#x} {sz} B')
        if sig:
            lines.append('Q_SIGNALS:')
            lines += sig
            lines.append('public:')
        lines += other
        lines.append('};')
        fn = os.path.join(out, cls + '.h')
        open(fn, 'w').write('\n'.join(lines) + '\n')
        files.append(cls)
    # IProxyExternalUI from the thunk table
    inst = layout.get('BlackMesaUIInstance', {})
    sec = [t for t in inst.get('tables', []) if t.get('offset_to_top') == -8]
    if sec:
        lines = ['// IProxyExternalUI: slot order from BlackMesaUIInstance\'s secondary vtable (non-virtual thunks).',
                 '// The interface is exported to client.so (ProxyUIEngineClient / ProxyUIRootPanel side).', '',
                 'class IProxyExternalUI', '{', 'public:']
        for i, x in enumerate(sec[0]['addrs']):
            d = dem.get(int(x, 16), x) if x.startswith('0x') else x
            d = d.replace('non-virtual thunk to BlackMesaUIInstance::', '').replace('~BlackMesaUIInstance', '~IProxyExternalUI')
            lines.append(f'\tvirtual /*ret*/ {d} = 0;\t// [{i}]')
        lines.append('};')
        open(os.path.join(out, 'IProxyExternalUI.h'), 'w').write('\n'.join(lines) + '\n')
    print('\n'.join(files))


if __name__ == '__main__':
    main()
