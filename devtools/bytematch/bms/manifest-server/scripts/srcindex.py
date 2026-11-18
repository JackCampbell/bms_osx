"""Load the libclang definition indexes (index_src.py output) as lookup tables."""
import json, os, re
import cfg

CLONE = re.compile(r'(\.(part|isra|constprop|cold|lto_priv)\.\d+)+$')
HDR = ('.h', '.hpp', '.inl', '.hxx')


def norm(n):
    """Clone suffixes dropped; C1/C2/C3 ctor and D0/D1/D2 dtor variants merged."""
    n = CLONE.sub('', n)
    return re.sub(r'([CD])[0-3](E|I)', r'\1x\2', n)


def is_header(path):
    return path.lower().endswith(HDR)


class Index:
    def __init__(self, trees=('sdk', 'leak')):
        self.by_mangled = {}   # norm mangled -> [(tree, file, line, kind, static, template, inclass)]
        self.by_qual = {}      # 'Class::method' / 'func' -> {(tree, file)} for templates and fallbacks
        self.classes = {}      # qualified class -> {(tree, file)}
        self.tus = {}          # tree -> set of parsed .cpp
        for t in trees:
            p = f'{cfg.WORK}/index/{t}.jsonl'
            if not os.path.exists(p):
                continue
            self.tus[t] = set()
            for line in open(p):
                r = json.loads(line)
                self.tus[t].add(r['tu'])
                for d in r['defs']:
                    rec = (t, d['f'], d['l'], d['k'], d['st'], d['t'], d['inl'])
                    if d['m']:
                        lst = self.by_mangled.setdefault(norm(d['m']), [])
                        if rec not in lst:
                            lst.append(rec)
                    q = (d['q'] + '::' if d['q'] else '') + d['n']
                    self.by_qual.setdefault(q, set()).add((t, d['f']))
                for c in r['classes']:
                    self.classes.setdefault(c['n'], set()).add((t, c['f']))

    def lookup(self, names):
        out = []
        for n in names:
            for rec in self.by_mangled.get(norm(n), ()):
                if rec not in out:
                    out.append(rec)
        return out
