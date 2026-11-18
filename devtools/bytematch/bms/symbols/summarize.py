"""Coverage tables from out/<build>/*.{lnx,win}.stats.json (markdown on stdout, JSON to out/<build>/summary.json)."""
import collections, glob, json, os
import bmscfg


def load(kind):
    st = {}
    for p in glob.glob(f'{bmscfg.OUT}/*.{kind}.stats.json'):
        s = json.load(open(p))
        st[s['module']] = s
    return st


def fmt_tiers(d):
    return ' / '.join(str(d.get(k, 0)) for k in ('high', 'medium', 'low'))


def main():
    out = {}
    for kind, label in (('lnx', 'Linux'), ('win', 'Windows')):
        st = load(kind)
        mods = [m for m in bmscfg.ORDER if m in st]
        if not mods:
            continue
        print(f'\n### {label}\n')
        if kind == 'lnx':
            print('| module | funcs | third-party/runtime | own funcs named % | own bytes named % | bytes % high / medium / low | '
                  'funcs high / medium / low | from _srv names (funcs) |')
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
                      f"{fmt_tiers(s['own_tiers'])} | {srv} |")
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
            for m in mods:
                xv = st[m].get('xval', {})
                acc.update(xv.get('vs_srv', {}))
                accb.update(xv.get('vs_srv_bytes', {}))
                tiers.update(xv.get('vs_srv_by_tier', {}))
            if acc:
                print('\nHeuristic accuracy against withheld _srv names (modules: ' +
                      ', '.join(m for m in mods if st[m].get('xval', {}).get('vs_srv')) + ')\n')
                print('| method | agree | disagree | precision (funcs) | precision (bytes) |')
                print('|---|---|---|---|---|')
                for k in sorted({x.rsplit(':', 1)[0] for x in acc if not x.startswith('(')}):
                    a, d = acc.get(k + ':agree', 0), acc.get(k + ':disagree', 0)
                    ab, db = accb.get(k + ':agree', 0), accb.get(k + ':disagree', 0)
                    if a + d:
                        print(f'| {k} | {a} | {d} | {100 * a / (a + d):.1f}% | {100 * ab / max(ab + db, 1):.1f}% |')
                print(f"\nnot named when _srv names are withheld: {acc.get('(unnamed):-', 0)} functions")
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
