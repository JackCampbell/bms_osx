"""Anchors from a compiled reference (cref.py) against a stripped retail ELF.

The reference is linked with --emit-relocs, so every relocated field of a reference function is
known. Stages, each only for target functions not yet paired:

  cref-exact    masked bytes identical (relocated fields, the 2 opcode bytes before GOT32, and
                branches leaving the function wildcarded), same size, unique both ways
  cref-canon    identical normalized instruction stream (alignment nops dropped, internal branches as
                instruction indices, masked operands wildcarded), unique both ways
  cref-sameops  identical instruction shapes (mnemonics, registers, addressing modes) with different
                displacements/immediates: field-offset or constant drift; unique both ways, >= 12
                instructions, sizes within 10%
  cref-order    equal-length gaps between consecutive monotone anchors (link order = VPC $File order,
                functions of a TU stay together), paired in order when sizes agree
  cref-near     remaining gap functions whose mnemonic sequences are >= 90% similar (mutual best)

-> {target addr: (ref addr, conf, method, evidence)}"""
import bisect, collections, os, re
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
import bmscfg, cref
from gccanchor import _mask_branches, canon, alias_key

R_386_GOT32, R_386_GOT32X = 3, 43
MIN_FIXED = 8
SAMEOPS_MIN_INSNS = 12
ORDER_MAX_GAP = 12
NEAR_RATIO, NEAR_MARGIN, NEAR_MAX_GAP = 0.9, 0.05, 40


def reloc_offsets(path):
    """Virtual address -> relocation type for every relocation applied to executable sections."""
    out = {}
    with open(path, 'rb') as f:
        e = ELFFile(f)
        secs = list(e.iter_sections())
        for s in secs:
            if not isinstance(s, RelocationSection) or s['sh_info'] == 0:
                continue
            tgt = secs[s['sh_info']]
            if not tgt['sh_flags'] & 0x4:
                continue
            for r in s.iter_relocations():
                out[r['r_offset']] = r['r_info_type']
    return out


def map_objects(path):
    """Link map -> sorted [(start, end, object)] for .text input sections."""
    rows = []
    pend = None
    pat = re.compile(r'^\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+)\s*$')
    for line in open(path, errors='replace'):
        m = re.match(r'^ (\.text\S*)(.*)$', line)
        if m:
            rest = m.group(2)
            m2 = pat.match(rest) if rest.strip() else None
            if m2:
                rows.append((int(m2.group(1), 16), int(m2.group(2), 16), m2.group(3)))
                pend = None
            else:
                pend = m.group(1)
            continue
        if pend:
            m2 = pat.match(line)
            if m2:
                rows.append((int(m2.group(1), 16), int(m2.group(2), 16), m2.group(3)))
            pend = None
    out = []
    for a, n, f in rows:
        if n == 0 or a == 0:
            continue
        f = re.sub(r'^.*/lib/', '', f)
        f = re.sub(r'^obj_[^/]+/', '', f)
        out.append((a, a + n, f))
    out.sort()
    return out


def obj_of(R, path):
    secs = map_objects(path + '.map')
    starts = [s for s, _, _ in secs]
    res = {}
    for a in R.funcs:
        i = bisect.bisect_right(starts, a) - 1
        if i >= 0 and a < secs[i][1]:
            res[a] = secs[i][2]
    return res


def load(mod):
    """Compiled reference of `mod` as a matcher reference image (names, objects, relocation masks)."""
    from elf_img import ELFImage
    p = cref.path(mod)
    R = ELFImage(p)
    R.prepare()
    R.as_reference()
    R.obj_of = obj_of(R, p)
    R.relocs = reloc_offsets(p)
    return R, p


def pattern(R, f):
    code = R.read(f.start, f.size)
    if not code or len(code) != f.size:
        return None, None
    mask = bytearray(b'\1' * f.size)
    for off in range(f.start, f.start + f.size):
        typ = R.relocs.get(off)
        if typ is None:
            continue
        lo = off - f.start - (2 if typ in (R_386_GOT32, R_386_GOT32X) else 0)
        for k in range(max(lo, 0), min(off - f.start + 4, f.size)):
            mask[k] = 0
    _mask_branches(code, mask)
    return code, bytes(mask)


