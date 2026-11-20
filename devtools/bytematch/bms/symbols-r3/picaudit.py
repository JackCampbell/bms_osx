"""Audit fnmatch_named.py's masking for unhandled PIC/relocation forms.

usage: python picaudit.py <module> [--json out] [--examples N]
       python picaudit.py --retail <so> [--map M] --objs <dir|obj>... [--json out]

For every compiled function whose named retail partner has the same size but isn't exact, each unmasked
differing byte is attributed to an instruction of ours and to a field of it (disp32, imm32, disp8, imm8,
other). Functions whose differences are all in 4-byte fields ("field-only") are where a missed
relocation would show up. Only fields whose instruction bytes agree outside the field count, and
retail's value is classified:
  pic    - disp32 off a PIC base register, per bytematch's linked-code tracker (thunk + add)
  gotoff - a base-less disp32 or an imm32 moved/added into a register, |value| >= 0x8000, with
           GOT + value inside a retail symbol (what a GOTOFF computed without the PIC register holds)
  abs    - the same forms with the value itself inside a retail symbol
  stack  - ebp/esp displacement
  const  - anything else (small values, member offsets, constants)
A field-only miss with pic/gotoff/abs fields and no relocation in our object would be a matcher false
negative; each one is printed for checking by hand."""
import argparse, bisect, collections, json, os, sys
import capstone
from elftools.elf.elffile import ELFFile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'linux'))
import fnmatch_named as F  # noqa: E402
sys.path.insert(0, os.path.join(HERE, '..', '..'))
from bytematch import x86 as BX  # noqa: E402

_cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
_cs.detail = True


def sections(path):
    """The GOT address and sorted (start, end) extents of every retail symbol."""
    with open(path, 'rb') as f:
        e = ELFFile(f)
        gp = e.get_section_by_name('.got.plt')
        got = gp['sh_addr'] if gp else None
        syms = set()
        for tn in ('.symtab', '.dynsym'):
            t = e.get_section_by_name(tn)
            if t is None:
                continue
            for s in t.iter_symbols():
                if s['st_shndx'] not in ('SHN_UNDEF', 'SHN_ABS') and s['st_value']:
                    syms.add((s['st_value'], s['st_value'] + max(s['st_size'], 1)))
    return got, sorted(syms)


def on_symbol(syms, va):
    i = bisect.bisect_right(syms, (va, 1 << 33)) - 1
    for i in range(i, max(i - 64, -1), -1):
        if syms[i][0] <= va < syms[i][1]:
            return True
    return False


def classify_value(syms, got, v, pic):
    if pic:
        return 'pic'
    if got is not None and on_symbol(syms, (got + v) & 0xffffffff):
        return 'gotoff'
    if on_symbol(syms, v & 0xffffffff):
        return 'abs'
    return 'const'


def fields(ins):
    out = []
    if ins.disp_size:
        out.append(('disp%d' % (8 * ins.disp_size), ins.disp_offset, ins.disp_size))
    if ins.imm_size:
        out.append(('imm%d' % (8 * ins.imm_size), ins.imm_offset, ins.imm_size))
    return out


def audit_fn(fn, rb, addr, syms, got):
    c, m = fn['code'], fn['mask']
    diffs = {k for k in range(len(c)) if m[k] and c[k] != rb[k]}
    if not diffs:
        return None
    ours = list(_cs.disasm(c, 0))
    theirs = {i.address: i for i in _cs.disasm(rb, 0)}
    picf = {off for off, w, kind in BX.address_fields(rb, addr) if kind == 'pic'}
    rows, field_only = [], True
    for ins in ours:
        hit = sorted(k - ins.address for k in diffs if ins.address <= k < ins.address + ins.size)
        if not hit:
            continue
        r = theirs.get(ins.address)
        kind = 'other'
        if r is not None and r.size == ins.size:
            for name, off, w in fields(ins):
                lo, hi = ins.address + off, ins.address + off + w
                if not all(off <= h < off + w for h in hit):
                    continue
                if c[ins.address:lo] != rb[ins.address:lo] or c[hi:ins.address + ins.size] != rb[hi:ins.address + ins.size]:
                    continue
                kind = name
                rv = int.from_bytes(rb[lo:hi], 'little', signed=True)
                ov = int.from_bytes(c[lo:hi], 'little', signed=True)
                mem = [op for op in ins.operands if op.type == capstone.x86.X86_OP_MEM]
                if name.startswith('disp'):
                    form = ('baseless' if mem and not mem[0].mem.base and not mem[0].mem.index else
                            'stack' if mem and ins.reg_name(mem[0].mem.base) in ('ebp', 'esp') else 'based')
                else:
                    form = ('reg' if ins.operands and ins.operands[0].type == capstone.x86.X86_OP_REG
                            and ins.mnemonic in ('mov', 'add', 'sub', 'lea', 'push') else 'operand')
                if w != 4 or abs(rv) < 0x100 or form == 'stack':
                    rc = 'stack' if form == 'stack' else 'const'
                elif lo in picf:
                    rc = 'pic'
                elif form in ('baseless', 'reg') and abs(rv) >= 0x8000:
                    rc = classify_value(syms, got, rv, False)
                else:
                    rc = 'const'
                rows.append(dict(at=ins.address, field=name, ours=f'{ins.mnemonic} {ins.op_str}',
                                 retail=f'{r.mnemonic} {r.op_str}', rv=rv, ov=ov, rclass=rc))
                break
        if kind == 'other':
            rows.append(dict(at=ins.address, field='other', ours=f'{ins.mnemonic} {ins.op_str}',
                             retail=f'{r.mnemonic} {r.op_str}' if r else None))
        if kind not in ('disp32', 'imm32'):
            field_only = False
    return dict(field_only=field_only, rows=rows)


