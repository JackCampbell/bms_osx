#!/usr/bin/env python3
"""Relocation-masked function matching of gcc objects against a retail ELF with a .symtab.

usage: fnmatch_named.py [--json out.json] [--quiet] [--retail-map M] <retail.so> <obj.o|dir> [...]

Retail must carry function names (the Black Mesa *_srv.so builds keep a full .symtab; for
stripped modules pass the symbol survey's name map with --retail-map). Each STT_FUNC of size > 0 in
the objects is masked like linux-scratch/fnmatch_elf.py of the HL2 survey (relocated fields,
2 opcode bytes before GOT32/GOT32X, rel8/rel32 of branches leaving the function) and then:

  named   - a retail function with the same symbol name exists; compare at its address
  exact   - masked bytes identical at the named address (size equal)
  found   - masked pattern found somewhere in retail .text (name-independent, as HL2)

Misses with a named partner are classified:
  same_ops     - same instruction count and mnemonic sequence (operand/displacement drift)
  near         - mnemonic sequences differ by <= 10% (difflib ratio >= 0.9)
  different    - everything else
  wrong_target - masked bytes identical, but a masked field points at a different symbol in retail
  wrong_literal - masked bytes and targets identical, but a string or constant it reads differs

Target check (on by default; --no-check-targets only for diagnostics): every masked call/jump,
GOTOFF and GOT-slot field of a masked-exact function is resolved on both sides, ours from the
object's relocation symbol (or the function a same-section branch lands on), retail from the field's
value (branch target, GOT + offset, GOT slot's dynamic relocation, PLT stub). It's a miss when retail
names the target and ours isn't among those names, or the same symbol at a different offset. Names
compare with clone numbers, `_ZL` and CSWTCH/__tcf numbering ignored, plus ctor/dtor aliases at one
address. Unnamed retail targets aren't counted (only from a full .symtab). In stripped modules a
map-named target counts only at the high tier (--high) and when its code doesn't also match our symbol's. Section-relative fields
without a symbol aren't target-checked. A section-relative GOTOFF address where an object ends and the next
one starts names the next object, unless the code uses it as a one-past-the-end pointer (a `lea` whose
register is next stepped by `sub`/`add` or compared, as in an atexit array destructor's loop): then it also
passes as the end of the object before it, compared as start + size in retail.

Pairing: a file-static function with several same-named retail copies (__tcf_N, clones, header statics) is
tried against the copies nearest its own unit first (the retail addresses of the object's uniquely named
functions), so a miss is reported against its own unit's copy. COMDAT copies that differ between objects
follow the link: --linked if given, else a strong definition over weak ones, then an object retail links over
one it doesn't. With a full retail .symtab, an object that defines strong functions none of which retail has,
and whose static initializer retail lacks, is an archive member retail's link didn't pull (e.g. choreoobjects'
sceneimage.o); its file-static functions aren't matched either.

Literal check (on by default; --no-check-literals only for diagnostics): every GOTOFF or absolute field into one of
the object's mergeable string/constant sections (.LC labels: string literals, float and SSE constants)
must address the same bytes in retail (a string up to its NUL, a constant over its entry size).
With both checks a function is exact only if code, targets and literals all agree.
"""
import sys, os, json, re, collections, difflib, argparse, bisect, struct
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
import capstone

R_386_PC32, R_386_GOT32, R_386_PLT32, R_386_GOTOFF, R_386_GOT32X = 2, 3, 4, 9, 43
R_386_32, R_386_GLOB_DAT, R_386_RELATIVE = 1, 6, 8
_cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
_cs.detail = True
_cs_plain = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def load_map(path, names, conf, min_conf=0.0):
    """Add map rows to names: `ADDR NAME SIZE` (<mod>.lnx.retail.map) or the tab-separated
    `ADDR NAME SIZE CONFIDENCE METHOD EVIDENCE` (<mod>.lnx.map); conf[(addr, size)] keeps the
    best confidence per retail function (None when the map has no confidence column)."""
    n = 0
    for line in open(path):
        if line.startswith('#') or not line.strip():
            continue
        f = line.rstrip('\n').split('\t') if '\t' in line else line.split()
        if len(f) < 3 or not f[0].startswith('0x'):   # evidence text may wrap onto its own line
            continue
        c = float(f[3]) if len(f) > 3 and f[3] else None
        if c is not None and c < min_conf:
            continue
        v = (int(f[0], 16), int(f[2]))
        if not v[1]:
            continue
        if v not in names[f[1]]:
            names[f[1]].append(v)
            n += 1
        if v not in conf or (c is not None and (conf[v] is None or c > conf[v])):
            conf[v] = c
    return n


def load_retail(path, maps=(), min_conf=0.0, targets=False):
    with open(path, 'rb') as f:
        e = ELFFile(f)
        segs = []
        for s in e.iter_sections():
            if s['sh_type'] == 'SHT_PROGBITS' and s['sh_flags'] & 0x4 and s['sh_addr']:
                segs.append((s['sh_addr'], s.data()))
        text = e.get_section_by_name('.text')
        names = collections.defaultdict(list)
        conf = {}
        full = False                                  # a .symtab with local functions (the _srv modules)
        for tn in ('.symtab', '.dynsym'):
            t = e.get_section_by_name(tn)
            if t is None:
                continue
            for sym in t.iter_symbols():
                if sym['st_info']['type'] == 'STT_FUNC' and sym['st_size'] and sym['st_shndx'] != 'SHN_UNDEF':
                    v = (sym['st_value'], sym['st_size'])
                    if v not in names[sym.name]:
                        names[sym.name].append(v)
                    conf[v] = 1.0
                    full |= tn == '.symtab' and sym['st_info']['bind'] == 'STB_LOCAL'
        for m in maps:
            load_map(m, names, conf, min_conf)
        R = dict(text=text.data(), base=text['sh_addr'], segs=segs, names=names, conf=conf, full=full)
        if targets:
            R['T'] = retail_targets(e, names, conf)
        return R


