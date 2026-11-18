"""Itanium-to-Itanium matching: stripped Linux ELF target vs symbolized macOS i386 reference.

Adds to match.Matcher:
  * symbol anchors (target .symtab/.dynsym names, exact mangled-name lookup in the reference);
  * vtable mapping per class segment (the slots a class introduces past its primary base), which
    tolerates virtuals added to base classes, plus override checks on both sides;
  * names for target-only classes from their ancestors' slot methods (Class::method, synthesized
    mangled name when the substitution table allows it).
"""
import collections, re
from match import Matcher, tokens, norm_mac_cls
from common import demangle_elf, split_params, qualname

PURE = ('__cxa_pure_virtual', '___cxa_pure_virtual', '__cxa_deleted_virtual', '___cxa_deleted_virtual')


_ext_cache = {}


def cls_name(img, b):
    if b is None:
        return None
    if isinstance(b, tuple):
        n = '_' + b[1].lstrip('_')
        if n not in _ext_cache:
            d = demangle_elf([n])[0]
            _ext_cache[n] = d[len('typeinfo for '):] if d.startswith('typeinfo for ') else None
        return _ext_cache[n]
    return img.typeinfo.get(b)


class ClassInfo:
    """Primary vtables, primary-base chains, slot ownership for one image."""

    def __init__(self, img, kind):
        self.img, self.kind = img, kind
        self.prim = {}
        self.sec = collections.defaultdict(list)
        cnt = collections.Counter((v['cls'], v['offset']) for v in img.vtables)
        for v in img.vtables:
            if cnt[(v['cls'], v['offset'])] != 1:
                continue
            slots = [self._slot(s) for s in v['slots']]
            if v['offset'] == 0:
                self.prim[v['cls']] = slots
            else:
                self.sec[v['cls']].append((v['offset'], slots))
        self._chain = {}
        self._bcache = {}

    def _slot(self, s):
        if self.kind == 'elf':
            if isinstance(s, tuple):
                return ('ext', s[1])
            return s
        a, bind = s
        if a is not None:
            return a
        return ('ext', bind) if bind else None

    def primary_base(self, c):
        if c in self._bcache:
            return self._bcache[c]
        ti = self.img.ti_of_cls.get(c)
        r = None
        if ti is not None:
            for b, off, virt in self.img.ti_bases.get(ti, []):
                if off == 0 and not virt:
                    r = cls_name(self.img, b)
                    break
        self._bcache[c] = r
        return r

    def chain(self, c):
        if c in self._chain:
            return self._chain[c]
        out, seen = [c], {c}
        b = self.primary_base(c)
        while b and b not in seen:
            out.append(b)
            seen.add(b)
            b = self.primary_base(b)
        self._chain[c] = out
        return out

    def L(self, c):
        v = self.prim.get(c)
        return len(v) if v is not None else None

    def owner(self, c, i):
        """Highest class in c's primary chain whose primary vtable has the same function at slot i."""
        f = self.prim[c][i]
        own = c
        for b in self.chain(c)[1:]:
            v = self.prim.get(b)
            if v is None:
                continue
            if i < len(v) and v[i] == f:
                own = b
            else:
                break
        return own


def method_part(dem):
    """'A::B::meth(int) const' -> ('meth', '(int) const'); None for thunks/odd names."""
    if not dem or 'thunk to' in dem or '(' not in dem:
        return None
    name, params = split_params(dem)
    tail = dem[len(name):]
    q = qualname(dem)
    if '::' not in q:
        return None
    return q.rsplit('::', 1)[1], tail


def _src(n):
    return f'{len(n)}{n}'


def rename_mangled(mangled, newcls):
    """Re-scope an Itanium method name to class `newcls` (simple identifiers only). None if unsafe."""
    m = mangled.lstrip('_')
    if not m.startswith('ZN') or not re.fullmatch(r'[A-Za-z_]\w*(::[A-Za-z_]\w*)*', newcls):
        return None
    p = 2
    cv = ''
    while p < len(m) and m[p] in 'rVK':
        cv += m[p]; p += 1
    comps = []
    while p < len(m) and m[p].isdigit():
        k = p
        while m[k].isdigit():
            k += 1
        n = int(m[p:k])
        comps.append(m[k:k + n])
        p = k + n
    if p >= len(m) or len(comps) < 1:
        return None
    rest = m[p:]
    # method name may be a ctor/dtor/operator code instead of a source name
    if rest[:2] in ('D0', 'D1', 'D2', 'C1', 'C2'):
        meth = rest[:2]; rest = rest[2:]
        scope = comps
    else:
        if len(comps) < 2:
            return None
        meth = _src(comps[-1]); scope = comps[:-1]
    if not rest.startswith('E'):
        return None
    params = rest[1:]
    if 'S' in re.sub(r'St|Sa|Sb|Ss|Si|So|Sd', '', params):
        return None   # substitutions refer to the old scope components
    return 'ZN' + cv + ''.join(_src(x) for x in newcls.split('::')) + meth + 'E' + params


