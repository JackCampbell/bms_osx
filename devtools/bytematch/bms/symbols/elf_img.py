"""Linux i386 ELF loader: .eh_frame function boundaries, dynsym names, PLT/GOT imports, Itanium vtables."""
import bisect, struct
import lief
from common import demangle_elf, qualname, read_cstr

R_386_32, R_386_GLOB_DAT, R_386_JUMP_SLOT, R_386_RELATIVE = 1, 6, 7, 8


class Func:
    __slots__ = ('start', 'end', 'how', 'name', 'mangled', 'q', 'aliases', 'glob')

    def __init__(self, start, end, how):
        self.start, self.end, self.how = start, end, how
        self.name = self.mangled = self.q = None
        self.aliases, self.glob = [], False

    @property
    def size(self):
        return self.end - self.start


def _uleb(b, o):
    r = s = 0
    while True:
        c = b[o]; o += 1
        r |= (c & 0x7f) << s; s += 7
        if c < 0x80:
            return r, o


def _sleb(b, o):
    r = s = 0
    while True:
        c = b[o]; o += 1
        r |= (c & 0x7f) << s; s += 7
        if c < 0x80:
            if c & 0x40:
                r -= 1 << s
            return r, o


class ELFImage:
    kind = 'elf'

    def __init__(self, path):
        self.path = path
        self.buf = open(path, 'rb').read()
        e = lief.ELF.parse(path)
        self.secs = []
        for s in e.sections:
            if s.virtual_address == 0:
                continue
            self.secs.append(dict(name=s.name, addr=s.virtual_address, size=s.size, off=s.offset,
                                  nobits=s.type == lief.ELF.Section.TYPE.NOBITS,
                                  exe=bool(s.flags & 4), write=bool(s.flags & 1)))
        self.secs.sort(key=lambda s: s['addr'])
        self._ss = [s['addr'] for s in self.secs]
        self.sec = {s['name']: s for s in self.secs}
        # relocations
        self.rel_target = {}   # location -> target address (RELATIVE / R_386_32 to defined sym)
        self.rel_sym = {}      # location -> symbol name (GLOB_DAT / JUMP_SLOT / 32 to undefined sym)
        for r in e.dynamic_relocations:
            t = int(r.type) & 0xff
            loc = r.address
            sym = r.symbol if r.has_symbol else None
            if t == R_386_RELATIVE:
                self.rel_target[loc] = self.u32(loc)
            elif t in (R_386_GLOB_DAT, R_386_JUMP_SLOT, R_386_32):
                if sym is not None and sym.value and sym.shndx != 0:
                    self.rel_target[loc] = sym.value + (self.u32(loc) if t == R_386_32 else 0)
                    if sym.name:
                        self.rel_sym[loc] = sym.name
                elif sym is not None and sym.name:
                    self.rel_sym[loc] = sym.name
        self.pltrel = [r for r in e.pltgot_relocations]
        # symbols
        self.symnames = {}
        for s in list(e.symtab_symbols) + list(e.dynamic_symbols):
            if s.type == lief.ELF.Symbol.TYPE.FUNC and s.value and s.shndx != 0:
                self.symnames.setdefault(s.value, set()).add(s.name)
        self.data_syms = {}
        for s in list(e.symtab_symbols) + list(e.dynamic_symbols):
            if s.type == lief.ELF.Symbol.TYPE.OBJECT and s.value and s.shndx != 0:
                self.data_syms[s.value] = (s.name, s.size)
        self.exports = {}
        for s in e.dynamic_symbols:
            if s.type == lief.ELF.Symbol.TYPE.FUNC and s.value and s.shndx != 0:
                self.exports.setdefault(s.value, set()).add(s.name)
        self.text = self.sec['.text']
        self._plt()
        self._funcs()
        self._vtables()
        self._ti_bases()
        self._gaps()

    def sec_at(self, a):
        i = bisect.bisect_right(self._ss, a) - 1
        if i >= 0 and a < self.secs[i]['addr'] + self.secs[i]['size']:
            return self.secs[i]
        return None

    def read(self, a, n):
        s = self.sec_at(a)
        if not s or s['nobits']:
            return None
        o = s['off'] + a - s['addr']
        return self.buf[o:o + n]

    def u32(self, a):
        d = self.read(a, 4)
        return struct.unpack('<I', d)[0] if d and len(d) == 4 else None

    def _plt(self):
        self.plt = {}
        gotplt = self.sec.get('.got.plt')
        got_base = gotplt['addr'] if gotplt else None
        self.got_base = got_base
        relsym = {}
        for r in self.pltrel:
            if r.has_symbol and r.symbol.name:
                relsym[r.address] = r.symbol.name
        for nm in ('.plt', '.plt.got', '.plt.sec'):
            s = self.sec.get(nm)
            if not s:
                continue
            d = self.read(s['addr'], s['size'])
            step = 16 if nm != '.plt.got' else 8
            for k in range(0, s['size'], step):
                ent = d[k:k + step]
                if ent[:2] == b'\xff\xa3':
                    off = struct.unpack('<i', ent[2:6])[0]
                    slot = got_base + off
                elif ent[:2] == b'\xff\x25':
                    slot = struct.unpack('<I', ent[2:6])[0]
                else:
                    continue
                name = relsym.get(slot) or self.rel_sym.get(slot)
                if name:
                    self.plt[s['addr'] + k] = name
                elif slot in self.rel_target:
                    self.plt[s['addr'] + k] = ('local', self.rel_target[slot])

    def _eh_frame_fdes(self):
        s = self.sec.get('.eh_frame')
        if not s:
            return []
        b = self.read(s['addr'], s['size'])
        base = s['addr']
        o = 0
        cies = {}
        out = []
        while o + 4 <= len(b):
            ln = struct.unpack_from('<I', b, o)[0]
            if ln == 0:
                break
            start = o + 4
            cid = struct.unpack_from('<I', b, start)[0]
            if cid == 0:
                p = start + 4
                ver = b[p]; p += 1
                e = b.index(b'\0', p); aug = b[p:e].decode(); p = e + 1
                _, p = _uleb(b, p); _, p = _sleb(b, p)
                if ver == 1:
                    p += 1
                else:
                    _, p = _uleb(b, p)
                enc = 0
                if aug.startswith('z'):
                    al, p = _uleb(b, p)
                    q = p
                    for ch in aug[1:]:
                        if ch == 'R':
                            enc = b[q]; q += 1
                        elif ch == 'P':
                            penc = b[q]; q += 1
                            q += 4
                        elif ch == 'L':
                            q += 1
                cies[o] = enc
            else:
                cie_off = start - cid
                enc = cies.get(cie_off, 0x1b)
                p = start + 4
                v = struct.unpack_from('<i', b, p)[0]
                if (enc & 0x70) == 0x10:
                    pc = (base + p + v) & 0xffffffff
                else:
                    pc = v & 0xffffffff
                rng = struct.unpack_from('<I', b, p + 4)[0]
                if rng:
                    out.append((pc, pc + rng))
            o = start + ln
        return out

    def _funcs(self):
        fdes = self._eh_frame_fdes()
        tlo, thi = self.text['addr'], self.text['addr'] + self.text['size']
        self.funcs = {}
        for a, e in fdes:
            if tlo <= a < thi:
                self.funcs.setdefault(a, Func(a, e, 'eh_frame'))
        for a in self.symnames:
            if tlo <= a < thi and a not in self.funcs:
                self.funcs[a] = Func(a, a + 1, 'symbol')
        # fix sizes for symbol-only starts; fill gaps up to next start
        st = sorted(self.funcs)
        for k, a in enumerate(st):
            f = self.funcs[a]
            nxt = st[k + 1] if k + 1 < len(st) else thi
            if f.how == 'symbol' or f.end > nxt:
                f.end = nxt
        names = sorted({n for v in self.symnames.values() for n in v})
        dem = dict(zip(names, demangle_elf(names)))
        for a, f in self.funcs.items():
            if a in self.symnames:
                ns = sorted(self.symnames[a], key=len)
                f.mangled = ns[0]
                f.name = dem[ns[0]]
                f.q = qualname(f.name)
                f.aliases = [dem[n] for n in ns[1:]]
                f.glob = True
        self.fstarts = st
        # x86 pc thunks
        self.pc_thunks = {}
        regs = {0x1c: 'ebx', 0x04: 'eax', 0x0c: 'ecx', 0x14: 'edx', 0x34: 'esi', 0x3c: 'edi', 0x2c: 'ebp'}
        import re
        tb = self.read(tlo, thi - tlo)
        for m in re.finditer(rb'\x8b[\x1c\x04\x0c\x14\x34\x3c\x2c]\x24\xc3', tb):
            self.pc_thunks[tlo + m.start()] = regs[tb[m.start() + 1]]

    def _vtables(self):
        ro = self.sec.get('.rodata')
        rolo, rohi = (ro['addr'], ro['addr'] + ro['size']) if ro else (0, 0)
        # typeinfo objects: location L+4 points to a type-name string in .rodata
        tinames = {}
        locs = sorted(self.rel_target)
        for L in locs:
            t = self.rel_target[L]
            if rolo <= t < rohi and (L - 4) in self.rel_target or (L - 4) in self.rel_sym:
                if not (rolo <= t < rohi):
                    continue
                s = read_cstr(self.read(t, 512) or b'', 0)
                if s and (s[:1].isdigit() or s[:1] == b'N') and all(32 < c < 127 for c in s):
                    tinames[L - 4] = s.decode()
        dem = dict(zip(tinames.values(), demangle_elf(['_ZTS' + n for n in tinames.values()])))
        self.typeinfo = {a: dem[n].replace('typeinfo name for ', '') for a, n in tinames.items()}
        self.typeinfo_raw = dict(tinames)
        tlo, thi = self.text['addr'], self.text['addr'] + self.text['size']
        self.vtables = []
        tiaddrs = set(self.typeinfo)
        for L in locs:
            if self.rel_target[L] not in tiaddrs:
                continue
            if (L - 4) in self.rel_target or (L - 4) in self.rel_sym:
                continue
            ott = struct.unpack('<i', self.read(L - 4, 4))[0]
            if ott > 0 or ott < -0x100000:
                continue
            if (L - 8) in tiaddrs or L - 8 in self.typeinfo:
                continue
            slots = []
            q = L + 4
            while True:
                if q in self.rel_target:
                    v = self.rel_target[q]
                    if not (tlo <= v < thi) and v not in self.funcs:
                        break
                    slots.append(v)
                elif q in self.rel_sym:
                    slots.append(('ext', self.rel_sym[q]))
                else:
                    break
                q += 4
            if not slots:
                continue
            self.vtables.append(dict(addr=L + 4, cls=self.typeinfo[self.rel_target[L]], offset=-ott, slots=slots))

    def _ti_bases(self):
        """typeinfo addr -> [(base typeinfo addr or ('ext', name), offset, virtual)] from __si/__vmi_class_type_info."""
        self.ti_bases = {}
        for a in self.typeinfo:
            kind = self.rel_sym.get(a, '')
            if 'si_class_type_info' in kind:
                b = self.rel_target.get(a + 8) or (('ext', self.rel_sym[a + 8]) if a + 8 in self.rel_sym else None)
                if b is not None:
                    self.ti_bases[a] = [(b, 0, False)]
            elif 'vmi_class_type_info' in kind:
                n = self.u32(a + 12) or 0
                out = []
                for k in range(min(n, 64)):
                    p = a + 16 + 8 * k
                    b = self.rel_target.get(p) or (('ext', self.rel_sym[p]) if p in self.rel_sym else None)
                    of = struct.unpack('<i', self.read(p + 4, 4))[0]
                    out.append((b, of >> 8, bool(of & 1)))
                self.ti_bases[a] = out
            else:
                self.ti_bases[a] = []
        self.ti_of_cls = {}
        for a, c in self.typeinfo.items():
            self.ti_of_cls.setdefault(c, a)

    def _gaps(self):
        """Code in .text not covered by an FDE (assembly, functions built without unwind tables)."""
        tlo, thi = self.text['addr'], self.text['addr'] + self.text['size']
        st = sorted(self.funcs)
        ends = [(self.funcs[a].start, self.funcs[a].end) for a in st]
        cur = tlo
        new = []
        for s, e in ends + [(thi, thi)]:
            if s > cur:
                d = self.read(cur, s - cur)
                k = 0
                while k < len(d) and d[k] in (0x90, 0xcc, 0x00):
                    k += 1
                # skip multi-byte nop forms used for alignment (lea esi,[esi]; lea edi,[edi]; 66 90; 0f 1f ..)
                while k < len(d):
                    for pat in (b'\x8d\xb4\x26\x00\x00\x00\x00', b'\x8d\xbc\x27\x00\x00\x00\x00', b'\x8d\x76\x00',
                                b'\x8d\x74\x26\x00', b'\x8d\xb6\x00\x00\x00\x00', b'\x8d\xbf\x00\x00\x00\x00',
                                b'\x89\xf6', b'\x8d\x36', b'\x66\x90', b'\x90', b'\x8d\x27'):
                        if d[k:k + len(pat)] == pat:
                            k += len(pat)
                            break
                    else:
                        break
                if k < len(d) and len(d) - k >= 2:
                    new.append((cur + k, s))
            cur = max(cur, e)
        for a, e in new:
            self.funcs[a] = Func(a, e, 'gap')
        self.fstarts = sorted(self.funcs)

    def ptr_runs(self, minlen=3):
        """Runs of consecutive relocated function pointers in data, outside vtables and typeinfo."""
        skip = set()
        for v in self.vtables:
            for i in range(-2, len(v['slots'])):
                skip.add(v['addr'] + 4 * i)
        for a in self.typeinfo:
            for i in range(0, 4):
                skip.add(a + 4 * i)
        locs = sorted(L for L, t in self.rel_target.items() if t in self.funcs and L not in skip)
        runs, cur = [], []
        for L in locs:
            if cur and L == cur[-1][0] + 4:
                cur.append((L, self.rel_target[L]))
            else:
                if len(cur) >= minlen:
                    runs.append([t for _, t in cur])
                cur = [(L, self.rel_target[L])]
        if len(cur) >= minlen:
            runs.append([t for _, t in cur])
        return runs

    def as_reference(self, names=None):
        """Make this (symbolized or map-named) ELF usable as the matcher's reference image, in the
        interface macho_img.MachImage provides. names: optional {addr: (mangled, demangled)} overrides."""
        from common import qualname
        if names:
            for a, (mg, dem) in names.items():
                f = self.funcs.get(a)
                if f is not None and not f.mangled:
                    f.mangled, f.name, f.q = mg, dem, qualname(dem) if dem else None
        self.obj_of = {}
        self.syms = [(f.mangled, 0, 0, 0, a) for a, f in self.funcs.items() if f.mangled]
        for v in self.vtables:
            v['slots'] = [(s, None) if isinstance(s, int) else (None, s[1]) for s in v['slots']]
        self.is_ref = True
        return self

    # ---- feature interface ----
    def prepare(self):
        pn = sorted({n for n in self.plt.values() if isinstance(n, str)} |
                    {n for n in self.rel_sym.values()})
        dem = dict(zip(pn, demangle_elf(pn)))
        self.imp_key = {}
        for a, n in self.plt.items():
            if isinstance(n, str):
                d = dem[n]
                self.imp_key[a] = qualname(d) if '(' in d else d
        self.got_key = {}
        for a, n in self.rel_sym.items():
            if a not in self.rel_target:
                d = dem[n]
                self.got_key[a] = qualname(d) if '(' in d else d
        self.plt_local = {a: n[1] for a, n in self.plt.items() if isinstance(n, tuple)}
        self._vt = {}
        for v in self.vtables:
            self._vt[v['addr']] = (v['cls'], v['offset'])
        ro = self.sec.get('.rodata')
        self._ro = (ro['addr'], ro['addr'] + ro['size']) if ro else (0, 0)

    def iter_insns(self, func):
        from feats import MD
        return MD.disasm(self.read(func.start, func.end - func.start), func.start)

    def classify(self, a, size, how):
        if how == 'call':
            if a in self.funcs:
                return ('func', a)
            if a in self.imp_key:
                return ('imp', self.imp_key[a])
            if a in self.plt_local and self.plt_local[a] in self.funcs:
                return ('func', self.plt_local[a])
            return None
        if a in self.got_key:
            return ('imp', self.got_key[a])
        if how == 'callmem':
            if a in self.rel_target and self.rel_target[a] in self.funcs:
                return ('func', self.rel_target[a])
            return None
        if how == 'mem' and a in self.rel_target:
            t = self.rel_target[a]
            if t in self.funcs:
                return ('func', t)
            if t in self._vt:
                return ('vt', self._vt[t])
            return ('d', t)
        if a in self.funcs:
            return ('func', a)
        if a in self._vt:
            return ('vt', self._vt[a])
        lo, hi = self._ro
        if lo <= a < hi:
            if how in ('lea', 'imm'):
                d = self.read(a, 2048)
                e = d.find(b'\0')
                if e >= 1 and all(32 <= c < 127 or c in (9, 10, 13) or c >= 0x80 for c in d[:e]):
                    return ('str', d[:e].decode('latin-1'))
                return ('d', ('rodata', a))
            if how == 'mem' and size in (4, 8, 16):
                return ('k', self.read(a, size).hex())
            return ('d', ('rodata', a))
        s = self.sec_at(a)
        if s and not s['exe']:
            return ('d', a)
        return None
