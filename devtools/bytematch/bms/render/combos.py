#!/usr/bin/env python3
"""Shader combo tables from a retail shader DLL (CS:GO-style fxctmp9 headers).

Every generated .inc defines `static const ShaderComboSemantics_t <shader>_combos` = { name,
dynamic array, count, static array, count } over 12-byte { name, min, max } entries, and a static
ConstructMe object that registers it. In a PIC .so these land in .data.rel.ro with
R_386_RELATIVE pointers; this finds them all, plus the order each _GLOBAL__sub_I_* registers them.

usage: combos.py [--so stdshader_dx9.so] [--map <lnx.map>] [--json out.json]
"""
import sys, re, json, struct, argparse, collections
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
import capstone

BIN = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin'
MAPS = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286'
SHADER_RX = re.compile(r'^[A-Za-z0-9_]+_(vs|ps)[0-9]+[a-z]?(_togl)?$')


class Image:
    def __init__(self, path):
        self.f = open(path, 'rb')
        self.elf = ELFFile(self.f)
        self.secs = [s for s in self.elf.iter_sections() if s['sh_addr']]
        self.rel = set()
        for s in self.elf.iter_sections():
            if isinstance(s, RelocationSection):
                for r in s.iter_relocations():
                    if r['r_info_type'] == 8:  # R_386_RELATIVE
                        self.rel.add(r['r_offset'])

    def sec(self, name):
        return self.elf.get_section_by_name(name)

    def read(self, addr, n):
        for s in self.secs:
            a = s['sh_addr']
            if a <= addr < a + s['sh_size'] and s['sh_type'] != 'SHT_NOBITS':
                return s.data()[addr - a:addr - a + n]
        return None

    def u32(self, addr):
        b = self.read(addr, 4)
        return struct.unpack('<I', b)[0] if b and len(b) == 4 else None

    def cstr(self, addr):
        b = self.read(addr, 256)
        if not b or b'\0' not in b:
            return None
        s = b[:b.index(b'\0')]
        try:
            return s.decode('ascii')
        except UnicodeDecodeError:
            return None


def combo_array(img, addr, n):
    out = []
    for i in range(n):
        p = addr + 12 * i
        if p not in img.rel:
            return None
        name = img.cstr(img.u32(p))
        lo, hi = struct.unpack('<ii', img.read(p + 4, 8))
        if name is None or not (0 <= lo <= hi < 4096):
            return None
        out.append([name, lo, hi])
    return out


def find_semantics(img):
    found = {}
    for secname in ('.data.rel.ro', '.data.rel.ro.local', '.data'):
        s = img.sec(secname)
        if s is None:
            continue
        base, data = s['sh_addr'], s.data()
        for off in range(0, len(data) - 20 + 1, 4):
            a = base + off
            if a not in img.rel:
                continue
            name = img.cstr(img.u32(a))
            if not name or not SHADER_RX.match(name):
                continue
            pd, nd, ps, ns = struct.unpack('<IiIi', data[off + 4:off + 20])
            if not (0 <= nd < 64 and 0 <= ns < 64):
                continue
            if (nd and a + 4 not in img.rel) or (ns and a + 12 not in img.rel):
                continue
            dyn = combo_array(img, pd, nd) if nd else []
            sta = combo_array(img, ps, ns) if ns else []
            if dyn is None or sta is None:
                continue
            found[a] = dict(shader=name, addr=a, dynamic=dyn, static=sta)
    return found


def load_map(path):
    m = {}
    for line in open(path):
        p = line.split('\t')
        if len(p) >= 3 and p[0].startswith('0x'):
            m[int(p[0], 16)] = (p[1], int(p[2]))
    return m


def init_order(img, sems, mp):
    """For each named _GLOBAL__sub_I_*, the combo records it references, in code order."""
    got = img.sec('.got.plt')['sh_addr']
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    out = collections.OrderedDict()
    for addr, (name, size) in sorted(mp.items()):
        if not name.startswith('_GLOBAL__sub_I_'):
            continue
        seq = []
        for ins in cs.disasm(img.read(addr, size), addr):
            for mm in re.finditer(r'\[e[a-z]x ([+-]) (0x[0-9a-f]+)\]', ins.op_str):
                d = int(mm.group(2), 16) * (1 if mm.group(1) == '+' else -1)
                t = (got + d) & 0xffffffff
                if t in sems:
                    seq.append(sems[t]['shader'])
        out[name] = seq
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--so', default=f'{BIN}/stdshader_dx9.so')
    ap.add_argument('--map', default=None)
    ap.add_argument('--json')
    a = ap.parse_args()
    img = Image(a.so)
    sems = find_semantics(img)
    mp = load_map(a.map or f"{MAPS}/{a.so.rsplit('/', 1)[-1][:-3]}.lnx.map")
    order = init_order(img, sems, mp)
    shaders = {}
    conflicts = []
    for r in sems.values():
        k = (r['shader'])
        v = dict(dynamic=r['dynamic'], static=r['static'])
        if k in shaders and shaders[k] != v:
            conflicts.append(k)
        shaders.setdefault(k, v)
    print(f"{len(sems)} combo records, {len(shaders)} shaders, {len(conflicts)} conflicting duplicates",
          file=sys.stderr)
    for k in conflicts:
        print(f"  conflict {k}", file=sys.stderr)
    res = dict(shaders=shaders, init_order=order)
    if a.json:
        json.dump(res, open(a.json, 'w'), indent=1)
    else:
        for k, v in sorted(shaders.items()):
            print(k, 'D:', ' '.join(f"{n}={lo}..{hi}" for n, lo, hi in v['dynamic']),
                  '| S:', ' '.join(f"{n}={lo}..{hi}" for n, lo, hi in v['static']))


if __name__ == '__main__':
    main()
