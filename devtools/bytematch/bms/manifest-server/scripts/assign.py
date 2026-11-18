#!/usr/bin/env python3
"""Assign every retail server_srv.so function to a translation unit (TU) in link order.

Layout (GNU ld 2.22 default script, GCC 4.8.4):
  .text = [.text.unlikely*][.text.startup*][crt][main: per TU in link order][archives][libgcc/libc]
Inside a TU, COMDAT template/inline instances are interleaved with the TU's own functions in emission
order (the retail build behaves like -ffunction-sections), so there is no "COMDATs last" boundary rule.
`_GLOBAL__sub_I_<base>.cpp` in .text.startup lists every TU with a static initializer in link order;
that list is the slot skeleton. SDK/leak TUs without a static initializer become extra slots.

Slot identity: a startup slot is the SDK/leak file of the same basename only if that keeps the loose
objects in VPC order (makefile file strings compared uppercased, as VPC sorts them); otherwise the
file is Crowbar's (same name, other directory). Archive members at the tail are identified by name.

Evidence per main-region function:
  anchor   name defined in a .cpp (libclang index), in a reference object's own .text, or a
           referenced __FILE__ string: candidate TU paths. Strong for a slot whose identity is that
           path, weak for a slot that only shares the basename.
  data     references to .bss/.data objects owned by a startup TU (ownership = what the TU's static
           initializer touches, cleaned with a longest non-decreasing subsequence over link order)
  name     class name matches the slot's file name (CNPC_Gonarch -> npc_gonarch.cpp)
  class    second pass: methods of a class follow where the first pass put the class's other
           evidenced methods (not applied to COMDAT-kind functions)
A monotone Viterbi over (functions x slots) picks the segmentation.

Output: scratch/assign_srv.json"""
import bisect, collections, json, os, pickle, re, sys
import numpy as np
import cfg
import srcindex as S

TOOLCHAIN_PREFIX = ('_Unwind_', '__register_frame', '__deregister_frame', '__frame_state_for', '__udivdi3',
                    '__umoddi3', '__divdi3', '__moddi3', '__stack_chk_fail_local', '__i686.get_pc_thunk',
                    'uw_', 'execute_cfa_program', 'execute_stack_op', 'init_dwarf_reg_size_table', 'read_sleb128',
                    'read_uleb128', 'fde_', 'frame_downheap', 'frame_heapsort', 'size_of_encoded_value',
                    'read_encoded_value', 'get_cie_encoding', 'base_from_', 'linear_search_fdes',
                    'classify_object_over_fdes', 'add_fdes', 'search_object', '_Unwind_IteratePhdrCallback')
LIB_DIRS = ('tier1', 'tier2', 'tier3', 'mathlib', 'particles', 'dmxloader', 'bitmap', 'vtf', 'raytrace',
            'choreoobjects')
BUILD_ROOT = '/workspace/src/'
# function templates the datadesc/sendtable macros specialize explicitly in each .cpp (ordinary
# non-COMDAT functions of that TU)
EXPLICIT_SPEC = ('DataMapInit<', 'ServerClassInit<', 'DmxElementUnpackInit<', 'PredMapInit<')


def basename(p):
    return os.path.basename(p)


def is_lib(p):
    return p.split('/')[0] in LIB_DIRS or basename(p).startswith('choreo')


def demangled_core(d):
    for op in ('operator<<=', 'operator<<', 'operator<=', 'operator<', 'operator>>=', 'operator>>',
               'operator>=', 'operator>', 'operator->', 'operator()'):
        d = d.replace(op, 'OP')
    depth = 0
    for i, ch in enumerate(d):
        if ch == '<':
            depth += 1
        elif ch == '>':
            depth -= 1
        elif ch == '(' and depth == 0:
            return d[:i]
    return d


def class_of(dem):
    """'Ns::Class::method(...)' -> 'Ns::Class' ('' for free functions)."""
    if not dem:
        return ''
    for p in ('non-virtual thunk to ', 'virtual thunk to ', 'covariant return thunk to '):
        if dem.startswith(p):
            dem = dem[len(p):]
    core = demangled_core(dem)
    depth, last = 0, -1
    for i in range(len(core) - 1):
        ch = core[i]
        if ch == '<':
            depth += 1
        elif ch == '>':
            depth -= 1
        elif ch == ':' and core[i + 1] == ':' and depth == 0:
            last = i
    return core[:last] if last > 0 else ''


