#!/usr/bin/env python3
"""Relocation-masked function matching of gcc objects against a retail ELF with a .symtab.

usage: fnmatch_named.py [--json out.json] [--quiet] [--retail-map M] <retail.so> <obj.o|dir> [...]

Retail must carry function names (the Black Mesa *_srv.so builds keep a full .symtab; for
stripped modules pass the symbol survey's name map with --retail-map). Each STT_FUNC of size > 0 in
the objects is masked like linux-scratch/fnmatch_elf.py of the HL2 survey (relocated fields,
2 opcode bytes before GOT32/GOT32X, rel8/rel32 of branches leaving the function) and then:

  named   - a retail function with the same symbol name exists; compare at its address
  exact   - masked bytes identical at the named address (size equal)
  found   - masked pattern found somewhere in retail .text (name-independent, as HL2)

Misses with a named partner are classified:
  same_ops   - same instruction count and mnemonic sequence (operand/displacement drift)
  near       - mnemonic sequences differ by <= 10% (difflib ratio >= 0.9)
  different  - everything else
"""
import sys, os, json, re, collections, difflib, argparse
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
import capstone

R_386_GOT32, R_386_GOT32X = 3, 43
_cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
_cs.detail = True
_cs_plain = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def load_map(path, names, conf, min_conf=0.0):
    """Add map rows to names: `ADDR NAME SIZE` (<mod>.lnx.retail.map) or the tab-separated
    `ADDR NAME SIZE CONFIDENCE METHOD EVIDENCE` (<mod>.lnx.map); conf[(addr, size)] keeps the
    best confidence per retail function (None when the map has no confidence column)."""
    n = 0
    for line in open(path):
        if line.startswith('#') or not line.strip():
            continue
        f = line.rstrip('\n').split('\t') if '\t' in line else line.split()
        if len(f) < 3 or not f[0].startswith('0x'):   # evidence text may wrap onto its own line
            continue
        c = float(f[3]) if len(f) > 3 and f[3] else None
        if c is not None and c < min_conf:
            continue
        v = (int(f[0], 16), int(f[2]))
        if not v[1]:
            continue
        if v not in names[f[1]]:
            names[f[1]].append(v)
            n += 1
        if v not in conf or (c is not None and (conf[v] is None or c > conf[v])):
            conf[v] = c
    return n


def load_retail(path, maps=(), min_conf=0.0):
    with open(path, 'rb') as f:
        e = ELFFile(f)
        segs = []
        for s in e.iter_sections():
            if s['sh_type'] == 'SHT_PROGBITS' and s['sh_flags'] & 0x4 and s['sh_addr']:
                segs.append((s['sh_addr'], s.data()))
        text = e.get_section_by_name('.text')
        names = collections.defaultdict(list)
        conf = {}
        for tn in ('.symtab', '.dynsym'):
            t = e.get_section_by_name(tn)
            if t is None:
                continue
            for sym in t.iter_symbols():
                if sym['st_info']['type'] == 'STT_FUNC' and sym['st_size'] and sym['st_shndx'] != 'SHN_UNDEF':
                    v = (sym['st_value'], sym['st_size'])
                    if v not in names[sym.name]:
                        names[sym.name].append(v)
                    conf[v] = 1.0
        for m in maps:
            load_map(m, names, conf, min_conf)
        return dict(text=text.data(), base=text['sh_addr'], segs=segs, names=names, conf=conf)


def retail_bytes(R, addr, size):
    for a, d in R['segs']:
        if a <= addr and addr + size <= a + len(d):
            return d[addr - a:addr - a + size]
    return None


def mask_external_branches(code, mask, start):
    n = 0
    for ins in _cs.disasm(code, start):
        if not (ins.group(capstone.CS_GRP_JUMP) or ins.group(capstone.CS_GRP_CALL)):
            continue
        ops = ins.operands
        if len(ops) != 1 or ops[0].type != capstone.x86.X86_OP_IMM:
            continue
        tgt = ops[0].imm
        if start <= tgt < start + len(code):
            continue
        rel = ins.address - start
        width = 1 if ins.size == 2 else 4
        for k in range(rel + ins.size - width, rel + ins.size):
            mask[k] = 0
        n += 1
    return n


