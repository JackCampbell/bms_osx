"""Confidence calibration for names from references other than the same build.

Precision per method is measured against withheld _srv names (server.so: game code; engine.so: engine
code; see xval.vs_srv in their stats: the reference chain rerun without _srv anchors and without the
_srv ELF reference). Rows whose method came from the compiled reference ('cref-*') or the HL2 macOS
reference ('hl2ref-*') are capped at the pooled precision of that method; methods with fewer than
MIN_SAMPLES scored names use their family's pooled precision. Same-build methods (srv-*, symbol,
objmatch, unprefixed _srv-ELF-reference heuristics) are left alone.

usage: python calib.py [module ...]   rewrites out/<build>/<mod>.lnx.{json,csv,map,retail.map,stats.json}"""
import collections, csv, json, os, sys
import bmscfg

FAMILIES = ('cref-', 'hl2ref-')
SOURCES = ('server', 'engine')
MIN_SAMPLES = 20
# Names from methods measured below this precision are more likely wrong than right: they leave the
# maps and stay in the JSON/CSV as hints.
DROP_BELOW = 0.5


def precision_table():
    agree, dis = collections.Counter(), collections.Counter()
    for m in SOURCES:
        p = f'{bmscfg.OUT}/{m}.lnx.stats.json'
        if not os.path.exists(p):
            continue
        for k, v in json.load(open(p)).get('xval', {}).get('vs_srv', {}).items():
            meth, res = k.rsplit(':', 1)
            fam = next((f for f in FAMILIES if meth.startswith(f)), None)
            for key in (meth, fam + '*') if fam else (meth,):
                if res == 'agree':
                    agree[key] += v
                elif res == 'disagree':
                    dis[key] += v
    return {m: round(agree[m] / (agree[m] + dis[m]), 3) for m in set(agree) | set(dis)
            if agree[m] + dis[m] >= MIN_SAMPLES}


def hl2_heuristic(row, stats):
    """Calibration key for a row: its method if it came from a cross-build reference, else None."""
    meth = row.get('method', '')
    if not row.get('name'):
        return None
    return meth if meth.startswith(FAMILIES) else None


def apply(mod, prec):
    out = bmscfg.OUT
    jp, sp = f'{out}/{mod}.lnx.json', f'{out}/{mod}.lnx.stats.json'
    rows, stats = json.load(open(jp)), json.load(open(sp))
    changed = hinted = 0
    for r in rows:
        base = hl2_heuristic(r, stats)
        if base is None:
            continue
        if base not in prec:
            base = next(f for f in FAMILIES if base.startswith(f)) + '*'
            if base not in prec:
                continue
        cap = prec[base]
        if cap < DROP_BELOW:
            r['hint'] = dict(name=r.pop('name'), demangled=r.pop('demangled', None), method=r.pop('method'),
                             confidence=cap)
            r.pop('confidence', None)
            r.pop('tier', None)
            r['evidence'] = list(r['evidence']) + [f'name demoted to a hint: measured precision of {base} vs _srv '
                                                   f'names is {cap}']
            hinted += 1
        elif r['confidence'] > cap:
            r['confidence'] = cap
            r['tier'] = 'high' if cap >= 0.9 else 'medium' if cap >= 0.7 else 'low'
            r['evidence'] = list(r['evidence']) + [f'confidence capped at measured precision of {base} vs _srv names ({cap})']
            changed += 1
    relabeled = relabel_third_party(rows)
    json.dump(rows, open(jp, 'w'), indent=0)
    write_tables(mod, rows, stats['target'])
    own = [r for r in rows if not r['third_party']]
    tp = [r for r in rows if r['third_party']]
    stats.update(thirdparty_funcs=len(tp), thirdparty_bytes=sum(r['size'] for r in tp), own_funcs=len(own),
                 own_bytes=sum(r['size'] for r in own),
                 thirdparty_relabeled=relabeled + stats.get('thirdparty_relabeled', 0))
    ob = sum(r['size'] for r in own)
    tiers, tiers_b = collections.Counter(), collections.Counter()
    meth, meth_b = collections.Counter(), collections.Counter()
    for r in own:
        if r.get('name'):
            tiers[r['tier']] += 1
            tiers_b[r['tier']] += r['size']
            meth[r['method']] += 1
            meth_b[r['method']] += r['size']
    named = [r for r in own if r.get('name')]
    pct = lambda n, d: round(100 * n / d, 1) if d else 0.0
    stats.update(own_tiers=dict(tiers), own_tier_bytes=dict(tiers_b),
                 own_named_funcs=len(named), own_named_bytes=sum(r['size'] for r in named),
                 pct_own_funcs=pct(len(named), len(own)), pct_own_bytes=pct(sum(r['size'] for r in named), ob),
                 pct_own_funcs_by_tier={k: pct(v, len(own)) for k, v in tiers.items()},
                 pct_own_bytes_by_tier={k: pct(v, ob) for k, v in tiers_b.items()},
                 methods=dict(meth), method_bytes=dict(meth_b),
                 hint_funcs=sum(1 for r in own if r.get('hint')),
                 pct_own_bytes_hints=pct(sum(r['size'] for r in own if r.get('hint')), ob),
                 calibration=dict(changed=changed + stats.get('calibration', {}).get('changed', 0),
                                  hinted=hinted + stats.get('calibration', {}).get('hinted', 0),
                                  table=prec, drop_below=DROP_BELOW))
    json.dump(stats, open(sp, 'w'), indent=1)
    return changed, hinted