_CLONE = re.compile(r'\.(part|isra|constprop|clone)\.\d+')
_ZL = re.compile(r'^_ZL(\d+)')
_GCC_NUM = re.compile(r'^(CSWTCH\.|__tcf_)\d+$')


_VEC = re.compile(r'U8__vector(\w)|Dv\d+_(\w)')
_WRAP = re.compile(r'^__(wrap|real)_')


def norm(name):
    """Name for target comparison: clone numbers dropped, a file-static `_ZL` name equal to the global
    of the same name, GCC's per-unit CSWTCH/__tcf numbering ignored (as bytematch's check_targets).
    Also equal: the two vector manglings GCC emits as aliases (`U8__vectorf`, `Dv4_f`), and `--wrap`
    names (the link turns an object's `mkdir` into `__wrap_mkdir`, `__real_freopen` into `freopen`)."""
    name = _WRAP.sub('', _CLONE.sub(r'.\1', name))
    name = _VEC.sub(lambda m: 'Dv_' + (m.group(1) or m.group(2)), name)
    m = _GCC_NUM.match(name)
    if m:
        return m.group(1)
    m = _ZL.match(name)
    if m and len(name) == m.end() + int(m.group(1)):
        return name[m.end():]
    return name


def retail_targets(e, names, conf):
    """Name lookups for the target check: every defined symbol of .symtab/.dynsym plus the map rows,
    PLT stubs by their jump slot's symbol, GOT slots by their dynamic relocation."""
    at = collections.defaultdict(set)          # address -> normalized names
    raw = collections.defaultdict(set)         # address -> names as written, for the listing
    defs = collections.defaultdict(set)        # normalized name -> addresses
    from_elf = set()                           # addresses named by an ELF symbol table (not a map)
    objs = []                                  # (addr, size, name) for containing-symbol lookups
    full = False                               # a .symtab with local functions (the _srv modules)
    for tn in ('.symtab', '.dynsym'):
        t = e.get_section_by_name(tn)
        if t is None:
            continue
        for s in t.iter_symbols():
            if (not s.name or not isinstance(s['st_shndx'], int)
                    or s['st_info']['type'] in ('STT_SECTION', 'STT_FILE', 'STT_TLS')):
                continue
            if tn == '.symtab' and s['st_info']['type'] == 'STT_FUNC' and s['st_info']['bind'] == 'STB_LOCAL':
                full = True
            n, a = norm(s.name), s['st_value']
            at[a].add(n); defs[n].add(a); from_elf.add(a); raw[a].add(s.name)
            if s['st_size']:
                objs.append((a, s['st_size'], s.name))
    for raw_name, lst in names.items():
        n = norm(raw_name)
        for a, size in lst:
            at[a].add(n); defs[n].add(a); raw[a].add(raw_name)
    objs.sort()
    gp = e.get_section_by_name('.got.plt')
    got = gp['sh_addr'] if gp is not None else None
    dynsym = e.get_section_by_name('.dynsym')
    slot = {}                                  # GOT slot address -> symbol name, or ('addr', value)
    dynamic = {}                               # non-PIC imports relocated in .text by ld.so
    data = {}
    alloc = []
    for s in e.iter_sections():
        if s['sh_type'] == 'SHT_PROGBITS' and s['sh_addr'] and s.name in ('.got', '.got.plt'):
            data[s['sh_addr']] = s.data()
        if s['sh_type'] == 'SHT_PROGBITS' and s['sh_addr'] and s['sh_flags'] & 0x2 and not s['sh_flags'] & 0x4:
            alloc.append((s['sh_addr'], s.data()))
    for s in e.iter_sections():
        if not isinstance(s, RelocationSection) or dynsym is None:
            continue
        for r in s.iter_relocations():
            typ, off = r['r_info_type'], r['r_offset']
            if typ in (R_386_32, R_386_PC32) and r['r_info_sym']:
                dynamic[off] = (typ, dynsym.get_symbol(r['r_info_sym']).name)
            if typ in (R_386_GLOB_DAT, R_386_32, 7) and r['r_info_sym']:      # 7 = JUMP_SLOT
                slot[off] = dynsym.get_symbol(r['r_info_sym']).name
            elif typ == R_386_RELATIVE:
                for a, d in data.items():
                    if a <= off < a + len(d) - 3:
                        slot[off] = ('addr', struct.unpack_from('<I', d, off - a)[0])
    plt = {}
    ps = e.get_section_by_name('.plt')
    if ps is not None and got is not None:
        d, base = ps.data(), ps['sh_addr']
        for k in range(16, len(d) - 5, 16):
            if d[k] == 0xff and d[k + 1] == 0xa3:                             # jmp *disp(%ebx)
                n = slot.get(got + struct.unpack_from('<i', d, k + 2)[0])
                if isinstance(n, str):
                    plt[base + k] = n
    sizes = {a: s for lst in names.values() for a, s in lst}
    fnorm = collections.defaultdict(list)      # normalized function name -> retail (addr, size)
    for raw_name, lst in names.items():
        fnorm[norm(raw_name)].extend(v for v in lst if v not in fnorm[norm(raw_name)])
    return dict(at=at, raw=raw, defs=defs, from_elf=from_elf, objs=objs, starts=[o[0] for o in objs], got=got,
                slot=slot, dynamic=dynamic, plt=plt, full=full, conf=conf, sizes=sizes, ours={}, min_conf=0.9,
                fnorm=fnorm, alloc=alloc, literals=False)


