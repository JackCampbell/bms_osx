#!/usr/bin/env python3
"""Diff retail Black Mesa class layouts against source-tree layouts.

Inputs: <scratch>/retail/*.json (retail.py), *.sizes.json (sizes.py) and
<scratch>/source/<tree>.json (srclayouts.py). For every retail class with
a vtable or size evidence, per module context and per tree:

  vtable  per table (keyed by offset_to_top): slots added in Black Mesa,
          removed, reordered, or with a changed signature; unnamed retail
          slots only count through their position and the table length.
  size    retail sizeof evidence (factory / new) against sizeof in the tree.

Writes <scratch>/diff.json (everything) and, under this directory,
delta.md / delta.csv (the prioritised header delta list for our tree) and
summary.json (counts).

Usage: diff.py [--trees leak sdkmp ours]
"""
import argparse
import collections
import csv
import gzip
import json
import os
import re

import paths
import retail_sigs
import srclayouts

# Interfaces whose version Crowbar changed or took from later Valve branches
# (bms-survey/engine-delta.md), with the retail classes that implement them.
BUMPED = {
    'VEngineClient015': ('IVEngineClient', 'engine', 'CEngineClient'),
    'VClient018': ('IBaseClientDLL', 'client', 'CHLClient'),
    'VClientPrediction002': ('IPrediction', 'client', 'CPrediction'),
    'VMaterialSystem081': ('IMaterialSystem', 'materialsystem', 'CMaterialSystem'),
    'EngineTraceClient004': ('IEngineTrace', 'engine', 'CEngineTraceClient'),
    'EngineTraceServer004': ('IEngineTrace', 'engine', 'CEngineTraceServer'),
    'VEngineServer023': ('IVEngineServer', 'engine', 'CVEngineServer'),
    'ServerGameDLL010': ('IServerGameDLL', 'server', 'CServerGameDLL'),
}
RANK = {'factory': 3, 'new': 2, 'new-inline': 1}


def norm_sig(s):
    if s is None:
        return None
    s = re.sub(r'\s+', '', s)
    return s


def same_sig(a, b):
    """Signatures from a pure virtual's dump line ('≈...', spelled as written) only compare by name."""
    if a.startswith('≈') or b.startswith('≈'):
        return name_of(a) == name_of(b)
    return norm_sig(a) == norm_sig(b)


def source_sig(sym, cls):
    """Probe slot symbol -> owner-free signature; the probe's own destructor becomes '~'."""
    if sym is None:
        return None
    if sym.startswith('≈'):
        return '~' if sym[1:].startswith('~') else sym
    if '__bm_p_' in sym:
        return '~' if '~__bm_p_' in sym else None
    if sym == '__cxa_pure_virtual':
        return 'pure'
    if sym.startswith('ptr '):
        return None
    return retail_sigs.strip_owner(sym)


def name_of(sig):
    return sig.split('(')[0].lstrip('≈') if sig else sig


