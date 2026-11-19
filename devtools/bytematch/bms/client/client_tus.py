#!/usr/bin/env python3
"""Map retail client.so translation units to compiled objects.

usage: client_tus.py [--out manifest.json] [--tsv manifest.tsv] <obj dir> [...]

client.so is stripped and keeps only four __FILE__ paths, so the TU skeleton comes from
.init_array: entry 0 is crtstuff's frame_dummy, entries 1..748 are the _GLOBAL__sub_I_<file>
initializers in link order (VPC makefile order). Each initializer is fingerprinted by

  - the C strings its code references (GOT-relative displacements into .rodata on the
    retail side, R_386_GOTOFF relocations against .rodata* symbols in the objects), and
  - for the retail side, the names the datatables lane recorded for that initializer
    (ConVars, RecvTables, ClientClasses, datamaps, entity factories).

Retail initializers are aligned with the objects' initializers (both in makefile order) by a
monotone weighted alignment on Jaccard similarity. Named retail functions (client.lnx.map,
confidence >= --min-conf) whose name is defined in an object's own .text then give each
matched TU a retail .text range, and place objects without a static initializer.
"""
import argparse, collections, difflib, json, os, struct, sys
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
import capstone

DEPOT = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so'
MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map'
DT = '/Volumes/Storage/sco/bms-survey/datatables-scratch/client.json'
R_386_GOTOFF = 9

_cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
_cs.detail = True
_cs_plain = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def mnems(code):
    return [i.mnemonic for i in _cs_plain.disasm(code, 0)]


def cstr(data, off, minlen=3):
    end = data.find(b'\0', off)
    if end < 0 or end - off < minlen or end - off > 512:
        return None
    s = data[off:end]
    if any(c < 0x20 and c not in (9, 10, 13) or c > 0x7e for c in s):
        return None
    return s.decode()