def _runs(mask):
    runs, i, n = [], 0, len(mask)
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


def exact(T, R, pats, todo_t, todo_r):
    by_size = collections.defaultdict(list)
    for a in todo_t:
        by_size[T.funcs[a].size].append(a)
    tbytes = {}
    idx_cache = {}
    t_hits = collections.defaultdict(set)
    r_hits = {}
    for r in todo_r:
        code, mask = pats[r]
        if code is None or sum(mask) < MIN_FIXED:
            continue
        n = len(code)
        cands = by_size.get(n)
        if not cands:
            continue
        runs = _runs(mask)
        x, y = max(runs, key=lambda q: q[1] - q[0])
        key = (n, x, y)
        idx = idx_cache.get(key)
        if idx is None:
            idx = collections.defaultdict(list)
            for a in cands:
                b = tbytes.get(a)
                if b is None:
                    b = tbytes[a] = T.read(a, n)
                idx[b[x:y]].append(a)
            idx_cache[key] = idx
        found = [a for a in idx.get(code[x:y], ()) if all(tbytes[a][p:q] == code[p:q] for p, q in runs)]
        if found:
            r_hits[r] = found
            for a in found:
                t_hits[a].add(r)
    return t_hits, r_hits


def _unique_pairs(t_hits, r_hits, R):
    out = {}
    for r, ts in r_hits.items():
        if len(ts) != 1:
            continue
        t = ts[0]
        rs = t_hits[t]
        if len(rs) == 1 or len({alias_key(R.funcs[x].mangled or f'@{x}') for x in rs}) == 1:
            out[t] = r
    return out


def _canon_index(img, addrs, mask_of=None):
    shapes, full = {}, {}
    by = collections.defaultdict(list)
    for a in addrs:
        f = img.funcs[a]
        if f.size < 12:
            continue
        if mask_of is not None:
            code, mask = mask_of[a]
            c = canon(code, mask) if code else None
        else:
            c = canon(img.read(a, f.size))
        if not c:
            continue
        sh = tuple(s for s, _ in c)
        full[a] = c
        by[sh].append(a)
    return by, full