def obj_functions(path):
    with open(path, 'rb') as f:
        e = ELFFile(f)
        secs = {}
        for i, s in enumerate(e.iter_sections()):
            if s['sh_type'] == 'SHT_PROGBITS' and s['sh_flags'] & 0x4:
                secs[i] = (s.name, s.data())
        relocs = collections.defaultdict(list)
        for s in e.iter_sections():
            if isinstance(s, RelocationSection) and s['sh_info'] in secs:
                for r in s.iter_relocations():
                    relocs[s['sh_info']].append((r['r_offset'], r['r_info_type']))
        symtab = e.get_section_by_name('.symtab')
        out = []
        for sym in symtab.iter_symbols():
            if sym['st_info']['type'] != 'STT_FUNC' or sym['st_size'] == 0:
                continue
            idx = sym['st_shndx']
            if not isinstance(idx, int) or idx not in secs:
                continue
            start, size = sym['st_value'], sym['st_size']
            secname, data = secs[idx]
            code = bytes(data[start:start + size])
            mask = bytearray(b'\x01' * size)
            for off, typ in relocs[idx]:
                if start <= off < start + size:
                    lo = off - start - (2 if typ in (R_386_GOT32, R_386_GOT32X) else 0)
                    for k in range(max(lo, 0), min(off - start + 4, size)):
                        mask[k] = 0
            mask_external_branches(code, mask, start)
            out.append(dict(name=sym.name, section=secname, size=size, code=code, mask=bytes(mask),
                            bind=sym['st_info']['bind']))
        return out


def literal_runs(code, mask):
    runs, i, n = [], 0, len(code)
    while i < n:
        if mask[i]:
            j = i
            while j < n and mask[j]:
                j += 1
            runs.append((i, j))
            i = j
        else:
            i += 1
    return runs


def masked_eq(seg, code, mask):
    return len(seg) == len(code) and all(seg[k] == code[k] or not mask[k] for k in range(len(code)))


def find_all(text, code, mask, limit=4):
    runs = literal_runs(code, mask)
    if not runs:
        return []
    a0, a1 = max(runs, key=lambda r: r[1] - r[0])
    anchor = code[a0:a1]
    hits, pos = [], text.find(anchor)
    n = len(code)
    while pos != -1 and len(hits) < limit:
        b = pos - a0
        if b >= 0 and b + n <= len(text) and all(text[b + k] == code[k] for r in runs for k in range(*r)):
            hits.append(b)
        pos = text.find(anchor, pos + 1)
    return hits


def mnems(code):
    return [i.mnemonic for i in _cs_plain.disasm(code, 0)]


def classify(a, b):
    ma, mb = mnems(a), mnems(b)
    if ma == mb:
        return 'same_ops'
    r = difflib.SequenceMatcher(None, ma, mb, autojunk=False).ratio() if len(ma) + len(mb) < 6000 else 0
    return 'near' if r >= 0.9 else 'different'


