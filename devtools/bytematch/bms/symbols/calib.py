"""Confidence calibration for HL2-macOS-reference heuristics.

Precision per method is measured against withheld _srv names (server.so: game code; engine.so: engine
code; see xval.vs_srv in their stats). Names produced by those methods against the HL2 reference are
capped at the pooled precision. Same-build methods (srv-*, symbol, objmatch, ELF-reference heuristics)
are left alone.

usage: python calib.py [module ...]   rewrites out/<build>/<mod>.lnx.{json,csv,map,retail.map,stats.json}"""
import collections, csv, json, os, sys
import bmscfg

SAME_BUILD = ('srv-', 'symbol', 'objmatch')
SOURCES = ('server', 'engine')


def precision_table():
    agree, dis = collections.Counter(), collections.Counter()
    for m in SOURCES:
        p = f'{bmscfg.OUT}/{m}.lnx.stats.json'
        if not os.path.exists(p):
            continue
        for k, v in json.load(open(p)).get('xval', {}).get('vs_srv', {}).items():
            meth, res = k.rsplit(':', 1)
            if res == 'agree':
                agree[meth] += v
            elif res == 'disagree':
                dis[meth] += v
    return {m: round(agree[m] / (agree[m] + dis[m]), 3) for m in set(agree) | set(dis) if agree[m] + dis[m] >= 20}


def hl2_heuristic(row, stats):
    meth = row.get('method', '')
    if meth.startswith('hl2ref-'):
        return meth[len('hl2ref-'):]
    if meth.startswith(SAME_BUILD) or not row.get('name'):
        return None
    ref = stats.get('reference', '')
    if ' + ' in ref:   # two-pass module: only 'hl2ref-' rows came from the HL2 reference
        return None
    return meth if ref.endswith('.dylib') else None


def apply(mod, prec):
    out = bmscfg.OUT
    jp, sp = f'{out}/{mod}.lnx.json', f'{out}/{mod}.lnx.stats.json'
    rows, stats = json.load(open(jp)), json.load(open(sp))
    changed = 0
    for r in rows:
        base = hl2_heuristic(r, stats)
        if base is None or base not in prec:
            continue
        cap = prec[base]
        if r['confidence'] > cap:
            r['confidence'] = cap
            r['tier'] = 'high' if cap >= 0.9 else 'medium' if cap >= 0.7 else 'low'
            r['evidence'] = list(r['evidence']) + [f'confidence capped at measured precision of {base} vs _srv names ({cap})']
            changed += 1
    json.dump(rows, open(jp, 'w'), indent=0)
    with open(f'{out}/{mod}.lnx.csv', 'w', newline='') as fp:
        w = csv.writer(fp)
        w.writerow(['address', 'size', 'name', 'demangled', 'confidence', 'method', 'third_party', 'mac_obj', 'evidence'])
        for r in rows:
            w.writerow([r['address'], r['size'], r.get('name', ''), r.get('demangled', ''), r.get('confidence', ''),
                        r.get('method', ''), int(r['third_party']), r.get('mac_obj', ''), '; '.join(r.get('evidence', []))])
    with open(f'{out}/{mod}.lnx.map', 'w') as fp:
        fp.write(f"# {stats['target']}\n# ADDR NAME SIZE CONFIDENCE METHOD EVIDENCE (tab separated)\n")
        for r in rows:
            if r.get('name'):
                ev = '; '.join(r['evidence']).replace('\t', ' ').replace('\n', ' ')
                fp.write(f"{r['address']}\t{r['name'].replace('#', '_')}\t{r['size']}\t{r['confidence']}\t{r['method']}\t{ev}\n")
    own = [r for r in rows if not r['third_party']]
    ob = sum(r['size'] for r in own)
    tiers, tiers_b = collections.Counter(), collections.Counter()
    for r in own:
        if r.get('name'):
            tiers[r['tier']] += 1
            tiers_b[r['tier']] += r['size']
    pct = lambda n, d: round(100 * n / d, 1) if d else 0.0
    stats.update(own_tiers=dict(tiers), own_tier_bytes=dict(tiers_b),
                 pct_own_funcs_by_tier={k: pct(v, len(own)) for k, v in tiers.items()},
                 pct_own_bytes_by_tier={k: pct(v, ob) for k, v in tiers_b.items()},
                 calibration=dict(changed=changed, table=prec))
    json.dump(stats, open(sp, 'w'), indent=1)
    return changed


def main(argv):
    prec = precision_table()
    print('precision vs _srv names:', dict(sorted(prec.items())))
    mods = argv or [m for m in bmscfg.ORDER if os.path.exists(f'{bmscfg.OUT}/{m}.lnx.json')]
    for m in mods:
        print(m, 'capped', apply(m, prec), flush=True)


if __name__ == '__main__':
    main(sys.argv[1:])
