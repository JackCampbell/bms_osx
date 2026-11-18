"""Coverage tables from out/<build>/*.{lnx,win}.stats.json (markdown on stdout, JSON to out/<build>/summary.json).

usage: summarize.py [--compare <earlier out/<build> dir>]   adds a before/after table per platform"""
import collections, glob, json, os, sys
import bmscfg


def load(kind, out=None):
    st = {}
    for p in glob.glob(f'{out or bmscfg.OUT}/*.{kind}.stats.json'):
        s = json.load(open(p))
        st[s['module']] = s
    return st


def fmt_tiers(d):
    return ' / '.join(str(d.get(k, 0)) for k in ('high', 'medium', 'low'))


def compare(kind, st, prev_dir):
    prev = load(kind, prev_dir)
    print(f'\n| module | own bytes named % (before → now) | high-tier bytes % (before → now) | '
          f'own funcs named % (before → now) | bytes named by compiled reference % |')
    print('|---|---|---|---|---|')
    for m in [m for m in bmscfg.ORDER if m in st]:
        s, p = st[m], prev.get(m, {})
        cref_b = sum(v for k, v in s.get('method_bytes', {}).items() if k.startswith('cref-'))
        pb = lambda d: d.get('pct_own_bytes_by_tier', {}).get('high', 0)
        old = lambda k: p.get(k, '–') if p else '–'
        print(f"| {m} | {old('pct_own_bytes')} → {s['pct_own_bytes']} | {pb(p) if p else '–'} → {pb(s)} | "
              f"{old('pct_own_funcs')} → {s['pct_own_funcs']} | "
              f"{round(100 * cref_b / s['own_bytes'], 1) if s.get('own_bytes') else 0} |")


def main():
    prev_dir = sys.argv[sys.argv.index('--compare') + 1] if '--compare' in sys.argv else None
    out = {}
    for kind, label in (('lnx', 'Linux'), ('win', 'Windows')):
        st = load(kind)
        mods = [m for m in bmscfg.ORDER if m in st]
        if not mods:
            continue
        if prev_dir:
            print(f'\n### {label}: before / after')
            compare(kind, st, prev_dir)
        print(f'\n### {label}\n')
        if kind == 'lnx':
            print('| module | funcs | third-party/runtime | own funcs named % | own bytes named % | bytes % high / medium / low | '
                  'funcs high / medium / low | from _srv names (funcs) | hints (funcs) |')
        else:
            print('| module | funcs | static CRT (exact) | own funcs named % | own bytes named % | bytes % high / medium / low | '
                  'funcs high / medium / low | reference names used % |')
        print('|---|---|---|---|---|---|---|---|')
        for m in mods:
            s = st[m]
            pb = s['pct_own_bytes_by_tier']
            tb = ' / '.join(f"{pb.get(k, 0)}" for k in ('high', 'medium', 'low'))
            if kind == 'lnx':
                srv = sum(v for k, v in s['methods'].items() if k.startswith('srv'))
                print(f"| {m} | {s['funcs']} | {s['thirdparty_funcs']} | {s['pct_own_funcs']} | {s['pct_own_bytes']} | {tb} | "
                      f"{fmt_tiers(s['own_tiers'])} | {srv} | {s.get('hint_funcs', 0)} |")
            else:
                print(f"| {m} | {s['funcs']} | {s['crt_funcs']} | {s['pct_own_funcs']} | {s['pct_own_bytes']} | {tb} | "
                      f"{fmt_tiers(s['own_tiers'])} | {s['pct_ref_named_found']} |")
        meth = collections.Counter()
        for m in mods:
            meth.update(st[m]['methods'])
        print('\nmethods:', dict(meth.most_common()))
        if kind == 'lnx':
            acc = collections.Counter()
            accb = collections.Counter()
            tiers = collections.Counter()
            qual = collections.Counter()
            src = [m for m in mods if m in ('server', 'engine')] if '--all-xval' not in sys.argv else mods
            for m in src:
                xv = st[m].get('xval', {})
                acc.update(xv.get('vs_srv', {}))
                accb.update(xv.get('vs_srv_bytes', {}))
                tiers.update(xv.get('vs_srv_by_tier', {}))
                qual.update(xv.get('vs_srv_same_qualname', {}))
            if acc:
                print('\nAccuracy against withheld _srv names (modules: ' +
                      ', '.join(m for m in src if st[m].get('xval', {}).get('vs_srv')) + ')\n')
                print('| method | agree | disagree | precision (funcs) | precision (bytes) | '
                      'precision counting right Class::method |')
                print('|---|---|---|---|---|---|')
                for k in sorted({x.rsplit(':', 1)[0] for x in acc if not x.startswith('(')}):
                    a, d = acc.get(k + ':agree', 0), acc.get(k + ':disagree', 0)
                    ab, db = accb.get(k + ':agree', 0), accb.get(k + ':disagree', 0)
                    if a + d:
                        print(f'| {k} | {a} | {d} | {100 * a / (a + d):.1f}% | {100 * ab / max(ab + db, 1):.1f}% | '
                              f'{100 * (a + qual.get(k, 0)) / (a + d):.1f}% |')
                print(f"\nnot named when _srv names are withheld: {acc.get('(unnamed):-', 0)} functions")
                import calib
                ptab = calib.precision_table()
                ct = collections.defaultdict(lambda: [0, 0, set()])
                for k in {x.rsplit(':', 1)[0] for x in acc if not x.startswith('(')}:
                    fam = next((f for f in calib.FAMILIES if k.startswith(f)), None)
                    p = ptab.get(k, ptab.get(f'{fam}*') if fam else None)
                    if p is None:
                        continue
                    t = 'hint' if p < calib.DROP_BELOW else 'high' if p >= 0.9 else 'medium' if p >= 0.7 else 'low'
                    ct[t][0] += acc.get(k + ':agree', 0)
                    ct[t][1] += acc.get(k + ':disagree', 0)
                    ct[t][2].add(k)
                print('\n| calibrated tier | agree | disagree | precision | methods |')
                print('|---|---|---|---|---|')
                for t in ('high', 'medium', 'low', 'hint'):
                    a, d, ks = ct[t]
                    if a + d:
                        print(f'| {t} | {a} | {d} | {100 * a / (a + d):.1f}% | {", ".join(sorted(ks))} |')
                print('\nuncalibrated tiers of the withheld run:')
                print('\n| tier | agree | disagree | precision |')
                print('|---|---|---|---|')
                for t in ('high', 'medium', 'low'):
                    a, d = tiers.get(t + ':agree', 0), tiers.get(t + ':disagree', 0)
                    if a + d:
                        print(f'| {t} | {a} | {d} | {100 * a / (a + d):.1f}% |')
            out['lnx_accuracy'] = dict(funcs=acc, bytes=accb, tiers=tiers)
        out[kind] = st
    json.dump(out, open(f'{bmscfg.OUT}/summary.json', 'w'), indent=1)


if __name__ == '__main__':
    main()