def align(r, s):
    """Edit-distance alignment of retail slots r with source slots s.

    Unnamed slots (None) on either side match anything; named slots match when
    the method names agree. Yields ('match', i, j), ('add', i, None) for a
    retail-only slot and ('remove', i, j) for a source-only slot (i = retail
    position it would precede)."""
    def eq(a, b):
        return a is None or b is None or name_of(a) == name_of(b)

    def named_eq(a, b):
        return a is not None and b is not None and name_of(a) == name_of(b)

    n, m = len(r), len(s)
    if n == m and all(eq(a, b) for a, b in zip(r, s)):
        for k in range(n):
            yield ('match', k, k)
        return
    lo = 0
    while lo < n and lo < m and named_eq(r[lo], s[lo]):
        lo += 1
    hi_r, hi_s = n, m
    while hi_r > lo and hi_s > lo and named_eq(r[hi_r - 1], s[hi_s - 1]):
        hi_r -= 1
        hi_s -= 1
    for k in range(lo):
        yield ('match', k, k)
    rr, ss = r[lo:hi_r], s[lo:hi_s]
    a, b = len(rr), len(ss)
    # cost: gaps 1, named matches 0, matches through an unnamed slot 0.4 (so real names align first);
    # differently named slots never pair (a gap on each side instead)
    prev = [float(j) for j in range(b + 1)]
    back = [[0] * (b + 1) for _ in range(a + 1)]
    for j in range(1, b + 1):
        back[0][j] = 2
    for i in range(1, a + 1):
        cur = [float(i)] + [0.0] * b
        back[i][0] = 1
        ri = rr[i - 1]
        for j in range(1, b + 1):
            best, how = prev[j] + 1, 1          # retail-only
            if cur[j - 1] + 1 < best:
                best, how = cur[j - 1] + 1, 2   # source-only
            sj = ss[j - 1]
            if ri is None or sj is None:
                c = prev[j - 1] + 0.4
            elif name_of(ri) == name_of(sj):
                c = prev[j - 1]
            else:
                c = None
            if c is not None and c <= best:
                best, how = c, 0
            cur[j] = best
            back[i][j] = how
        prev = cur
    ops = []
    i, j = a, b
    while i > 0 or j > 0:
        how = back[i][j]
        if how == 0:
            ops.append(('match', lo + i - 1, lo + j - 1))
            i, j = i - 1, j - 1
        elif how == 1:
            ops.append(('add', lo + i - 1, None))
            i -= 1
        else:
            ops.append(('remove', lo + i, lo + j - 1))
            j -= 1
    yield from reversed(ops)
    for k in range(n - hi_r):
        yield ('match', hi_r + k, hi_s + k)


def compare_table(r, s):
    """r: retail sigs (None = unknown), s: source sigs (or 'pure') -> dict of differences."""
    out = {'retail_len': len(r), 'source_len': len(s)}
    sn = [x if x != 'pure' else None for x in s]
    # positional agreement wherever both sides are named
    if len(r) == len(s):
        bad = [i for i, (a, b) in enumerate(zip(r, sn)) if a and b and not same_sig(a, b)]
        if not bad:
            out['status'] = 'match'
            out['unknown'] = sum(1 for a in r if a is None)
            return out
    added, removed, sigchg = [], [], []
    first = None
    for op, i, j in align(r, sn):
        if op == 'match':
            a, b = r[i], sn[j]
            if a and b and not same_sig(a, b):
                sigchg.append({'index': i, 'retail': a, 'source': b})
                first = i if first is None else first
            continue
        if op == 'add':
            added.append({'index': i, 'retail': r[i]})
            first = i if first is None else first
        else:
            removed.append({'index': j, 'source': sn[j] or s[j]})
            first = i if first is None else first
    an = {name_of(x['retail']) for x in added if x['retail']}
    rn = {name_of(x['source']) for x in removed if x['source'] and x['source'] != 'pure'}
    moved = sorted(an & rn)
    out['status'] = 'mismatch'
    out['first_diff'] = first
    out['added'] = [x for x in added if not x['retail'] or name_of(x['retail']) not in moved]
    out['removed'] = [x for x in removed if not x['source'] or name_of(x['source']) not in moved]
    out['moved'] = moved
    out['signature'] = sigchg
    out['unknown_added'] = sum(1 for x in out['added'] if x['retail'] is None)
    if not out['added'] and not out['removed'] and not moved and not sigchg:
        out['status'] = 'match'
    return out


