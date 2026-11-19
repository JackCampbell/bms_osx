#!/usr/bin/env python3
"""Source-file manifest for Black Mesa's stripped Linux client.so (build 26713286).

usage: manifest_client.py --objs <obj dir> --tus <client_tus.json> --res <fnmatch json> --out <dir>

Skeleton: .init_array entries 1..748 are the static initializers in link order (one per TU with
static data; client.so keeps no _GLOBAL__sub_I_ names). client_tus.py aligns them with our objects.
Every function of the main .text region is then placed in a TU by a monotone segmentation (TUs
are contiguous in link order; a TU's COMDAT tail follows its own functions, so ties stay with the
earlier TU). Evidence per function:
  own     named (map) function defined in the matched object's own .text
  init    called or address-taken by the TU's static initializer
  data    references .bss/.data inside the TU's data range (ranges from what each initializer
          touches, made monotone)
  file    references a __FILE__ path string
Classification: SDK-unchanged candidate / SDK-modified (by our object's match results),
library member (archive tail), Crowbar-new (no object of ours). Crowbar files get a suggested
path from the server manifest: same cvars/datamaps/factories/tables as a server game/shared file
-> that shared path; same DT_ table or entity class as a server game/server file -> c_<name>.
"""
import argparse, bisect, collections, csv, json, os, re, sys
import numpy as np
import capstone
from capstone import x86

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '../../../../..'))
sys.path.insert(0, os.path.join(TREE, 'devtools/bytematch/bms/client'))
from client_tus import Retail, DEPOT  # noqa: E402
from fnmatch_client import obj_functions  # noqa: E402

CSV = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.csv'
DTC = '/Volumes/Storage/sco/bms-survey/datatables-scratch/client.json'
DTS = os.path.join(TREE, 'devtools/bytematch/bms/datatables/json/server_srv.json')
SMAN = os.path.join(TREE, 'devtools/bytematch/bms/manifest-server/server.manifest.json')
MAK = os.path.join(TREE, 'game/client/client_linux32_bms.mak')

cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
cs.detail = True


def load_functions():
    fns = []
    for r in csv.DictReader(open(CSV)):
        fns.append(dict(a=int(r['address'], 16), size=int(r['size']), name=r['name'],
                        dem=r['demangled'], conf=float(r['confidence'] or 0), tp=r['third_party'] == '1'))
    fns.sort(key=lambda f: f['a'])
    return fns


def refs(R, f, secs):
    """Call targets and GOT-relative addresses a function uses: (text targets, data addresses)."""
    code = R.code(f['a'], f['size'])
    calls, data, gotregs = set(), set(), set()
    insns = list(cs.disasm(code, f['a']))
    for k, ins in enumerate(insns):
        if ins.mnemonic == 'call' and ins.operands and ins.operands[0].type == x86.X86_OP_IMM:
            t = ins.operands[0].imm
            calls.add(t)
            # PIC thunk: next insn "add reg, imm" makes reg the GOT base
            if k + 1 < len(insns) and insns[k + 1].mnemonic == 'add':
                o = insns[k + 1].operands
                if len(o) == 2 and o[0].type == x86.X86_OP_REG and o[1].type == x86.X86_OP_IMM:
                    if insns[k + 1].address + insns[k + 1].size + o[1].imm == R.got or True:
                        gotregs.add(o[0].reg)
            continue
        for op in ins.operands:
            if op.type == x86.X86_OP_MEM and op.mem.base in gotregs and op.mem.index == 0:
                a = (R.got + op.mem.disp) & 0xffffffff
                if ins.mnemonic == 'lea' and secs['text'][0] <= a < secs['text'][1]:
                    calls.add(a)
                else:
                    data.add(a)
    return calls, data


