"""Map retail functions to source files (translation units) and recover object order.

Evidence, strongest first:
  symbol     the retail mangled name (GCC clone suffixes stripped) is defined in exactly one TU's own file
  sinit      `_GLOBAL__sub_I_<file>` static initializer names the object's main file
  file       a `/workspace/src/<path>` string referenced by the function names a TU
  qualname   same qualified name, different signature (Crowbar changed parameters)
  class      unanchored member function whose class is anchored in a neighbouring object
  between    unanchored function between two anchors of the same object (GCC emits a TU contiguously)
  comdat     inline/template code from a header placed after the preceding object (COMDAT kept first)
  gap-*      position-only placement between two different objects
.text layout (ld 2.22 default script): .text.unlikely, .text.exit, .text.startup, .text.hot, then .text,
each in link order. The startup block (static initializers) therefore lists objects in link order.
"""
import collections, os, re
import elfmod, leakdb
from names import qual, cls
from leakdb import TU

TOOLCHAIN = {
    '_init', '_fini', 'deregister_tm_clones', 'register_tm_clones', '__do_global_dtors_aux', 'frame_dummy',
    '__do_global_ctors_aux', '__x86.get_pc_thunk.bx', '__x86.get_pc_thunk.cx', '__x86.get_pc_thunk.dx',
    '__x86.get_pc_thunk.ax', '__x86.get_pc_thunk.si', '__x86.get_pc_thunk.di', '__x86.get_pc_thunk.bp',
    '__i686.get_pc_thunk.bx', '__i686.get_pc_thunk.cx', 'atexit', '__stat', 'stat', 'fstat', 'lstat', '__fstat',
    '__lstat', 'stat64', 'fstat64', 'lstat64', '__stat64', '__fstat64', '__lstat64', 'mknod', '__mknod',
    'fstatat', 'fstatat64', '__libc_csu_init', '__libc_csu_fini', '__udivdi3', '__umoddi3', '__divdi3',
    '__moddi3', 'pthread_atfork', '__stack_chk_fail_local', 'set_fast_math',
}
# static libgcc_eh unwinder (linked by -static-libgcc)
LIBGCC_EH = re.compile(
    r'^(_Unwind_\w+|uw_\w+|__register_frame\w*|__deregister_frame\w*|__frame_state_for|execute_cfa_program|'
    r'execute_stack_op|init_dwarf_reg_size_table|read_[su]leb128|read_encoded_value\w*|size_of_encoded_value|'
    r'get_cie_encoding|base_from_object|base_from_cb_data|fde_\w+|frame_downheap|frame_heapsort|'
    r'linear_search_fdes|binary_search_\w+|classify_object_over_fdes|add_fdes|search_object|init_object|'
    r'get_count|start_fde_sort|end_fde_sort|fde_insert|fde_split|unseen_objects|seen_objects|'
    r'__gcc_personality_v0|__emutls_\w+|emutls_\w+)(\.\w+\.\d+)?$')


class RF:
    __slots__ = ('addr', 'size', 'name', 'dem', 'q', 'c', 'block', 'cands', 'ev', 'tu', 'conf', 'hdr', 'newbase',
                 'files', 'kind', 'twin', 'lane', 'nconf', 'nmethod', 'note', 'leakdef', 'alt', 'aliases')

    def __init__(self, addr, size, name=None, dem=None):
        self.addr, self.size, self.name, self.dem = addr, size, name, dem
        self.q = qual(dem) if dem else None
        self.c = cls(self.q) if self.q else None
        self.block = 'main'
        self.cands, self.ev, self.tu, self.conf = set(), None, None, 0.0
        self.hdr = self.newbase = None
        self.files, self.kind, self.twin, self.lane = [], None, None, None
        self.nconf = self.nmethod = self.note = None
        self.leakdef = None
        self.alt = None
        self.aliases = None

    @property
    def base(self):
        return elfmod.strip_suffix(self.name) if self.name else None


_CTOR = re.compile(r'([CD])([0-5])(?=E|I|B)')


def _variant(mg, table):
    """GCC emits C1/C2 (complete/base) constructors and D0/D1/D2 destructors; libclang names one."""
    if mg in table:
        return mg
    ms = list(_CTOR.finditer(mg))
    if not ms:
        return None
    m = ms[-1]
    for alt in ('1', '2', '0'):
        cand = mg[:m.start(2)] + alt + mg[m.end(2):]
        if cand in table:
            return cand
    return None


