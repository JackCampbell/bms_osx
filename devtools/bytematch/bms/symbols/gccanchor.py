"""Exact-byte anchors from scout g++-4.8 ELF objects against a stripped retail ELF.

Per object function (STT_FUNC, size > 0): relocated fields are wildcarded (GOT32/GOT32X also mask the
2 preceding bytes that ld may relax), as are rel8/rel32 operands of direct branches that leave the
function. A hit must start at a retail function start (.eh_frame FDE) whose size equals the object
function size. Object sets: gcc48 out dirs listed in OBJ_ROOTS (each a <tree>/<dir>/*.o hierarchy)."""
import collections, glob, hashlib, os, pickle
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
import bmscfg

WORK = bmscfg.WORK
OBJ_ROOTS = [p for p in os.environ.get('GCC_OBJ_ROOTS', f'{WORK}/objs/base').split(':') if p]
R_386_GOT32, R_386_GOT32X = 3, 43
_cs = None


def _mask_branches(code, mask):
    global _cs
    import capstone
    if _cs is None:
        _cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        _cs.detail = True
    for ins in _cs.disasm(code, 0):
        if not (ins.group(capstone.CS_GRP_JUMP) or ins.group(capstone.CS_GRP_CALL)):
            continue
        ops = ins.operands
        if len(ops) != 1 or ops[0].type != capstone.x86.X86_OP_IMM:
            continue
        if 0 <= ops[0].imm < len(code):
            continue
        w = 1 if ins.size == 2 else 4
        for k in range(ins.address + ins.size - w, ins.address + ins.size):
            mask[k] = 0


def obj_functions(path):
    with open(path, 'rb') as f:
        e = ELFFile(f)
        secs = {}
        for i, s in enumerate(e.iter_sections()):
            if s['sh_type'] == 'SHT_PROGBITS' and s['sh_flags'] & 0x4:
                secs[i] = s.data()
        relocs = collections.defaultdict(list)
        for s in e.iter_sections():
            if isinstance(s, RelocationSection) and s['sh_info'] in secs:
                for r in s.iter_relocations():
                    relocs[s['sh_info']].append((r['r_offset'], r['r_info_type']))
        st = e.get_section_by_name('.symtab')
        out = []
        if st is None:
            return out
        for sym in st.iter_symbols():
            if sym['st_info']['type'] != 'STT_FUNC' or sym['st_size'] == 0:
                continue
            idx = sym['st_shndx']
            if not isinstance(idx, int) or idx not in secs:
                continue
            a, n = sym['st_value'], sym['st_size']
            code = bytes(secs[idx][a:a + n])
            mask = bytearray(b'\1' * n)
            for off, typ in relocs[idx]:
                if a <= off < a + n:
                    lo = off - a - (2 if typ in (R_386_GOT32, R_386_GOT32X) else 0)
                    for k in range(max(lo, 0), min(off - a + 4, n)):
                        mask[k] = 0
            _mask_branches(code, mask)
            out.append((sym.name, code, bytes(mask), sym['st_info']['bind'] == 'STB_GLOBAL' or
                        sym['st_info']['bind'] == 'STB_WEAK'))
        return out


def load_objects(roots=None):
    roots = roots or OBJ_ROOTS
    files = sorted(p for r in roots for p in glob.glob(f'{r}/**/*.o', recursive=True))
    sig = hashlib.sha1(repr([(p, os.path.getsize(p), int(os.path.getmtime(p))) for p in files]).encode()).hexdigest()[:12]
    cp = os.path.join(bmscfg.CACHE, f'gccobjs-{sig}.pkl')
    if os.path.exists(cp):
        return pickle.load(open(cp, 'rb'))
    pats = {}   # (code, mask) -> list of (name, src)
    for p in files:
        rel = None
        for r in roots:
            if p.startswith(r + '/'):
                rel = os.path.basename(r) + ':' + p[len(r) + 1:-2]
        try:
            fns = obj_functions(p)
        except Exception:
            continue
        for name, code, mask, glob_ in fns:
            pats.setdefault((code, mask), []).append((name, rel))
    os.makedirs(bmscfg.CACHE, exist_ok=True)
    pickle.dump(pats, open(cp, 'wb'))
    return pats


def match(T, pats, min_fixed=8):
    text = T.read(T.text['addr'], T.text['size'])
    base = T.text['addr']
    starts = {a: f.size for a, f in T.funcs.items()}
    hits = {}
    for (code, mask), names in pats.items():
        n = len(code)
        if sum(mask) < min_fixed:
            continue
        runs, i = [], 0
        while i < n:
            if mask[i]:
                j = i
                while j < n and mask[j]:
                    j += 1
                runs.append((i, j))
                i = j
            else:
                i += 1
        a0, a1 = max(runs, key=lambda r: r[1] - r[0])
        anchor = code[a0:a1]
        found = []
        pos = text.find(anchor)
        while pos != -1 and len(found) < 8:
            b = pos - a0
            if b >= 0 and starts.get(base + b) == n and all(text[b + x:b + y] == code[x:y] for x, y in runs):
                found.append(base + b)
            pos = text.find(anchor, pos + 1)
        if not found:
            continue
        nm = sorted({x for x, _ in names}, key=lambda s: (len(s), s))
        src = names[0][1]
        for a in found:
            prev = hits.get(a)
            amb = len(found) > 1
            if prev is None:
                hits[a] = [nm[0], src, n, amb, set(nm)]
            else:
                prev[4] |= set(nm)
                prev[3] = prev[3] or amb
    return {a: (h[0], h[1], h[2], h[3] or len({alias_key(x) for x in h[4]}) > 1, sorted(h[4])) for a, h in hits.items()}


