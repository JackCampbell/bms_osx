"""Owner-free slot signatures for the retail vtables, with names propagated where slots are unnamed.

A slot's signature is the demangled method without its class ('GetModelIndex() const');
destructors become '~', pure virtuals stay None until a name is found. Unnamed slots
(stripped modules, pure virtuals) take the signature of the same slot:

  - in a base class's table (a derived table starts with each base's table),
  - in any derived class's table (overriders keep the slot's signature),
  - in the same class of another Black Mesa module whose tables have the same lengths
    (one build, one set of headers). There, a symbol-table name also replaces a name that
    came from a stripped module's code-similarity map.
"""
import json
import os
import re

import paths

THUNK = re.compile(r'^(?:non-virtual|virtual) thunk to ')
# how much a slot name is trusted, by extract_elf.py provenance
STRENGTH = {'symbol': 2, 'import': 2, 'thunk': 2, 'map': 1, 'thunk-map': 1}


def strip_owner(sym):
    """'CFoo::Bar(int) const' -> 'Bar(int) const'; destructors -> '~'; unnamed -> None."""
    if sym is None or sym == '__cxa_pure_virtual' or sym.startswith('sub_') or sym.startswith('ptr '):
        return None
    s = THUNK.sub('', sym)
    if '/' in s.split('(')[0]:
        s = s.split('/', 1)[1]
    depth, paren = 0, None
    for i, ch in enumerate(s):
        if ch == '<':
            depth += 1
        elif ch == '>':
            depth -= 1
        elif ch == '(' and depth == 0:
            paren = i
            break
    head = s[:paren] if paren is not None else s
    depth, cut = 0, 0
    for i, ch in enumerate(head):
        if ch == '<':
            depth += 1
        elif ch == '>':
            depth -= 1
        elif depth == 0 and head[i:i + 2] == '::':
            cut = i + 2
    out = s[cut:]
    if out.startswith('~'):
        return '~'
    return re.sub(r'\s*\[clone [^\]]*\]|\s*\(\.(?:part|isra|constprop)\.\d+\)', '', out)


def load_module(mod):
    p = os.path.join(paths.RETAIL, mod + '.json')
    return json.load(open(p)) if os.path.exists(p) else None


def module_sigs(mods):
    """{module: {class: {'tables': [(ott, [sig|None]), ...], 'bases': [...], 'pure': [[bool]]}}} with propagation."""
    data = {}
    for m in mods:
        d = load_module(m)
        if not d:
            continue
        cls = {}
        for c, v in d['classes'].items():
            if not v.get('tables'):
                continue
            cls[c] = {'tables': [[t['offset_to_top'], [strip_owner(s) for s in t['slots']]] for t in v['tables']],
                      'strength': [[STRENGTH.get(x, 0) for x in t.get('src', [None] * len(t['slots']))]
                                   for t in v['tables']],
                      'pure': [[s == '__cxa_pure_virtual' for s in t['slots']] for t in v['tables']],
                      'bases': v.get('bases', []), 'named_raw': sum(1 for t in v['tables'] for s in t['slots']
                                                                    if s and not s.startswith('sub_'))}
        for c, v in d['classes'].items():
            if c not in cls and v.get('bases') is not None:
                cls[c] = {'tables': [], 'strength': [], 'pure': [], 'bases': v['bases'], 'named_raw': 0}
        data[m] = cls
    for _ in range(6):
        changed = 0
        for m, cls in data.items():
            changed += _propagate_bases(cls)
        changed += _propagate_modules(data)
        if not changed:
            break
    return data


def _table(cls, c, ott):
    """-> (signatures, strengths) of class c's table at offset_to_top ott, or (None, None)."""
    v = cls.get(c, {})
    for k, t in enumerate(v.get('tables', [])):
        if t[0] == ott:
            return t[1], v['strength'][k]
    return None, None


def _propagate_bases(cls):
    """Fill unnamed slots from base tables (up) and from derived tables (down); names keep their strength."""
    changed = 0
    for d, v in cls.items():
        for base in v.get('bases', []):
            if len(base) > 2 and 'virtual' in base[2:]:
                continue
            b, off = base[0], base[1]
            if b not in cls:
                continue
            for k, (bott, bsl) in enumerate(cls[b]['tables']):
                bst = cls[b]['strength'][k]
                dsl, dst = _table(cls, d, bott - off)
                if dsl is None:
                    continue
                for i in range(min(len(bsl), len(dsl))):
                    if dsl[i] is None and bsl[i] is not None:
                        dsl[i], dst[i] = bsl[i], bst[i]
                        changed += 1
                    elif bsl[i] is None and dsl[i] is not None:
                        bsl[i], bst[i] = dsl[i], dst[i]
                        changed += 1
    return changed


def _propagate_modules(data):
    changed = 0
    by_class = {}
    for m, cls in data.items():
        for c, v in cls.items():
            if v['tables']:
                by_class.setdefault(c, []).append(v)
    for c, vs in by_class.items():
        if len(vs) < 2:
            continue
        shapes = {}
        for v in vs:
            shapes.setdefault(tuple((t[0], len(t[1])) for t in v['tables']), []).append(v)
        for group in shapes.values():
            if len(group) < 2:
                continue
            for ti in range(len(group[0]['tables'])):
                for si in range(len(group[0]['tables'][ti][1])):
                    named = [g for g in group if g['tables'][ti][1][si] is not None]
                    if not named:
                        continue
                    best = max(named, key=lambda g: g['strength'][ti][si])
                    known, strength = best['tables'][ti][1][si], best['strength'][ti][si]
                    for g in group:
                        cur = g['tables'][ti][1][si]
                        if cur is None or (strength >= 2 and g['strength'][ti][si] < 2 and cur != known):
                            g['tables'][ti][1][si] = known
                            g['strength'][ti][si] = min(strength, 1.5)
                            changed += 1
    return changed


def coverage(data):
    out = {}
    for m, cls in data.items():
        tot = sum(len(t[1]) for v in cls.values() for t in v['tables'])
        named = sum(1 for v in cls.values() for t in v['tables'] for s in t[1] if s is not None)
        out[m] = (named, tot)
    return out