def _containing(T, va):
    """[(name, offset)] of the sized retail symbols that contain va."""
    out = []
    i = bisect.bisect_right(T['starts'], va) - 1
    while i >= 0 and va - T['objs'][i][0] < 1 << 20:
        a, size, n = T['objs'][i]
        if a <= va < a + size:
            out.append((n, va - a))
        i -= 1
    return out


def _desc(T, va):
    if va in T['plt']:
        return T['plt'][va] + '@plt'
    c = _containing(T, va)
    if c:
        n, off = min(c, key=lambda x: x[1])
        return n if not off else f'{n}+{off:#x}'
    if T['raw'].get(va):
        return ' = '.join(sorted(T['raw'][va]))
    return hex(va)


def _basis(T, va):
    if va in T['plt']:
        return 'plt'
    if va in T['from_elf']:
        return 'symtab'
    c = T['conf'].get((va, T['sizes'].get(va)))
    return f'map:{c:.2f}' if c is not None else 'map'


def retail_bytes(R, addr, size):
    for a, d in R['segs']:
        if a <= addr and addr + size <= a + len(d):
            return d[addr - a:addr - a + size]
    return None


def mask_external_branches(code, mask, start, out=None):
    """Mask rel8/rel32 of branches leaving the function; out collects (field offset, width, target)."""
    n = 0
    for ins in _cs.disasm(code, start):
        if not (ins.group(capstone.CS_GRP_JUMP) or ins.group(capstone.CS_GRP_CALL)):
            continue
        ops = ins.operands
        if len(ops) != 1 or ops[0].type != capstone.x86.X86_OP_IMM:
            continue
        tgt = ops[0].imm
        if start <= tgt < start + len(code):
            continue
        rel = ins.address - start
        width = 1 if ins.size == 2 else 4
        for k in range(rel + ins.size - width, rel + ins.size):
            mask[k] = 0
        if out is not None:
            out.append((rel + ins.size - width, width, tgt))
        n += 1
    return n


def _sym_at(syms, x, exact):
    """(name, offset) of a named symbol in one section at offset x (exact) or containing it."""
    for v, size, name in syms:
        if v == x or (not exact and v <= x < v + size):
            return name, x - v
    return None


def _sym_end(syms, x):
    """(name, size) of a sized symbol in one section that ends exactly at offset x (a one-past-the-end
    address, e.g. an array destructor's loop bound)."""
    for v, size, name in syms:
        if size and v + size == x:
            return name, size
    return None


def _end_pointers(code, start, offsets):
    """The field offsets among `offsets` used as a one-past-the-end pointer: the field is a `lea`'s
    displacement, and the register it loads is next read by a `sub`/`add` stepping it or a `cmp`, never
    dereferenced or passed on (as an object's address is)."""
    ins = list(_cs.disasm(code, start))
    out = set()
    for i, a in enumerate(ins):
        k = a.address - start
        hit = [o for o in offsets if k <= o < k + a.size]
        if not hit or a.mnemonic != 'lea' or a.operands[0].type != capstone.x86.X86_OP_REG:
            continue
        r = a.operands[0].reg
        for b in ins[i + 1:]:
            read, written = b.regs_access()
            if r in read:
                if b.mnemonic == 'cmp' or (b.mnemonic in ('sub', 'add') and b.operands[0].type == capstone.x86.X86_OP_REG
                                           and b.operands[0].reg == r):
                    out.update(hit)
                break
            if r in written:
                break
    return out