def alias_key(n):
    """C1/C2 (complete/base ctor) and D1/D2 dtor variants are emitted at one address."""
    import re
    return re.sub(r'([CD])[12](E|I)', r'\1x\2', n)


def _is_nop(ins):
    from capstone import x86 as X
    mn = ins.mnemonic
    if mn.startswith('nop'):
        return True
    ops = ins.operands
    if mn == 'xchg' and len(ops) == 2 and ops[0].type == X.X86_OP_REG and ops[1].type == X.X86_OP_REG and ops[0].reg == ops[1].reg:
        return True
    if mn == 'mov' and len(ops) == 2 and ops[0].type == X.X86_OP_REG and ops[1].type == X.X86_OP_REG and ops[0].reg == ops[1].reg:
        return True
    if mn == 'lea' and len(ops) == 2 and ops[1].type == X.X86_OP_MEM:
        m = ops[1].mem
        if m.base == ops[0].reg and m.disp == 0 and (m.index == 0 or m.index == X.X86_REG_EIZ) and m.segment == 0:
            return True
    return False


def canon(code, mask=None):
    """Normalized instruction stream: [(shape, values)] without alignment nops. Internal branch targets
    become instruction indices; values of instructions touching masked bytes are None."""
    global _cs
    import capstone
    from capstone import x86 as X
    if _cs is None:
        _cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        _cs.detail = True
    ins = []
    end = 0
    for i in _cs.disasm(code, 0):
        ins.append(i)
        end = i.address + i.size
    if end != len(code):
        return None
    keep = [i for i in ins if not _is_nop(i)]
    idx = {}
    k = 0
    for i in ins:
        idx[i.address] = k
        if not _is_nop(i):
            k += 1
    out = []
    for i in keep:
        shp = [i.mnemonic]
        vals = []
        masked = mask is not None and any(not mask[b] for b in range(i.address, i.address + i.size))
        isbr = i.group(capstone.CS_GRP_JUMP) or i.group(capstone.CS_GRP_CALL)
        for op in i.operands:
            if op.type == X.X86_OP_REG:
                shp.append(i.reg_name(op.reg))
            elif op.type == X.X86_OP_IMM:
                if isbr:
                    t = op.imm
                    shp.append(('T', idx[t]) if not masked and 0 <= t < len(code) and t in idx else 'X')
                else:
                    shp.append('I')
                    vals.append(op.imm & 0xffffffff)
            elif op.type == X.X86_OP_MEM:
                m = op.mem
                shp.append(('M', m.segment, m.base, m.index, m.scale, op.size))
                vals.append(m.disp & 0xffffffff)
        out.append((tuple(shp), None if masked or isbr else tuple(vals)))
    return out


def canon_match(T, pats, done, min_insns=6):
    """Second pass for object functions without an exact hit: normalized-stream equality."""
    starts = sorted(T.funcs)
    tc = {}
    by = collections.defaultdict(list)
    for a in starts:
        f = T.funcs[a]
        if f.size < 12:
            continue
        c = canon(T.read(a, f.size))
        if not c or len(c) < min_insns:
            continue
        tc[a] = c
        by[hash(tuple(s for s, _ in c))].append(a)
    hits = {}
    for (code, mask), names in pats.items():
        nm = sorted({x for x, _ in names}, key=lambda s: (len(s), s))
        if nm[0] in done:
            continue
        c = canon(code, mask)
        if not c or len(c) < min_insns:
            continue
        found = []
        for a in by.get(hash(tuple(s for s, _ in c)), ()):
            t = tc[a]
            if len(t) == len(c) and all(x[0] == y[0] and (x[1] is None or x[1] == y[1]) for x, y in zip(c, t)):
                found.append(a)
        for a in found[:8]:
            prev = hits.get(a)
            amb = len(found) > 1
            if prev is None:
                hits[a] = [nm[0], names[0][1], len(code), amb, set(nm)]
            else:
                prev[4] |= set(nm)
                prev[3] = prev[3] or amb
    return {a: (h[0], h[1] + ' [nop-normalized]', h[2], h[3] or len({alias_key(x) for x in h[4]}) > 1, sorted(h[4]))
            for a, h in hits.items()}


def match_all(T, pats):
    h = match(T, pats)
    done = {n for v in h.values() for n in v[4]}
    h2 = canon_match(T, pats, done)
    for a, v in h2.items():
        if a not in h:
            h[a] = v
    return h


_PATS = None


def hits_for(T, mod):
    global _PATS
    if _PATS is None:
        _PATS = load_objects()
    key = f'gcchits-v1:{mod}:{T.path}:{len(_PATS)}:{len(T.funcs)}'
    import run_lnx
    return run_lnx.cached(key + '|'.join(sorted(OBJ_ROOTS)), lambda: match_all(T, _PATS))


if __name__ == '__main__':
    import sys, json
    from elf_img import ELFImage
    roots = sys.argv[2].split(':')
    pats = load_objects(roots)
    for mod in sys.argv[1].split(','):
        T = ELFImage(bmscfg.lnx(mod))
        h = match_all(T, pats) if os.environ.get('CANON', '1') == '1' else match(T, pats)
        sz = sum(T.funcs[a].size for a in h)
        uniq = sum(1 for v in h.values() if not v[3])
        print(f'{mod}: hits {len(h)} (unambiguous {uniq}), bytes {sz} = {100 * sz / sum(f.size for f in T.funcs.values()):.1f}% of funcs; '
              f'{len(pats)} patterns', flush=True)