def compare_tables(rtabs, stabs):
    """Pair retail and source tables (by order when the counts agree, else by offset_to_top) and compare."""
    out = []
    sotts = list(stabs)
    if len(rtabs) == len(sotts):
        pairs = [(r, s) for r, s in zip(rtabs, sotts)]
    else:
        pairs = [(r, r[0] if r[0] in stabs else None) for r in rtabs]
    used = set()
    for (ott, sl), sott in pairs:
        if sott is None:
            out.append({'offset_to_top': ott, 'status': 'missing-table', 'retail_len': len(sl)})
            continue
        used.add(sott)
        d = compare_table(sl, stabs[sott])
        d['offset_to_top'] = ott
        if sott != ott:
            d['source_offset_to_top'] = sott
            d['status'] = 'mismatch'
            d.setdefault('first_diff', None)
            for k in ('added', 'removed', 'moved', 'signature'):
                d.setdefault(k, [])
            d.setdefault('unknown_added', 0)
        out.append(d)
    for sott in sotts:
        if sott not in used:
            out.append({'offset_to_top': sott, 'status': 'extra-table', 'source_len': len(stabs[sott])})
    return out


def best_size(sizes):
    """Strongest evidence wins (factory > new > new-inline); 'new' sizes that disagree count only with a 2:1 majority."""
    if not sizes:
        return None
    ranked = sorted(sizes.items(), key=lambda kv: (max(RANK[k] for k in kv[1]), sum(kv[1].values())), reverse=True)
    best = ranked[0]
    kind = max(best[1], key=lambda k: RANK[k])
    n = sum(best[1].values())
    runner = sum(ranked[1][1].values()) if len(ranked) > 1 else 0
    confident = kind == 'factory' or len(ranked) == 1 or n >= 2 * runner
    return {'size': int(best[0]), 'kind': kind, 'n': n, 'ambiguous': len(sizes) > 1, 'confident': confident,
            'all': {k: v for k, v in sizes.items()}}


def load_sizes(mods):
    out = {}
    for m in mods:
        p = os.path.join(paths.RETAIL, m + '.sizes.json')
        if not os.path.exists(p):
            continue
        for c, s in json.load(open(p))['classes'].items():
            merged = out.setdefault(c, {})
            for size, kinds in s.items():
                for k, n in kinds.items():
                    merged.setdefault(size, {}).setdefault(k, 0)
                    merged[size][k] += n
    return {c: best_size(s) for c, s in out.items()}


DATAMAP_MODULES = {'server': 'server_srv', 'client': 'client', 'engine': 'engine'}


def load_field_offsets(ctx):
    """class -> {member: offset} from the datatables lane's datamaps (DATADESC / prediction descs)."""
    m = DATAMAP_MODULES.get(ctx)
    p = os.path.join(paths.DATATABLES, f'{m}.json') if m else None
    if not p or not os.path.exists(p):
        return {}
    out = {}
    for dm in json.load(open(p)).get('datamaps', []):
        f = out.setdefault(dm['cls'], {})
        for fld in dm['fields']:
            if fld.get('name') and fld.get('type') not in ('FIELD_VOID', 'FIELD_FUNCTION') and not fld.get('func'):
                f.setdefault(fld['name'], fld['offset'])
    return out


def compare_fields(retail, fields):
    """retail {name: offset} vs source own fields [[off, type, name], ...] -> summary or None."""
    own = {f[2]: f[0] for f in fields if f[2]}
    common = sorted((n for n in retail if n in own), key=lambda n: retail[n])
    if not common:
        return None
    bad = [[n, retail[n], own[n]] for n in common if retail[n] != own[n]]
    out = {'checked': len(common), 'mismatch': bad}
    shifts = collections.Counter(r - s for _, r, s in bad)
    if bad and len(shifts) == 1 and len(bad) == len(common):
        out['uniform_shift'] = next(iter(shifts))
    elif bad:
        out['first_moved'] = bad[0][0]
        out['shifts'] = dict(shifts.most_common(4))
    return out


