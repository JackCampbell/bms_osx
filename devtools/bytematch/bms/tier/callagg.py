#!/usr/bin/env python3
"""Tree-wide call-target differences of non-exact functions, aggregated by callee.

usage: callagg.py <tree> <variant> [--json out.json] [--min-ratio R] [module-or-lib-key ...]

Reads <tree>/obj_bms/<variant>/res/*.json (tree_report.sh results; keys like engine_srv or
lib_tier1_srv). For every 'named_diff' function whose size is within R (default 0.7) of retail's,
the direct call targets (clone numbers and @plt dropped) are counted on both sides: ours from the
object's relocations, retail by disassembling the _srv module. A callee called more often by ours is
one retail inlines at some of those sites (or never calls); called more often by retail, one retail
keeps out of line. The table sums these per callee over the tree; a header function that is
consistently on one side is a candidate for an `inline`/`FORCEINLINE` or body-size difference.
"""
import argparse, collections, glob, json, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import capstone
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
from tdiff import Retail

DEPOT = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286'
cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
cs.detail = True
clone = re.compile(r'\.(part|isra|constprop)\.\d+$')


def norm(n):
    n = n.split('+0x')[0]
    if n.endswith('@plt'):
        n = n[:-4]
    n = clone.sub('', n)
    # complete/base object ctor and dtor aliases share an address; retail reports either name
    return re.sub(r'([CD])2(E)', r'\g<1>1\2', n)


def retail_calls(R, addr, size):
    out = collections.Counter()
    code = R.data(addr, size) or b''
    for ins in cs.disasm(code, addr):
        if ins.group(capstone.CS_GRP_CALL) and ins.operands and ins.operands[0].type == capstone.x86.X86_OP_IMM:
            t = ins.operands[0].imm
            if addr <= t < addr + size:
                continue
            n = R.sym(t)
            if n and not n.startswith('__x86.get_pc_thunk'):
                out[norm(n)] += 1
    return out


class Obj:
    def __init__(self, path):
        self.e = e = ELFFile(open(path, 'rb'))
        st = e.get_section_by_name('.symtab')
        self.syms = list(st.iter_symbols())
        self.funcs = {}
        for s in self.syms:
            if s['st_info']['type'] == 'STT_FUNC' and s['st_size'] and isinstance(s['st_shndx'], int):
                self.funcs[s.name] = (s['st_shndx'], s['st_value'], s['st_size'])
        self.rels = collections.defaultdict(list)
        for rs in e.iter_sections():
            if isinstance(rs, RelocationSection):
                for r in rs.iter_relocations():
                    self.rels[rs['sh_info']].append((r['r_offset'], r['r_info_sym'], r['r_info_type']))

    def calls(self, name):
        shn, val, size = self.funcs[name]
        data = self.e.get_section(shn).data()
        code = data[val:val + size]
        rel = {o: (si, ty) for o, si, ty in self.rels[shn] if val <= o < val + size}
        out = collections.Counter()
        for ins in cs.disasm(code, val):
            if ins.group(capstone.CS_GRP_CALL) and ins.bytes[0] == 0xe8:
                r = rel.get(ins.address + 1)
                if r:
                    n = self.syms[r[0]].name
                    if n and not n.startswith('__x86.get_pc_thunk'):
                        out[norm(n)] += 1
        return out


