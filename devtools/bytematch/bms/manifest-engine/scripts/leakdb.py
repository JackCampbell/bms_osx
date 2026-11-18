"""Per-module definition database built from the libclang index (index_leak.py) and projects.json."""
import gzip, json, os, re
import cfg, index_leak
from names import qual as _q

THIRD_PARTY_TU = [
    (re.compile(r'^utils/lzma/'), 'LZMA SDK'),
    (re.compile(r'^utils/bzip2/'), 'bzip2 1.0.2'),
    (re.compile(r'^utils/jpeglib/'), 'libjpeg 8b'),
    (re.compile(r'^tier1/snappy'), 'snappy'),
    (re.compile(r'^external/(?!vpc/)'), 'external'),
]

ALT_INDEXES = {
    'bytematch': '/Volumes/Storage/sco/bms-survey/delta-scratch/idx/bytematch.json',
    'sdk_mp_0d8dceea': '/Volumes/Storage/sco/bms-survey/delta-scratch/idx/sdk_0d8dceea_mp.json',
    'leak_any': '/Volumes/Storage/sco/bms-survey/delta-scratch/idx/leak.json',
}


def third_party_of(path):
    for rx, lab in THIRD_PARTY_TU:
        if rx.search(path):
            return lab
    return None


class TU:
    __slots__ = ('idx', 'path', 'origin', 'key', 'own', 'hdr', 'classes', 'ndiag', 'rank', 'third', 'new',
                 'basis', 'variant')

    def __init__(self, idx, path, origin, key=None, new=False):
        self.idx, self.path, self.origin, self.key, self.new = idx, path, origin, key, new
        self.own, self.hdr, self.classes, self.ndiag = [], [], {}, 0
        self.rank = idx
        self.third = third_party_of(path) if path else None
        self.basis = None
        self.variant = None

    @property
    def base(self):
        return os.path.basename(self.path) if self.path else None


def load_projects():
    return json.load(open(os.path.join(cfg.OUT, 'projects.json')))


def tu_list(pj, mod, variant):
    P = pj['modules'][mod][variant]
    out = []
    for f in P['files']:
        if f.endswith(('.cpp', '.c', '.cc', '.cxx')):
            out.append((f, 'module', P))
    for lib in P['libs']:
        if lib.startswith('-l'):
            continue
        L = pj['libs'].get(lib, {}).get(variant)
        if L is None:
            out.append((None, 'archive:' + lib, None))
            continue
        for f in L['files']:
            if f.endswith(('.cpp', '.c', '.cc', '.cxx')):
                out.append((f, 'lib:' + lib, L))
    return out


class DB:
    def __init__(self, mod, variant):
        self.mod, self.variant = mod, variant
        pj = load_projects()
        self.project = pj['modules'][mod][variant]
        self.tus = []
        idxdir = os.path.join(cfg.SCRATCH, 'index')
        for k, (path, origin, P) in enumerate(tu_list(pj, mod, variant)):
            if path is None:
                t = TU(k, None, origin)
                t.third = cfg.EXTERNAL_LIBS.get(origin.split(':', 1)[1], 'external archive')
                self.tus.append(t)
                continue
            key = index_leak.tu_key(path, index_leak.tu_args(P, path))
            t = TU(k, path, origin, key)
            t.variant = variant
            fn = os.path.join(idxdir, key + '.json.gz')
            if os.path.exists(fn):
                d = json.load(gzip.open(fn, 'rt'))
                t.ndiag = d.get('ndiag', 0)
                t.classes = d.get('classes', {})
                for row in d['defs']:
                    mg, q, disp, f, l1, l2, fl = row
                    if f == path or (f.endswith(('.cpp', '.c', '.cxx', '.cc')) and not f.endswith('.h')):
                        t.own.append(row)
                    else:
                        t.hdr.append(row)
            self.tus.append(t)
        self._build()

    def _build(self):
        self.mg_tu, self.q_tu, self.mg_hdr, self.q_hdr, self.cls_file = {}, {}, {}, {}, {}
        self.q_tmpl = set()
        for t in self.tus:
            for mg, q, disp, f, l1, l2, fl in t.own:
                if mg:
                    self.mg_tu.setdefault(mg, set()).add(t.idx)
                self.q_tu.setdefault(q, set()).add(t.idx)
                if 't' in fl:
                    self.q_tmpl.add(q)
            for mg, q, disp, f, l1, l2, fl in t.hdr:
                if mg:
                    self.mg_hdr.setdefault(mg, f)
                self.q_hdr.setdefault(q, set()).add(f)
            for c, (f, line) in t.classes.items():
                self.cls_file.setdefault(c, f)
        self.by_path = {}
        for t in self.tus:
            if t.path:
                self.by_path.setdefault(t.path, []).append(t.idx)
        self.topdirs = {t.path.split('/')[0] for t in self.tus if t.path} | {'public', 'common', 'external'}
        self.by_base = {}
        for t in self.tus:
            if t.path:
                self.by_base.setdefault(t.base.lower(), []).append(t.idx)


_ALT = {}


def alt_index(name):
    if name not in _ALT:
        p = ALT_INDEXES[name]
        _ALT[name] = json.load(open(p)) if os.path.exists(p) else {}
    return _ALT[name]


def alt_key(q):
    """Key format of the delta survey's regex indexes: last two qualified components."""
    parts = []
    depth, cur = 0, ''
    i = 0
    while i < len(q):
        c = q[i]
        if c == '(':
            depth += 1
        elif c == ')':
            depth -= 1
        if depth == 0 and q[i:i + 2] == '::':
            parts.append(cur)
            cur = ''
            i += 2
            continue
        cur += c
        i += 1
    parts.append(cur)
    return '::'.join(parts[-2:])