ZLIB = re.compile(
    r'^(adler32\w*|crc32\w*|get_crc_table|gf2_matrix_\w+|deflate\w*|inflate\w*|fill_window|longest_match|lm_init|'
    r'putShortMSB|flush_pending|read_buf|updatewindow|fixedtables|syncsearch|zlibVersion|zlibCompileFlags|zError|'
    r'zcalloc|zcfree|compress2?|compressBound|uncompress|gz\w+|_tr_\w+|init_block|pqdownheap|gen_bitlen|gen_codes|'
    r'build_tree|scan_tree|send_tree|build_bl_tree|send_all_trees|compress_block|detect_data_type|bi_reverse|'
    r'bi_flush|bi_windup|copy_block|tr_static_init)(\.\w+\.\d+)?$')


# libedit's C API and static helpers (only applied to modules that link libedit)
LIBEDIT = re.compile(
    r'^(el_\w+|ch_\w+|c_\w+|cv_\w+|ce_\w+|ed_\w+|em_\w+|vi_\w+|hist_\w+|history\w*|tty_\w+|terminal_\w+|'
    r'term_\w+|map_\w+|keymacro_\w+|key_\w+|read_\w+|re_\w+|sig_\w+|parse_\w+|prompt_\w+|refresh_\w+|'
    r'search_\w+|tok_\w+|fn_\w+|rl_\w+|readline\w*|add_history|init_tinfo_functions|_el_\w+|_fn_\w+|'
    r'ct_\w+|wcsdup|wcstok|fgetln|strlcpy|strlcat|vis\w*|strvis\w*|unvis\w*|strunvis\w*|filename_completion\w*|'
    r'completion_matches|tilde_expand|username_completion\w*|fn_tilde_expand|setup_tinfo\w*)(\.\w+\.\d+)?$')


def _thirdparty_name(f, edit=False):
    """-> archive stem for code from a prebuilt third-party archive, recognised by name."""
    d = f.dem or ''
    if 'CryptoPP::' in d:
        return 'libcryptopp'
    n = f.name or ''
    if n.startswith('_Z'):
        return None
    if n.startswith(('curl_', 'Curl_')):
        return 'libcurl'
    if ZLIB.match(n):
        return 'libz'
    if edit and LIBEDIT.match(n):
        return 'libedit'
    return None


def _archive_tu(tus, stem):
    for t in tus:
        if t.origin == 'archive:' + stem:
            return t
    import cfg
    t = TU(len(tus), None, 'archive:' + stem)
    t.third = cfg.EXTERNAL_LIBS.get(stem, stem)
    t.rank = len(tus) + 1000
    t.basis = 'not in the leak VPC link line; recognised by function names'
    tus.append(t)
    return t