def derived_counts(classes):
    """class -> number of retail classes deriving from it (transitively)."""
    kids = collections.defaultdict(set)
    for c, v in classes.items():
        for b in v.get('bases', []):
            if b[0]:
                kids[b[0]].add(c)
    memo = {}

    def count(c, seen=()):
        if c in memo:
            return memo[c]
        tot = set()
        for k in kids.get(c, ()):
            if k in seen:
                continue
            tot.add(k)
            tot |= count(k, seen + (c,))
        memo[c] = tot
        return tot

    return {c: len(count(c)) for c in list(kids)}


def pick_reference(data, ctx_mods, c):
    """The module whose copy of class c has the most named slots (symbol modules first)."""
    best = None
    for m in ctx_mods:
        v = data.get(m, {}).get(c)
        if not v or not v['tables']:
            continue
        named = sum(1 for t in v['tables'] for s in t[1] if s)
        tot = sum(len(t[1]) for t in v['tables'])
        key = (named / max(tot, 1), m.endswith('_srv'), tot)
        if best is None or key > best[0]:
            best = (key, m, v)
    return best


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--trees', nargs='*', default=['leak', 'sdkmp', 'ours'])
    a = ap.parse_args()
    all_mods = [paths.module_name(m) for m in paths.MODULES]
    data = retail_sigs.module_sigs(all_mods)
    src = {}
    fails = {}
    for t in a.trees:
        p = os.path.join(paths.SOURCE, f'{t}.json')
        if os.path.exists(p):
            src[t] = json.load(open(p))
            fails[t] = json.load(open(os.path.join(paths.SOURCE, f'{t}.failures.json')))
    result = {}
    for ctx, cfg in srclayouts.CONTEXTS.items():
        mods = [m for m in cfg['modules'] if m in data]
        if not mods:
            continue
        sizes = load_sizes(cfg['modules'])
        offsets = load_field_offsets(ctx)
        allcls = {}
        for m in mods:
            for c, v in data[m].items():
                allcls.setdefault(c, v)
        dcount = derived_counts(allcls)
        names = sorted({c for m in mods for c, v in data[m].items() if v['tables']} | set(sizes))
        res = {}
        for c in names:
            ref = pick_reference(data, mods, c)
            rec = {'modules': [m for m in mods if c in data[m] and data[m][c]['tables']],
                   'derived': dcount.get(c, 0)}
            if ref:
                rec['reference'] = ref[1]
                rec['tables'] = [[t[0], t[1]] for t in ref[2]['tables']]
                rec['bases'] = ref[2]['bases']
            if c in sizes and sizes[c]:
                rec['retail_size'] = sizes[c]
            rec['trees'] = {}
            for t in src:
                sv = src[t].get(ctx, {}).get(c)
                if sv is None:
                    f = fails[t].get(ctx, {}).get(c)
                    if '<' in c or '(' in c or 'anonymous' in c or c.startswith(('std::', '__')):
                        st = 'not-probed'
                    else:
                        st = 'no-declaration' if not f or not f.get('file') else 'probe-failed'
                    rec['trees'][t] = {'status': st, 'error': (f or {}).get('error', '')[:200]}
                    continue
                tr = {'file': sv.get('file'), 'size': sv.get('size'), 'status': 'ok'}
                stabs = {tt['offset_to_top']: [source_sig(x, c) for x in tt['slots']] for tt in sv.get('tables', [])}
                if ref:
                    tr['tables'] = compare_tables(ref[2]['tables'], stabs)
                    tr['vtable'] = 'match' if all(x['status'] == 'match' for x in tr['tables']) else 'mismatch'
                if rec.get('retail_size') and sv.get('size') is not None and rec['retail_size']['confident']:
                    tr['size_delta'] = rec['retail_size']['size'] - sv['size']
                if c in offsets:
                    fc = compare_fields(offsets[c], sv.get('fields', []))
                    if fc:
                        tr['fields'] = fc
                rec['trees'][t] = tr
            res[c] = rec
        result[ctx] = res
    json.dump(result, open(os.path.join(paths.SCRATCH, 'diff.json'), 'w'), indent=0, sort_keys=True)
    write_reports(result, list(src))
    write_reference(result)