def iter_objs(args):
    for a in args:
        if os.path.isdir(a):
            for dp, dn, fn in os.walk(a):
                for f in sorted(fn):
                    if f.endswith('.o'):
                        yield os.path.join(dp, f)
        else:
            yield a


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--json')
    ap.add_argument('--quiet', action='store_true')
    ap.add_argument('--no-search', action='store_true', help='skip name-independent search')
    ap.add_argument('--retail-map', action='append', default=[],
                    help='extra retail names for stripped modules: <mod>.lnx.map (with confidence) '
                         'or <mod>.lnx.retail.map (ADDR NAME SIZE)')
    ap.add_argument('--min-confidence', type=float, default=0.0,
                    help='ignore map names below this confidence (survey tiers: high >= 0.9)')
    ap.add_argument('--high', type=float, default=0.9, help='confidence of the high tier for the summary')
    ap.add_argument('retail')
    ap.add_argument('objs', nargs='+')
    a = ap.parse_args()
    R = load_retail(a.retail, a.retail_map, a.min_confidence)
    seen = {}
    rows = []
    for o in iter_objs(a.objs):
        for fn in obj_functions(o):
            key = fn['name'] if fn['bind'] != 'STB_LOCAL' else (fn['name'], fn['code'], fn['mask'])
            if key in seen:
                continue
            seen[key] = True
            cands = R['names'].get(fn['name'], [])
            st, cls, at, key_at = 'unnamed', None, None, None
            if cands:
                st = 'named_diff'
                best = None
                for addr, size in cands:
                    rb = retail_bytes(R, addr, size)
                    if rb is None:
                        continue
                    if size == fn['size'] and masked_eq(rb, fn['code'], fn['mask']):
                        st, at, key_at = 'exact', addr, (addr, size)
                        break
                    if best is None or abs(size - fn['size']) < abs(best[1] - fn['size']):
                        best = (addr, size, rb)
                if st != 'exact' and best is not None:
                    at, key_at = best[0], best[:2]
                    cls = ('sizediff_' if best[1] != fn['size'] else '') + classify(fn['code'], best[2])
            found = None
            if st != 'exact' and not a.no_search:
                found = bool(find_all(R['text'], fn['code'], fn['mask'], limit=1))
            rows.append(dict(obj=os.path.basename(o), name=fn['name'], size=fn['size'], section=fn['section'],
                             status=st, cls=cls, retail=hex(at) if at else None,
                             conf=R['conf'].get(key_at) if key_at else None,
                             found=True if st == 'exact' else found))
    if a.json:
        json.dump(rows, open(a.json, 'w'), indent=0)

    named = [r for r in rows if r['status'] != 'unnamed']
    ex = [r for r in named if r['status'] == 'exact']
    def pct(x, y):
        return 100.0 * x / y if y else 0.0
    nb = sum(r['size'] for r in named); eb = sum(r['size'] for r in ex)
    anyf = [r for r in rows if r['found']]
    print(f"objects funcs={len(rows)} named_in_retail={len(named)} "
          f"exact={len(ex)} ({pct(len(ex), len(named)):.1f}%) bytes {eb}/{nb} ({pct(eb, nb):.1f}%) | "
          f"found_anywhere={len(anyf)}/{len(rows)} ({pct(len(anyf), len(rows)):.1f}%)")
    retail_funcs = {v for lst in R['names'].values() for v in lst}
    rb = sum(s for _, s in retail_funcs)
    print(f"retail funcs={len(retail_funcs)} bytes={rb}; exact-matched retail bytes={eb} ({pct(eb, rb):.1f}%)")
    if a.retail_map:
        hi = [r for r in named if r['conf'] is not None and r['conf'] >= a.high]
        he = [r for r in hi if r['status'] == 'exact']
        hb = sum(r['size'] for r in hi); heb = sum(r['size'] for r in he)
        print(f"high-confidence names (>= {a.high}): named={len(hi)} exact={len(he)} "
              f"({pct(len(he), len(hi)):.1f}%) bytes {heb}/{hb} ({pct(heb, hb):.1f}%)")
    if not a.quiet:
        for lo, hi in ((0, 16), (16, 64), (64, 256), (256, 1024), (1024, 1 << 30)):
            sub = [r for r in named if lo <= r['size'] < hi]
            if sub:
                e2 = [r for r in sub if r['status'] == 'exact']
                print(f"  size [{lo},{hi}) named={len(sub)} exact={len(e2)} ({pct(len(e2), len(sub)):.1f}%)")
        c = collections.Counter(r['cls'] for r in named if r['status'] != 'exact')
        print('  misses by class:', dict(c))
        per = collections.defaultdict(lambda: [0, 0, 0, 0])
        for r in named:
            p = per[r['obj']]
            p[0] += 1; p[2] += r['size']
            if r['status'] == 'exact':
                p[1] += 1; p[3] += r['size']
        full = sum(1 for p in per.values() if p[0] == p[1])
        print(f"  objects with every named function exact: {full}/{len(per)}")


if __name__ == '__main__':
    main()