def explicit_spec_class(dem):
    core = demangled_core(dem or '')
    for p in EXPLICIT_SPEC:
        i = core.find(p)
        if i >= 0:
            return core[i + len(p):].rstrip('>').strip()
    return None


def is_template_instance(dem):
    """Implicit template instance (COMDAT). Instances over a lambda or other local type of a .cpp
    function have internal linkage and stay in the TU's .text."""
    core = demangled_core(dem or '')
    return '<' in core and explicit_spec_class(dem) is None and 'lambda' not in core and \
        '{anonymous}' not in core


def aff_class(f):
    """Class a function belongs to for affinity: the method's class, or the class an explicit
    DataMapInit/ServerClassInit specialization is for."""
    dem = f['dem'][0] if f['dem'] else ''
    c = explicit_spec_class(dem)
    if c:
        return re.sub(r'^DT_|::ignored$', '', c)
    return class_of(dem)


def thunk_target(mangled):
    m = re.match(r'_ZTh(n?\d+)_(.*)', mangled) or re.match(r'_ZTv(n?\d+)_(n?\d+)_(.*)', mangled)
    return ('_Z' + m.groups()[-1]) if m else None


def squash(s):
    s = s.lower()
    for suf in ('.cpp', '_shared', '_server'):
        s = s.replace(suf, '')
    return re.sub(r'[^a-z0-9]', '', s)


class Data:
    """Retail data symbols, section lookup."""

    def __init__(self, R):
        self.secs = R['info']['sections']
        self.objs = R['objects']
        self.oa = [o[0] for o in self.objs]

    def sec(self, a):
        for n, (lo, sz) in self.secs.items():
            if lo <= a < lo + sz:
                return n
        return None

    def obj(self, a):
        i = bisect.bisect_right(self.oa, a) - 1
        if i >= 0 and self.objs[i][0] <= a < self.objs[i][0] + max(self.objs[i][1], 1):
            return i
        return None


def lis_keep(pairs):
    """pairs [(addr, slot)] sorted by addr; indices of a longest subsequence with non-decreasing slot."""
    tails, tidx, prev = [], [], [-1] * len(pairs)
    for i, (_, s) in enumerate(pairs):
        k = bisect.bisect_right(tails, s)
        if k == len(tails):
            tails.append(s); tidx.append(i)
        else:
            tails[k] = s; tidx[k] = i
        prev[i] = tidx[k - 1] if k else -1
    out, i = [], tidx[-1] if tidx else -1
    while i >= 0:
        out.append(i)
        i = prev[i]
    return set(out)


def vpc_chain(cands, key):
    """cands: [(slot, path)] (several paths per slot allowed). Longest chain with increasing slot and
    non-decreasing key(path). Returns {slot: path}."""
    n = len(cands)
    best, prev = [1] * n, [-1] * n
    keys = [key(p) for _, p in cands]
    for j in range(n):
        for i in range(j):
            if cands[i][0] < cands[j][0] and keys[i] <= keys[j] and best[i] + 1 > best[j]:
                best[j], prev[j] = best[i] + 1, i
    if not n:
        return {}
    j = max(range(n), key=lambda x: best[x])
    out = {}
    while j >= 0:
        out[cands[j][0]] = cands[j][1]
        j = prev[j]
    return out


