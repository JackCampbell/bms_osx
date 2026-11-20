"""Extra compiled-reference anchor stage for round 3, hooked into crefanchor before cref-near.

cref-exact-order: identical copies (per-TU template COMDATs, same-offset this-adjusting thunks, empty
virtuals) are ambiguous module-wide, so cref-exact leaves them. Inside one gap between consecutive
monotone anchors with as many unpaired functions on both sides, reference functions with identical
masked bytes form a group; when the group's retail matches in that gap are exactly as many as the
group, match nothing else there and sit at the same indices in the gap, they pair in address order
(bms-render's pairorder.py did this per object). Without the equal-gap and equal-index conditions the
withheld-_srv test measured 87.6% on engine.so (a class missing on one side shifts every later copy).
"""
import bisect, collections
import crefanchor

MAX_GAP = 400
# `sub/add $N,4(%esp)` opens a this-adjusting thunk: its only distinguishing field, the jump target, is
# masked, so copies can't be told apart here; r3post.py names thunks from their jump targets instead.
THUNK_PREFIX = {b'\x81\x6c\x24\x04', b'\x83\x6c\x24\x04', b'\x81\x44\x24\x04', b'\x83\x44\x24\x04'}


def _key(code, mask):
    return bytes(c if m else 0 for c, m in zip(code, mask)), mask


def exact_order(T, R, rf, pats, out, chain, stats):
    for t, v in out.items():
        chain.setdefault(t, v[0])
    mono = crefanchor._monotone(chain)
    tst, rst = sorted(T.funcs), sorted(rf)
    paired_r = set(chain.values())
    tcache = {}
    for (t0, r0), (t1, r1) in zip(mono, mono[1:]):
        i0, i1 = bisect.bisect_right(tst, t0), bisect.bisect_left(tst, t1)
        j0, j1 = bisect.bisect_right(rst, r0), bisect.bisect_left(rst, r1)
        gt = [a for a in tst[i0:i1] if a not in chain]
        gr = [a for a in rst[j0:j1] if a not in paired_r]
        if not gt or not gr or len(gt) > MAX_GAP or len(gr) > MAX_GAP:
            continue
        groups = collections.defaultdict(list)
        for r in gr:
            code, mask = pats[r]
            if code is None or sum(mask) < 4 or code[:4] in THUNK_PREFIX:
                continue
            groups[_key(code, mask)].append(r)
        hits = {}
        for (kc, mask), rs in groups.items():
            n = len(mask)
            ts = []
            for t in gt:
                if T.funcs[t].size != n:
                    continue
                b = tcache.get(t)
                if b is None:
                    b = tcache[t] = T.read(t, n)
                if b and all(not m or b[i] == kc[i] for i, m in enumerate(mask)):
                    ts.append(t)
            hits[(kc, mask)] = ts
        claimed = collections.Counter(t for ts in hits.values() for t in ts)
        if len(gt) != len(gr):
            stats['exact-order-gap-unequal'] += 1
            continue
        ti, ri = {t: i for i, t in enumerate(gt)}, {r: i for i, r in enumerate(gr)}
        for k, rs in groups.items():
            ts = hits[k]
            if not ts or len(ts) != len(rs) or any(claimed[t] != 1 for t in ts):
                continue
            if any(ti[t] != ri[r] for t, r in zip(sorted(ts), sorted(rs))):
                stats['exact-order-index-mismatch'] += 1
                continue
            for t, r in zip(sorted(ts), sorted(rs)):
                if t in out:
                    continue
                out[t] = (r, 0.95 if len(rs) > 1 else 0.97, 'cref-exact-order',
                          [f'exact bytes vs compiled {R.funcs[r].mangled or hex(r)} ({R.funcs[r].size} B, relocs '
                           f'masked) in {R.obj_of.get(r, "?")}; {len(rs)} identical copies in this gap, paired in '
                           f'address order'])
                chain[t] = r
                stats['exact-order'] += 1
        paired_r = set(chain.values())


R_386_GOTOFF = 9
LIT_MAX = 48


def _rodata_str(img, a):
    ro = img.sec.get('.rodata')
    if not ro or not ro['addr'] <= a < ro['addr'] + ro['size']:
        return None
    b = img.read(a, min(LIT_MAX, ro['addr'] + ro['size'] - a)) or b''
    return b.split(b'\0', 1)[0]