class Retail:
    def __init__(self, path):
        self.f = open(path, 'rb')
        e = ELFFile(self.f)
        self.secs = {s.name: s for s in e.iter_sections()}
        t = self.secs['.text']
        self.text, self.tbase = t.data(), t['sh_addr']
        ro = self.secs['.rodata']
        self.ro, self.robase = ro.data(), ro['sh_addr']
        self.got = self.secs['.got.plt']['sh_addr']
        d = self.secs['.init_array'].data()
        self.inits = list(struct.unpack('<%dI' % (len(d) // 4), d))

    def code(self, addr, size):
        o = addr - self.tbase
        return self.text[o:o + size]

    def strings(self, addr, size):
        out = set()
        for ins in _cs.disasm(self.code(addr, size), addr):
            for op in ins.operands:
                if op.type == capstone.x86.X86_OP_MEM and op.mem.base != 0 and op.mem.index == 0:
                    d = op.mem.disp
                elif op.type == capstone.x86.X86_OP_IMM:
                    d = op.imm
                else:
                    continue
                if d >= 1 << 31:
                    d -= 1 << 32
                a = self.got + d
                if self.robase <= a < self.robase + len(self.ro):
                    s = cstr(self.ro, a - self.robase)
                    if s:
                        out.add(s)
        return out


def load_functions(mapfile, csvfile=None):
    """Retail function starts/sizes and map names (with confidence)."""
    fns = {}
    import csv
    for r in csv.DictReader(open(csvfile or mapfile.replace('.map', '.csv'))):
        a = int(r['address'], 16)
        c = float(r['confidence']) if r['confidence'] else 0.0
        fns[a] = dict(size=int(r['size']), name=r['name'] or None, conf=c,
                      tp=r['third_party'] == '1')
    return fns


def obj_info(path):
    """Own .text functions, initializer and the strings each function references."""
    with open(path, 'rb') as f:
        e = ELFFile(f)
        secs = list(e.iter_sections())
        symtab = e.get_section_by_name('.symtab')
        syms = list(symtab.iter_symbols())
        data = {i: s.data() for i, s in enumerate(secs)
                if s['sh_type'] == 'SHT_PROGBITS' and (s.name.startswith('.rodata') or s['sh_flags'] & 4)}
        strs = collections.defaultdict(set)   # (secidx, offset) -> strings
        for s in secs:
            if not isinstance(s, RelocationSection) or s['sh_info'] not in data:
                continue
            tgt = s['sh_info']
            if not secs[tgt]['sh_flags'] & 4:
                continue
            tdata = data[tgt]
            for r in s.iter_relocations():
                if r['r_info_type'] != R_386_GOTOFF:
                    continue
                sym = syms[r['r_info_sym']]
                si = sym['st_shndx']
                if not isinstance(si, int) or not secs[si].name.startswith('.rodata'):
                    continue
                add = struct.unpack_from('<i', tdata, r['r_offset'])[0]
                st = cstr(data[si], sym['st_value'] + add)
                if st:
                    strs[tgt].add((r['r_offset'], st))
        own, init, comdat = [], None, []
        for sym in syms:
            if sym['st_info']['type'] != 'STT_FUNC' or not sym['st_size']:
                continue
            si = sym['st_shndx']
            if not isinstance(si, int):
                continue
            sn = secs[si].name
            lo, hi = sym['st_value'], sym['st_value'] + sym['st_size']
            ss = {st for off, st in strs.get(si, ()) if lo <= off < hi}
            rec = dict(name=sym.name, size=sym['st_size'], strings=ss, local=sym['st_info']['bind'] == 'STB_LOCAL')
            if sn == '.text.startup':
                rec['code'] = data[si][lo:hi]
                init = rec
            elif sn == '.text':
                own.append((sym['st_value'], rec))
            else:
                comdat.append(rec)
        own.sort(key=lambda x: x[0])
        ro = set()
        for i, s in enumerate(secs):
            if s.name.startswith('.rodata') and i in data:
                for part in data[i].split(b'\0'):
                    if 3 <= len(part) <= 512 and all(32 <= c < 127 for c in part):
                        ro.add(part.decode())
        return dict(own=[r for _, r in own], init=init, comdat=comdat, rodata=ro)


def dt_items(path):
    d = json.load(open(path))
    items = collections.defaultdict(set)
    for kind, key in (('convars', 'name'), ('recvtables', 'name'), ('clientclasses', 'name'),
                      ('datamaps', 'cls'), ('factories', 'classname')):
        for it in d[kind]:
            tu = it.get('tu')
            if tu and it.get(key):
                items[tu['init']].add(it[key])
    return items


def align(R, O, score, thr):
    """Monotone alignment maximizing the summed score of pairs above thr."""
    n, m = len(R), len(O)
    best = [[0.0] * (m + 1) for _ in range(n + 1)]
    for i in range(1, n + 1):
        bi, bp = best[i], best[i - 1]
        for j in range(1, m + 1):
            s = score(i - 1, j - 1)
            v = max(bp[j], bi[j - 1], bp[j - 1] + s if s >= thr else -1)
            bi[j] = v
    pairs, i, j = [], n, m
    while i and j:
        s = score(i - 1, j - 1)
        if s >= thr and abs(best[i][j] - (best[i - 1][j - 1] + s)) < 1e-9:
            pairs.append((i - 1, j - 1, s)); i -= 1; j -= 1
        elif best[i][j] == best[i - 1][j]:
            i -= 1
        else:
            j -= 1
    return pairs[::-1]


def makefile_order(objdirs):
    """Objects in makefile order when a .mak sits next to the obj dir, else sorted."""
    out = []
    for d in objdirs:
        names = sorted(f for f in os.listdir(d) if f.endswith('.o'))
        proj = os.path.dirname(os.path.abspath(d))
        maks = [f for f in os.listdir(proj) if f.endswith('.mak')]
        order = None
        for mk in maks:
            seq = [line.split('/', 1)[1].split(' ', 1)[0] for line in open(os.path.join(proj, mk))
                   if line.startswith('$(OBJ_DIR)/') and '.o : ' in line]
            if seq:
                order = seq
                break
        if order:
            rank = {n: k for k, n in enumerate(order)}
            names.sort(key=lambda n: rank.get(n, 1 << 30))
        out += [os.path.join(d, n) for n in names]
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--retail', default=DEPOT)
    ap.add_argument('--map', default=MAP)
    ap.add_argument('--datatables', default=DT)
    ap.add_argument('--min-conf', type=float, default=0.9)
    ap.add_argument('--thr', type=float, default=0.3)
    ap.add_argument('--out')
    ap.add_argument('--tsv')
    ap.add_argument('objdirs', nargs='+')
    a = ap.parse_args()

    R = Retail(a.retail)
    fns = load_functions(a.map)
    starts = sorted(fns)
    items = dt_items(a.datatables)
    rinit = []
    for k, addr in enumerate(R.inits[1:], 1):
        size = fns.get(addr, {}).get('size') or 0
        rinit.append(dict(idx=k, addr=addr, size=size,
                          strings=R.strings(addr, size) if size else set(), items=items.get(k, set())))

    objs = []
    for p in makefile_order(a.objdirs):
        try:
            info = obj_info(p)
        except Exception as ex:
            print(f'skipping {p}: {ex}', file=sys.stderr)
            continue
        info['path'] = p
        info['obj'] = os.path.basename(p)
        objs.append(info)
    withinit = [o for o in objs if o['init']]

    def fp_r(r):
        return r['strings'] | r['items']

    def fp_o(o):
        s = set(o['init']['strings']) | o['rodata']
        for f in o['own']:
            s |= f['strings']
        return s
    FR = [fp_r(r) for r in rinit]
    FO = [o['init']['strings'] for o in withinit]
    FOall = [fp_o(o) for o in withinit]

    def score(i, j):
        r, o = FR[i], FO[j]
        if not r:
            return 0.0
        jac = len(r & o) / len(r | o) if o else 0.0
        # retail items (table/class names) also appear among the TU's other strings
        cov = len(r & FOall[j]) / len(r)
        return max(jac, 0.8 * cov)
    pairs = align(rinit, withinit, score, a.thr)

    # second pass: inside each gap between string anchors, align by instruction shape
    RM = [mnems(R.code(r['addr'], r['size'])) for r in rinit]
    OM = [mnems(o['init']['code']) for o in withinit]

    def shape(i, j):
        if FR[i] or FO[j] or withinit[j]['rodata'] & FR[i]:
            return 0.0
        x, y = RM[i], OM[j]
        if x == y:
            return 1.0
        if not x or not y or min(len(x), len(y)) < 0.7 * max(len(x), len(y)):
            return 0.0
        return difflib.SequenceMatcher(None, x, y, autojunk=False).ratio()
    full = []
    bounds = [(-1, -1, None)] + pairs + [(len(rinit), len(withinit), None)]
    for (i0, j0, s0), (i1, j1, s1) in zip(bounds, bounds[1:]):
        if s0 is not None:
            full.append((i0, j0, s0, 'strings'))
        if i1 - i0 > 1 and j1 - j0 > 1:
            sub = align(range(i0 + 1, i1), range(j0 + 1, j1),
                        lambda i, j: 0.9 * shape(i0 + 1 + i, j0 + 1 + j), 0.75)
            full += [(i0 + 1 + i, j0 + 1 + j, s, 'shape') for i, j, s in sub]
    match = {i: (j, s, how) for i, j, s, how in full}

    # .text placement from named functions
    owner = {}
    for o in objs:
        for f in o['own']:
            if not f['local']:
                owner.setdefault(f['name'], o['obj'])
    byobj = collections.defaultdict(list)
    for addr, f in fns.items():
        if f['name'] and f['conf'] >= a.min_conf and f['name'] in owner:
            byobj[owner[f['name']]].append(addr)

    rows = []
    for k, r in enumerate(rinit):
        j, s, how = match.get(k, (None, 0.0, None))
        o = withinit[j] if j is not None else None
        addrs = sorted(byobj.get(o['obj'], [])) if o else []
        sample = sorted(r['items'])[:3] or sorted(r['strings'], key=len)[:3]
        rows.append(dict(idx=r['idx'], init=hex(r['addr']), obj=o['obj'] if o else None, score=round(s, 3), how=how,
                         nstr=len(r['strings']), nitems=len(r['items']), sample=sample,
                         text=[hex(addrs[0]), hex(addrs[-1])] if addrs else None, nnamed=len(addrs)))
    placed = {row['obj'] for row in rows if row['obj']}
    noinit = []
    for o in objs:
        if o['obj'] in placed:
            continue
        addrs = sorted(byobj.get(o['obj'], []))
        noinit.append(dict(obj=o['obj'], has_init=bool(o['init']), nnamed=len(addrs),
                           text=[hex(addrs[0]), hex(addrs[-1])] if addrs else None))
    res = dict(retail=a.retail, inits=rows, unplaced_objects=noinit)
    if a.out:
        json.dump(res, open(a.out, 'w'), indent=1)
    if a.tsv:
        with open(a.tsv, 'w') as f:
            f.write('idx\tinit\tobj\tscore\thow\tnstr\tnitems\tnnamed\ttext\tsample\n')
            for r in rows:
                f.write(f"{r['idx']}\t{r['init']}\t{r['obj'] or '-'}\t{r['score']}\t{r['how'] or '-'}\t"
                        f"{r['nstr']}\t{r['nitems']}\t"
                        f"{r['nnamed']}\t{'-'.join(r['text']) if r['text'] else '-'}\t{' | '.join(r['sample'])}\n")
    m = sum(1 for r in rows if r['obj'])
    print(f'retail initializers {len(rows)}, matched to objects {m}; objects with initializer '
          f'{len(withinit)}, unmatched {len(withinit) - m}; objects without initializer '
          f'{sum(1 for o in objs if not o["init"])}')


if __name__ == '__main__':
    main()