def lis_ranges(ranges):
    """Keep the longest increasing chain of (slot, lo, hi) data ranges; drop the others."""
    items = [(s, lo, hi) for s, (lo, hi) in sorted(ranges.items())]
    best, prev = [], [-1] * len(items)
    tails = []
    for i, (s, lo, hi) in enumerate(items):
        j = bisect.bisect_left([items[t][1] for t in tails], lo)
        if j > 0:
            prev[i] = tails[j - 1]
        if j == len(tails):
            tails.append(i)
        else:
            tails[j] = i
    out, i = {}, tails[-1] if tails else -1
    while i >= 0:
        s, lo, hi = items[i]
        out[s] = (lo, hi)
        i = prev[i]
    return out


def obj_paths():
    paths = {}
    for line in open(MAK):
        m = re.match(r'\$\(OBJ_DIR\)/(\S+)\.o\s*:\s*\$\(abspath\s+(\S+?)\)', line)
        if m:
            paths[m.group(1) + '.o'] = os.path.normpath(os.path.join('game/client', m.group(2)))
    return paths


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--objs', required=True)
    ap.add_argument('--tus', required=True)
    ap.add_argument('--res', required=True)
    ap.add_argument('--out', required=True)
    a = ap.parse_args()
    R = Retail(DEPOT)
    E = R.f
    from elftools.elf.elffile import ELFFile
    elf = ELFFile(open(DEPOT, 'rb'))
    sec = {s.name: (s['sh_addr'], s['sh_addr'] + s['sh_size']) for s in elf.iter_sections() if s['sh_addr']}
    secs = dict(text=sec['.text'], data=sec['.data'], bss=sec['.bss'], drr=sec['.data.rel.ro'], ro=sec['.rodata'])
    fns = load_functions()
    addrs = [f['a'] for f in fns]
    byaddr = {f['a']: i for i, f in enumerate(fns)}
    byname = collections.defaultdict(list)
    for i, f in enumerate(fns):
        if f['name']:
            byname[f['name']].append(i)
    inits = R.inits[1:]
    nslot = len(inits)
    ist = {x: s for s, x in enumerate(inits)}
    lo_init, hi_init = min(inits), max(fns[byaddr[x]]['a'] + fns[byaddr[x]]['size'] for x in inits if x in byaddr)
    region = []
    for f in fns:
        region.append('startup' if lo_init <= f['a'] < hi_init else 'pre' if f['a'] < lo_init else 'main')
    main_idx = [i for i, r in enumerate(region) if r == 'main']

    tus = json.load(open(a.tus))['inits']
    slot_obj = [t['obj'] for t in tus]
    paths = obj_paths()

    # evidence: own functions of matched objects
    votes = collections.defaultdict(lambda: collections.Counter())
    how = collections.defaultdict(lambda: collections.Counter())
    obj_own = {}
    for s, o in enumerate(slot_obj):
        if not o:
            continue
        own = [fn['name'] for fn in obj_functions(os.path.join(a.objs, o)) if fn['section'] == '.text']
        obj_own[o] = own
        for n in own:
            for i in byname.get(n, []):
                if fns[i]['conf'] >= 0.75 and len(byname[n]) == 1:
                    votes[i][s] += 3
                    how[i]['own'] += 1
    # evidence: initializer references, data ranges
    init_data = {}
    for s, x in enumerate(inits):
        if x not in byaddr:
            continue
        calls, data = refs(R, fns[byaddr[x]], secs)
        for t in calls:
            if t in byaddr and region[byaddr[t]] == 'main':
                votes[byaddr[t]][s] += 2
                how[byaddr[t]]['init'] += 1
        init_data[s] = data
    ranges = {}
    for name in ('bss', 'data'):
        lo, hi = secs[name]
        rr = {}
        for s, d in init_data.items():
            v = [x for x in d if lo <= x < hi]
            if v:
                rr[s] = (min(v), max(v))
        ranges[name] = lis_ranges(rr)
    dstarts = {k: sorted((lo, hi, s) for s, (lo, hi) in v.items()) for k, v in ranges.items()}

    def data_slot(addr):
        for k in ('bss', 'data'):
            lo, hi = secs[k]
            if lo <= addr < hi:
                L = dstarts[k]
                j = bisect.bisect_right([x[0] for x in L], addr) - 1
                if j >= 0 and L[j][0] <= addr <= L[j][1]:
                    return L[j][2]
        return None
    # __FILE__ strings
    filestr = {}
    ro = R.ro
    for m in re.finditer(rb'[A-Za-z0-9_./\\-]+\.(?:cpp|h)\x00', ro):
        sx = m.group(0)[:-1].decode()
        if '/' in sx or '\\' in sx:
            filestr[R.robase + m.start()] = sx
    fileref = collections.defaultdict(set)
    for i in main_idx:
        calls, data = refs(R, fns[i], secs)
        for d in data:
            s = data_slot(d)
            if s is not None:
                votes[i][s] += 1
                how[i]['data'] += 1
            if d in filestr:
                fileref[i].add(filestr[d])
    # segmentation (monotone, ties to the earlier slot)
    F = len(main_idx)
    best = np.zeros(nslot, dtype=np.float32)
    back = np.zeros((F, nslot), dtype=np.int16)
    ar = np.arange(nslot)
    for k, i in enumerate(main_idx):
        prev = np.concatenate(([-np.inf], np.maximum.accumulate(best)[:-1]))
        strict = best > prev
        arg = np.maximum.accumulate(np.where(strict, ar, 0))
        pm = np.maximum.accumulate(best)
        back[k] = arg
        best = pm.copy()
        for s, w in votes[i].items():
            best[s] += min(w, 6)
    s = int(np.argmax(best))
    assign = [0] * F
    for k in range(F - 1, -1, -1):
        assign[k] = s
        s = int(back[k][s])
    tu_fns = collections.defaultdict(list)
    for k, i in enumerate(main_idx):
        tu_fns[assign[k]].append(i)
    for s, x in enumerate(inits):
        if x in byaddr:
            tu_fns[s].insert(0, byaddr[x])

    # match results of our objects
    res = json.load(open(a.res))
    ostat = collections.defaultdict(collections.Counter)
    for r in res:
        if r.get('section') == '.text' and r['status'] != 'unnamed':
            ostat[r['obj']][r['status']] += 1
    last_loose = max(s for s, o in enumerate(slot_obj) if o)

    # naming from the server side
    dc, ds = json.load(open(DTC)), json.load(open(DTS))
    man = json.load(open(SMAN))
    sfile = {t['basename']: t for t in man['tus']}
    sitems = collections.defaultdict(lambda: collections.defaultdict(set))
    for kind, key in (('convars', 'name'), ('datamaps', 'cls'), ('factories', 'classname'), ('sendtables', 'name')):
        for x in ds[kind]:
            if x.get('tu') and x['tu'].get('file'):
                sitems[kind][x[key]].add(x['tu']['file'])
    citems = collections.defaultdict(lambda: collections.defaultdict(set))
    for kind, key in (('convars', 'name'), ('datamaps', 'cls'), ('factories', 'classname'), ('recvtables', 'name')):
        for x in dc[kind]:
            if x.get('tu') and x['tu'].get('init'):
                citems[x['tu']['init'] - 1][kind].add(x[key])

    def suggest(s):
        it = citems.get(s, {})
        sc = collections.Counter()
        for kind in ('convars', 'datamaps', 'factories'):
            for n in it.get(kind, ()):
                for fl in sitems[kind].get(n, ()):
                    sc[fl] += 1
        for n in it.get('recvtables', ()):
            for fl in sitems['sendtables'].get(n, ()):
                sc[fl] += 1
        if not sc:
            return None, None, 0
        fl, n = sc.most_common(1)[0]
        t = sfile.get(fl)
        spath = t['file'] if t else fl
        if spath.startswith('game/shared/'):
            return spath, 'same items as server ' + spath, n
        base = os.path.basename(spath)
        cdir = 'game/client/bms' if '/bms' in spath else 'game/client'
        return f'{cdir}/c_{base}', 'client twin of server ' + spath, n

    tus_out = []
    totals = collections.defaultdict(lambda: collections.Counter())
    for s in range(nslot):
        idx = sorted(tu_fns.get(s, []), key=lambda i: fns[i]['a'])
        o = slot_obj[s]
        nbytes = sum(fns[i]['size'] for i in idx)
        rec = dict(link_index=s + 1, init=hex(inits[s]), object=o, n_functions=len(idx), bytes=nbytes)
        sample = sorted({fns[i]['dem'].split('(')[0] for i in idx if fns[i]['name'] and fns[i]['conf'] >= 0.9})[:6]
        rec['sample'] = sample
        rec['items'] = {k: sorted(v)[:8] for k, v in citems.get(s, {}).items()}
        files = sorted({p for i in idx for p in fileref.get(i, ())})
        if files:
            rec['file_strings'] = files
        if o:
            st = ostat.get(o, {})
            nown = len(obj_own.get(o, []))
            ex = st.get('exact', 0)
            named = sum(st.values())
            rec['path'] = paths.get(o, o)
            rec['match'] = dict(own=nown, named=named, exact=ex)
            ratio = len(idx) / max(1, len(obj_functions(os.path.join(a.objs, o))))
            if named and ex / named >= 0.95 and 0.85 <= ratio <= 1.15:
                rec['classification'] = 'sdk-unchanged'
            elif rec['path'].startswith(('game/client/bms', 'game/shared/bms')):
                rec['classification'] = 'crowbar-new'
            else:
                rec['classification'] = 'sdk-modified'
            if '/bms/init_' in rec['path']:
                rec['classification'] = 'crowbar-new'
        elif s > last_loose:
            rec['classification'] = 'library-member'
        else:
            rec['classification'] = 'crowbar-new'
            p, why, n = suggest(s)
            if p:
                rec['suggested_path'], rec['suggested_why'], rec['suggested_score'] = p, why, n
        ev = collections.Counter()
        for i in idx:
            ev.update(how[i].keys() if how[i] else ['adjacency'])
        rec['evidence'] = dict(ev)
        rec['functions'] = [[hex(fns[i]['a']), fns[i]['size'], fns[i]['name'] or None,
                             round(fns[i]['conf'], 3), '+'.join(sorted(how[i])) or 'adjacency'] for i in idx]
        tus_out.append(rec)
        totals[rec['classification']].update(files=1, functions=len(idx), bytes=nbytes)
    os.makedirs(a.out, exist_ok=True)
    pre = [i for i, r in enumerate(region) if r == 'pre']
    doc = dict(schema=1, module='bms/bin/client.so', build='26713286',
               notes=['link_index = .init_array index (VPC $File order); functions in address order',
                      'function = [address, size, map name, map confidence, evidence]',
                      'classification: sdk-unchanged candidate (>=95% of our object\'s named own functions exact, function count within 15%), sdk-modified, crowbar-new (no object of ours or a client_bms.vpc stub), library-member (archive tail)'],
               totals={k: dict(v) for k, v in totals.items()},
               unplaced=dict(pre_startup_functions=len(pre), bytes=sum(fns[i]['size'] for i in pre)),
               file_strings=sorted(set(filestr.values())), tus=tus_out)
    with open(os.path.join(a.out, 'client.manifest.json'), 'w') as fp:
        fp.write('{\n')
        for k in list(doc)[:-1]:
            fp.write(f' {json.dumps(k)}: {json.dumps(doc[k])},\n')
        fp.write(' "tus": [\n' + ',\n'.join('  ' + json.dumps(t) for t in tus_out) + '\n ]\n}\n')
    print(json.dumps(doc['totals'], indent=1), doc['unplaced'])


if __name__ == '__main__':
    main()