def iter_newest(paths):
    """Newest object per basename across the given dirs (lanes build per-TU variants)."""
    best = {}
    for o in F.iter_objs(paths):
        b = os.path.basename(o)
        t = os.path.getmtime(o)
        if b not in best or t > best[b][0]:
            best[b] = (t, o)
    return [o for _, o in sorted(best.values(), key=lambda x: x[1])]


def run(retail, maps, objs, examples=5):
    R = F.load_retail(retail, maps)
    got, syms = sections(retail)
    seen = set()
    c = collections.Counter()
    pic_like = []
    fo_examples = []
    for o in objs:
        try:
            fns = F.obj_functions(o)
        except Exception as ex:                       # truncated object (lane compiling)
            c['bad_objects'] += 1
            continue
        for fn in fns:
            key = fn['name'] if fn['bind'] != 'STB_LOCAL' else (fn['name'], fn['code'], fn['mask'])
            if key in seen:
                continue
            seen.add(key)
            cands = R['names'].get(fn['name'], [])
            if not cands:
                continue
            c['named'] += 1
            same = []
            exact = False
            for addr, size in cands:
                rb = F.retail_bytes(R, addr, size)
                if rb is None or size != fn['size']:
                    continue
                if F.masked_eq(rb, fn['code'], fn['mask']):
                    exact = True
                    break
                same.append((addr, rb))
            if exact:
                c['exact'] += 1
                continue
            if not same:
                c['size_diff'] += 1
                continue
            c['same_size_diff'] += 1
            addr, rb = same[0]
            a = audit_fn(fn, rb, addr, syms, got)
            if not a['field_only']:
                continue
            c['field_only'] += 1
            classes = collections.Counter(r['rclass'] for r in a['rows'])
            for k, v in classes.items():
                c['field_' + k] += v
            if classes.keys() - {'const', 'stack'}:
                c['field_only_with_address_like'] += 1
                pic_like.append(dict(obj=os.path.basename(o), name=fn['name'], retail=hex(addr), rows=a['rows']))
            elif len(fo_examples) < examples:
                fo_examples.append(dict(obj=os.path.basename(o), name=fn['name'], retail=hex(addr), rows=a['rows']))
    return dict(counts=dict(c), address_like=pic_like, const_examples=fo_examples)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('module', nargs='?')
    ap.add_argument('--retail')
    ap.add_argument('--map', action='append', default=[])
    ap.add_argument('--objs', nargs='+', default=[])
    ap.add_argument('--newest', action='store_true', help='newest object per basename across --objs dirs')
    ap.add_argument('--json')
    ap.add_argument('--examples', type=int, default=5)
    a = ap.parse_args()
    if a.module:
        import r3env, bmscfg  # noqa: F401
        import measure
        retail, maps, objs = bmscfg.lnx(a.module), [os.path.join(r3env.PUBLISHED, f'{a.module}.lnx.map.r3')], measure.objs(a.module)
    else:
        retail, maps = a.retail, a.map
        objs = iter_newest(a.objs) if a.newest else list(F.iter_objs(a.objs))
    res = run(retail, maps, objs, a.examples)
    res['retail'], res['objects'] = retail, len(objs)
    print(json.dumps(res['counts']))
    for x in res['address_like'][:20]:
        print(x['obj'], x['name'], x['retail'])
        for r in x['rows']:
            if r.get('rclass') not in ('const', 'stack'):
                print('   ', r)
    if a.json:
        json.dump(res, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