def obj_functions(path, refs=False):
    """STT_FUNCs with relocation-masked code. refs=True adds the masked fields the target check
    resolves: (offset, width, kind, symbol, offset into symbol), kind 'branch', 'gotoff', 'abs' or 'got'."""
    with open(path, 'rb') as f:
        e = ELFFile(f)
        secs = {}
        for i, s in enumerate(e.iter_sections()):
            if s['sh_type'] == 'SHT_PROGBITS' and s['sh_flags'] & 0x4:
                secs[i] = (s.name, s.data())
        symtab = e.get_section_by_name('.symtab')
        relocs = collections.defaultdict(list)
        for s in e.iter_sections():
            if isinstance(s, RelocationSection) and s['sh_info'] in secs:
                for r in s.iter_relocations():
                    relocs[s['sh_info']].append((r['r_offset'], r['r_info_type'], r['r_info_sym']))
        syms = []
        bysec = collections.defaultdict(list)
        lits = {}                                 # mergeable constant/string sections: (data, flags, entsize)
        for i, s in enumerate(e.iter_sections()):
            if refs and s['sh_type'] == 'SHT_PROGBITS' and s['sh_flags'] & 0x10:      # SHF_MERGE
                lits[i] = (s.data(), s['sh_flags'], s['sh_entsize'])
        for sym in symtab.iter_symbols():
            syms.append(sym)
            if (refs and sym.name and isinstance(sym['st_shndx'], int)
                    and sym['st_info']['type'] in ('STT_FUNC', 'STT_OBJECT')):
                bysec[sym['st_shndx']].append((sym['st_value'], sym['st_size'], sym.name))
        out = []
        for sym in syms:
            if sym['st_info']['type'] != 'STT_FUNC' or sym['st_size'] == 0:
                continue
            idx = sym['st_shndx']
            if not isinstance(idx, int) or idx not in secs:
                continue
            start, size = sym['st_value'], sym['st_size']
            secname, data = secs[idx]
            code = bytes(data[start:start + size])
            mask = bytearray(b'\x01' * size)
            fields = [] if refs else None
            consts = [] if refs else None
            ends = {} if refs else None
            for off, typ, si in relocs[idx]:
                if start <= off < start + size:
                    lo = off - start - (2 if typ in (R_386_GOT32, R_386_GOT32X) else 0)
                    for k in range(max(lo, 0), min(off - start + 4, size)):
                        mask[k] = 0
                    if refs and off - start + 4 <= size:
                        addend = struct.unpack_from('<i', data, off)[0]
                        s = syms[si]
                        if typ in (R_386_GOTOFF, R_386_32) and s['st_shndx'] in lits:
                            c = _literal(lits[s['st_shndx']], s['st_value'] + addend)
                            if c is not None:
                                consts.append((off - start, c, typ))
                            continue
                        fields.append(_ref(s, typ, addend, off - start, bysec, ends))
            if ends:
                keep = _end_pointers(code, start, ends)
                ends = {k: v for k, v in ends.items() if k in keep}
            br = [] if refs else None
            mask_external_branches(code, mask, start, br)
            f = dict(name=sym.name, section=secname, size=size, code=code, mask=bytes(mask),
                     bind=sym['st_info']['bind'])
            if refs:
                have = {r[0] for r in fields if r}
                for k, w, tgt in br:
                    if k not in have:                     # assembler-resolved call/jump within the section
                        t = _sym_at(bysec[idx], tgt, True)
                        if t:
                            fields.append((k, w, 'branch', t[0], 0))
                f['refs'] = [r for r in fields if r]
                f['literals'] = consts
                f['ends'] = ends
            out.append(f)
        return out


def _literal(sec, x):
    """(bytes, is_string, alternatives) a GOTOFF field addresses in a mergeable section: the string up to and
    including its NUL, or one entsize-wide constant. A field that doesn't address a string's start may be
    `literal - k` (GCC writes "vp"[i] for i >= 1 as `"vp" - 1`, reading the byte before the string, which is
    another string's tail and merges differently in retail): alternatives = [(k, the string k <= 8 bytes on)]."""
    data, flags, ent = sec
    if not 0 <= x < len(data):
        return None
    if flags & 0x20:                              # SHF_STRINGS
        end = data.find(b'\0', x)
        if end < 0:
            return None
        alt = []
        if x and data[x - 1] != 0 and end - x < 8:
            nxt = data.find(b'\0', end + 1)
            if nxt >= 0:
                alt.append((end + 1 - x, bytes(data[end + 1:nxt + 1])))
        return bytes(data[x:end + 1]), True, alt
    return (bytes(data[x:x + ent]), False, []) if ent and x + ent <= len(data) else None