def literals(T, R, r, t):
    """Strings and .LC constants a reference function reads through GOTOFF fields, and what the retail
    function reads at the same field offsets: (ours, retail), None where the field isn't a .rodata address."""
    f = R.funcs[r]
    ours, theirs = [], []
    for off in range(f.start, f.start + f.size - 3):
        if R.relocs.get(off) != R_386_GOTOFF:
            continue
        k = off - f.start
        ours.append(_rodata_str(R, (R.got_base + R.u32(off)) & 0xffffffff))
        theirs.append(_rodata_str(T, (T.got_base + T.u32(t + k)) & 0xffffffff) if T.got_base else None)
    return ours, theirs


def lit_sig(R, r):
    f = R.funcs[r]
    return tuple(_rodata_str(R, (R.got_base + R.u32(off)) & 0xffffffff)
                 for off in range(f.start, f.start + f.size - 3) if R.relocs.get(off) == R_386_GOTOFF)


def lit_agree(T, R, r, t):
    ours, theirs = literals(T, R, r, t)
    return all(o is None or o == x for o, x in zip(ours, theirs))


_exact = crefanchor.exact


def exact(T, R, pats, todo_t, todo_r):
    """cref-exact with a literal tie-break: masked bytes can't separate copies that differ only in a string
    (message maps, ClientClassInit, DataMapInit) or a float constant. Where a reference function's exact hits
    are several retail functions, or a retail function's are several reference functions, keep the
    candidates whose literals agree, if any do."""
    t_hits, r_hits = _exact(T, R, pats, todo_t, todo_r)
    if not getattr(T, 'got_base', None) or not getattr(R, 'got_base', None):
        return t_hits, r_hits
    st = crefanchor._r3_lit_stats = collections.Counter()
    for r, ts in list(r_hits.items()):
        if len(ts) > 1 and lit_sig(R, r):
            keep = [t for t in ts if lit_agree(T, R, r, t)]
            if keep and len(keep) < len(ts):
                r_hits[r] = keep
                st['r-side-narrowed'] += 1
    t_hits = collections.defaultdict(set)
    for r, ts in r_hits.items():
        for t in ts:
            t_hits[t].add(r)
    for t, rs in list(t_hits.items()):
        if len(rs) > 1:
            keep = {r for r in rs if lit_sig(R, r) and lit_agree(T, R, r, t)}
            if keep and len(keep) < len(rs):
                for r in rs - keep:
                    r_hits[r] = [x for x in r_hits[r] if x != t]
                    if not r_hits[r]:
                        del r_hits[r]
                t_hits[t] = keep
                st['t-side-narrowed'] += 1
    return t_hits, r_hits


_near = crefanchor.near


def near(T, R, rf, pats, out, chain, stats):
    exact_order(T, R, rf, pats, out, chain, stats)
    _near(T, R, rf, pats, out, chain, stats)


STRONG = ('cref-exact', 'cref-canon', 'cref-exact-order')


def pool_overrides(mt, srv, pairs):
    """srv-pool names come from identical code in any _srv module; for code the _srv modules don't share
    (shaderapidx9 getters, UI stubs) that pairs unrelated small functions (`CTraceListData::IsEmpty` on a
    CHardwareConfig getter). A module-unique match against this module's own compiled code wins."""
    from gccanchor import alias_key
    out = dict(srv)
    for t, (r, conf, meth, ev) in pairs.items():
        s = out.get(t)
        if s is None or s[3] != 'srv-pool' or not meth.startswith(STRONG):
            continue
        ours = mt.M.funcs[r].mangled or ''
        if alias_key(ours.lstrip('_')) == alias_key(s[0].lstrip('_')):
            continue
        del out[t]
        ev.append(f'overrides srv-pool name {s[0]} (identical code in a _srv module, not this module\'s)')
        mt.stats['r3-srv-pool-overridden'] += 1
    return out


_run_lnx = None


def run_lnx(self, obj_hits=None, use_vtables=True, use_symbols=True, use_objs=True, srv=None, pairs=None):
    if srv and pairs:
        srv = pool_overrides(self, srv, pairs)
    return _run_lnx(self, obj_hits=obj_hits, use_vtables=use_vtables, use_symbols=use_symbols, use_objs=use_objs,
                    srv=srv, pairs=pairs)


if not getattr(crefanchor, '_r3_hooked', False):
    import lnx_match
    crefanchor.near = near
    crefanchor.exact = exact
    _run_lnx = lnx_match.LMatcher.run_lnx
    lnx_match.LMatcher.run_lnx = run_lnx
    crefanchor._r3_hooked = True
