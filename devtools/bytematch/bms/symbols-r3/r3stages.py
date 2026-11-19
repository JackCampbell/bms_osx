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
            if code is None or sum(mask) < 4:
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


_near = crefanchor.near


def near(T, R, rf, pats, out, chain, stats):
    exact_order(T, R, rf, pats, out, chain, stats)
    _near(T, R, rf, pats, out, chain, stats)


if not getattr(crefanchor, '_r3_hooked', False):
    crefanchor.near = near
    crefanchor._r3_hooked = True