def _lit_text(b, is_str):
    if is_str:
        return json.dumps(b.split(b'\0')[0].decode('latin-1'))[:80]
    if len(b) == 8:
        return '%.17g' % struct.unpack('<d', b)
    if len(b) in (4, 16):
        return '/'.join('%.9g' % v for v in struct.unpack('<%df' % (len(b) // 4), b))
    return b.hex()


def literal_misses(R, fn, rb):
    """Fields into string/constant pools whose retail bytes differ from ours: (offset, 'literal',
    ours, retail, 'bytes'), strings quoted, constants as float/double values. A `literal - k` field passes
    when the literal k bytes on agrees (see _literal)."""
    T = R['T']
    bad = []

    def at(va, n):
        sec = next(((a, d) for a, d in T['alloc'] if a <= va < a + len(d)), None)
        return (sec, sec[1][va - sec[0]:va - sec[0] + n]) if sec else (None, None)

    for k, (c, is_str, alt), typ in fn['literals']:
        if typ == R_386_GOTOFF and T['got'] is None:
            continue
        base = T['got'] if typ == R_386_GOTOFF else 0
        va = (base + struct.unpack_from('<i', rb, k)[0]) & 0xffffffff
        sec, r = at(va, len(c))
        o = va - sec[0] if sec else 0
        if r != c and not any(at(va + j, len(s))[1] == s for j, s in alt):
            shown = (sec[1][o:o + 200] if is_str else r) if sec else None
            bad.append((k, 'literal', _lit_text(c, is_str), _lit_text(shown, is_str) if sec else hex(va), 'bytes'))
    return bad


def _ref(sym, typ, addend, k, bysec, ends=None):
    """One relocated field as (offset, 4, kind, symbol, offset into symbol), or None when it can't be
    named (other relocation types, section-relative data without a covering symbol). A section-relative
    GOTOFF address where a symbol ends may be that symbol's one-past-the-end: ends[k] = (symbol, size)
    (obj_functions keeps it only for end-pointer uses), and when nothing starts there it is the field's
    only name."""
    kind = {R_386_PC32: 'branch', R_386_PLT32: 'branch', R_386_GOTOFF: 'gotoff',
            R_386_32: 'abs', R_386_GOT32: 'got', R_386_GOT32X: 'got'}.get(typ)
    if kind is None:
        return None
    sect = sym['st_info']['type'] == 'STT_SECTION'
    if kind == 'branch':
        x = addend + 4
        if sect:
            t = _sym_at(bysec[sym['st_shndx']], sym['st_value'] + x, True)
            return (k, 4, kind, t[0], 0) if t else None
        return (k, 4, kind, sym.name, x) if sym.name else None
    if kind == 'got':
        return (k, 4, kind, sym.name, 0) if sym.name and not sect else None
    if sect:
        x = sym['st_value'] + addend
        t = _sym_at(bysec[sym['st_shndx']], x, False)
        e = _sym_end(bysec[sym['st_shndx']], x)
        if t is None and e is not None:
            return (k, 4, kind, e[0], e[1])
        if e is not None and ends is not None:
            ends[k] = e
        return (k, 4, kind, t[0], t[1]) if t else None
    return (k, 4, kind, sym.name, addend) if sym.name else None


def target_misses(R, fn, addr, rb):
    """Masked fields of fn (from obj_functions(refs=True)) that retail at addr (bytes rb) points
    elsewhere: [(offset, kind, ours, retail, basis)], plus [(kind, reason)] for fields that couldn't
    be decided either way."""
    T = R['T']
    bad, unk = [], []
    for k, w, kind, name, inner in fn['refs']:
        ours = norm(name)
        mine = T['defs'].get(ours, set())
        # An unresolved import holds a REL addend, not a linked address.
        # PC-relative calls use -4 because the displacement precedes the next instruction.
        if w == 4 and addr + k in T['dynamic']:
            typ, symbol = T['dynamic'][addr + k]
            offset = struct.unpack_from('<i', rb, k)[0] + (4 if typ == R_386_PC32 else 0)
            expected = 'branch' if typ == R_386_PC32 else 'abs'
            if kind != expected or norm(symbol) != ours or inner != offset:
                bad.append((k, kind, f'{name}+{inner:#x}', f'{symbol}+{offset:#x}', 'dynamic'))
            continue
        if kind == 'branch':
            va = (addr + k + w + struct.unpack_from('<i' if w == 4 else '<b', rb, k)[0]) & 0xffffffff
            if inner:
                unk.append((kind, 'symbol+offset'))
                continue
            rn = {norm(T['plt'][va])} if va in T['plt'] else T['at'].get(va, set())
            if ours in rn or va in mine or any(mine & T['defs'].get(n, set()) for n in rn):
                continue
            if rn:
                if va not in T['from_elf'] and va not in T['plt'] and _ambiguous(R, name, mine, va):
                    unk.append((kind, 'map can\'t tell the copies apart'))
                    continue
                bad.append((k, kind, name, _desc(T, va), _basis(T, va)))
            elif T['full'] and mine:
                bad.append((k, kind, name, hex(va), 'unnamed'))
            else:
                unk.append((kind, 'retail target unnamed'))
            continue
        if kind != 'abs' and T['got'] is None:
            unk.append((kind, 'no GOT'))
            continue
        field = struct.unpack_from('<i', rb, k)[0]
        if kind in ('gotoff', 'abs'):
            va = ((T['got'] if kind == 'gotoff' else 0) + field) & 0xffffffff
            base = (va - inner) & 0xffffffff
            if ours in T['at'].get(base, ()) or base in mine:
                continue
            end = fn.get('ends', {}).get(k)
            if end is not None:
                eb, en = (va - end[1]) & 0xffffffff, norm(end[0])
                if en in T['at'].get(eb, ()) or eb in T['defs'].get(en, ()):
                    continue
            c = _containing(T, va)                # ELF symbols only, so a hit is authoritative
            if any(norm(n) == ours for n, off in c):
                bad.append((k, kind, f'{name}+{inner:#x}', _desc(T, va), 'offset'))
            elif c:
                bad.append((k, kind, f'{name}+{inner:#x}' if inner else name, _desc(T, va), 'symtab'))
            elif T['full'] and mine:
                bad.append((k, kind, f'{name}+{inner:#x}', hex(va), 'unnamed'))
            else:
                unk.append((kind, 'retail target unnamed'))
            continue
        s = T['slot'].get((T['got'] + field) & 0xffffffff)
        if isinstance(s, str):
            if norm(s) == ours or mine & T['defs'].get(norm(s), set()):
                continue
            bad.append((k, kind, name, s + '@got', 'got'))
        elif s is not None:
            rn = T['at'].get(s[1], set())
            if ours in rn or s[1] in mine:
                continue
            if rn and not (s[1] not in T['from_elf'] and _ambiguous(R, name, mine, s[1])):
                bad.append((k, kind, name, _desc(T, s[1]) + '@got', _basis(T, s[1])))
            else:
                unk.append((kind, 'map can\'t tell the copies apart' if rn else 'retail target unnamed'))
        else:
            unk.append((kind, 'no GOT slot relocation'))
    return bad, unk


def _ambiguous(R, name, mine, va):
    """A map-named retail target that doesn't prove a different callee: its code is byte-identical to the
    code at one of our symbol's retail addresses, our own copy of the symbol matches it under the relocation
    mask (same-size twins the map placed by order), or its name is below the high tier (--high)."""
    n = R['T']['sizes'].get(va)
    if not n:
        return False
    b = retail_bytes(R, va, n)
    if b is None:
        return False
    if any(R['T']['sizes'].get(a) == n and retail_bytes(R, a, n) == b for a in mine):
        return True
    o = R['T']['ours'].get(name)
    if o is not None and len(o[0]) == n and masked_eq(b, o[0], o[1]):
        return True
    c = R['T']['conf'].get((va, n))
    return c is not None and c < R['T']['min_conf']


def literal_runs(code, mask):
    runs, i, n = [], 0, len(code)
    while i < n:
        if mask[i]:
            j = i
            while j < n and mask[j]:
                j += 1
            runs.append((i, j))
            i = j
        else:
            i += 1
    return runs


def masked_eq(seg, code, mask):
    return len(seg) == len(code) and all(seg[k] == code[k] or not mask[k] for k in range(len(code)))


def find_all(text, code, mask, limit=4):
    runs = literal_runs(code, mask)
    if not runs:
        return []
    a0, a1 = max(runs, key=lambda r: r[1] - r[0])
    anchor = code[a0:a1]
    hits, pos = [], text.find(anchor)
    n = len(code)
    while pos != -1 and len(hits) < limit:
        b = pos - a0
        if b >= 0 and b + n <= len(text) and all(text[b + k] == code[k] for r in runs for k in range(*r)):
            hits.append(b)
        pos = text.find(anchor, pos + 1)
    return hits


def mnems(code):
    return [i.mnemonic for i in _cs_plain.disasm(code, 0)]


def classify(a, b):
    ma, mb = mnems(a), mnems(b)
    if ma == mb:
        return 'same_ops'
    r = difflib.SequenceMatcher(None, ma, mb, autojunk=False).ratio() if len(ma) + len(mb) < 6000 else 0
    return 'near' if r >= 0.9 else 'different'


def linked_functions(path):
    """{function name: code} from our own linked module (unstripped, or its .dbg if that keeps .text). The
    version script makes most symbols local, so local ones count too; names defined at several addresses
    (file statics) are left out."""
    out, where = {}, collections.defaultdict(set)
    with open(path, 'rb') as f:
        e = ELFFile(f)
        segs = [(s['sh_addr'], s.data()) for s in e.iter_sections()
                if s['sh_type'] == 'SHT_PROGBITS' and s['sh_flags'] & 0x4 and s['sh_addr']]
        st = e.get_section_by_name('.symtab')
        for s in (st.iter_symbols() if st is not None else ()):
            if s['st_info']['type'] == 'STT_FUNC' and s['st_size'] and isinstance(s['st_shndx'], int):
                a, n = s['st_value'], s['st_size']
                where[s.name].add(a)
                for b, d in segs:
                    if b <= a and a + n <= b + len(d):
                        out[s.name] = d[a - b:a - b + n]
                        break
    return {k: v for k, v in out.items() if len(where[k]) == 1}


def unlinked_objects(R, fns):
    """Objects retail doesn't link (archive members its link didn't pull): with a full retail .symtab, an
    object that defines strong global functions in its own .text, none of which retail has, and whose
    static initializer (`_GLOBAL__sub_I_<file>`) retail doesn't have either."""
    if not R.get('full'):
        return set()
    own, seen = set(), set()
    for o, fn in fns:
        if fn['bind'] == 'STB_GLOBAL' and fn['section'] == '.text':
            own.add(o)
        if (fn['bind'] == 'STB_GLOBAL' and fn['section'] == '.text'
                or fn['name'].startswith('_GLOBAL__sub_I_')) and fn['name'] in R['names']:
            seen.add(o)
    return own - seen


def resolve_copies(fns, linked, unlinked=frozenset()):
    """Global functions defined with different code in several objects (COMDAT copies compiled in different
    units): {name: index into fns of the copy to match}. With our linked module, the copy whose masked bytes
    equal the one the link kept; otherwise the copy a link would take: a strong definition over weak ones,
    an object retail links over one it doesn't (unlinked), then the first copy. Also returns counts."""
    groups = collections.defaultdict(list)
    for i, (o, fn) in enumerate(fns):
        if fn['bind'] != 'STB_LOCAL':
            groups[fn['name']].append(i)
    pick, c = {}, collections.Counter()
    for name, idx in groups.items():
        if len({(fns[i][1]['code'], fns[i][1]['mask']) for i in idx}) < 2:
            continue
        c['differing'] += 1
        lb = linked.get(name)
        hit = [i for i in idx if lb is not None and len(lb) == fns[i][1]['size']
               and masked_eq(lb, fns[i][1]['code'], fns[i][1]['mask'])]
        pick[name] = hit[0] if hit else min(idx, key=lambda i: (fns[i][1]['bind'] != 'STB_GLOBAL',
                                                                fns[i][0] in unlinked, i))
        if hit:
            c['linked'] += 1
            c['changed'] += hit[0] != idx[0]
        elif pick[name] != idx[0]:
            c['ranked'] += 1
    return pick, c


def find_linked(args):
    """(path or None, note) for --linked auto: the single *.so the build left in an object directory
    argument, when it keeps a .symtab and is no older than the objects next to it."""
    sos = [os.path.join(a, f) for a in args if os.path.isdir(a) for f in sorted(os.listdir(a)) if f.endswith('.so')]
    if len(sos) != 1:
        return None, 'no linked module in the object dirs' if not sos else f'{len(sos)} .so files in the object dirs'
    so = sos[0]
    d = os.path.dirname(so)
    newest = max((os.path.getmtime(os.path.join(d, f)) for f in os.listdir(d) if f.endswith('.o')), default=0)
    if os.path.getmtime(so) < newest:
        return None, f'{so} is older than its objects (relink, or pass --linked)'
    with open(so, 'rb') as f:
        if ELFFile(f).get_section_by_name('.symtab') is None:
            return None, f'{so} has no .symtab'
    return so, so


def strict_exact(R, fn, addr, rb, literals=True):
    """The metric's exact test for lane tools that pair functions themselves: masked bytes equal, and
    (when R was loaded with targets=True and fn with obj_functions(refs=True)) no call/data target or
    literal differs. Drop-in for masked_eq(rb, fn['code'], fn['mask']) at a known retail address."""
    if len(rb) != fn['size'] or not masked_eq(rb, fn['code'], fn['mask']):
        return False
    if 'T' not in R or 'refs' not in fn:
        return True
    bad, _ = target_misses(R, fn, addr, rb)
    return not bad and not (literals and literal_misses(R, fn, rb))


def iter_objs(args):
    for a in args:
        if os.path.isdir(a):
            for dp, dn, fn in os.walk(a):
                for f in sorted(fn):
                    if f.endswith('.o'):
                        yield os.path.join(dp, f)
        else:
            yield a


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--json')
    ap.add_argument('--quiet', action='store_true')
    ap.add_argument('--no-search', action='store_true', help='skip name-independent search')
    ap.add_argument('--retail-map', action='append', default=[],
                    help='extra retail names for stripped modules: <mod>.lnx.map (with confidence) '
                         'or <mod>.lnx.retail.map (ADDR NAME SIZE)')
    ap.add_argument('--min-confidence', type=float, default=0.0,
                    help='ignore map names below this confidence (survey tiers: high >= 0.9)')
    ap.add_argument('--high', type=float, default=0.9, help='confidence of the high tier for the summary')
    ap.add_argument('--no-check-targets', dest='check_targets', action='store_false',
                    help='diagnostics only: count masked-exact functions as exact even when a call, jump or '
                         'GOT-relative field points at a different symbol in retail')
    ap.add_argument('--no-check-literals', dest='check_literals', action='store_false',
                    help='diagnostics only: count a function exact even when a string literal or constant '
                         '(.LC pools) it reads differs from retail\'s')
    ap.add_argument('--check-literals', dest='check_literals', action='store_true', help=argparse.SUPPRESS)
    ap.add_argument('--linked', default='auto',
                    help='our linked module (unstripped): where objects carry different copies of a global function '
                         '(COMDAT), match the copy this link kept instead of the first. Default auto: the one .so '
                         'the build left in the object dirs, if it is no older than their objects; none: first copy')
    ap.add_argument('retail')
    ap.add_argument('objs', nargs='+')
    a = ap.parse_args()
    refs = a.check_targets or a.check_literals
    R = load_retail(a.retail, a.retail_map, a.min_confidence, targets=refs)
    seen = {}
    rows = []
    unchecked = collections.Counter()

    def check(fn, addr, rb):
        bad, unk = target_misses(R, fn, addr, rb) if a.check_targets else ([], [])
        return bad + (literal_misses(R, fn, rb) if a.check_literals else []), unk
    fns = [(o, fn) for o in iter_objs(a.objs) for fn in obj_functions(o, refs=refs)]
    if a.linked == 'auto':
        linked, linked_note = find_linked(a.objs)
    elif a.linked == 'none':
        linked, linked_note = None, '--linked none'
    else:
        linked, linked_note = a.linked, a.linked
    unlinked = unlinked_objects(R, fns)
    pick, copies = resolve_copies(fns, linked_functions(linked) if linked else {}, unlinked)
    if a.check_targets:
        R['T']['min_conf'] = a.high
        for i, (o, fn) in enumerate(fns):
            if fn['bind'] != 'STB_LOCAL' and pick.get(fn['name'], i) == i:
                R['T']['ours'].setdefault(fn['name'], (fn['code'], fn['mask']))
    # retail addresses of each object's uniquely named own functions: a file-static function with several
    # same-named retail copies (__tcf_0, clones) is paired with the copy nearest its own unit first
    anchors = collections.defaultdict(list)
    for o, fn in fns:
        if fn['bind'] == 'STB_GLOBAL' and fn['section'] == '.text' and len(R['names'].get(fn['name'], ())) == 1:
            anchors[o].append(R['names'][fn['name']][0][0])
    for v in anchors.values():
        v.sort()

    def dist(o, addr):
        A = anchors[o]
        j = bisect.bisect_left(A, addr)
        return min(abs(A[k] - addr) for k in (j - 1, j) if 0 <= k < len(A))
    for i, (o, fn) in enumerate(fns):
        if fn['bind'] == 'STB_LOCAL' and o in unlinked:
            continue
        key = fn['name'] if fn['bind'] != 'STB_LOCAL' else (fn['name'], fn['code'], fn['mask'])
        if key in seen or pick.get(key, i) != i:
            continue
        seen[key] = True
        near = (lambda v, o=o: dist(o, v[0])) if fn['bind'] == 'STB_LOCAL' and anchors.get(o) else None
        cands = R['names'].get(fn['name'], [])
        if near and len(cands) > 1:
            cands = sorted(cands, key=near)
        st, cls, at, key_at, wrong = 'unnamed', None, None, None, None
        if cands:
            st = 'named_diff'
            best = None
            for addr, size in cands:
                rb = retail_bytes(R, addr, size)
                if rb is None:
                    continue
                if size == fn['size'] and masked_eq(rb, fn['code'], fn['mask']):
                    bad, unk = check(fn, addr, rb)
                    if not bad:
                        st, at, key_at, wrong = 'exact', addr, (addr, size), None
                        unchecked.update(unk)
                        break
                    if wrong is None:
                        wrong = (addr, size, bad)
                    continue
                if best is None or abs(size - fn['size']) < abs(best[1] - fn['size']):
                    best = (addr, size, rb)
            if wrong is not None and norm(fn['name']) != fn['name']:
                # GCC numbers __tcf_N and clones per unit: the same-named retail copy can belong to
                # another unit, so try the copies whose names differ only in that number
                more = R['T']['fnorm'].get(norm(fn['name']), [])
                for addr, size in (sorted(more, key=near) if near else more):
                    rb = retail_bytes(R, addr, size)
                    if (rb is not None and (addr, size) not in cands and size == fn['size']
                            and masked_eq(rb, fn['code'], fn['mask'])):
                        bad, unk = check(fn, addr, rb)
                        if not bad:
                            st, at, key_at, wrong = 'exact', addr, (addr, size), None
                            unchecked.update(unk)
                            break
                        if near and near((addr, size)) < near(wrong):
                            wrong = (addr, size, bad)
            if wrong is not None:
                at, key_at = wrong[0], wrong[:2]
                cls = 'wrong_literal' if all(b[1] == 'literal' for b in wrong[2]) else 'wrong_target'
            elif st != 'exact' and best is not None:
                at, key_at = best[0], best[:2]
                cls = ('sizediff_' if best[1] != fn['size'] else '') + classify(fn['code'], best[2])
        found = None
        if wrong is not None:
            found = True
        elif st != 'exact' and not a.no_search:
            found = bool(find_all(R['text'], fn['code'], fn['mask'], limit=1))
        row = dict(obj=os.path.basename(o), name=fn['name'], size=fn['size'], section=fn['section'],
                   status=st, cls=cls, retail=hex(at) if at else None,
                   conf=R['conf'].get(key_at) if key_at else None,
                   found=True if st == 'exact' else found)
        if wrong is not None:
            row['targets'] = [dict(off=hex(k), kind=kind, ours=ours, retail=ret, basis=basis)
                              for k, kind, ours, ret, basis in wrong[2]]
        rows.append(row)
    if a.json:
        json.dump(rows, open(a.json, 'w'), indent=0)

    named = [r for r in rows if r['status'] != 'unnamed']
    ex = [r for r in named if r['status'] == 'exact']
    def pct(x, y):
        return 100.0 * x / y if y else 0.0
    nb = sum(r['size'] for r in named); eb = sum(r['size'] for r in ex)
    anyf = [r for r in rows if r['found']]
    print(f"objects funcs={len(rows)} named_in_retail={len(named)} "
          f"exact={len(ex)} ({pct(len(ex), len(named)):.1f}%) bytes {eb}/{nb} ({pct(eb, nb):.1f}%) | "
          f"found_anywhere={len(anyf)}/{len(rows)} ({pct(len(anyf), len(rows)):.1f}%)")
    if copies['differing']:
        print(f"COMDAT copies: {copies['differing']} global functions differ between objects; "
              + (f"{copies['linked']} resolved to the copy {linked} kept ({copies['changed']} not the first copy)"
                 if linked else f'{linked_note}; pass --linked <our .so> to use the copy our link kept')
              + f"; {copies['ranked']} others take a strong definition or a linked object's copy over the first")
    if unlinked:
        print(f"objects retail doesn't link (no own function in retail; their copies and statics not matched): "
              + ', '.join(sorted(os.path.basename(o) for o in unlinked)))
    if a.check_targets:
        wt = [r for r in named if r['cls'] == 'wrong_target']
        print(f"target check: wrong_target={len(wt)} (masked bytes exact, a call/data target differs; "
              f"listed in --json 'targets'); undecided fields in exact functions: "
              + (', '.join(f'{k} {r} {n}' for (k, r), n in unchecked.most_common()) or 'none'))
    else:
        print('target check: off (--no-check-targets; masked-exact counts as exact)')
    if a.check_literals:
        wl = [r for r in named if r['cls'] == 'wrong_literal']
        print(f"literal check: wrong_literal={len(wl)} (code and targets exact, a string or constant differs; "
              f"listed in --json 'targets')")
    else:
        print('literal check: off (--no-check-literals; strings and constants not compared)')
    retail_funcs = {v for lst in R['names'].values() for v in lst}
    rb = sum(s for _, s in retail_funcs)
    print(f"retail funcs={len(retail_funcs)} bytes={rb}; exact-matched retail bytes={eb} ({pct(eb, rb):.1f}%)")
    if a.retail_map:
        hi = [r for r in named if r['conf'] is not None and r['conf'] >= a.high]
        he = [r for r in hi if r['status'] == 'exact']
        hb = sum(r['size'] for r in hi); heb = sum(r['size'] for r in he)
        print(f"high-confidence names (>= {a.high}): named={len(hi)} exact={len(he)} "
              f"({pct(len(he), len(hi)):.1f}%) bytes {heb}/{hb} ({pct(heb, hb):.1f}%)")
    if not a.quiet:
        for lo, hi in ((0, 16), (16, 64), (64, 256), (256, 1024), (1024, 1 << 30)):
            sub = [r for r in named if lo <= r['size'] < hi]
            if sub:
                e2 = [r for r in sub if r['status'] == 'exact']
                print(f"  size [{lo},{hi}) named={len(sub)} exact={len(e2)} ({pct(len(e2), len(sub)):.1f}%)")
        c = collections.Counter(r['cls'] for r in named if r['status'] != 'exact')
        print('  misses by class:', dict(c))
        per = collections.defaultdict(lambda: [0, 0, 0, 0])
        for r in named:
            p = per[r['obj']]
            p[0] += 1; p[2] += r['size']
            if r['status'] == 'exact':
                p[1] += 1; p[3] += r['size']
        full = sum(1 for p in per.values() if p[0] == p[1])
        print(f"  objects with every named function exact: {full}/{len(per)}")


if __name__ == '__main__':
    main()