def write_reference(result):
    """reference.json.gz: retail tables and sizes of every class some tree declares (input of check_layouts.py)."""
    strings, index = [], {}

    def sid(s):
        if s is None:
            return -1
        if s not in index:
            index[s] = len(strings)
            strings.append(s)
        return index[s]

    ctxs = {}
    for ctx, res in result.items():
        out = {}
        for c, rec in res.items():
            if not any(t.get('status') == 'ok' or t.get('status') == 'probe-failed' for t in rec['trees'].values()):
                continue
            e = {}
            if rec.get('tables'):
                e['m'] = rec['reference']
                e['t'] = [[ott, [sid(s) for s in sl]] for ott, sl in rec['tables']]
            if rec.get('retail_size') and rec['retail_size']['confident']:
                rs = rec['retail_size']
                e['s'] = rs['size']
                e['k'] = rs['kind']
            if e:
                out[c] = e
        ctxs[ctx] = out
    doc = {'build': 26713286, 'source': 'Black Mesa Linux depot 362892 (retail.py, sizes.py, diff.py)',
           'strings': strings, 'contexts': ctxs}
    with gzip.open(os.path.join(paths.HERE, 'reference.json.gz'), 'wt') as fh:
        json.dump(doc, fh, separators=(',', ':'), sort_keys=True)


def class_verdict(tr):
    if tr.get('status') != 'ok':
        return tr.get('status')
    v = tr.get('vtable', 'n/a')
    sd = tr.get('size_delta')
    fm = tr.get('fields', {}).get('mismatch')
    if v in ('match', 'n/a') and not sd and not fm:
        return 'match'
    return 'differs'


def change_text(rec, tree):
    tr = rec['trees'][tree]
    parts = []
    for t in tr.get('tables', []):
        if t['status'] == 'match':
            continue
        o = t['offset_to_top']
        label = '' if o == 0 else f' (table at {-o:+d})'
        if t['status'] in ('missing-table', 'extra-table'):
            parts.append(f"{t['status']}{label}")
            continue
        bits = []
        if 'source_offset_to_top' in t:
            bits.append(f"subobject at offset {-t['source_offset_to_top']}→{-o}")
        named_add = [x['retail'] for x in t['added'] if x['retail']]
        if named_add:
            bits.append('add ' + ', '.join(f'`{s}`' for s in named_add[:6]) + (' …' if len(named_add) > 6 else ''))
        if t['unknown_added']:
            bits.append(f"{t['unknown_added']} unnamed retail slot(s)")
        rem = [x['source'] for x in t['removed'] if x['source']]
        if rem:
            bits.append('remove ' + ', '.join(f'`{s}`' for s in rem[:6]) + (' …' if len(rem) > 6 else ''))
        if t['moved']:
            bits.append('reorder ' + ', '.join(f'`{s}`' for s in t['moved'][:6]))
        if t['signature']:
            bits.append('signature ' + ', '.join(f"`{x['source']}`→`{x['retail']}`" for x in t['signature'][:4]))
        head = f"slots {t['source_len']}→{t['retail_len']}{label}"
        if t.get('first_diff') is not None:
            head += f", first at {t['first_diff']}"
        parts.append(head + ': ' + '; '.join(bits))
    if tr.get('size_delta'):
        rs = rec['retail_size']
        parts.append(f"sizeof {tr['size']}→{rs['size']} ({rs['kind']}{', ambiguous' if rs['ambiguous'] else ''})")
    fm = tr.get('fields', {}).get('mismatch')
    if fm:
        f = tr['fields']
        if 'uniform_shift' in f:
            parts.append(f"all {f['checked']} datamap members shifted {f['uniform_shift']:+d} (a base grew)")
        else:
            n, r, s = fm[0]
            parts.append(f"{len(fm)}/{f['checked']} datamap members moved, first `{n}` {s}→{r}")
    return ' | '.join(parts)