_SUBST = re.compile(r'S[0-9A-Z]*_')


_prefix_cache = {}


def rescope_mangled(mangled, oldcls, newraw):
    """Re-scope an Itanium member name from class `oldcls` (demangled) to the class whose RTTI type name
    is `newraw` (e.g. '14CEntityFactoryI6CWorldE', 'N4vgui5PanelE'). Handles template classes. None if the
    class prefix cannot be located or the substitution structure would change."""
    m = mangled.lstrip('_')
    if not m.startswith('ZN'):
        return None
    p = 2
    while p < len(m) and m[p] in 'rVK':
        p += 1
    cv, body = m[2:p], m[p:]
    key = (body, oldcls)
    if key not in _prefix_cache:
        cands = [(k, w) for k in range(1, min(len(body), 400)) for w in (False, True)]
        dem = demangle_elf(['_ZTS' + (f'N{body[:k]}E' if w else body[:k]) for k, w in cands])
        _prefix_cache[key] = next((k for (k, w), d in zip(cands, dem) if d == 'typeinfo name for ' + oldcls), None)
    k = _prefix_cache[key]
    if k is None:
        return None
    new = newraw[1:-1] if newraw.startswith('N') and newraw.endswith('E') else newraw
    rest = body[k:]
    if _SUBST.search(re.sub(r'S[tabsiod](?![0-9A-Z]*_)', '', rest)):
        return None   # substitutions may refer to the old class components
    return '_ZN' + cv + new + rest


