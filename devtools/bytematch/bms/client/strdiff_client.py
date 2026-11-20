#!/usr/bin/env python3
"""String-constant diff per client.so TU (bms-render-r2's idea; bms-ccl-shared's strdiff.py over the whole
client manifest): strings retail's functions of a TU read that our object for the TU doesn't carry.

usage: strdiff_client.py [--owner LANE|all] [--tu SUBSTR] [--min N] [--elsewhere] [--json out] <obj dir or .o> ...

Objects: every .o under the given paths (recursively); the newest file wins per basename, so pass the
build's object directory plus any later single-TU copies. Owners come from the crowbar-client-<lane>.txt
lists (link index); other TUs are bms-client-r2's when the manifest gives a game/client or public path,
bms-server-r2's (request patches) for game/shared, and "unplaced" otherwise. A reference is a
GOT-relative operand inside .rodata; a retail string counts as ours when a .rodata* string of the
object equals it or ends with it (the linker merges suffixes).
"""
import argparse, collections, glob, json, os, re, struct, subprocess, sys
from elftools.elf.elffile import ELFFile
import capstone

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so'
MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map.r3d'
MANIFEST = os.path.join(TREE, 'devtools/bytematch/bms/manifest-client/client.manifest.json')
BRIEFS = '/Volumes/Storage/sco/bms-survey/briefs'
LANES = {'hud': 'bms-ccl-hud', 'npc-weapons': 'bms-ccl-npc-weapons', 'shared': 'bms-ccl-shared',
         'world-a': 'bms-ccl-world-a-r2', 'world-b': 'bms-ccl-world-b'}
MOVED = {'game/client/hl2/hud_weaponselection.cpp': 'bms-ccl-npc-weapons'}
PR = set(range(32, 127)) | {9, 10, 13}


def cstrings(data):
    i = 0
    while i < len(data):
        j = data.find(b'\0', i)
        if j < 0:
            break
        s = data[i:j]
        if s and all(c in PR for c in s):
            yield s
        i = j + 1


def obj_tails(path):
    S = set()
    for sec in ELFFile(open(path, 'rb')).iter_sections():
        if sec.name.startswith('.rodata') and sec['sh_type'] == 'SHT_PROGBITS':
            for s in cstrings(sec.data()):
                for k in range(len(s)):
                    S.add(s[k:])
    return S


class Retail:
    def __init__(self, path):
        e = ELFFile(open(path, 'rb'))
        self.got = e.get_section_by_name('.got.plt')['sh_addr']
        ro = e.get_section_by_name('.rodata')
        self.ro_lo, self.ro = ro['sh_addr'], ro.data()
        t = e.get_section_by_name('.text')
        self.tlo, self.tdata = t['sh_addr'], t.data()
        self.cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.cs.detail = True

    def string_at(self, va):
        o = va - self.ro_lo
        if not 0 <= o < len(self.ro):
            return None
        s = self.ro[o:self.ro.find(b'\0', o)]
        return s if s and all(c in PR for c in s) else None

    def refs(self, addr, size):
        o = addr - self.tlo
        for ins in self.cs.disasm(self.tdata[o:o + size], addr):
            for op in ins.operands:
                if op.type == capstone.x86.X86_OP_MEM and op.mem.base and op.mem.index == 0 and op.mem.disp:
                    va = (self.got + op.mem.disp) & 0xffffffff
                    s = self.string_at(va)
                    if s and va % 4 == 0 and len(s) >= 4 and is_float(s[:4]):
                        s = None
                    if s:
                        yield s


def is_float(b):
    """A 4-byte float literal such as 0.9f ('fff?') that string_at reads as text."""
    v = abs(struct.unpack('<f', b)[0])
    return b[3:4] in b'<=>?@AB' and 1e-4 < v < 1e5 and abs(v * 1e4 - round(v * 1e4)) < 0.5


def owners():
    own = {}
    for k, lane in LANES.items():
        for l in open(os.path.join(BRIEFS, f'crowbar-client-{k}.txt')):
            m = re.search(r'link (\d+)', l)
            if m:
                lane2 = re.search(r'moved to (bms-[\w-]+)', l)
                own[int(m.group(1))] = (lane2.group(1) if lane2 else lane, l.split('\t')[0].strip())
    return own


