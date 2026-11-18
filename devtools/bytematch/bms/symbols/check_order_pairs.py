"""Plausibility of srv-twin-order pairs: share of a pair's direct callees (both resolvable through exact
srv-twin pairs) that correspond. usage: check_order_pairs.py <module> [...]"""
import collections, json, sys
import bmscfg, srvport
from elf_img import ELFImage
from feats import MD


def callees(img, f):
    out = []
    for ins in MD.disasm(img.read(f.start, f.size) or b'', f.start):
        if ins.mnemonic == 'call' and ins.operands and ins.operands[0].type == 2:
            t = ins.operands[0].imm & 0xffffffff
            if t in img.funcs and t != f.start:
                out.append(t)
    return out


def main():
    res = {}
    for mod in sys.argv[1:]:
        T = ELFImage(bmscfg.lnx(mod))
        tk = srvport.keys_of(T, T.path)
        S, sk = srvport.load(srvport.srv_path(srvport.SRV[mod]))
        pairs = srvport.twin_port(T, tk, S, sk)
        exact = {t: s for t, (s, c, m, e) in pairs.items() if m == 'srv-twin'}
        c = collections.Counter()
        for t, (s, conf, m, ev) in pairs.items():
            if m != 'srv-twin-order':
                continue
            tc = [exact[x] for x in callees(T, T.funcs[t]) if x in exact]
            sc = set(callees(S, S.funcs[s]))
            if not tc:
                c['no-evidence'] += 1
            elif sum(1 for x in tc if x in sc) >= 0.5 * len(tc):
                c['consistent'] += 1
            else:
                c['inconsistent'] += 1
        res[mod] = dict(c)
        print(mod, dict(c), flush=True)
    json.dump(res, open(f'{bmscfg.OUT}/order_pair_check.json', 'w'), indent=1)


if __name__ == '__main__':
    main()
