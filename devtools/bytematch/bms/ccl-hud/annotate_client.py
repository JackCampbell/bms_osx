#!/usr/bin/env python3
"""Make headless-Ghidra output of client.so readable: &UNK_/DAT_ addresses become string literals,
ConVar/table names or float values; func_0x... become client map names (with confidence);
vtable calls through the function's own `this` get the slot name (RTTI tables, layouts lane).
Ghidra maps the image at +0x10000.

usage: annotate_client.py in.c > out.c
"""
import json, re, struct, subprocess, sys

from elftools.elf.elffile import ELFFile

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so'
MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map.r3e'
RTTI = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail/client.json'
DT = __file__.rsplit('/', 2)[0] + '/datatables/json/client.json'
BASE = 0x10000


def demangle(xs):
    p = subprocess.run(['c++filt'], input='\n'.join(xs), capture_output=True, text=True)
    return p.stdout.split('\n')[:len(xs)]


def main():
    e = ELFFile(open(RETAIL, 'rb'))
    secs = [(s.name, s['sh_addr'], s.data()) for s in e.iter_sections() if s['sh_addr'] and s['sh_type'] != 'SHT_NOBITS']
    plt = {}
    relplt = e.get_section_by_name('.rel.plt')
    pltsec = e.get_section_by_name('.plt')
    if relplt and pltsec:
        ds = e.get_section(relplt['sh_link'])
        for i, r in enumerate(relplt.iter_relocations()):
            plt[pltsec['sh_addr'] + 16 * (i + 1)] = ds.get_symbol(r['r_info_sym']).name + '@plt'
    raw, conf = {}, {}
    for line in open(MAP):
        if line.startswith('#') or not line.strip():
            continue
        f = line.rstrip('\n').split('\t')
        raw[int(f[0], 16)] = f[1]
        conf[int(f[0], 16)] = float(f[3]) if len(f) > 3 and f[3] else 1.0
    ks = list(raw)
    dem = dict(zip(ks, demangle([raw[k] for k in ks])))
    data = {}
    dt = json.load(open(DT))
    for c in dt['convars']:
        data[int(c['addr'], 16)] = c['name']
    for t in dt['recvtables']:
        data[int(t['addr'], 16)] = t['name'] + '::g_RecvTable'
    for t in dt['datamaps']:
        data[int(t['addr'], 16)] = t['cls'] + '::m_DataMap'
    rtti = json.load(open(RTTI))['classes']
    owner = {}
    slots = {}
    for cls, c in rtti.items():
        if not c['tables']:
            continue
        L = []
        for a in c['tables'][0]['addrs']:
            a = int(a, 16) if a.startswith('0x') else -1
            nm = dem.get(a, '')
            L.append(nm.split('(')[0].split('::')[-1] if nm else 'sub_%x' % a)
        slots[cls] = L
        for ti, t in enumerate(c['tables']):
            for a in t['addrs']:
                if a.startswith('0x'):
                    owner.setdefault(int(a, 16), []).append(cls)

    def lookup(a):
        for name, base, d in secs:
            if base <= a < base + len(d):
                return name, d[a - base:a - base + 256]
        return None, None

    def fname(a):
        if a in plt:
            return plt[a]
        if a in dem:
            return '%s/*%.2f*/' % (dem[a].split('(')[0], conf[a]) if conf[a] < 0.9 else dem[a].split('(')[0]
        if a in owner:
            return 'sub_%x/*%s*/' % (a, owner[a][0])
        return None

    def rep_addr(m):
        a = int(m.group(2), 16) - BASE
        if a in data:
            return m.group(1) + data[a]
        name, rw = lookup(a)
        if name == '.rodata':
            s = rw.split(b'\0')[0]
            if len(s) >= 1 and all(32 <= c < 127 or c in (9, 10) for c in s):
                return m.group(1) + '"' + s.decode().replace('\n', '\\n').replace('\t', '\\t') + '"'
            f = struct.unpack_from('<f', rw)[0]
            return '%s%s/*%g*/' % (m.group(1), m.group(0)[len(m.group(1)):], f)
        n = fname(a)
        return m.group(1) + n if n else m.group(0)

    def rep_func(m):
        a = int(m.group(1), 16) - BASE
        return fname(a) or m.group(0)

    def rep_bare(m):
        a = int(m.group(1), 16) - BASE
        if a in data:
            return m.group(0) + '/*&' + data[a] + '*/'
        n = fname(a)
        return m.group(0) + '/*&' + n + '*/' if n else m.group(0)

    def rep_imm(m):
        v = int(m.group(1), 16)
        f = struct.unpack('<f', struct.pack('<I', v))[0]
        if 0x30000000 <= v <= 0x4f000000 or 0xb0000000 <= v <= 0xcf000000:
            return '%s/*%g*/' % (m.group(0), f)
        return m.group(0)

    cls = None
    for line in open(sys.argv[1]):
        m = re.match(r'// ==== 0x([0-9a-f]+) ', line)
        if m:
            a = int(m.group(1), 16)
            cls = None
            if a in owner:
                cls = owner[a][0]
            elif '::' in dem.get(a, ''):
                cls = dem[a].split('(')[0].rsplit('::', 1)[0]
            line = '// ==== 0x%x %s [%s] owners=%s\n' % (a, dem.get(a, '?'), '%.2f' % conf[a] if a in conf else '-',
                                                       ','.join(owner.get(a, [])[:4]))
        if cls in slots:
            L = slots[cls]

            def rep_v(mm):
                off = int(mm.group(2), 0)
                nm = L[off // 4] if off % 4 == 0 and off // 4 < len(L) else None
                return mm.group(0) + ('/*%s*/' % nm if nm else '')
            line = re.sub(r'\*(param_1|this) \+ (0x[0-9a-f]+|\d+)\)', rep_v, line)
        line = re.sub(r'(&?)(?:UNK|DAT|PTR|s_[^_]*|u_[^_]*)_([0-9a-f]{8})', rep_addr, line)
        line = re.sub(r'func_0x([0-9a-f]{8})', rep_func, line)
        line = re.sub(r'FUN_([0-9a-f]{8})', rep_func, line)
        line = re.sub(r'(?<![\w/])0x([0-9a-f]{8})(?![0-9a-f])', rep_imm, line)
        line = re.sub(r'(?<![\w/&])0x([0-9a-f]{6})(?![0-9a-f])', rep_bare, line)
        sys.stdout.write(line)


if __name__ == '__main__':
    main()