class LMatcher(Matcher):
    def __init__(self, T, M, tf, mf):
        super().__init__(T, M, tf, mf, crt={})
        import math
        self.ttok = {a: tokens(f, norm_mac_cls) for a, f in tf.items()}
        self.dft = collections.Counter(t for s in self.ttok.values() for t in s)
        N = len(tf) + len(mf)
        self.idf = {}
        for t in set(self.dft) | set(self.dfm):
            w = math.log(N / (self.dft[t] + self.dfm[t]))
            w *= {'m': 0.4, 'k': 0.6, 'c': 0.5, 'o': 0.3}.get(t[0], 1.0)
            self.idf[t] = w
        self.TI = ClassInfo(T, 'elf')
        self.MI = ClassInfo(M, 'mac')
        self.mac_by_mangled = {}
        for a, f in M.funcs.items():
            if f.mangled:
                self.mac_by_mangled.setdefault(f.mangled.lstrip('_'), a)
        for (name, ntype, nsect, ndesc, nvalue) in M.syms:
            if not ntype & 0xe0 and nvalue in M.funcs:
                self.mac_by_mangled.setdefault(name.lstrip('_'), nvalue)
        self._mnames = None

    # target-side names are kept in the 'msvc' field of the base class's record
    def commit_name(self, t, name, conf, method, ev):
        return self.commit(t, None, conf, method, ev, msvc=name)

    def anchor_symbols(self, skip=False):
        for a, f in self.T.funcs.items():
            if not f.mangled or a not in self.tf or a in self.t2m:
                continue
            names = [f.mangled] + []
            m = None
            for n in names:
                m = self.mac_by_mangled.get(n.lstrip('_'))
                if m is not None:
                    break
            if skip:
                continue
            exp = 'export' if a in getattr(self.T, 'exports', {}) else 'symtab'
            if m is not None and self.free_m(m):
                self.commit(a, m, 1.0, 'symbol', [f'{exp} {f.mangled}'], msvc=f.mangled)
            else:
                self.commit_name(a, f.mangled, 1.0, 'symbol', [f'{exp} {f.mangled}' + ('' if m is None else ' (reference name taken)')])

    def anchor_objs_elf(self, hits):
        """hits: {addr: (mangled, src, size, ambiguous, names)} from gccanchor.match."""
        for a, (nm, src, n, amb, names) in hits.items():
            if a not in self.tf or a in self.t2m:
                continue
            if len({x for x in names}) > 1:
                qs = {qualname(d) for d in demangle_elf(names)}
                if len(qs) > 1:
                    self.stats['obj-skip-multiname'] += 1
                    continue
            conf = 0.75 if amb else 0.99
            ev = [f'exact bytes vs {src} ({n} B, relocs masked)' + (' [same bytes elsewhere too]' if amb else '')]
            m = self.mac_by_mangled.get(nm.lstrip('_'))
            if m is not None and self.free_m(m):
                self.commit(a, m, conf, 'objmatch', ev, msvc=nm)
            else:
                self.commit_name(a, nm, conf, 'objmatch-nomac' if m is None else 'objmatch', ev)

    # ---- vtables ----
    def _mac_method(self, cls, j):
        """Method name + param text for reference class `cls` slot j (from it or any descendant)."""
        if self._mnames is None:
            self._mnames = collections.defaultdict(collections.Counter)
            for c, slots in self.MI.prim.items():
                for k, s in enumerate(slots):
                    if isinstance(s, int) and self.M.funcs.get(s) and self.M.funcs[s].name:
                        mp = method_part(self.M.funcs[s].name)
                        if mp:
                            own = self.MI.owner(c, k)
                            for b in self.MI.chain(c):
                                L = self.MI.L(b)
                                if L is not None and k < L:
                                    self._mnames[(b, k)][(mp, s)] += 1
        c = self._mnames.get((cls, j))
        if not c:
            return None
        meths = collections.Counter()
        rep = {}
        for (mp, s), n in c.items():
            meths[mp[0]] += n
            rep.setdefault(mp[0], (mp, s))
        (best, n), *rest = meths.most_common()
        if rest and rest[0][1] == n:
            return None
        return rep[best]

    def _segments(self, c, x):
        """Map target class c's primary slots to reference class x's slots via shared chain boundaries."""
        tch = self.TI.chain(c)
        if x not in tch:
            return None
        k = tch.index(x)
        bounds = [(0, 0)]
        for y in reversed(tch[k:]):
            lt, lm = self.TI.L(y), self.MI.L(y)
            if lt is not None and lm is not None:
                bounds.append((lt, lm))
        bounds = sorted(set(bounds))
        for (a0, b0), (a1, b1) in zip(bounds, bounds[1:]):
            if a1 < a0 or b1 < b0:
                return None
        segs = []
        for (a0, b0), (a1, b1) in zip(bounds, bounds[1:]):
            segs.append((a0, a1, b0, b1))
        return segs

    def _seg_map(self, segs, tslots, mslots, scored):
        mp = {}
        for a0, a1, b0, b1 in segs:
            if a1 - a0 == b1 - b0:
                for i in range(a0, a1):
                    mp[i] = (b0 + i - a0, 1.0)
                continue
            if not scored:
                continue
            best = None
            for mode in ('prefix', 'suffix'):
                n = min(a1 - a0, b1 - b0)
                pairs = [(a0 + i, b0 + i) for i in range(n)] if mode == 'prefix' else \
                    [(a1 - n + i, b1 - n + i) for i in range(n)]
                agree = dis = 0
                for i, j in pairs:
                    if i >= len(tslots) or j >= len(mslots):
                        continue
                    info = self.t2m.get(tslots[i]) if isinstance(tslots[i], int) else None
                    if info is None or info['m'] is None or not isinstance(mslots[j], int):
                        continue
                    if info['m'] == mslots[j]:
                        agree += 1
                    else:
                        dis += 1
                sc = (agree - 3 * dis, mode, pairs, agree, dis)
                if best is None or sc[0] > best[0]:
                    best = sc
            if best and best[3] >= 2 and best[4] == 0:
                for i, j in best[2]:
                    mp[i] = (j, 0.8)
        return mp

    def _derived_mangled(self, rm, rep, c):
        """Mangled name for target class c's override of the reference method rm (at rep)."""
        if not rm:
            return None
        raw = getattr(self.T, 'typeinfo_raw', {}).get(self.T.ti_of_cls.get(c))
        d = self.M.funcs[rep].name or ''
        if raw and '::' in qualname(d) and 'thunk to ' not in d:
            name, _ = split_params(d)
            mg = rescope_mangled(rm, name.rsplit('::', 1)[0], raw)
            if mg:
                return mg
        mg = rename_mangled(rm, c)
        return '_' + mg if mg else None

    def anchor_vtables_itanium(self, scored=False):
        votes = collections.defaultdict(collections.Counter)
        names = collections.defaultdict(collections.Counter)
        why = {}
        TI, MI = self.TI, self.MI
        for c, tslots in TI.prim.items():
            if c in MI.prim:
                x = c
            else:
                x = next((y for y in TI.chain(c)[1:] if y in MI.prim), None)
                if x is None:
                    continue
            segs = self._segments(c, x)
            if not segs:
                self.stats['vt-skip-chain'] += 1
                continue
            mslots = MI.prim[x]
            mp = self._seg_map(segs, tslots, mslots, scored)
            lim = len(tslots) if x == c else (TI.L(x) or 0)
            for i in range(min(lim, len(tslots))):
                ft = tslots[i]
                if not isinstance(ft, int) or ft not in self.tf or i not in mp:
                    continue
                if TI.owner(c, i) != c:
                    continue
                j, w = mp[i]
                if j >= len(mslots):
                    continue
                fm = mslots[j]
                if x == c and isinstance(fm, int) and MI.owner(c, j) == c:
                    votes[ft][fm] += w
                    why.setdefault((ft, fm), f'vtable {c} slot {i}' + (f' (ref slot {j})' if j != i else ''))
                    continue
                # target class overrides; reference has no own function here: derive Class::method
                mm = self._mac_method(x, j)
                if mm is None:
                    continue
                (meth, tail), rep = mm
                dem = f'{c}::{meth}{tail}' if not meth.startswith('~') else f'{c}::~{c.rsplit("::", 1)[-1].split("<")[0]}{tail}'
                rm = self.M.funcs[rep].mangled
                mg = self._derived_mangled(rm, rep, c)
                tag = 'inherits it in the reference' if x == c else f'class absent from reference; slot of {x}'
                names[ft][(mg or dem, dem)] += w
                why.setdefault((ft, (mg or dem, dem)), f'vtable {c} slot {i} overrides {meth} ({tag})')
        for ft, cn in votes.items():
            (fm, w), *rest = cn.most_common()
            if rest and rest[0][1] >= w:
                continue
            if ft in self.t2m:
                self.stats['vt-xcheck-' + ('agree' if self.t2m[ft]['m'] == fm else 'disagree')] += 1
                continue
            self.commit(ft, fm, 0.95 if w >= 1 else 0.85, 'vtable', [why[(ft, fm)]])
        for ft, cn in names.items():
            if ft in self.t2m:
                continue
            (nm, w), *rest = cn.most_common()
            if rest and rest[0][1] >= w:
                continue
            self.commit_name(ft, nm[0], 0.85 if w >= 1 else 0.75, 'vtable-derived', [why[(ft, nm)], f'demangled {nm[1]}'])
        # secondary vtables of classes present on both sides with equal length: slot-by-slot
        for c, lst in TI.sec.items():
            ms = dict(MI.sec.get(c, []))
            for off, tslots in lst:
                mslots = ms.get(off)
                if mslots is None or len(mslots) != len(tslots):
                    continue
                for ft, fm in zip(tslots, mslots):
                    if isinstance(ft, int) and isinstance(fm, int) and ft in self.tf and ft not in self.t2m \
                            and self.free_m(fm):
                        self.commit(ft, fm, 0.9, 'vtable', [f'secondary vtable {c}+{off}'])

    def anchor_srv(self, anchors):
        """anchors: {addr: (mangled, demangled, conf, method, evidence)} from srvport."""
        for a, (mg, dem, conf, meth, ev) in anchors.items():
            if a not in self.tf or a in self.t2m:
                continue
            m = self.mac_by_mangled.get(mg.lstrip('_'))
            if m is not None and self.free_m(m):
                self.commit(a, m, conf, meth, ev, msvc=mg)
            else:
                self.commit_name(a, mg, conf, meth, ev)

    def anchor_pairs(self, pairs):
        """pairs: {target addr: (reference addr, conf, method, evidence)} from crefanchor."""
        for t, (m, conf, meth, ev) in pairs.items():
            if t not in self.tf:
                continue
            if t in self.t2m:
                info = self.t2m[t]
                got = info['msvc'] or (self.M.funcs[info['m']].mangled if info['m'] is not None else '')
                same = info['m'] == m or (got or '').lstrip('_') == (self.M.funcs[m].mangled or '').lstrip('_')
                self.stats[f'xcheck-{meth}-vs-seed-' + ('agree' if same else 'disagree')] += 1
                continue
            self.commit(t, m, conf, meth, ev)

    def run_lnx(self, obj_hits=None, use_vtables=True, use_symbols=True, use_objs=True, srv=None, pairs=None):
        if srv:
            self.anchor_srv(srv)
        if pairs:
            self.anchor_pairs(pairs)
        if use_objs and obj_hits:
            self.anchor_objs_elf(obj_hits)
        if use_symbols:
            self.anchor_symbols()
        if use_vtables:
            self.anchor_vtables_itanium(scored=False)
        self.anchor_strings()
        self.callsite_groups()
        for rnd in range(10):
            a = self.propagate()
            b = self.fuzzy()
            c = self.tables()
            if use_vtables and rnd == 0:
                self.anchor_vtables_itanium(scored=True)
            c += self.locality() if not a + b + c else 0
            self.stats[f'round{rnd}'] = a + b + c
            if a + b + c == 0:
                break
        self.fuzzy(0.4, 0.2)
        for _ in range(4):
            if not (self.propagate() + self.tables() + self.locality()):
                break