def anchors(mod, T, R, seeds=None):
    """seeds: {target addr: mangled} already named (e.g. _srv anchors); they join the order chain."""
    seeds = seeds or {}
    rf = {a: f for a, f in R.funcs.items() if R.text['addr'] <= a < R.text['addr'] + R.text['size']}
    pats = {a: pattern(R, f) for a, f in rf.items()}
    out = {}
    stats = collections.Counter()
    todo_t = set(T.funcs)
    todo_r = set(rf)
    t_hits, r_hits = exact(T, R, pats, todo_t, todo_r)
    for t, r in _unique_pairs(t_hits, r_hits, R).items():
        out[t] = (r, 0.99, 'cref-exact', [f'exact bytes vs compiled {R.funcs[r].mangled or hex(r)} '
                                          f'({R.funcs[r].size} B, relocs masked) in {R.obj_of.get(r, "?")}'])
    stats['exact'] = len(out)
    stats['exact-ambiguous-t'] = sum(1 for t, rs in t_hits.items() if t not in out)
    done_r = {v[0] for v in out.values()}
    amb_t = set(t_hits) - set(out)
    amb_r = set(r_hits) - done_r
    # canon / same-ops: unique on both sides among functions not yet paired or exactly ambiguous
    tl = [a for a in T.funcs if a not in out and a not in amb_t]
    rl = [a for a in rf if a not in done_r and a not in amb_r]
    tby, tfull = _canon_index(T, tl)
    rby, rfull = _canon_index(R, rl, pats)
    for sh, rs in rby.items():
        ts = tby.get(sh)
        if not ts or len(ts) != 1 or len(rs) != 1:
            continue
        t, r = ts[0], rs[0]
        ok = all(x[1] is None or x[1] == y[1] for x, y in zip(rfull[r], tfull[t]))
        if ok:
            out[t] = (r, 0.97, 'cref-canon', [f'same normalized code as compiled {R.funcs[r].mangled or hex(r)} '
                                              f'in {R.obj_of.get(r, "?")}'])
            stats['canon'] += 1
            continue
        if len(rfull[r]) >= SAMEOPS_MIN_INSNS:
            a, b = T.funcs[t].size, R.funcs[r].size
            if min(a, b) / max(a, b) >= 0.9:
                nd = sum(1 for x, y in zip(rfull[r], tfull[t]) if x[1] is not None and x[1] != y[1])
                out[t] = (r, 0.9, 'cref-sameops', [f'same instruction shapes as compiled {R.funcs[r].mangled or hex(r)} '
                                                   f'({len(rfull[r])} insns, {nd} with other operands) in {R.obj_of.get(r, "?")}'])
                stats['sameops'] += 1
    # order: monotone chain through anchors (+ seeds resolved by name) and equal-length gaps
    by_name = {}
    for a, f in rf.items():
        if f.mangled:
            by_name.setdefault(f.mangled, a)
    chain = {t: v[0] for t, v in out.items()}
    used = set(chain.values())
    for t, mg in seeds.items():
        r = by_name.get(mg)
        if t not in chain and r is not None and r not in used:
            chain[t] = r
            used.add(r)
    stats['order-chain-input'] = len(chain)
    mono = _monotone(chain)
    # exact hits with several candidates: keep the one candidate between the neighbouring anchors
    mt = [t for t, _ in mono]
    for t in sorted(amb_t):
        if t in out:
            continue
        k = bisect.bisect_left(mt, t)
        if k == 0 or k == len(mt):
            continue
        lo, hi = mono[k - 1][1], mono[k][1]
        cs = [r for r in t_hits[t] if lo < r < hi and r not in used]
        if len(cs) == 1 and sum(1 for x in r_hits[cs[0]] if mt[k - 1] < x < mt[k]) == 1:
            r = cs[0]
            out[t] = (r, 0.97, 'cref-exact', [f'exact bytes vs compiled {R.funcs[r].mangled or hex(r)} '
                                              f'({R.funcs[r].size} B, relocs masked) in {R.obj_of.get(r, "?")}; '
                                              f'{len(t_hits[t])} identical candidates, chosen by link order'])
            chain[t] = r
            used.add(r)
            stats['exact-by-order'] += 1
    mono = _monotone(chain)
    stats['order-chain-monotone'] = len(mono)
    tst = sorted(T.funcs)
    rst = sorted(rf)
    paired_r = set(chain.values())
    for (t0, r0), (t1, r1) in zip(mono, mono[1:]):
        i0, i1 = bisect.bisect_right(tst, t0), bisect.bisect_left(tst, t1)
        j0, j1 = bisect.bisect_right(rst, r0), bisect.bisect_left(rst, r1)
        gt = [a for a in tst[i0:i1] if a not in chain]
        gr = [a for a in rst[j0:j1] if a not in paired_r]
        if not gt or len(gt) != len(gr) or len(gt) > ORDER_MAX_GAP:
            if gt:
                stats['order-gap-skipped'] += 1
            continue
        ratios = [min(T.funcs[x].size, R.funcs[y].size) / max(T.funcs[x].size, R.funcs[y].size, 1) for x, y in zip(gt, gr)]
        if min(ratios) < 0.5:
            stats['order-gap-size-mismatch'] += 1
            continue
        conf = 0.85 if min(ratios) >= 0.8 else 0.75
        for (x, y), q in zip(zip(gt, gr), ratios):
            if x in out:
                continue
            out[x] = (y, conf, 'cref-order', [f'gap of {len(gt)} between ordered anchors; compiled '
                                              f'{R.funcs[y].mangled or hex(y)} in {R.obj_of.get(y, "?")}, size '
                                              f'{T.funcs[x].size} vs {R.funcs[y].size}'])
            stats['order'] += 1
    near(T, R, rf, pats, out, chain, stats)
    return out, dict(stats)


