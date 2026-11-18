#!/usr/bin/env python3
"""Make headless-Ghidra output of client.so readable: &UNK_/DAT_ addresses become string
literals, float values or map names; FUN_/func_0x calls become map names (client.lnx.map,
confidence >= 0.7, plus names.tsv); float-looking hex immediates get a comment.
Ghidra maps the image at +0x10000.

usage: annotate.py in.c > out.c
"""
import os, re, struct, subprocess, sys

from elftools.elf.elffile import ELFFile

HERE = os.path.dirname(os.path.abspath(__file__))
RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so'
MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map'
BASE = 0x10000


def load_names():
    raw = {}
    for line in open(MAP):
        if line.startswith('#') or not line.strip():
            continue
        f = line.rstrip('\n').split('\t')
        if len(f) > 3 and f[3] and float(f[3]) < 0.7:
            continue
        raw.setdefault(int(f[0], 16), f[1])
    p = os.path.join(HERE, 'names.tsv')
    if os.path.exists(p):
        for line in open(p):
            if line.strip() and not line.startswith('#'):
                a, n = line.rstrip('\n').split('\t')[:2]
                raw[int(a, 16)] = n
    keys = list(raw)
    dem = subprocess.run(['c++filt'], input='\n'.join(raw[k] for k in keys), capture_output=True, text=True).stdout.split('\n')
    return {k: d.split('(')[0] for k, d in zip(keys, dem)}


def main():
    e = ELFFile(open(RETAIL, 'rb'))
    secs = [(s.name, s['sh_addr'], s.data()) for s in e.iter_sections() if s['sh_addr'] and s['sh_type'] != 'SHT_NOBITS']
    syms = load_names()
    for t in ('.dynsym',):
        for s in e.get_section_by_name(t).iter_symbols():
            if s['st_value']:
                syms.setdefault(s['st_value'], s.name)

    def lookup(a):
        for name, base, data in secs:
            if base <= a < base + len(data):
                return name, data[a - base:a - base + 256]
        return None, None

    def rep_addr(m):
        a = int(m.group(2), 16) - BASE
        name, raw = lookup(a)
        if name == '.rodata':
            s = raw.split(b'\0')[0]
            if len(s) >= 2 and all(32 <= c < 127 or c in (9, 10) for c in s):
                return m.group(1) + '"' + s.decode().replace('\n', '\\n').replace('\t', '\\t') + '"'
            f = struct.unpack_from('<f', raw)[0]
            return '%s%s/*%g*/' % (m.group(1), m.group(0)[len(m.group(1)):], f)
        if a in syms:
            return m.group(1) + syms[a]
        if a in gm:
            return m.group(0) + '/*' + gm[a] + '*/'
        return m.group(0)

    def rep_func(m):
        a = int(m.group(1), 16) - BASE
        return syms.get(a) or m.group(0)

    def rep_imm(m):
        v = int(m.group(1), 16)
        f = struct.unpack('<f', struct.pack('<I', v))[0]
        if 0x30000000 <= v <= 0x4f000000 or 0xb0000000 <= v <= 0xcf000000:
            return '%s/*%g*/' % (m.group(0), f)
        return m.group(0)

    import json, bisect
    dt = json.load(open(os.path.join(HERE, '..', 'datatables', 'json', 'client.json')))
    objs = []
    for c in dt['convars']:
        if c.get('addr'):
            objs.append((int(c['addr'], 16), 120, 'cvar:' + c['name']))
    for r in dt['recvtables']:
        if r.get('addr'):
            objs.append((int(r['addr'], 16), 20, 'recvtable:' + r['name']))
    for c in dt['clientclasses']:
        if c.get('addr'):
            objs.append((int(c['addr'], 16), 40, 'clientclass:' + c.get('name', '?')))
    objs.sort()
    starts = [o[0] for o in objs]

    gm = {}
    gp = '/Volumes/Storage/sco/bms-survey/ccl-npc-weapons-scratch/gotmap.json'
    if os.path.exists(gp):
        raw = json.load(open(gp))
        ks = list(raw)
        dd = subprocess.run(['c++filt'], input='\n'.join(raw[k] for k in ks), capture_output=True, text=True).stdout.split('\n')
        gm = {int(k, 16): d for k, d in zip(ks, dd)}

    def dataname(a):
        if a in gm:
            return gm[a]
        i = bisect.bisect_right(starts, a) - 1
        if i >= 0 and objs[i][0] <= a < objs[i][0] + objs[i][1]:
            return objs[i][2] + ('+%#x' % (a - objs[i][0]) if a != objs[i][0] else '')
        return None

    def rep_ram(m):
        a = int(m.group(2), 16) - BASE
        n = dataname(a)
        if n:
            return m.group(0) + '/*' + n + '*/'
        return rep_addr(m)

    for line in open(sys.argv[1]):
        line = re.sub(r'(\w*)Ram([0-9a-f]{8})', rep_ram, line)
        line = re.sub(r'\(\w+ \*\)0x([0-9a-f]{6,8})\b', lambda m: m.group(0) + ('/*' + dataname(int(m.group(1), 16) - BASE) + '*/' if dataname(int(m.group(1), 16) - BASE) else ''), line)
        line = re.sub(r'(&?)(?:UNK|DAT|PTR|s_[^_]*)_([0-9a-f]{8})', rep_addr, line)
        line = re.sub(r'(?:func_0x|FUN_)([0-9a-f]{8})', rep_func, line)
        line = re.sub(r'(?<![\w/])0x([0-9a-f]{8})(?![0-9a-f])', rep_imm, line)
        sys.stdout.write(line)


if __name__ == '__main__':
    main()