def assign(funcs, db, refs=None):
    """funcs: RF list sorted by address. refs: {addr: [paths]}. Returns dict with tus (incl. new ones)."""
    refs = refs or {}
    tus = list(db.tus)
    # ---- blocks
    sinit = [f for f in funcs if f.name and f.name.startswith('_GLOBAL__sub_I_')]
    if sinit:
        s0, s1 = sinit[0].addr, sinit[-1].addr + sinit[-1].size
        for f in funcs:
            f.block = 'pre' if f.addr < s0 else ('startup' if f.addr < s1 else 'main')
    # ---- candidates
    for f in funcs:
        f.files = refs.get(f.addr, [])
        if not f.name:
            continue
        b = f.base
        if b in TOOLCHAIN or b.startswith(('__x86.get_pc_thunk', '__i686.get_pc_thunk')) or \
                (LIBGCC_EH.match(f.name) and b not in db.mg_tu):
            f.kind = 'toolchain'
            continue
        if b.startswith('_GLOBAL__sub_I_'):
            base = b[len('_GLOBAL__sub_I_'):].lower()
            c = db.by_base.get(base)
            if c:
                f.cands, f.ev = set(c), 'sinit'
            else:
                f.newbase = b[len('_GLOBAL__sub_I_'):]
            continue
        b = _variant(b, db.mg_tu) or b
        if b in db.mg_tu:
            f.cands, f.ev, f.leakdef = set(db.mg_tu[b]), 'symbol', 'symbol'
        if not f.cands:
            for p in f.files:
                if p in db.by_path:
                    f.cands, f.ev = set(db.by_path[p]), 'file'
                    break
        if not f.cands and f.q in db.q_tu:
            kind = 'template' if f.q in db.q_tmpl else 'qualname'
            f.cands, f.ev, f.leakdef = set(db.q_tu[f.q]), kind, kind
        b = _variant(b, db.mg_hdr) or b
        if b in db.mg_hdr:
            f.hdr = db.mg_hdr[b]
            f.leakdef = f.leakdef or 'header'
        elif f.q in db.q_hdr:
            f.hdr = sorted(db.q_hdr[f.q])[0]
            f.leakdef = f.leakdef or 'header'
        if not f.leakdef:
            for p in f.files:
                if p.endswith('.h'):
                    f.hdr = p
    edit = any(t.origin == 'archive:libedit' for t in tus)
    for f in funcs:
        if f.kind == 'toolchain' or f.cands or not f.name or f.block == 'startup':
            continue
        stem = _thirdparty_name(f, edit) or ('libcrypto' if f.kind == 'third-party' else None)
        if stem and f.base not in db.mg_tu:
            t = _archive_tu(tus, stem)
            f.kind, f.tu, f.ev, f.conf, f.cands = 'third-party', t.idx, 'third-party-name', 0.9, {t.idx}
    _elsewhere(funcs, tus, db)
    # ---- startup order: objects with static initializers, in link order (includes new objects)
    sorder = []
    for f in funcs:
        if f.block != 'startup' or not f.name or not f.name.startswith('_GLOBAL__sub_I_'):
            continue
        sorder.append(f)
    # resolve duplicate basenames in startup order by rank monotonicity
    last_rank = -1
    for f in sorder:
        if len(f.cands) > 1:
            ok = sorted((tus[i].rank for i in f.cands if tus[i].rank > last_rank))
            pick = [i for i in f.cands if ok and tus[i].rank == ok[0]]
            if pick:
                f.cands = {pick[0]}
        if len(f.cands) == 1:
            last_rank = tus[next(iter(f.cands))].rank
    # new objects from static initializers: rank between neighbours
    for k, f in enumerate(sorder):
        if f.newbase is None:
            continue
        prev = next((tus[next(iter(g.cands))] for g in reversed(sorder[:k]) if len(g.cands) == 1), None)
        nxt = next((tus[next(iter(g.cands))] for g in sorder[k + 1:] if len(g.cands) == 1), None)
        lo = prev.rank if prev else -1
        hi = nxt.rank if nxt else lo + 1
        hits = leak_basenames().get(f.newbase.lower(), [])
        tp = [h for h in hits if leakdb.third_party_of(h)]
        basis = f'static initializer _GLOBAL__sub_I_{f.newbase} between {prev.path if prev else "start"} ' \
                f'and {nxt.path if nxt else "end"}'
        if tp and len(tp) == len(hits):
            stem = 'libcryptopp' if any('crypto++' in h for h in tp) else None
            arch = [t for t in tus if t.path is None and t.rank >= lo and (stem is None or t.origin.endswith(stem))]
            if arch:
                f.cands, f.ev = {min(arch, key=lambda t: t.rank).idx}, 'sinit'
                f.note = f'{basis}; leak: {", ".join(tp[:3])}'
                continue
        t = TU(len(tus), None, prev.origin if prev else 'module', new=True)
        t.rank = lo + (hi - lo) * 0.5
        t.path = infer_path(f.newbase, prev, nxt, db)
        t.basis = basis + (f'; leak has {", ".join(hits[:3])}' if hits else '')
        tus.append(t)
        f.cands, f.ev = {t.idx}, 'sinit'
    for f in funcs:
        if len(f.cands) == 1 and f.ev in ('symbol', 'sinit', 'file', 'qualname', 'template'):
            f.tu = next(iter(f.cands))
            f.conf = {'symbol': 0.99, 'sinit': 0.99, 'file': 0.95, 'qualname': 0.85, 'template': 0.95}[f.ev]
    # ---- main block: displaced anchors (moved functions) are re-placed by position
    main = [f for f in funcs if f.block == 'main']
    _displace(main, tus)
    _fill(main, tus, db)
    _elsewhere_objects(main, tus, db)
    pre = [f for f in funcs if f.block == 'pre']
    _fill(pre, tus, db, allow_gap=False)
    for f in funcs:
        if f.leakdef or f.kind or not f.dem:
            continue
        if 'thunk to ' in f.dem:
            f.leakdef = 'thunk'
        elif f.c and _is_special(f.q) and f.c in db.cls_file:
            f.leakdef = 'implicit'
    for f in funcs:
        if f.kind == 'toolchain':
            f.tu = None
        if f.tu is not None and tus[f.tu].third:
            f.kind = f.kind or 'third-party'
    return tus


