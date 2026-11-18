"""Score compiled-reference anchors against the _srv names of the same target functions.

usage: python crefcheck.py <module> ...  (modules with _srv twin or pool coverage: engine, server, replay)
Agreement = identical mangled name modulo C1/C2 and D1/D2 aliases (renamed clones count as errors)."""
import collections, json, sys
import bmscfg, crefanchor, srvport
from elf_img import ELFImage
from gccanchor import alias_key


def score(mod, res, R, srv):
    c = collections.Counter()
    bad = collections.defaultdict(list)
    twin = any(v[3] == 'srv-twin' for v in srv.values())
    for t, (r, conf, meth, ev) in res.items():
        s = srv.get(t)
        if s is None or s[2] < 0.9 or (twin and s[3] != 'srv-twin'):
            continue
        got = R.funcs[r].mangled or ''
        ok = alias_key(got) == alias_key(s[0])
        c[(meth, ok)] += 1
        if not ok and len(bad[meth]) < 15:
            bad[meth].append((hex(t), s[0], got))
    return c, bad


def main(mods):
    for mod in mods:
        T = ELFImage(bmscfg.lnx(mod))
        R, _ = crefanchor.load(mod)
        srv = srvport.srv_anchors(mod, T)
        res, st = crefanchor.anchors(mod, T, R)
        c, bad = score(mod, res, R, srv)
        meths = sorted({m for m, _ in c})
        print(mod, st)
        for m in meths:
            a, d = c[(m, True)], c[(m, False)]
            print(f'  {m}: agree {a} disagree {d} precision {100 * a / max(a + d, 1):.1f}%')
            for x in bad[m][:6]:
                print('     ', x)


if __name__ == '__main__':
    main(sys.argv[1:])
