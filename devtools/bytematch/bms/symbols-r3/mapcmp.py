"""Named-exact on the composite lane objects through two map suffixes (e.g. r3 vs r3b).

usage: python mapcmp.py <old tag> <new tag> <module>..."""
import json, os, subprocess, sys, tempfile
import r3env
import bmscfg
import measure


def run(mod, tag, tmp):
    out = os.path.join(tmp, f'{mod}.{tag}.json')
    mp = os.path.join(r3env.PUBLISHED, f'{mod}.lnx.map.{tag}')
    r = subprocess.run([measure.PY, measure.FN, '--quiet', '--no-search', '--json', out, '--retail-map', mp,
                        bmscfg.lnx(mod)] + measure.objs(mod), capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(r.stderr[-2000:])
    return {(x['obj'], x['name']): x['status'] for x in json.load(open(out))}


def main():
    old, new, mods = sys.argv[1], sys.argv[2], sys.argv[3:]
    for mod in mods:
        with tempfile.TemporaryDirectory(dir=r3env.WORK) as tmp:
            a, b = run(mod, old, tmp), run(mod, new, tmp)
        ea = sum(1 for v in a.values() if v == 'exact')
        eb = sum(1 for v in b.values() if v == 'exact')
        gained = sorted(k[1] for k in b if b[k] == 'exact' and a.get(k) != 'exact')
        lost = sorted(k[1] for k in a if a[k] == 'exact' and b.get(k) != 'exact')
        print(json.dumps(dict(module=mod, **{f'{old}_exact': ea, f'{new}_exact': eb}, gained=len(gained),
                              lost=len(lost), gained_names=gained[:30], lost_names=lost[:30])), flush=True)


if __name__ == '__main__':
    main()