ELSEWHERE = (('leak_any', 'leak'), ('bytematch', 'our tree'), ('sdk_mp_0d8dceea', 'SDK 2013 MP 0d8dceea'))


def _elsewhere(funcs, tus, db):
    """Tag functions the module's VPC files lack but another source file defines (leak first, then our
    tree, then SDK 2013 MP; the delta survey's regex indexes key names by their last two components)."""
    for f in funcs:
        if f.kind or f.cands or f.leakdef not in (None, 'header') or not f.q or f.block == 'startup':
            continue
        key = leakdb.alt_key(f.q)
        for idxname, label in ELSEWHERE:
            fl = sorted({p for p in leakdb.alt_index(idxname).get(key, []) if p.endswith(('.cpp', '.c', '.cc', '.cxx'))})
            if len(fl) == 1:
                f.alt = (fl[0], label)
                if fl[0].split('/')[0] not in db.topdirs:
                    f.alt = (fl[0], label + ' (implausible directory)')
                break
            if fl:
                break


def _elsewhere_objects(funcs, tus, db):
    """A run of two or more position-placed functions defined in one file outside the VPC list becomes an
    object of its own (a file Crowbar added to the project); single functions keep their placement."""
    runs, cur = [], []
    for f in funcs:
        weak = f.ev in (None, 'gap-prev', 'gap-next', 'gap-multi', 'gap-single', 'comdat')
        if f.alt and weak and f.block == 'main' and (not cur or cur[-1].alt == f.alt):
            cur.append(f)
            continue
        if len(cur) >= 2:
            runs.append(cur)
        cur = [f] if (f.alt and weak and f.block == 'main') else []
    if len(cur) >= 2:
        runs.append(cur)
    made = {}
    for fs in runs:
        path, label = fs[0].alt
        if path in db.by_path or 'implausible' in label:
            continue
        existing = [t for t in tus if t.new and t.path and t.origin != 'added' and
                    os.path.basename(t.path).lower() == os.path.basename(path).lower()]
        if existing:
            t = existing[0]
            if t.basis and 'source:' not in t.basis:
                t.basis += f'; source: {label} {path}'
            for f in fs:
                f.tu, f.ev, f.conf, f.leakdef = t.idx, 'elsewhere', 0.8, 'elsewhere:' + label
            continue
        if path not in made:
            t = TU(len(tus), path, 'added', new=True)
            t.rank = len(db.tus) + 0.5
            t.third = leakdb.third_party_of(path)
            t.basis = f'functions defined in {label} {path}, which the leak VPC list lacks'
            tus.append(t)
            made[path] = t
        t = made[path]
        for f in fs:
            f.tu, f.ev, f.conf, f.leakdef = t.idx, 'elsewhere', 0.75, 'elsewhere:' + label


def _is_special(q):
    leaf = q.rsplit('::', 1)[-1]
    c = q.rsplit('::', 2)[-2] if q.count('::') >= 1 else ''
    return leaf in (c, '~' + c, 'operator=')


def infer_path(base, prev, nxt, db):
    """Directory of a new object from its link-order neighbours. Module sources follow VPC order (sorted by
    path); archive members follow pull order, so a new member takes its predecessor's directory."""
    if prev is not None and prev.path and prev.origin.startswith('lib:'):
        return f'{os.path.dirname(prev.path)}/{base}'
    cands = []
    for t in (prev, nxt):
        if t is not None and t.path:
            d = os.path.dirname(t.path)
            if d not in cands:
                cands.append(d)
    for d in cands:
        p = f'{d}/{base}'
        lo = (prev.path or '').lower() if prev else ''
        hi = (nxt.path or '').lower() if nxt else '\uffff'
        if lo <= p.lower() <= hi:
            return p
    return f'{cands[0]}/{base}' if cands else base