def main(argv):
    R = json.load(open(cfg.scratch('retail_srv.json')))
    FE = {int(k): v for k, v in json.load(open(cfg.scratch('feats_srv.json'))).items()}
    CMP = {int(k): v for k, v in json.load(open(cfg.scratch('compare_srv.json'))).items()}
    I = S.Index()
    objs = pickle.load(open(f'{cfg.WORK}/refobjs.pkl', 'rb'))
    D = Data(R)
    sdk_cpp = [l.strip() for l in open(f'{cfg.WORK}/ref/sdk_cppfiles.txt') if l.strip()]
    sdk_vpc = {os.path.normpath(os.path.join('game/server', p)): p for p in sdk_cpp}

    def vpc_key(p):
        if p in sdk_vpc:
            return sdk_vpc[p].upper()
        return (p[len('game/server/'):] if p.startswith('game/server/') else '../../' + p).upper()

    # reference objects: name -> TU paths where the function is in the object's own .text
    ref_text, ref_comdat, ref_has_init = collections.defaultdict(set), set(), {}
    for o in objs.values():
        if o['src']:
            ref_has_init[o['src']] = ref_has_init.get(o['src'], False) or \
                any(f['name'].startswith('_GLOBAL__sub_I_') for f in o['funcs'])
        for f in o['funcs']:
            n = S.norm(f['name'])
            if f['sec'] == 'comdat':
                ref_comdat.add(n)
            elif o['src'] and f['sec'] in ('text', 'unlikely', 'startup', 'exit', 'hot'):
                ref_text[n].add(o['src'])

    funcs = R['funcs']
    startup = [f for f in funcs if f['region'] == 'startup']
    main_f = [f for f in funcs if f['region'] == 'main']

    # ---------- per-function evidence ----------
    def classify_fn(f):
        names = f['names']
        dem = f['dem'][0] if f['dem'] else ''
        n0 = names[0] if names else ''
        if any(n0.startswith(p) for p in TOOLCHAIN_PREFIX):
            return dict(kind='toolchain', cands=[], via=None)
        tgt = thunk_target(n0)
        look = [tgt] if tgt else names
        recs = I.lookup(look)
        cpp = sorted({r[1] for r in recs if not S.is_header(r[1])})
        hdr = sorted({r[1] for r in recs if S.is_header(r[1])})
        local_hdr = any(r[4] for r in recs if S.is_header(r[1]))
        refs = set()
        for n in look:
            refs |= ref_text.get(S.norm(n), set())
        via = 'index' if cpp else ('refobj' if refs else None)
        cands = sorted(set(cpp) | {p for p in refs if not S.is_header(p)})
        files = [s[len(BUILD_ROOT):] for s in FE.get(f['a'], {}).get('s', [])
                 if s.startswith(BUILD_ROOT) and not S.is_header(s)]
        if files:
            cands = sorted(set(cands) | set(files))
            via = '__FILE__'
        if cands:
            kind = 'anchor'
        elif hdr:
            kind = 'local-hdr' if local_hdr else 'comdat'
        elif any(S.norm(n) in ref_comdat for n in look) or is_template_instance(dem):
            kind = 'comdat'
        else:
            cls = class_of(dem)
            core = demangled_core(dem)
            meth = core.rsplit('::', 1)[-1] if '::' in core else ''
            special = meth.startswith('~') or meth == cls.rsplit('::', 1)[-1] or meth.startswith('operator=')
            kind = 'comdat' if (special and cls in I.classes) else 'unknown'
        # functions that cannot live in a COMDAT section
        clone = S.CLONE.search(n0) is not None
        base0 = look[0] if look else n0
        if base0.startswith('_ZL') or n0.startswith('__tcf_') or explicit_spec_class(dem) is not None:
            text_why = 'local'
        elif any(not S.is_header(r[1]) and not r[5] and not r[6] for r in recs) or \
                (bool(refs) and not any(S.norm(n) in ref_comdat for n in look)):
            text_why = 'sdk-def'       # out of line in the SDK; Crowbar may have made it inline
        else:
            text_why = None
        if clone and text_why != 'local':
            text_why = None
        phase = 'text' if text_why else 'tail' if kind == 'comdat' and not clone else None
        return dict(kind=kind, cands=cands, hdr=hdr, via=via, files=files, phase=phase, text_why=text_why)

    ev = [classify_fn(f) for f in main_f]
    # validation: MS_HOLDOUT=<fraction> hides that share of the .cpp anchors (they become unknown
    # functions) and reports how many the other evidence puts back into their TU
    # MS_HOLDOUT_TU=<fraction> hides every anchor of that share of the .cpp files instead (a TU then
    # looks like a Crowbar file: only data, static-initializer, name and class evidence remain)
    holdout = {}
    if os.environ.get('MS_HOLDOUT') or os.environ.get('MS_HOLDOUT_TU'):
        import random
        rnd = random.Random(int(os.environ.get('MS_SEED', '1')))
        hide_tu = set()
        if os.environ.get('MS_HOLDOUT_TU'):
            paths = sorted({p for e in ev if e['kind'] == 'anchor' for p in e['cands']})
            hide_tu = {p for p in paths if rnd.random() < float(os.environ['MS_HOLDOUT_TU'])}
        for i, e in enumerate(ev):
            if e['kind'] != 'anchor' or e['via'] != 'index':
                continue
            if (hide_tu and set(e['cands']) & hide_tu) or \
                    (os.environ.get('MS_HOLDOUT') and rnd.random() < float(os.environ['MS_HOLDOUT'])):
                holdout[i] = e['cands']
                ev[i] = dict(kind='unknown', cands=[], hdr=[], via=None, files=[], phase=None)

    # ---------- slots and their identity ----------
    slots = [dict(base=f['names'][0][len('_GLOBAL__sub_I_'):], startup=f['a'], kind='startup') for f in startup]
    byb = collections.defaultdict(set)
    for t, tus in I.tus.items():
        for p in tus:
            byb[basename(p)].add(p)
    for o in objs.values():
        if o['src']:
            byb[basename(o['src'])].add(o['src'])
    # archive members follow the last loose game object (choreo*.cpp under game/shared is choreoobjects.a)
    first_lib = 1 + max(k for k, s in enumerate(slots)
                        if any(p.startswith('game/') and not is_lib(p) for p in byb.get(s['base'], ())))
    while first_lib < len(slots) and not byb.get(slots[first_lib]['base']):
        first_lib += 1
    loose = [(k, p) for k in range(first_lib) for p in sorted(byb.get(slots[k]['base'], ())) if not is_lib(p)]
    chain = vpc_chain(loose, vpc_key)
    for k, s in enumerate(slots):
        c = sorted(byb.get(s['base'], ()))
        if k >= first_lib:
            lib = [p for p in c if is_lib(p)] or [p for p in c if not p.startswith('game/')]
            pick = [p for p in lib if p in I.tus.get('sdk', ())] or lib
            s.update(path=pick[0] if pick else None, ident='archive', archive=True)
        elif k in chain:
            s.update(path=chain[k], ident='vpc-order')
        else:
            s.update(path=None, ident='basename-only' if c else 'new', same_name=c)
    # __FILE__ strings name Crowbar paths directly
    for i, e in enumerate(ev):
        for p in e.get('files', ()):
            for k, s in enumerate(slots):
                if s['base'] == basename(p) and s['path'] in (None, p):
                    s.update(path=p, ident='__FILE__')

    # extra slots: SDK/leak TUs without a static initializer, placed by their anchors
    def expects_static_init(p):
        if p in ref_has_init:
            return ref_has_init[p]
        for root in (cfg.SDK_ROOT, cfg.LEAK_ROOT):
            fp = os.path.join(root, p)
            if os.path.exists(fp):
                src = open(fp, errors='replace').read()
                return bool(re.search(r'#include\s+"cbase\.h"|LINK_ENTITY_TO_CLASS|BEGIN_DATADESC|^\s*ConVar\s|'
                                      r'CON_COMMAND|IMPLEMENT_SERVERCLASS|BEGIN_SEND_TABLE', src, re.M))
        return True

    path_slot = {s['path']: k for k, s in enumerate(slots) if s.get('path')}
    startup_bases = {s['base'] for s in slots}
    addr_of = [f['a'] for f in main_f]
    slot_addrs, extra_addrs = collections.defaultdict(list), collections.defaultdict(list)
    for i, e in enumerate(ev):
        if e['kind'] != 'anchor':
            continue
        ks = [path_slot[p] for p in e['cands'] if p in path_slot]
        for k in ks:
            slot_addrs[k].append(addr_of[i])
        if not ks and len(e['cands']) == 1 and basename(e['cands'][0]) not in startup_bases:
            extra_addrs[e['cands'][0]].append(addr_of[i])
    pairs = sorted((float(np.median(v)), k) for k, v in slot_addrs.items())
    skel = [pairs[i] for i in sorted(lis_keep(pairs))]
    skel_addrs = [m for m, _ in skel]
    after = collections.defaultdict(list)
    for p, addrs in extra_addrs.items():
        if expects_static_init(p):
            continue
        m = float(np.median(addrs))
        j = bisect.bisect_left(skel_addrs, m)
        after[skel[j - 1][1] if j > 0 else -1].append((m, p))
    order = [dict(base=basename(p), path=p, kind='extra', startup=None, ident='no-static-init')
             for m, p in sorted(after.get(-1, []))]
    for k, s in enumerate(slots):
        order.append(s)
        order += [dict(base=basename(p), path=p, kind='extra', startup=None, ident='no-static-init',
                       archive=s.get('archive', False)) for m, p in sorted(after.get(k, []))]
    slots = order
    NS = len(slots)
    path_slot = {s['path']: k for k, s in enumerate(slots) if s.get('path')}
    base_slot = collections.defaultdict(list)
    for k, s in enumerate(slots):
        base_slot[s['base']].append(k)

    # ---------- data ownership from static initializers ----------
    obs = sorted((a, k) for k, s in enumerate(slots) if s['startup'] is not None
                 for a in FE.get(s['startup'], {}).get('d', []) if D.sec(a) in ('.bss', '.data'))
    kept = [obs[i] for i in sorted(lis_keep(obs))]
    rng = {}
    for a, k in kept:
        lo, hi = rng.get(k, (a, a))
        rng[k] = (min(lo, a), max(hi, a))
    owner = {}
    for k, (lo, hi) in rng.items():
        i0, i1 = D.obj(lo), D.obj(hi)
        if i0 is not None and i1 is not None:
            for oi in range(i0, i1 + 1):
                owner[oi] = k
    nref = collections.Counter()
    for f in main_f:
        for a in set(FE.get(f['a'], {}).get('d', [])):
            oi = D.obj(a)
            if oi is not None:
                nref[oi] += 1

    def private(oi):
        n = D.objs[oi][2]
        if n.startswith(('_ZL', '_ZZ')) or '_GLOBAL__N' in n:
            return 1.0
        if re.search(r'(DataDescInit|g_SendTable|m_DataMap|m_PredMap|_ClassReg|g_DataMapHolder|m_DataDesc)', n):
            return 1.0
        if n == '__dso_handle':
            return 0.0
        return 0.5 if nref[oi] <= 6 else 0.0

    # ---------- emission scores ----------
    N = len(main_f)
    A_STRONG, A_WEAK, A_MISS, DATA_W, CLASS_W, NAME_W, INIT_W, MOVE = 10.0, 3.0, -3.0, 2.0, 1.5, 2.0, 10.0, -1.0
    PHASE = -4.0
    phase = [e.get('phase') for e in ev]
    slot_key = collections.defaultdict(list)
    for k, s in enumerate(slots):
        slot_key[squash(s['base'])].append(k)

    name_cache = {}

    def name_slots(cls):
        """Slots whose file name is the class name, or ends with it (CBotDead -> ai_bot_dead.cpp)."""
        if cls in name_cache:
            return name_cache[cls]
        leaf = re.sub(r'<.*', '', cls.rsplit('::', 1)[-1])
        keys = {squash(leaf)}
        if leaf[:1] == 'C' and leaf[1:2].isupper():
            keys.add(squash(leaf[1:]))
        out = set()
        for key in keys:
            if len(key) < 5:
                continue
            out.update(slot_key.get(key, ()))
            if len(key) >= 7:
                for sk, ks in slot_key.items():
                    if sk != key and sk.endswith(key):
                        out.update(ks)
        name_cache[cls] = out
        return out

    # the functions a TU's static initializer calls or takes the address of are that TU's own
    # (atexit __tcf_N destructors, DataMapInit/ServerClassInit, command callbacks, interface factories),
    # unless they are anchored elsewhere or COMDAT
    main_idx = {f['a']: i for i, f in enumerate(main_f)}
    init_refs = collections.defaultdict(dict)
    for k, s in enumerate(slots):
        if s['startup'] is None:
            continue
        fe = FE.get(s['startup'], {})
        for a in set(fe.get('c', []) + fe.get('fr', [])):
            i = main_idx.get(a)
            if i is None or ev[i]['kind'] in ('comdat', 'toolchain'):
                continue
            n0 = main_f[i]['names'][0] if main_f[i]['names'] else ''
            dem = main_f[i]['dem'][0] if main_f[i]['dem'] else ''
            if n0.startswith('__tcf_') or explicit_spec_class(dem):
                init_refs[i][k] = INIT_W
            elif ev[i]['kind'] in ('unknown', 'local-hdr'):
                init_refs[i][k] = INIT_W / 2

    rows, miss = [], []
    for i, f in enumerate(main_f):
        sc = {}
        e = ev[i]
        e['strong'], e['weak'] = [], []
        if e['kind'] == 'anchor':
            for p in e['cands']:
                if p in path_slot:
                    e['strong'].append(path_slot[p])
                for k in base_slot.get(basename(p), ()):
                    if slots[k].get('path') in (None, p) and k not in e['strong']:
                        e['weak'].append(k)
            for k in e['strong']:
                sc[k] = sc.get(k, 0) + A_STRONG
            for k in e['weak']:
                sc[k] = max(sc.get(k, 0), A_WEAK)
            if not e['strong'] and not e['weak']:
                e['kind'] = 'moved'          # SDK code whose file has no slot: renamed/merged by Crowbar
        if e.get('text_why') == 'sdk-def' and not e['strong']:
            phase[i] = None                  # Crowbar's copy of SDK code: inline-ness not known
        if e['kind'] in ('unknown', 'moved', 'local-hdr') or (e['kind'] == 'anchor' and not e['strong']):
            for k in name_slots(aff_class(f)):
                sc[k] = sc.get(k, 0) + NAME_W
        votes = collections.Counter()
        for a in set(FE.get(f['a'], {}).get('d', [])):
            oi = D.obj(a)
            if oi is not None and oi in owner:
                w = private(oi)
                if w:
                    votes[owner[oi]] += w
        e['dvotes'] = dict(votes)
        for k, v in votes.items():
            sc[k] = sc.get(k, 0) + DATA_W * min(v, 3)
        e['init'] = init_refs.get(i, {})
        for k, v in e['init'].items():
            sc[k] = sc.get(k, 0) + v
        rows.append(sc)
        miss.append(A_MISS if e['strong'] else 0.0)

    def viterbi(rows):
        """Monotone two-phase path. Each TU is [own .text functions][COMDAT sections it emitted first];
        a function stays in its predecessor's slot (text -> text, text/tail -> tail) or starts the
        text phase of any later slot. Known COMDATs are penalised in the text phase, functions that
        cannot be COMDAT (statics, explicit specialisations, .cpp definitions) in the tail."""
        ar = np.arange(NS)
        Vt = Vc = None
        bt = np.zeros((N, NS), dtype=np.int16)   # text-state backpointer: state id (tail = NS + slot)
        bc = np.zeros((N, NS), dtype=np.int16)
        for i in range(N):
            em = np.full(NS, miss[i])
            for k, v in rows[i].items():
                em[k] = v
            et = em + (PHASE if phase[i] == 'tail' else 0.0)
            # unforced functions stay in the text phase until the TU's first known COMDAT
            ec = em + (PHASE if phase[i] == 'text' else -0.01 if phase[i] is None else 0.0)
            if Vt is None:
                Vt, Vc = et, ec + PHASE
                bt[i], bc[i] = ar, ar
                continue
            best = np.maximum(Vt, Vc)
            best_id = np.where(Vt >= Vc, ar, ar + NS)
            pm = np.maximum.accumulate(best)
            is_new = np.empty(NS, dtype=bool)
            is_new[0] = True
            is_new[1:] = best[1:] > pm[:-1]
            am = np.maximum.accumulate(np.where(is_new, ar, 0))
            come = np.full(NS, -np.inf)
            come[1:] = pm[:-1] + MOVE
            from_id = np.zeros(NS, dtype=np.int64)
            from_id[1:] = best_id[am[:-1]]
            # on ties enter the later slot as late as possible: unevidenced code between two
            # TUs' evidence stays with the earlier TU
            stay = Vt > come
            nVt = np.where(stay, Vt, come) + et
            bt[i] = np.where(stay, ar, from_id)
            from_tail = Vc >= Vt
            nVc = np.where(from_tail, Vc, Vt) + ec
            bc[i] = np.where(from_tail, ar + NS, ar)
            Vt, Vc = nVt, nVc
        lab = np.zeros(N, dtype=np.int32)
        ph = np.zeros(N, dtype=np.int8)
        st = int(np.argmax(np.concatenate([Vt, Vc])))
        for i in range(N - 1, -1, -1):
            k, tail = st % NS, st >= NS
            lab[i], ph[i] = k, tail
            st = int(bc[i][k] if tail else bt[i][k])
        return lab, ph

    lab, ph = viterbi(rows)
    cls_slot = collections.defaultdict(collections.Counter)
    for i, f in enumerate(main_f):
        e = ev[i]
        if e['kind'] != 'comdat' and rows[i] and int(lab[i]) in rows[i]:
            c = aff_class(f)
            if c:
                cls_slot[c][int(lab[i])] += 1
    for i, f in enumerate(main_f):
        if ev[i]['kind'] in ('comdat', 'toolchain'):
            continue
        c = aff_class(f)
        if c in cls_slot:
            tot = sum(cls_slot[c].values())
            for k, v in cls_slot[c].most_common(2):
                rows[i][k] = rows[i].get(k, 0) + CLASS_W * v / tot
    lab, ph = viterbi(rows)

    if os.environ.get('MS_DEBUG'):          # MS_DEBUG=lo,hi (hex): dump evidence of that address range
        lo, hi = (int(x, 16) for x in os.environ['MS_DEBUG'].split(','))
        for i, f in enumerate(main_f):
            if lo <= f['a'] < hi:
                print(hex(f['a']), int(lab[i]), slots[int(lab[i])]['base'], 'tail' if ph[i] else 'text',
                      phase[i], ev[i]['kind'], rows[i], miss[i], (f['dem'] or [''])[0][:60])
    out_f = []
    for i, f in enumerate(main_f):
        e = ev[i]
        k = int(lab[i])
        if e['kind'] == 'toolchain':
            how = 'toolchain'
        elif k in e['strong']:
            how = 'anchor'
        elif k in e['weak']:
            how = 'anchor-same-name'
        elif k in e['init']:
            how = 'static-init'
        elif str(k) in {str(x) for x in e['dvotes']}:
            how = 'data'
        elif k in rows[i]:
            how = 'class'
        else:
            how = 'adjacency'
        out_f.append(dict(a=f['a'], size=f['size'], name=f['names'][0] if f['names'] else None,
                          dem=f['dem'][0] if f['dem'] else None, slot=k, kind=e['kind'], how=how,
                          phase='tail' if ph[i] else 'text',
                          cands=e['cands'], via=e.get('via'), hdr=e.get('hdr', []),
                          dvotes={str(x): v for x, v in e['dvotes'].items()}, cmp=CMP.get(f['a'])))
    if holdout:
        judged = [(i, c) for i, c in holdout.items() if any(p in path_slot for p in c)]
        ok = sum(1 for i, c in judged if slots[int(lab[i])].get('path') in c)
        print(f'holdout: {len(judged)} hidden anchors with a TU of their own, {ok} placed back '
              f'({100 * ok / max(1, len(judged)):.1f}%)')
        return
    res = dict(slots=slots, funcs=out_f, data_ranges={str(k): v for k, v in rng.items()},
               owner={str(D.objs[oi][0]): k for oi, k in owner.items()}, first_lib=first_lib)
    json.dump(res, open(cfg.scratch('assign_srv.json'), 'w'))
    strong = [i for i, e in enumerate(ev) if e['strong']]
    agree = sum(1 for i in strong if int(lab[i]) in ev[i]['strong'])
    print(f'{N} main functions, {NS} slots ({sum(1 for s in slots if s["kind"] == "extra")} extra), '
          f'{len(set(lab.tolist()))} used; idents {collections.Counter(s["ident"] for s in slots)}; '
          f'strong anchors {len(strong)} agreeing {agree}; how {collections.Counter(f["how"] for f in out_f)}')


if __name__ == '__main__':
    main(sys.argv[1:])
