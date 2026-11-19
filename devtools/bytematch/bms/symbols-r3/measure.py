"""Matcher before/after: lane objects of a module against retail through the published map and the .r3 map.

usage: python measure.py <module>... | all
The objects are the module's own TUs in the composite snapshot (each owner lane's newest build). Runs
fnmatch_named.py twice (published map without search; .r3 map with the name-independent search) and
compares per function: named, exact, found anywhere, flips. Writes measure/<mod>.json (counts + flips)."""
import collections, json, os, subprocess, sys, tempfile
import r3env
import bmscfg, cref

HERE = r3env.HERE
FN = os.path.join(HERE, '..', 'linux', 'fnmatch_named.py')
PY = os.environ.get('BMS_PY', '/Users/yashsingh/.t3/worktrees/source-engine/bms-xengine-74f32aed2701c559/'
                              'devtools/bytematch/.venv-bms/bin/python')


def objs(mod):
    projdir, mak = bmscfg.CREF[mod]
    p = cref.parse(cref.SNAP, projdir, mak)
    d = os.path.join(cref.SNAP, projdir, f'obj_{cref.VAR}')
    return [os.path.join(d, o) for o in p['objs'] if os.path.exists(os.path.join(d, o))]


def run(mod, mp, search, tmp):
    out = os.path.join(tmp, os.path.basename(mp) + '.json')
    cmd = [PY, FN, '--quiet', '--json', out, '--retail-map', mp] + ([] if search else ['--no-search'])
    r = subprocess.run(cmd + [bmscfg.lnx(mod)] + objs(mod), capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(r.stderr[-2000:])
    return {(x['obj'], x['name']): x for x in json.load(open(out))}, r.stdout.strip()


def measure(mod):
    with tempfile.TemporaryDirectory(dir=r3env.WORK) as tmp:
        old, so = run(mod, os.path.join(r3env.PUBLISHED, f'{mod}.lnx.map'), False, tmp)
        new, sn = run(mod, os.path.join(r3env.PUBLISHED, f'{mod}.lnx.map.r3'), True, tmp)
    c = collections.Counter()
    flips = collections.defaultdict(list)
    for k, n in new.items():
        o = old.get(k)
        if not o:
            continue
        c['funcs'] += 1
        c['found'] += bool(n['found'])
        for tag, r in (('old', o), ('new', n)):
            c[f'{tag}_named'] += r['status'] != 'unnamed'
            c[f'{tag}_exact'] += r['status'] == 'exact'
            c[f'{tag}_exact_bytes'] += r['size'] if r['status'] == 'exact' else 0
            c[f'{tag}_found_not_named_exact'] += bool(n['found']) and r['status'] != 'exact'
        if o['status'] != 'exact' and n['status'] == 'exact':
            c['to_exact'] += 1
            c[f'to_exact_from_{o["status"]}'] += 1
            flips['to_exact'].append((k[0], k[1], o['status'], o['retail'], n['retail']))
        elif o['status'] == 'exact' and n['status'] != 'exact':
            c['lost_exact'] += 1
            flips['lost_exact'].append((k[0], k[1], n['status'], o['retail'], n['retail']))
        if o['status'] == 'unnamed' and n['status'] != 'unnamed':
            c['newly_named'] += 1
    s = dict(module=mod, objects=len(objs(mod)), counts=dict(c), old_summary=so, new_summary=sn,
             flips={k: v for k, v in flips.items()})
    os.makedirs(os.path.join(HERE, 'measure'), exist_ok=True)
    json.dump(s, open(os.path.join(HERE, 'measure', f'{mod}.json'), 'w'), indent=0)
    return s


if __name__ == '__main__':
    a = sys.argv[1:]
    for m in (r3env.MODULES[:-1] if a == ['all'] else a):
        s = measure(m)
        print(json.dumps(dict(module=m, **{k: s['counts'].get(k, 0) for k in (
            'funcs', 'found', 'old_named', 'new_named', 'old_exact', 'new_exact', 'to_exact', 'lost_exact',
            'old_found_not_named_exact', 'new_found_not_named_exact')})), flush=True)
