"""Check that devtools/bytematch accepts every retail map: `funcs --map` loads the names and a
self-diff (retail vs retail, map on both sides) is 100% exact. Writes out/<build>/bytematch_check.json.

usage: check_maps.py [glob]   (default: all *.retail.map and srv/*.map)"""
import glob, json, os, re, subprocess, sys
import bmscfg

BM = os.environ.get('BYTEMATCH', '/Volumes/Expansion/mac-ports/blackmesa-work/symbols/bytematch/devtools/bytematch/bin/bytematch')
PY = bmscfg.VENV_PY


def module_for(mp):
    first = open(mp).readline()
    return first[2:].strip() if first.startswith('# ') else None


def main():
    pats = sys.argv[1:] or [f'{bmscfg.OUT}/*.retail.map', f'{bmscfg.OUT}/srv/*.map']
    maps = sorted(p for g in pats for p in glob.glob(g) if not p.endswith('.full.map'))
    res = []
    for mp in maps:
        mod = module_for(mp)
        n = sum(1 for l in open(mp) if l.strip() and not l.startswith('#'))
        f = subprocess.run([PY, BM, 'funcs', mod, '--map', mp], capture_output=True, text=True, timeout=3600)
        d = subprocess.run([PY, BM, 'diff', '--retail', mod, '--retail-map', mp, '--ours', mod, '--ours-map', mp,
                            '--all-retail'], capture_output=True, text=True, timeout=3600)
        summ = [l for l in d.stdout.splitlines() if l.startswith('scope=')]
        m = re.search(r'^(\d+) functions', f.stdout, re.M)
        r = dict(map=mp, module=mod, map_entries=n, funcs_listed=int(m.group(1)) if m else None,
                 selfdiff=summ[0] if summ else (d.stderr.strip().splitlines() or ['?'])[-1], ok=bool(summ) and '(100.0%)' in summ[0])
        res.append(r)
        print(json.dumps(r), flush=True)
    jp = f'{bmscfg.OUT}/bytematch_check.json'
    prev = {r['map']: r for r in json.load(open(jp))} if os.path.exists(jp) else {}
    prev.update({r['map']: r for r in res})
    json.dump(sorted(prev.values(), key=lambda r: r['map']), open(jp, 'w'), indent=1)


if __name__ == '__main__':
    main()
