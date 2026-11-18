"""Match functions of a stripped target image (Windows PE) to the fully-symbolized macOS i386 image."""
import collections, math
from common import strip_templates, msvc_qualname

INEXACT = {'callgraph-single', 'callgraph-sim', 'token-sim', 'obj-locality', 'callsite-group'}
MULTI_PREFIX = ('_GLOBAL__', '__GLOBAL__', '__cxx_global_var_init', '___cxx_global_var_init')


def norm_mac_cls(c):
    c = c.replace('(anonymous namespace)::', '')
    return strip_templates(c) + '<>' if '<' in c else c


def norm_win_cls(c):
    parts = [p for p in c.split('::') if not p.startswith('?A')]
    return '::'.join(parts)


NOISE_IMPORTS = {'__stack_chk_fail', '__stack_chk_guard', '_Unwind_Resume', '__cxa_atexit', '__dso_handle',
                 '__gxx_personality_v0', '__cxa_begin_catch', '__cxa_end_catch', '__cxa_rethrow',
                 '__cxa_guard_acquire', '__cxa_guard_release', '__cxa_guard_abort', '__cxa_pure_virtual',
                 'dyld_stub_binder', '_chkstk', 'chkstk', 'alloca_probe', '_alloca_probe', 'ftol2', 'ftol2_sse',
                 'security_check_cookie', '__security_cookie', 'security_cookie', 'purecall'}


def const_tokens(hexstr):
    import struct as _s
    b = bytes.fromhex(hexstr)
    out = set()
    vals = []
    if len(b) == 8:
        vals = [_s.unpack('<d', b)[0]]
    elif len(b) == 4:
        vals = [_s.unpack('<f', b)[0]]
    elif len(b) == 16:
        vals = list(_s.unpack('<4f', b))
    for v in vals:
        if v != v or abs(v) > 1e30 or (v != 0 and abs(v) < 1e-30):
            out.add(('k', b.hex()))
        else:
            out.add(('k', float('%.6g' % v)))
    return out


def tokens(ft, cls_norm, extra_imports=()):
    t = set()
    for s in ft.strs:
        t.add(('s', s))
    for k in list(ft.icalls) + list(ft.dimps) + list(extra_imports):
        if k not in NOISE_IMPORTS and k.lstrip('_') not in NOISE_IMPORTS:
            t.add(('i', k.lstrip('_') if '::' not in k else k))
    for k in ft.consts:
        t |= const_tokens(k)
    for c, off in ft.vts:
        t.add(('v', cls_norm(c), off))
    for k in ft.imms:
        if k >= 0x400:
            t.add(('m', k))
    for d in ft.vcalls:
        t.add(('c', d))
    for d in ft.disps:
        t.add(('o', d))
    return t