def priority(ctx, c, rec):
    """P0 bumped/exported interfaces and their implementers, P1 bases with many derived classes, P2 the rest."""
    implementers = {v[2] for v in BUMPED.values()} | {v[0] for v in BUMPED.values()}
    if c in implementers or (c.startswith('I') and c[1:2].isupper() and rec['derived'] >= 2):
        return 'P0'
    if rec['derived'] >= 10:
        return 'P1'
    if rec['derived'] >= 2 or len(rec.get('modules', [])) >= 3:
        return 'P2'
    return 'P3'


def inherited_only(res, c, tree):
    """True when every vtable difference of class c lies inside base-class slots of a base that differs too,
    and its size/member differences can come from that base."""
    rec = res[c]
    tr = rec['trees'][tree]
    bases = {b[1]: b[0] for b in rec.get('bases', []) if b[0] and len(b) == 2 or (len(b) > 2 and 'virtual' not in b[2:])}
    if not bases:
        return False
    any_base_differs = False
    for t in tr.get('tables', []):
        if t['status'] == 'match':
            continue
        off = -t['offset_to_top']
        b = bases.get(off)
        brec = res.get(b) if b else None
        btr = brec['trees'].get(tree) if brec else None
        if not btr or btr.get('status') != 'ok' or class_verdict(btr) != 'differs':
            return False
        any_base_differs = True
        if t['status'] in ('missing-table', 'extra-table'):
            continue
        bt = next((x for x in btr.get('tables', []) if x['offset_to_top'] == 0), None)
        if bt is None:
            continue
        lr, ls = bt.get('retail_len', 0), bt.get('source_len', 0)
        if any(x['index'] >= lr for x in t.get('added', []) + t.get('signature', [])):
            return False
        if any(x['index'] >= ls for x in t.get('removed', [])):
            return False
    if not any_base_differs:
        # only size/member differences: inherited when a base's size differs
        f = tr.get('fields', {})
        prim = bases.get(0)
        btr = res.get(prim, {}).get('trees', {}).get(tree) if prim else None
        if not btr or class_verdict(btr) != 'differs':
            return False
        if f.get('mismatch') and 'uniform_shift' not in f:
            return False
    return True


def write_reports(result, trees):
    summary = {}
    rows = []
    for ctx, res in result.items():
        s = collections.Counter()
        for c, rec in res.items():
            for t in trees:
                tr = rec['trees'].get(t)
                if tr:
                    s[f'{t}:{class_verdict(tr)}'] += 1
            s['classes'] += 1
            s['with_vtable'] += 1 if rec.get('tables') else 0
            s['with_size'] += 1 if rec.get('retail_size') else 0
            if 'ours' in rec['trees'] and class_verdict(rec['trees']['ours']) == 'differs':
                tr = rec['trees']['ours']
                ref_ok = [t for t in trees if t != 'ours' and class_verdict(rec['trees'].get(t, {})) == 'match']
                inh = inherited_only(res, c, 'ours')
                s['ours:inherited-only'] += 1 if inh else 0
                rows.append({'priority': 'P4' if inh else priority(ctx, c, rec), 'context': ctx, 'class': c,
                             'file': tr['file'],
                             'derived': rec['derived'], 'reference': rec.get('reference', ''),
                             'matches_in': ','.join(ref_ok), 'change': change_text(rec, 'ours')})
        summary[ctx] = dict(s)
    rows.sort(key=lambda r: (r['priority'], -r['derived'], r['context'], r['class']))
    with open(os.path.join(paths.HERE, 'delta.csv'), 'w', newline='') as fh:
        w = csv.DictWriter(fh, fieldnames=['priority', 'context', 'class', 'file', 'derived', 'reference', 'matches_in',
                                           'change'])
        w.writeheader()
        w.writerows(rows)
    json.dump(summary, open(os.path.join(paths.HERE, 'summary.json'), 'w'), indent=1, sort_keys=True)
    write_md(result, rows, summary, trees)