def relabel_third_party(rows):
    """Mark statically linked third-party code from the final names (confidence >= 0.9): rows named by
    run_lnx.THIRD_PARTY, and rows without such a name between two of them. Returns rows newly marked."""
    import bisect
    from run_lnx import THIRD_PARTY
    named = [(int(r['address'], 16), bool(THIRD_PARTY.match(r['name']))) for r in rows
             if r.get('name') and r.get('confidence', 0) >= 0.9]
    named.sort()
    keys = [a for a, _ in named]
    n = 0
    for r in rows:
        if r['third_party']:
            continue
        a = int(r['address'], 16)
        i = bisect.bisect_left(keys, a)
        if i < len(keys) and keys[i] == a:
            hit = named[i][1]
        else:
            hit = 0 < i < len(keys) and named[i - 1][1] and named[i][1]
        if hit:
            r['third_party'] = True
            n += 1
    return n


def write_tables(mod, rows, target):
    """Rewrite <mod>.lnx.csv, .map and .retail.map from the JSON rows."""
    out = bmscfg.OUT
    with open(f'{out}/{mod}.lnx.csv', 'w', newline='') as fp:
        w = csv.writer(fp)
        w.writerow(['address', 'size', 'name', 'demangled', 'confidence', 'method', 'third_party', 'mac_obj', 'evidence',
                    'hint_name', 'hint_method', 'hint_confidence'])
        for r in rows:
            h = r.get('hint') or {}
            w.writerow([r['address'], r['size'], r.get('name', ''), r.get('demangled', ''), r.get('confidence', ''),
                        r.get('method', ''), int(r['third_party']), r.get('mac_obj', ''), '; '.join(r.get('evidence', [])),
                        h.get('name', ''), h.get('method', ''), h.get('confidence', '')])
    with open(f'{out}/{mod}.lnx.map', 'w') as fp, open(f'{out}/{mod}.lnx.retail.map', 'w') as fr:
        fp.write(f"# {target}\n# ADDR NAME SIZE CONFIDENCE METHOD EVIDENCE (tab separated)\n")
        fr.write(f'# {target}\n# ADDR NAME SIZE  (bytematch --retail-map)\n')
        for r in rows:
            if r.get('name'):
                nm = r['name'].replace('#', '_')
                ev = '; '.join(r['evidence']).replace('\t', ' ').replace('\n', ' ')
                fp.write(f"{r['address']}\t{nm}\t{r['size']}\t{r['confidence']}\t{r['method']}\t{ev}\n")
                fr.write(f"{r['address']} {nm} {r['size']}\n")


def main(argv):
    prec = precision_table()
    print('precision vs _srv names:', dict(sorted(prec.items())))
    mods = argv or [m for m in bmscfg.ORDER if os.path.exists(f'{bmscfg.OUT}/{m}.lnx.json')]
    for m in mods:
        c, h = apply(m, prec)
        print(m, 'capped', c, 'demoted to hints', h, flush=True)


if __name__ == '__main__':
    main(sys.argv[1:])