class Matcher:
    def __init__(self, T, M, tfeat, mfeat, crt=None):
        """crt: {target addr: decorated name} for functions identified as static CRT; calls to them
        become import tokens (mac reaches the same routines through libSystem stubs)."""
        self.T, self.M = T, M
        self.tf, self.mf = tfeat, mfeat
        crt = crt or {}
        ckey = {a: msvc_qualname(n) for a, n in crt.items()}
        self.ttok = {a: tokens(f, norm_win_cls, [ckey[c] for c in f.calls if c in ckey])
                     for a, f in tfeat.items()}
        self.mtok = {a: tokens(f, norm_mac_cls) for a, f in mfeat.items()}
        self.dft = collections.Counter(t for s in self.ttok.values() for t in s)
        self.dfm = collections.Counter(t for s in self.mtok.values() for t in s)
        N = len(tfeat) + len(mfeat)
        self.idf = {}
        for t in set(self.dft) | set(self.dfm):
            w = math.log(N / (self.dft[t] + self.dfm[t]))
            if t[0] == 'm':
                w *= 0.4
            elif t[0] == 'k':
                w *= 0.6
            elif t[0] == 'c':
                w *= 0.5
            elif t[0] == 'o':
                w *= 0.3
            self.idf[t] = w
        self.tcallees = {a: set(c for c in f.calls + f.frefs if c in tfeat and c != a and c not in crt)
                         for a, f in tfeat.items()}
        self.mcallees = {a: set(c for c in f.calls + f.frefs if c in mfeat and c != a) for a, f in mfeat.items()}
        self.tcallers = collections.defaultdict(set)
        self.mcallers = collections.defaultdict(set)
        for a, cs in self.tcallees.items():
            for c in cs:
                self.tcallers[c].add(a)
        for a, cs in self.mcallees.items():
            for c in cs:
                self.mcallers[c].add(a)
        self.t2m = {}   # t -> dict(m, conf, method, ev, aliases)
        self.m2t = collections.defaultdict(set)
        self.stats = collections.Counter()
        self.multi = {a for a, f in M.funcs.items() if f.mangled and f.mangled.startswith(MULTI_PREFIX)}

    # ---- bookkeeping ----
    def commit(self, t, m, conf, method, ev, aliases=(), msvc=None):
        if t in self.t2m:
            return False
        if m is not None and self.m2t[m] and m not in self.multi and method not in ('vtable-icf',):
            return False
        if t in self.tf and self.tf[t].size <= 16 and method in INEXACT:
            conf = min(conf, 0.4)
            ev = list(ev) + ['tiny function: identical code is folded across classes, name is one of several']
        self.t2m[t] = dict(m=m, conf=round(conf, 3), method=method, ev=ev, aliases=list(aliases), msvc=msvc)
        if m is not None:
            self.m2t[m].add(t)
        self.stats[method] += 1
        return True

    def anchor_objs(self, hits):
        """hits: {addr: (decorated, src, size, ambiguous, all names at addr)} from objanchor.match."""
        from common import undname_many, msvc_tkey, itanium_tkey
        byq = collections.defaultdict(list)
        byt = collections.defaultdict(list)
        for a, f in self.M.funcs.items():
            if f.q:
                byq[f.q].append(a)
            if f.name:
                byt[itanium_tkey(f.name)].append(a)
        dem = undname_many({n for h in hits.values() for n in h[4]})
        self.msvc_dem = dem
        later = []
        for a, (nm, src, n, amb, names) in hits.items():
            if a not in self.tf:
                continue
            conf = 0.7 if amb else 0.99
            ev = [f'exact bytes vs {src} ({n} B, relocs masked)' + (' [same bytes elsewhere too]' if amb else '')]
            if src.startswith(('libcmt', 'libcpmt')):
                self.commit(a, None, conf, 'objmatch-crt', ev, msvc=nm)
                continue
            qs = {msvc_qualname(x) for x in names}
            if len(qs) > 1:
                self.stats['obj-skip-multiname'] += 1
                continue
            tk = msvc_tkey(dem.get(nm, nm))
            cands = byt.get(tk) or byq.get(msvc_qualname(nm), [])
            later.append((a, nm, conf, ev, cands))
        self.pending_obj = {}
        for a, nm, conf, ev, cands in later:
            free = [m for m in cands if self.free_m(m)]
            if len(free) == 1 and len(cands) == 1:
                self.commit(a, free[0], conf, 'objmatch', ev, msvc=nm)
            elif free:
                sc = sorted(((self.sim(a, m)[0], m) for m in free), reverse=True)
                if len(cands) <= 4 and (len(sc) == 1 or sc[0][0] - sc[1][0] >= 0.05):
                    self.commit(a, sc[0][1], conf * 0.9, 'objmatch', ev + [f'overload chosen by sim {sc[0][0]:.2f}'], msvc=nm)
                else:
                    self.pending_obj[a] = (nm, conf, ev, set(cands))
            else:
                self.commit(a, None, conf, 'objmatch-winonly', ev + ['no mac symbol with this name'], msvc=nm)

    def finish_objs(self):
        """Ambiguous object hits (template instantiations, overloads): keep the mac name another stage chose."""
        for a, (nm, conf, ev, cands) in getattr(self, 'pending_obj', {}).items():
            info = self.t2m.get(a)
            if info is None:
                self.commit(a, None, conf, 'objmatch-winonly', ev + [f'{len(cands)} same-named mac functions'], msvc=nm)
            elif info['m'] in cands:
                info['msvc'] = nm
                info['conf'] = max(info['conf'], 0.9 if conf >= 0.9 else info['conf'])
                info['ev'] = ev + [f'mac instance chosen by {info["method"]} among {len(cands)} same-named functions'] + info['ev']
                info['method'] = 'objmatch+' + info['method']
            else:
                info['msvc'] = nm
                info['conf'] = min(info['conf'], 0.5)
                info['ev'] = info['ev'] + [f'CONFLICT: exact object match says {nm}']

    def free_m(self, m):
        return not self.m2t[m] or m in self.multi

    # ---- anchors ----
    def anchor_exports(self):
        byq = collections.defaultdict(list)
        for a, f in self.M.funcs.items():
            if f.q:
                byq[f.q].append(a)
        for a, names in getattr(self.T, 'exports', {}).items():
            if a not in self.tf:
                continue
            for n in names:
                q = msvc_qualname(n)
                c = byq.get(q, [])
                if len(c) == 1:
                    self.commit(a, c[0], 1.0, 'export', [f'export {n}'])
                    break

    def _mac_entries(self, v):
        out = []
        for a, bind in v['slots']:
            if a is not None:
                f = self.M.funcs[a]
                out.append((a, f.name or '', f.q or ''))
            else:
                out.append((None, bind or '', bind or ''))
        col, i = [], 0
        while i < len(out):
            if i + 1 < len(out) and '~' in out[i][1] and out[i][1] == out[i + 1][1] and out[i][0] is not None:
                col.append(out[i + 1])  # D0 (deleting) dtor ~ MSVC scalar deleting dtor slot
                i += 2
                continue
            col.append(out[i])
            i += 1
        while col and col[-1][0] is None and not col[-1][1]:
            col.pop()
        return col

    def _drop_itanium_extra(self, ents, mv, k):
        """Itanium repeats overriders of secondary-base virtuals in the primary vtable; MSVC does not.
        Drop the last k primary entries whose names also appear as thunks in the class's secondary vtables."""
        sec = set()
        for v in self.M.vtables:
            if v['cls'] == mv['cls'] and v['offset'] > 0:
                for a, _ in v['slots']:
                    if a is not None and self.M.funcs[a].name:
                        sec.add(self.M.funcs[a].name.replace('non-virtual thunk to ', ''))
        idx = [i for i, e in enumerate(ents) if e[0] is not None and e[1] in sec and '~' not in e[1]]
        if len(idx) < k:
            return None
        drop = set(idx[-k:])
        return [e for i, e in enumerate(ents) if i not in drop]

    def anchor_vtables(self):
        mvt = collections.defaultdict(list)
        for v in self.M.vtables:
            mvt[(norm_mac_cls(v['cls']), v['offset'])].append(v)
        tvt = collections.defaultdict(list)
        for v in self.T.vtables:
            tvt[(norm_win_cls(v['cls']), v['offset'])].append(v)
        mlen = {k: len(self._mac_entries(vs[0])) for k, vs in mvt.items() if len(vs) == 1}
        votes = collections.defaultdict(collections.Counter)
        why = {}
        for k, tvs in tvt.items():
            if len(tvs) != 1 or len(mvt.get(k, [])) != 1:
                self.stats['vt-skip-ambiguous'] += 1
                continue
            tv, mv = tvs[0], mvt[k][0]
            ents = self._mac_entries(mv)
            base_conf = 1.0
            if len(ents) > len(tv['slots']) and k[1] == 0:
                ents = self._drop_itanium_extra(ents, mv, len(ents) - len(tv['slots'])) or ents
                base_conf = 0.9
            if len(ents) != len(tv['slots']):
                self.stats['vt-skip-length'] += 1
                continue
            bounds = self._bounds(tv, mlen, len(ents))
            best = None
            for order, grouped in (msvc_order(ents, bounds), (list(range(len(ents))), set())):
                agree = disagree = 0
                for ta, j in zip(tv['slots'], order):
                    known = self.t2m.get(ta)
                    ma = ents[j][0]
                    if known is None or known['m'] is None or ma is None:
                        continue
                    tgt = [x for k_, x in self.mf[ma].tail if k_ == 'func'] if ma in self.mf else []
                    if known['m'] == ma or known['m'] in tgt:
                        agree += 1
                    else:
                        disagree += 1
                score = agree - 3 * disagree
                if best is None or score > best[0]:
                    best = (score, order, grouped, agree, disagree)
            _, order, grouped, agree, disagree = best
            if disagree > agree:
                self.stats['vt-skip-contradicted'] += 1
                continue
            self.stats['vt-used'] += 1
            for i, (ta, j) in enumerate(zip(tv['slots'], order)):
                ma = ents[j][0]
                if ma is None or ta not in self.tf:
                    continue
                if 'thunk to ' in ents[j][1] and not self._is_adjustor(ta):
                    tgt = [x for k_, x in self.mf[ma].tail if k_ == 'func'] if ma in self.mf else []
                    if not tgt:
                        continue
                    ma = tgt[0]
                w = (1.0 if j not in grouped else 0.6) * base_conf
                votes[ta][ma] += w
                why.setdefault((ta, ma), f'vtable {k[0]}+{k[1]} slot {i}')
        for ta, c in votes.items():
            (ma, w), *rest = c.most_common()
            al = [self.M.funcs[m].name for m, _ in rest]
            if not rest:
                self.commit(ta, ma, 0.95 if w >= 1 else 0.9 if w >= 0.9 else 0.8, 'vtable', [why[(ta, ma)]])
            else:
                self.commit(ta, ma, 0.8, 'vtable-icf', [why[(ta, ma)], f'{len(rest)} other vtable slot names'], al)

    def _is_adjustor(self, ta):
        """MSVC this-adjustor thunk: sub/add ecx, imm; jmp target."""
        d = self.T.read(ta, 12) or b''
        return (d[:2] in (b'\x83\xe9', b'\x83\xc1') and d[3:4] == b'\xe9') or \
               (d[:2] in (b'\x81\xe9', b'\x81\xc1') and d[6:7] == b'\xe9')

    def _bounds(self, tv, mlen, n):
        bases = tv.get('bases') or []
        s = None
        for i, b in enumerate(bases):
            if b['mdisp'] == tv['offset'] and (i == 0 or b['pdisp'] == -1):
                s = i
                break
        if s is None:
            return []
        out = set()
        j = s + 1
        while j < len(bases) and bases[j]['mdisp'] == bases[s]['mdisp'] and bases[j]['pdisp'] == -1:
            L = mlen.get((norm_win_cls(bases[j]['name'] or ''), 0))
            if L is not None and 0 < L < n:
                out.add(L)
            if bases[j]['ncont'] > 1:
                j += 1
            else:
                break
        return sorted(out)

    # ---- unique strings ----
    def anchor_strings(self):
        tby = collections.defaultdict(list)
        mby = collections.defaultdict(list)
        for a, ts in self.ttok.items():
            for t in ts:
                if t[0] == 's' and self.dft[t] == 1 and self.dfm[t] == 1:
                    tby[t].append(a)
        for a, ts in self.mtok.items():
            for t in ts:
                if t[0] == 's' and t in tby:
                    mby[t].append(a)
        votes = collections.defaultdict(collections.Counter)
        ev = collections.defaultdict(list)
        for t, (ta,) in tby.items():
            if t not in mby:
                continue
            ma = mby[t][0]
            w = min(3.0, 0.5 + len(t[1]) / 12)
            votes[ta][ma] += w
            ev[(ta, ma)].append(t[1][:60])
        mvoters = collections.defaultdict(set)
        for ta, c in votes.items():
            mvoters[c.most_common(1)[0][0]].add(ta)
        for ta, c in votes.items():
            (ma, w), *rest = c.most_common()
            tot = sum(c.values())
            if ta in self.t2m:
                self.stats['xcheck-str-vs-' + self.t2m[ta]['method'] + ('-agree' if self.t2m[ta]['m'] == ma else '-disagree')] += 1
                if self.t2m[ta]['m'] is None and self.t2m[ta]['method'] == 'objmatch-winonly' and w >= 0.75 * tot:
                    self.t2m[ta]['mac_hint'] = ma
                continue
            if w < 0.75 * tot:
                continue
            if len(mvoters[ma]) > 1 and ma not in self.multi:
                continue
            n = len(ev[(ta, ma)])
            conf = 0.92 if n >= 2 else (0.85 if w >= 1.0 else 0.7)
            self.commit(ta, ma, conf, 'unique-string', [f'{n} unique string(s): ' + ' | '.join(ev[(ta, ma)][:3])])

    # ---- similarity ----
    def sim(self, t, m):
        tt, mt = self.ttok[t], self.mtok[m]
        shared = tt & mt
        num = sum(self.idf[x] for x in shared)
        dt = sum(self.idf[x] for x in tt)
        dm = sum(self.idf[x] for x in mt)
        ce = self.tcallees[t]
        cm = self.mcallees[m]
        agree = sum(1 for c in ce if c in self.t2m and self.t2m[c]['m'] in cm)
        cr = self.tcallers.get(t, ())
        crm = self.mcallers.get(m, ())
        agree_r = sum(1 for c in cr if c in self.t2m and self.t2m[c]['m'] in crm)
        num += 3 * agree + 2 * agree_r
        dt += 3 * len(ce) + 2 * len(cr)
        dm += 3 * len(cm) + 2 * len(crm)
        if dt <= 0 or dm <= 0:
            return 0.0, 0
        s = num / math.sqrt(dt * dm)
        a, b = self.tf[t].size, self.mf[m].size
        r = min(a, b) / max(a, b, 1)
        if r < 0.4:
            s *= math.sqrt(r / 0.4)
        return s, agree + agree_r + len(shared)

    def propagate(self):
        added = 0
        for t, info in list(self.t2m.items()):
            m = info['m']
            if m is None:
                continue
            for tn, mn, label in ((self.tcallees[t], self.mcallees.get(m, ()), 'callee'),
                                  (self.tcallers.get(t, ()), self.mcallers.get(m, ()), 'caller')):
                tu = [x for x in tn if x not in self.t2m]
                mu = [x for x in mn if self.free_m(x) and x not in self.multi]
                if not tu or not mu:
                    continue
                if len(tu) == 1 and len(mu) == 1:
                    a, b = self.tf[tu[0]].size, self.mf[mu[0]].size
                    s, n = self.sim(tu[0], mu[0])
                    if min(a, b) / max(a, b, 1) >= 0.33 or s >= 0.4:
                        conf = 0.6 + 0.3 * min(1, s)
                        added += self.commit(tu[0], mu[0], conf, 'callgraph-single',
                                             [f'only unmatched {label} of matched pair', f'sim {s:.2f}'])
                    continue
                if len(tu) * len(mu) > 400:
                    continue
                sc = {(x, y): self.sim(x, y)[0] for x in tu for y in mu}
                for x in tu:
                    if x in self.t2m:
                        continue
                    best = sorted(((sc[(x, y)], y) for y in mu if self.free_m(y)), reverse=True)
                    if not best or best[0][0] < 0.3:
                        continue
                    y = best[0][1]
                    second = best[1][0] if len(best) > 1 else 0
                    back = max(sc[(z, y)] for z in tu if z not in self.t2m)
                    if best[0][0] - second >= 0.1 and back <= best[0][0] + 1e-9:
                        conf = min(0.88, 0.45 + 0.45 * best[0][0])
                        added += self.commit(x, y, conf, 'callgraph-sim',
                                             [f'{label} of matched pair', f'sim {best[0][0]:.2f} (next {second:.2f})'])
        return added

    def fuzzy(self, thresh=0.5, margin=0.15):
        inv = collections.defaultdict(list)
        for m, ts in self.mtok.items():
            if not self.free_m(m) or m in self.multi:
                continue
            for x in ts:
                if self.dfm[x] <= 8 and self.dft[x] <= 8:
                    inv[x].append(m)
        best_for_m = {}
        cand = {}
        for t, ts in self.ttok.items():
            if t in self.t2m:
                continue
            cs = set()
            for x in ts:
                cs.update(inv.get(x, ()))
            if not cs or len(cs) > 300:
                continue
            sc = sorted(((self.sim(t, m)[0], m) for m in cs), reverse=True)
            cand[t] = sc
            s, m = sc[0]
            if s > best_for_m.get(m, (0, None))[0]:
                best_for_m[m] = (s, t)
        added = 0
        for t, sc in cand.items():
            s, m = sc[0]
            second = sc[1][0] if len(sc) > 1 else 0
            if s >= thresh and s - second >= margin and best_for_m[m][1] == t:
                added += self.commit(t, m, min(0.8, 0.3 + 0.5 * s), 'token-sim', [f'sim {s:.2f} (next {second:.2f})'])
        return added

    def locality(self):
        """Both linkers keep functions grouped by object file (order inside an object differs).
        Candidates for an unmatched function = unmatched mac functions of its matched neighbours' objects."""
        obj = self.M.obj_of
        anchors = sorted((t, obj.get(i['m'])) for t, i in self.t2m.items() if i['m'] is not None and obj.get(i['m']))
        if not anchors:
            return 0
        import bisect
        akeys = [a for a, _ in anchors]
        mby = collections.defaultdict(list)
        for m in self.mf:
            if self.free_m(m) and m not in self.multi and obj.get(m):
                mby[obj[m]].append(m)
        region = {}
        for t in self.tf:
            if t in self.t2m:
                continue
            i = bisect.bisect_left(akeys, t)
            if i == 0 or i == len(akeys):
                continue
            o1, o2 = anchors[i - 1][1], anchors[i][1]
            region[t] = (o1, o2)
        cand = {}
        best_m = {}
        for t, (o1, o2) in region.items():
            ms = mby.get(o1, []) + (mby.get(o2, []) if o2 != o1 else [])
            if not ms or len(ms) > 400:
                continue
            sc = sorted(((self.sim(t, m)[0], m) for m in ms if self.free_m(m)), reverse=True)
            if not sc:
                continue
            cand[t] = sc
            s, m = sc[0]
            if s > best_m.get(m, (-1, None))[0]:
                best_m[m] = (s, t)
        added = 0
        for t, sc in cand.items():
            s, m = sc[0]
            second = sc[1][0] if len(sc) > 1 else 0.0
            inside = region[t][0] == region[t][1]
            a, b = self.tf[t].size, self.mf[m].size
            r = min(a, b) / max(a, b, 1)
            small = min(a, b) < 48
            ok = best_m[m][1] == t and s - second >= (0.3 if small else 0.12) and s >= (0.35 if inside else 0.45) \
                and r >= 0.4
            if ok and self.free_m(m):
                conf = min(0.7, 0.4 + 0.35 * s + (0.05 if inside else 0))
                added += self.commit(t, m, conf, 'obj-locality',
                                     [f'between matches from {region[t][0]}' + ('' if inside else f' / {region[t][1]}'),
                                      f'sim {s:.2f} (next {second:.2f})'])
        return added

    def tables(self):
        """Align function-pointer arrays: pick the (mac run, offset) that agrees with existing matches."""
        if not hasattr(self, '_truns'):
            self._truns = self.T.ptr_runs()
            self._mruns = self.M.ptr_runs()
            self._mpos = collections.defaultdict(list)
            for ri, r in enumerate(self._mruns):
                for j, m in enumerate(r):
                    self._mpos[m].append((ri, j))
        added = 0
        if not getattr(self, '_paired_lengths', False):
            self._paired_lengths = True
            added += self._pair_same_length()
        for tr in self._truns:
            votes = collections.Counter()
            for i, t in enumerate(tr):
                info = self.t2m.get(t)
                if info and info['m'] is not None:
                    for ri, j in self._mpos.get(info['m'], ()):
                        votes[(ri, j - i)] += 1
            if not votes:
                continue
            (ri, d), n = votes.most_common(1)[0]
            mr = self._mruns[ri]
            bad = 0
            for i, t in enumerate(tr):
                info = self.t2m.get(t)
                if info and info['m'] is not None and 0 <= i + d < len(mr) and mr[i + d] != info['m']:
                    bad += 1
            if n < 2 and len(tr) > 4 or bad > max(1, n // 4):
                continue
            for i, t in enumerate(tr):
                if t in self.t2m or not (0 <= i + d < len(mr)):
                    continue
                m = mr[i + d]
                if self.free_m(m) and m not in self.multi:
                    added += self.commit(t, m, 0.85 if n >= 3 else 0.75, 'ptr-table',
                                         [f'function-pointer array slot {i} (mac slot {i + d}); {n} anchors agree, {bad} disagree'])
        return added

    def _pair_same_length(self):
        """Long arrays without anchors (template function tables): pick mac array and offset by the
        correlation of the per-slot function size sequences (MSVC may fill the first slots elsewhere)."""
        import statistics
        added = 0
        cands = []
        for ti, tr in enumerate(self._truns):
            if len(tr) < 16:
                continue
            ts = [self.tf[x].size for x in tr]
            for mi, mr in enumerate(self._mruns):
                if not 0 <= len(mr) - len(tr) <= 8:
                    continue
                for d in range(len(mr) - len(tr) + 1):
                    ms = [self.mf[x].size for x in mr[d:d + len(tr)]]
                    try:
                        c = statistics.correlation(ts, ms)
                    except statistics.StatisticsError:
                        continue
                    cands.append((c, ti, mi, d))
        cands.sort(reverse=True)
        used_t, used_m = set(), set()
        for c, ti, mi, d in cands:
            if c < 0.9 or ti in used_t or mi in used_m:
                continue
            alt = max((x[0] for x in cands if x[1] == ti and (x[2], x[3]) != (mi, d) and x[2] not in used_m), default=0)
            if c - alt < 0.005:
                continue
            used_t.add(ti); used_m.add(mi)
            tr, mr = self._truns[ti], self._mruns[mi]
            for k, t in enumerate(tr):
                m = mr[k + d]
                if t not in self.t2m and self.free_m(m) and m not in self.multi:
                    added += self.commit(t, m, 0.85 if c >= 0.98 else 0.7, 'ptr-table',
                                         [f'function-pointer array slot {k + d}; size-sequence correlation {c:.3f} (next {alt:.3f})'])
        return added

    def callsite_groups(self):
        """Pair function pointers passed to the same call as identical unique strings
        (ConCommand / ConVar callbacks, thread entry points, registration tables)."""
        def index(feats):
            idx = collections.defaultdict(list)
            for a, f in feats.items():
                for strs, frefs in f.groups:
                    idx[frozenset(strs)].append(frefs)
            return idx
        ti, mi = index(self.tf), index(self.mf)
        added = 0
        for key, tl in ti.items():
            ml = mi.get(key)
            if len(tl) != 1 or not ml or len(ml) != 1 or sum(len(s) for s in key) < 4:
                continue
            tf, mf = tl[0], ml[0]
            if len(set(tf)) != 1 or len(set(mf)) != 1:
                continue
            t, m = tf[0], mf[0]
            if t in self.t2m or not self.free_m(m) or m in self.multi or t not in self.tf or m not in self.mf:
                continue
            added += self.commit(t, m, 0.85, 'callsite-group',
                                 ['passed to the same call as ' + ' | '.join(sorted(key))[:80]])
        return added

    def run(self, use_vtables=True, obj_hits=None):
        if obj_hits:
            self.anchor_objs(obj_hits)
        self.anchor_exports()
        if use_vtables:
            self.anchor_vtables()
        self.anchor_strings()
        self.callsite_groups()
        for rnd in range(10):
            a = self.propagate()
            b = self.fuzzy()
            c = self.tables()
            c += self.locality() if not a + b + c else 0
            self.stats[f'round{rnd}'] = a + b + c
            if a + b + c == 0:
                break
        self.fuzzy(0.4, 0.2)
        for _ in range(4):
            if not (self.propagate() + self.tables() + self.locality()):
                break
        self.finish_objs()


def msvc_order(ents, bounds):
    """Permutation mapping MSVC slot k -> Itanium (dtor-collapsed) entry index.

    MSVC groups a class's newly introduced overloads at the first declaration's position, in reverse order.
    Segments are the per-class ranges given by primary-base vtable lengths."""
    n = len(ents)
    cuts = [0] + [b for b in bounds if 0 < b < n] + [n]
    order, grouped = [], set()
    for s, e in zip(cuts, cuts[1:]):
        names = [ents[i][2] if ents[i][0] is not None else f'<ext{i}>' for i in range(s, e)]
        seen = set()
        for k, nm in enumerate(names):
            if nm in seen:
                continue
            seen.add(nm)
            grp = [s + j for j, x in enumerate(names) if x == nm]
            if len(grp) > 1:
                grouped.update(grp)
                order.extend(reversed(grp))
            else:
                order.extend(grp)
    return order, grouped