def write_md(result, rows, summary, trees):
    L = ['# Black Mesa layout delta (generated by diff.py)', '',
         'Header changes our tree needs to match the retail Linux layouts, by priority. '
         '`matches_in` names an upstream tree whose layout already matches retail (take it from there); '
         'empty means Crowbar changed the class. Evidence: retail vtables from the Linux modules '
         '(`reference` is the module used), sizeof from entity factories and `operator new` sites.', '']
    L += ['## Bumped interfaces', '', '| version | interface | implementer | retail slots | ours | leak | sdkmp | change (ours) |',
          '|---|---|---|---|---|---|---|---|']
    for ver, (iface, ctx, impl) in BUMPED.items():
        rec = result.get(ctx, {}).get(impl)
        if not rec:
            L.append(f'| {ver} | {iface} | {impl} | not found | | | | |')
            continue
        rl = len(rec['tables'][0][1]) if rec.get('tables') else '-'

        def tl(t):
            tr = rec['trees'].get(t, {})
            if tr.get('status') != 'ok':
                return tr.get('status', '-')
            tb = next((x for x in tr.get('tables', []) if x['offset_to_top'] == 0), None)
            return f"{tb.get('source_len', '-')}{'' if tb and tb['status'] == 'match' else ' ✗'}" if tb else '-'
        ch = change_text(rec, 'ours') if rec['trees'].get('ours', {}).get('status') == 'ok' else ''
        L.append(f'| {ver} | {iface} | {impl} ({rec.get("reference", "")}) | {rl} | {tl("ours")} | {tl("leak")} | '
                 f'{tl("sdkmp")} | {ch[:400]} |')
    L += ['', '## Summary per context', '',
          'Per tree: classes matching retail / differing / not declared in the tree (Crowbar-only or renamed) / '
          'probe failed. Template instantiations and local classes are not probed.', '',
          '| context | classes | vtables | sizes | templates | ' + ' | '.join(t for t in trees) + ' |',
          '|---|---|---|---|---|' + '---|' * len(trees)]
    for ctx, s in summary.items():
        cells = [f"{s.get(f'{t}:match', 0)} / {s.get(f'{t}:differs', 0)} / {s.get(f'{t}:no-declaration', 0)} / "
                 f"{s.get(f'{t}:probe-failed', 0)}" for t in trees]
        cells.insert(0, str(s.get(f'{trees[0]}:not-probed', 0)))
        L.append(f"| {ctx} | {s['classes']} | {s['with_vtable']} | {s['with_size']} | " + ' | '.join(cells) + ' |')
    titles = {'P0': 'interfaces and bumped-interface implementers', 'P1': 'bases with 10 or more retail subclasses',
              'P2': 'bases with 2 to 9 subclasses, or classes in 3 or more modules', 'P3': 'other classes with their own changes',
              'P4': 'differences inherited from a base listed above (no own change)'}
    for p in ('P0', 'P1', 'P2', 'P3', 'P4'):
        pr = [r for r in rows if r['priority'] == p]
        if not pr:
            continue
        cap = {'P3': 200, 'P4': 0}.get(p, 400)
        L += ['', f'## {p}: {titles[p]} ({len(pr)} classes)', '']
        if cap:
            L += ['| context | class | file | derived | matches in | change |', '|---|---|---|---|---|---|']
        for r in pr[:cap]:
            L.append(f"| {r['context']} | `{r['class']}` | {r['file']} | {r['derived']} | {r['matches_in']} | "
                     f"{r['change'][:500]} |")
        if len(pr) > cap:
            L.append(f'{len(pr) - cap} {"more " if cap else ""}classes listed in delta.csv.')
    open(os.path.join(paths.HERE, 'delta.md'), 'w').write('\n'.join(L) + '\n')


if __name__ == '__main__':
    main()