def _mnems(img, a, pats=None):
    if pats is not None:
        code, mask = pats[a]
        c = canon(code, mask) if code else None
    else:
        c = canon(img.read(a, img.funcs[a].size))
    return [s[0] for s, _ in c] if c else None


def near(T, R, rf, pats, out, chain, stats):
    """cref-near: inside the gaps left between monotone anchors, pair functions whose mnemonic sequences
    are >= NEAR_RATIO similar (mutual best, margin NEAR_MARGIN): drifted functions of the same TU."""
    import difflib
    for t, v in out.items():
        chain.setdefault(t, v[0])
    mono = _monotone(chain)
    tst, rst = sorted(T.funcs), sorted(rf)
    paired_r = set(chain.values())
    tm, rm = {}, {}
    for (t0, r0), (t1, r1) in zip(mono, mono[1:]):
        i0, i1 = bisect.bisect_right(tst, t0), bisect.bisect_left(tst, t1)
        j0, j1 = bisect.bisect_right(rst, r0), bisect.bisect_left(rst, r1)
        gt = [a for a in tst[i0:i1] if a not in chain and T.funcs[a].size >= 16]
        gr = [a for a in rst[j0:j1] if a not in paired_r and R.funcs[a].size >= 16]
        if not gt or not gr or len(gt) > NEAR_MAX_GAP or len(gr) > NEAR_MAX_GAP:
            continue
        sc = {}
        for x in gt:
            for y in gr:
                a, b = T.funcs[x].size, R.funcs[y].size
                if min(a, b) / max(a, b) < 0.7:
                    continue
                if x not in tm:
                    tm[x] = _mnems(T, x)
                if y not in rm:
                    rm[y] = _mnems(R, y, pats)
                if not tm[x] or not rm[y] or len(tm[x]) < 8:
                    continue
                sc[(x, y)] = difflib.SequenceMatcher(None, tm[x], rm[y], autojunk=False).ratio()
        for (x, y), s in sc.items():
            if s < NEAR_RATIO:
                continue
            alt_x = max((v for (p, q), v in sc.items() if p == x and q != y), default=0)
            alt_y = max((v for (p, q), v in sc.items() if q == y and p != x), default=0)
            if s - max(alt_x, alt_y) < NEAR_MARGIN or x in out:
                continue
            out[x] = (y, 0.8, 'cref-near', [f'mnemonic sequence {s:.2f} similar to compiled {R.funcs[y].mangled or hex(y)} '
                                            f'in {R.obj_of.get(y, "?")} (next {max(alt_x, alt_y):.2f}), between ordered '
                                            f'anchors'])
            stats['near'] += 1


def _monotone(chain):
    ts = sorted(chain)
    seq = [chain[t] for t in ts]
    return [(ts[i], seq[i]) for i in _lis(seq)]


def _lis(seq):
    """Indices of a longest strictly increasing subsequence."""
    tails, tidx, prev = [], [], [-1] * len(seq)
    for i, x in enumerate(seq):
        k = bisect.bisect_left(tails, x)
        if k == len(tails):
            tails.append(x); tidx.append(i)
        else:
            tails[k] = x; tidx[k] = i
        prev[i] = tidx[k - 1] if k else -1
    out, i = [], tidx[-1] if tidx else -1
    while i >= 0:
        out.append(i)
        i = prev[i]
    return out[::-1]


if __name__ == '__main__':
    import sys, json, time
    from elf_img import ELFImage
    for mod in sys.argv[1:]:
        t0 = time.time()
        T = ELFImage(bmscfg.lnx(mod))
        R, p = load(mod)
        res, st = anchors(mod, T, R)
        tb = sum(f.size for f in T.funcs.values())
        nb = sum(T.funcs[a].size for a in res)
        print(json.dumps(dict(module=mod, target_funcs=len(T.funcs), ref_funcs=len(R.funcs), anchored=len(res),
                              pct_bytes=round(100 * nb / tb, 1), stats=st, secs=round(time.time() - t0))), flush=True)