def names():
    nm = {}
    for line in open(MAP):
        if line.strip() and not line.startswith('#'):
            f = line.split()
            nm.setdefault(int(f[0], 16), f[1])
    return nm


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('paths', nargs='+')
    ap.add_argument('--owner', default='bms-client-r2')
    ap.add_argument('--tu', default='')
    ap.add_argument('--min', type=int, default=2)
    ap.add_argument('--json')
    ap.add_argument('--elsewhere', action='store_true',
                    help="drop strings any other given object carries (code the manifest credits to the wrong TU)")
    ap.add_argument('--extra', action='append', default=[],
                    help='object dir used only for --elsewhere (e.g. an integration build of the other lanes)')
    a = ap.parse_args()
    objs = {}
    for p in a.paths:
        for f in ([p] if p.endswith('.o') else glob.glob(os.path.join(p, '**', '*.o'), recursive=True)):
            b = os.path.basename(f)
            with open(f, 'rb') as fh:
                if fh.read(4) != b'\x7fELF':
                    continue
            if b not in objs or os.path.getmtime(f) > os.path.getmtime(objs[b]):
                objs[b] = f
    R, NM, OWN = Retail(RETAIL), names(), owners()
    blob = b''
    if a.elsewhere:
        parts = []
        extra = [f for d in a.extra for f in glob.glob(os.path.join(d, '**', '*.o'), recursive=True) if os.path.getsize(f)]
        for f in list(objs.values()) + extra:
            for sec in ELFFile(open(f, 'rb')).iter_sections():
                if sec.name.startswith('.rodata') and sec['sh_type'] == 'SHT_PROGBITS':
                    parts.append(sec.data())
        blob = b'\0'.join(parts)
    rows, total, counts = [], 0, collections.Counter()
    for t in json.load(open(MANIFEST))['tus']:
        link, path = t['link_index'], t.get('path')
        if path in MOVED:
            owner = MOVED[path]
        elif link in OWN:
            owner, path = OWN[link][0], path or OWN[link][1]
        elif path and (path.startswith('game/client/') or not path.startswith('game/')):
            owner = 'bms-client-r2'
        elif path and path.startswith('game/shared/bms/'):
            owner = 'bms-ccl-shared'
        elif path and path.startswith('game/shared/'):
            owner = 'bms-server-r2'
        else:
            owner = 'unplaced'
        if a.owner != 'all' and owner != a.owner or a.tu not in (path or '') + (t.get('object') or ''):
            continue
        ob = t.get('object') or (os.path.splitext(os.path.basename(path))[0] + '.o' if path else None)
        tails = obj_tails(objs[ob]) if ob in objs else set()
        miss = collections.defaultdict(list)
        for addr_s, size, mname, *_ in t['functions']:
            addr = int(addr_s, 16)
            for s in R.refs(addr, size):
                if len(s) >= a.min and s not in tails and not ( blob and s + b'\0' in blob ):
                    n = NM.get(addr, mname or '')
                    if (addr_s, n) not in miss[s]:
                        miss[s].append((addr_s, n))
        if not miss:
            continue
        counts[owner] += len(miss)
        total += len(miss)
        hdr = f'{link:4} {path or "?"} [{owner}] {"(no object) " if ob not in objs else ""}{len(miss)} retail-only strings'
        print(hdr)
        flat = [n for v in miss.values() for _, n in v]
        dm = iter(subprocess.run(['c++filt'], input='\n'.join(flat), capture_output=True, text=True).stdout.split('\n'))
        row = {'link': link, 'path': path, 'owner': owner, 'object': objs.get(ob), 'strings': []}
        for s, fs in miss.items():
            where = [(ad, next(dm)) for ad, _ in fs]
            print(f'       {s.decode()[:70]!r:74} <- ' + ', '.join(f'{ad} {n[:60]}' for ad, n in where))
            row['strings'].append({'s': s.decode(), 'funcs': where})
        rows.append(row)
    print(f'TOTAL {total} retail-only strings; ' + ', '.join(f'{k} {v}' for k, v in counts.most_common()))
    if a.json:
        json.dump(rows, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