def objdirs(tree, var):
    """basename of object dir per module/lib key"""
    d = {}
    for m in glob.glob(f'{tree}/**/obj_{var}_srv*/*.map', recursive=True):
        d[os.path.basename(m)[:-4]] = [os.path.dirname(m)]
    return d


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('tree'); ap.add_argument('var'); ap.add_argument('keys', nargs='*')
    ap.add_argument('--json'); ap.add_argument('--min-ratio', type=float, default=0.7)
    a = ap.parse_args()
    res = f'{a.tree}/obj_bms/{a.var}/res'
    dirs = objdirs(a.tree, a.var)
    retails = {}
    agg = collections.defaultdict(lambda: [0, 0, 0, 0, set()])  # ours-extra calls, fns, retail-extra calls, fns, modules
    perfn = []
    keys = a.keys or sorted(os.path.basename(p)[:-5] for p in glob.glob(f'{res}/*_srv.json'))
    for key in keys:
        rows = json.load(open(f'{res}/{key}.json'))
        if key.startswith('lib_'):
            proj = key[4:-4]
            cand = glob.glob(f'{a.tree}/**/{proj}/obj_{a.var}_srv', recursive=True) or \
                glob.glob(f'{a.tree}/**/obj_{a.var}_srv*/', recursive=True)
            od = [c for c in cand if os.path.basename(os.path.dirname(c.rstrip('/'))) == proj][:1]
            # host module: the one whose symbol at the first exact row's address has that name
            host = None
            probe = [r for r in rows if r['status'] == 'exact' and r.get('retail')][:5]
            for m in sorted(dirs):
                so = f'{DEPOT}/bms/bin/{m}.so' if m == 'server_srv' else f'{DEPOT}/bin/{m}.so'
                if not os.path.exists(so):
                    continue
                R = retails.get(so) or retails.setdefault(so, Retail(so))
                if probe and all(R.byname.get(r['name'], (None,))[0] == int(r['retail'], 16) for r in probe):
                    host = so
                    break
            if not host or not od:
                print(f'skip {key}: host {host} dirs {od}', file=sys.stderr)
                continue
        else:
            od = dirs.get(key)
            host = f'{DEPOT}/bms/bin/{key}.so' if key == 'server_srv' else f'{DEPOT}/bin/{key}.so'
            if not od or not os.path.exists(host):
                print(f'skip {key}', file=sys.stderr)
                continue
        R = retails.get(host) or retails.setdefault(host, Retail(host))
        objs = {}
        n = 0
        for r in rows:
            if r['status'] != 'named_diff' or not r.get('retail'):
                continue
            ra = int(r['retail'], 16)
            rsz = R.byname.get(r['name'], (ra, 0))[1]
            if not rsz or min(rsz, r['size']) < a.min_ratio * max(rsz, r['size']):
                continue
            p = os.path.join(od[0], r['obj'])
            if not os.path.exists(p):
                continue
            o = objs.get(p) or objs.setdefault(p, Obj(p))
            if r['name'] not in o.funcs:
                continue
            oc, rc = o.calls(r['name']), retail_calls(R, ra, rsz)
            n += 1
            diff = {}
            for c in set(oc) | set(rc):
                d = oc[c] - rc[c]
                if d:
                    diff[c] = d
                    x = agg[c]
                    if d > 0:
                        x[0] += d; x[1] += 1
                    else:
                        x[2] -= d; x[3] += 1
                    x[4].add(key)
            if diff:
                perfn.append(dict(module=key, obj=r['obj'], name=r['name'], ours=r['size'], retail=rsz, diff=diff))
        print(f'{key}: {n} functions compared', file=sys.stderr)
    if a.json:
        json.dump(dict(agg={k: v[:4] + [sorted(v[4])] for k, v in agg.items()}, functions=perfn), open(a.json, 'w'), indent=0)
    rows = sorted(agg.items(), key=lambda kv: -(kv[1][1] + kv[1][3]))
    import subprocess
    names = [k for k, _ in rows[:80]]
    dem = subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'], input='\n'.join(names), capture_output=True, text=True).stdout.splitlines()
    print(f'{"ours+":>6} {"fns":>4} {"retail+":>7} {"fns":>4}  callee (modules)')
    for (k, v), d in zip(rows[:80], dem):
        print(f'{v[0]:6d} {v[1]:4d} {v[2]:7d} {v[3]:4d}  {d[:110]} ({",".join(sorted(v[4]))[:60]})')


if __name__ == '__main__':
    main()