_BASENAMES = None


def leak_basenames():
    """basename (lower case) -> leak source paths."""
    global _BASENAMES
    if _BASENAMES is None:
        import cfg
        _BASENAMES = collections.defaultdict(list)
        root = cfg.LEAK_PRISTINE
        for dp, dns, fns in os.walk(root):
            dns[:] = [d for d in dns if not d.startswith('.')]
            for fn in fns:
                if fn.lower().endswith(('.cpp', '.c', '.cc', '.cxx')):
                    _BASENAMES[fn.lower()].append(os.path.relpath(os.path.join(dp, fn), root))
    return _BASENAMES


def _anchor(f):
    return f.tu is not None


def _displace(main, tus):
    anchors = [f for f in main if _anchor(f)]
    runs = []
    for f in anchors:
        if runs and runs[-1][0] == f.tu:
            runs[-1][1].append(f)
        else:
            runs.append((f.tu, [f]))
    best = {}
    for t, fs in runs:
        if t not in best or len(fs) > len(best[t]):
            best[t] = fs
    total = collections.Counter(f.tu for f in anchors)
    for k, (t, fs) in enumerate(runs):
        if fs is best[t]:
            continue
        if len(fs) <= 3 or len(fs) < 0.2 * total[t]:
            for f in fs:
                if f.ev == 'third-party-name':
                    f.tu = None     # third-party template/inline code emitted inside another object
                    continue
                f.note = f'displaced: leak defines it in {tus[t].path}'
                f.cands = set()
                f.tu, f.ev, f.conf = None, None, 0.0
    # order of objects in the main block = order of their best runs
    for t, fs in best.items():
        tus[t].basis = tus[t].basis or 'anchored'


