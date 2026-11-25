#!/usr/bin/env python3
"""Compare Integration 6 vs Integration 5 per-module and per-TU results."""
import collections, json, os, sys

def load_res(path):
    rows = json.load(open(path))
    by_name = {}
    for r in rows:
        if r['status'] == 'unnamed':
            continue
        # key by (obj, name) or name; prefer name-level as int5 compare did
        k = (r['name'], r.get('retail_addr'))
        by_name[r['name']] = r
    return rows, by_name

def summarize(rows):
    named = [r for r in rows if r['status'] != 'unnamed']
    ex = [r for r in named if r['status'] == 'exact']
    per = collections.defaultdict(lambda: [0, 0])
    for r in named:
        per[r['obj']][0] += 1
        per[r['obj']][1] += (r['status'] == 'exact')
    hi = [r for r in named if r.get('conf') is not None and r['conf'] >= 0.9]
    hi_ex = [r for r in hi if r['status'] == 'exact']
    cls = collections.Counter((r['cls'] or '').replace('sizediff_', '') for r in named if r['status'] != 'exact')
    return dict(
        named=len(named),
        exact=len(ex),
        bytes=sum(r['size'] for r in named),
        exact_bytes=sum(r['size'] for r in ex),
        tus_full=sum(1 for v in per.values() if v[0] == v[1]),
        tus_named=len(per),
        hi_named=len(hi),
        hi_exact=len(hi_ex),
        hi_bytes=sum(r['size'] for r in hi),
        hi_exact_bytes=sum(r['size'] for r in hi_ex),
        wrong_target=cls['wrong_target'],
        wrong_literal=cls['wrong_literal'],
    )

def compare_pair(label, old_path, new_path):
    if not (os.path.exists(old_path) and os.path.exists(new_path)):
        print(f"=== {label}: missing file ({old_path} / {new_path}) ===")
        return
    r_old, m_old = load_res(old_path)
    r_new, m_new = load_res(new_path)
    s_old, s_new = summarize(r_old), summarize(r_new)
    gained = []
    lost = []
    for name, rn in m_new.items():
        ro = m_old.get(name)
        if rn['status'] == 'exact' and (ro is None or ro['status'] != 'exact'):
            gained.append((rn['obj'], name, rn['size']))
        elif ro is not None and ro['status'] == 'exact' and rn['status'] != 'exact':
            lost.append((rn['obj'], name, ro['size'], rn.get('cls')))
    for name, ro in m_old.items():
        if ro['status'] == 'exact' and name not in m_new:
            lost.append((ro['obj'], name, ro['size'], 'missing'))
    pct = lambda a, b: 100.0 * a / b if b else 0.0
    print(f"=== {label} ===")
    print(f"  old: {s_old['exact']}/{s_old['named']} ({pct(s_old['exact'],s_old['named']):.2f}% fn, {pct(s_old['exact_bytes'],s_old['bytes']):.2f}% B, {s_old['exact_bytes']}/{s_old['bytes']} B, {s_old['tus_full']}/{s_old['tus_named']} TUs, wt={s_old['wrong_target']} wl={s_old['wrong_literal']})")
    print(f"  new: {s_new['exact']}/{s_new['named']} ({pct(s_new['exact'],s_new['named']):.2f}% fn, {pct(s_new['exact_bytes'],s_new['bytes']):.2f}% B, {s_new['exact_bytes']}/{s_new['bytes']} B, {s_new['tus_full']}/{s_new['tus_named']} TUs, wt={s_new['wrong_target']} wl={s_new['wrong_literal']})")
    if s_new['hi_named']:
        print(f"  hi-conf new: {s_new['hi_exact']}/{s_new['hi_named']} ({pct(s_new['hi_exact'],s_new['hi_named']):.2f}% fn, {pct(s_new['hi_exact_bytes'],s_new['hi_bytes']):.2f}% B)")
    print(f"  delta: +{len(gained)} / -{len(lost)} (net {len(gained)-len(lost):+d} exact, {s_new['exact_bytes']-s_old['exact_bytes']:+d} B, {s_new['tus_full']-s_old['tus_full']:+d} full TUs)")
    if lost:
        by_obj = collections.Counter(x[0] for x in lost)
        top_lost = ', '.join(f"{o} {c}" for o, c in by_obj.most_common(12))
        print(f"  lost by obj: {top_lost}")

if __name__ == '__main__':
    old_dir, new_dir = sys.argv[1], sys.argv[2]
    mods = sys.argv[3:] if len(sys.argv) > 3 else [
        'server_srv', 'engine_srv', 'engine', 'client', 'GameUI', 'inputsystem',
        'server', 'materialsystem_srv', 'datacache_srv', 'vphysics_srv',
        'studiorender_srv', 'shaderapidx9', 'stdshader_dx9', 'libtogl',
        'vgui2', 'vguimatsurface', 'ServerBrowser', 'filesystem_stdio',
        'dedicated_srv', 'replay_srv', 'replay', 'bsppack'
    ]
    for m in mods:
        compare_pair(m, os.path.join(old_dir, m + '.json'), os.path.join(new_dir, m + '.json'))