def _fill(seq, tus, db, allow_gap=True):
    # class -> TU majority from anchored functions
    clsvote = collections.defaultdict(collections.Counter)
    for f in seq:
        if _anchor(f) and f.c:
            clsvote[f.c][f.tu] += 1
    cls2tu = {c: v.most_common(1)[0][0] for c, v in clsvote.items()}
    # object order for gaps: anchored objects by first address, others by rank
    first = {}
    for f in seq:
        if _anchor(f) and f.tu not in first:
            first[f.tu] = f.addr
    anchored = sorted(first, key=lambda t: first[t])
    order = list(anchored)
    rank_sorted = sorted(range(len(tus)), key=lambda i: tus[i].rank)
    for i in rank_sorted:
        if i in first:
            continue
        # insert after the anchored object with the largest rank below it
        pred = max((t for t in anchored if tus[t].rank < tus[i].rank), key=lambda t: tus[t].rank, default=None)
        pos = order.index(pred) + 1 if pred is not None else 0
        while pos < len(order) and order[pos] not in first and tus[order[pos]].rank < tus[i].rank:
            pos += 1
        order.insert(pos, i)
    opos = {t: k for k, t in enumerate(order)}
    idx = [k for k, f in enumerate(seq) if _anchor(f)]
    for gi in range(len(idx) + 1):
        lo = idx[gi - 1] if gi > 0 else -1
        hi = idx[gi] if gi < len(idx) else len(seq)
        if hi - lo <= 1:
            continue
        X = seq[lo].tu if lo >= 0 else None
        Y = seq[hi].tu if hi < len(seq) else None
        gap = seq[lo + 1:hi]
        if X is not None and X == Y:
            for f in gap:
                if f.ev == 'third-party-name':
                    f.tu, f.ev, f.conf = (X, 'comdat-third-party', 0.8) if tus[X].path else (X, 'third-party-name', 0.9)
                    continue
                if f.kind in ('toolchain', 'third-party'):
                    continue
                if f.cands and X not in f.cands and f.ev == 'symbol':
                    f.note = (f.note or '') + f' (leak: {", ".join(tus[i].path for i in f.cands)})'
                f.tu, f.ev, f.conf = X, 'between', 0.95
            continue
        between = []
        if X is not None and Y is not None and X in opos and Y in opos and opos[X] < opos[Y]:
            between = [t for t in order[opos[X] + 1:opos[Y]] if t not in first]
        elif X is None and Y is not None and Y in opos:
            between = [t for t in order[:opos[Y]] if t not in first]
        elif Y is None and X is not None and X in opos:
            between = [t for t in order[opos[X] + 1:] if t not in first]
        allowed = {t for t in (X, Y) if t is not None} | set(between)
        for f in gap:
            if f.ev == 'third-party-name':
                f.tu = next(iter(f.cands))
                continue
            if f.kind in ('toolchain', 'third-party'):
                continue
            if f.cands:
                hit = [t for t in f.cands if t in allowed]
                if hit:
                    f.tu, f.ev, f.conf = hit[0], (f.ev or 'symbol') + '-multi', 0.8
                    continue
            if f.c and f.c in cls2tu and cls2tu[f.c] in allowed:
                f.tu, f.ev, f.conf = cls2tu[f.c], 'class', 0.85
                continue
            if f.c and f.c in db.cls_file:
                p = db.cls_file[f.c]
                hit = [t for t in allowed if tus[t].path == p]
                if hit:
                    f.tu, f.ev, f.conf = hit[0], 'class-def', 0.8
                    continue
            if not allow_gap:
                continue
            if not f.hdr and f.q and f.q.startswith(('std::', '__gnu_cxx::')):
                f.hdr = '<libstdc++>'
            if not f.hdr and f.c in db.cls_file and db.cls_file[f.c].endswith(('.h', '.hpp', '.inl')) and \
                    _is_special(f.q or ''):
                f.hdr = db.cls_file[f.c]
            archives = [t for t in between if tus[t].path is None]
            if archives and not f.leakdef and not f.hdr and not (f.name or '').startswith('_Z') and f.name:
                if len(archives) == 1:
                    f.tu, f.ev, f.conf = archives[0], 'archive-slot', 0.75
                    continue
            if f.hdr and X is not None:
                f.tu, f.ev, f.conf = X, 'comdat', 0.7
            elif len(between) == 1:
                f.tu, f.ev, f.conf = between[0], 'gap-single', 0.75
            elif not between and X is not None:
                f.tu, f.ev, f.conf = X, 'gap-prev', 0.6
            elif not between and Y is not None:
                f.tu, f.ev, f.conf = Y, 'gap-next', 0.5
            elif _name_match(f, [t for t in allowed if tus[t].path], tus) is not None:
                f.tu, f.ev, f.conf = _name_match(f, [t for t in allowed if tus[t].path], tus), 'class-file', 0.75
            else:
                f.note = (f.note or '') + ' unresolved between ' + \
                    ', '.join(str(tus[t].path or tus[t].origin) for t in ([X] if X is not None else []) + between +
                              ([Y] if Y is not None else []))
                f.ev = 'gap-multi'
        # unresolved functions sandwiched between two placed functions of one object belong to it
        for k, f in enumerate(gap):
            if f.tu is not None or f.ev != 'gap-multi':
                continue
            a = next((g.tu for g in reversed(gap[:k]) if g.tu is not None), X)
            b = next((g.tu for g in gap[k + 1:] if g.tu is not None), Y)
            if a is not None and a == b:
                f.tu, f.ev, f.conf = a, 'between', 0.7
    return seq


def _name_match(f, cands, tus):
    """Object whose file name contains the function's class name (CPrecacheSystem -> precachesystem.cpp)."""
    q = f.q or ''
    if q.startswith('__Create') and q.endswith('_interface'):
        c = q[len('__Create'):-len('_interface')].lower()
        hit = [t for t in cands if os.path.splitext(os.path.basename(tus[t].path))[0].lower() in c]
        return hit[0] if len(hit) == 1 else None
    if not f.c:
        return None
    c = f.c.split('::')[-1].lower()
    keys = {c}
    if len(c) > 1 and c[0] in 'ci' and c[1:2].isalpha():
        keys.add(c[1:])
    hit = [t for t in cands if any(k and len(k) >= 4 and k in os.path.basename(tus[t].path).lower()
                                   for k in keys)]
    return hit[0] if len(hit) == 1 else None
