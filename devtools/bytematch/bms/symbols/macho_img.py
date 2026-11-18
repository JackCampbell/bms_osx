"""macOS i386 dylib loader: full nlist symbols, stubs, non-lazy pointers, vtables and typeinfo."""
import struct, bisect, lief
from common import demangle_many, qualname, strip_templates

N_STAB, N_TYPE, N_EXT, N_SECT = 0xe0, 0x0e, 0x01, 0x0e
INDIRECT_SYMBOL_LOCAL, INDIRECT_SYMBOL_ABS = 0x80000000, 0x40000000


class Func:
    __slots__ = ('start', 'end', 'mangled', 'name', 'q', 'glob', 'aliases')

    def __init__(self, start, end, mangled=None, name=None):
        self.start, self.end, self.mangled, self.name = start, end, mangled, name
        self.q, self.glob, self.aliases = None, False, []

    @property
    def size(self):
        return self.end - self.start


class MachImage:
    kind = 'mac'

    def __init__(self, path):
        self.path = path
        self.buf = open(path, 'rb').read()
        b = self.buf
        magic, cpu, sub, ftype, ncmds, sizeofcmds, flags = struct.unpack_from('<7I', b, 0)
        assert magic == 0xfeedface and cpu == 7, 'expect i386 thin Mach-O'
        self.sections, self.segments = [], []
        off = 28
        symoff = nsyms = stroff = 0
        dysym = None
        for _ in range(ncmds):
            cmd, size = struct.unpack_from('<2I', b, off)
            if cmd == 0x1:  # LC_SEGMENT
                segname = b[off + 8:off + 24].rstrip(b'\0').decode()
                vmaddr, vmsize, fileoff, filesize, maxp, initp, nsects, sflags = struct.unpack_from('<8I', b, off + 24)
                self.segments.append((segname, vmaddr, vmsize, fileoff, filesize))
                so = off + 56
                for _ in range(nsects):
                    sname = b[so:so + 16].rstrip(b'\0').decode()
                    sseg = b[so + 16:so + 32].rstrip(b'\0').decode()
                    addr, ssize, soff, align, reloff, nreloc, sfl, r1, r2 = struct.unpack_from('<9I', b, so + 32)
                    self.sections.append(dict(seg=sseg, name=sname, addr=addr, size=ssize, off=soff,
                                              type=sfl & 0xff, r1=r1, r2=r2))
                    so += 68
            elif cmd == 0x2:  # LC_SYMTAB
                symoff, nsyms, stroff, strsize = struct.unpack_from('<4I', b, off + 8)
            elif cmd == 0xb:  # LC_DYSYMTAB
                dysym = struct.unpack_from('<18I', b, off + 8)
            off += size
        self.secs_by_addr = sorted(self.sections, key=lambda s: s['addr'])
        self._sec_starts = [s['addr'] for s in self.secs_by_addr]

        # nlist
        self.syms = []
        for i in range(nsyms):
            strx, ntype, nsect, ndesc, nvalue = struct.unpack_from('<IBBhI', b, symoff + 12 * i)
            e = b.find(b'\0', stroff + strx)
            name = b[stroff + strx:e].decode('latin-1')
            self.syms.append((name, ntype, nsect, ndesc, nvalue))

        # indirect symbols -> stub / pointer names
        self.imports = {}  # addr (stub or pointer slot) -> symbol name (mangled, with leading _)
        if dysym:
            indoff, nind = dysym[12], dysym[13]
            ind = struct.unpack_from(f'<{nind}I', b, indoff)
            for s in self.sections:
                t = s['type']
                if t in (6, 7):  # non-lazy / lazy pointers
                    esz, n = 4, s['size'] // 4
                elif t == 8:  # symbol stubs
                    esz = s['r2']; n = s['size'] // esz
                else:
                    continue
                for k in range(n):
                    si = ind[s['r1'] + k]
                    if si & (INDIRECT_SYMBOL_LOCAL | INDIRECT_SYMBOL_ABS):
                        continue
                    self.imports[s['addr'] + k * esz] = self.syms[si][0]
        self.import_names = {}

        # binds (vtable/typeinfo slots that point to other images)
        self.binds = {}
        try:
            lb = lief.MachO.parse(path).at(0)
            for bi in lb.bindings:
                if bi.has_symbol:
                    self.binds[bi.address] = bi.symbol.name
            fstarts = sorted(set(lb.function_starts.functions)) if lb.has_function_starts else []
            self.dic = [(e.offset, e.length) for e in lb.data_in_code.entries] if lb.has_data_in_code else []
        except Exception:
            fstarts, self.dic = [], []
        text = self.section('__TEXT', '__text')
        self.text = text
        self.base = self.segments[0][1] if self.segments[0][0] != '__PAGEZERO' else self.segments[1][1]

        # function symbols from nlist (text section only), dedupe by address
        tsect_idx = self.sections.index(text) + 1
        by_addr = {}
        data_syms = []
        for (name, ntype, nsect, ndesc, nvalue) in self.syms:
            if ntype & N_STAB:
                continue
            if (ntype & N_TYPE) != N_SECT:
                continue
            if nsect == tsect_idx:
                by_addr.setdefault(nvalue, []).append((name, bool(ntype & N_EXT)))
            else:
                data_syms.append((nvalue, name, nsect))
        starts = set(by_addr) | set(fstarts)
        starts = sorted(a for a in starts if text['addr'] <= a < text['addr'] + text['size'])
        tend = text['addr'] + text['size']
        self.funcs = {}
        allnames = sorted({n for v in by_addr.values() for n, _ in v})
        dem = dict(zip(allnames, demangle_many(allnames)))
        for i, a in enumerate(starts):
            end = starts[i + 1] if i + 1 < len(starts) else tend
            f = Func(a, end)
            names = by_addr.get(a, [])
            # prefer real C++ symbols over local labels like ltmp/L
            names = sorted(names, key=lambda x: (x[0].startswith(('ltmp', 'L', '___')), not x[1], len(x[0])))
            if names:
                f.mangled = names[0][0]
                f.name = dem[f.mangled]
                f.glob = names[0][1]
                f.q = qualname(f.name)
                f.aliases = [dem[n] for n, _ in names[1:]]
            self.funcs[a] = f
        self.fstarts = starts

        # stabs debug map: N_OSO object file for each N_FUN
        self.obj_of = {}
        cur = None
        for (name, ntype, nsect, ndesc, nvalue) in self.syms:
            if ntype == 0x66:
                cur = name.rsplit('/', 1)[-1]
            elif ntype == 0x24 and name and cur:
                self.obj_of[nvalue] = cur

        # data symbols: vtables, typeinfo, globals
        dnames = sorted({n for _, n, _ in data_syms})
        ddem = dict(zip(dnames, demangle_many(dnames)))
        data_syms.sort()
        self.data_syms = [(a, n, ddem[n]) for a, n, _ in data_syms]
        self._dsa = [a for a, _, _ in self.data_syms]
        self._dsa_set = set(self._dsa)
        self.vtables = self._parse_vtables()
        self.typeinfo = self._parse_typeinfo()

        # stub names demangled
        inames = sorted(set(self.imports.values()))
        idem = dict(zip(inames, demangle_many(inames)))
        self.import_dem = {a: idem[n] for a, n in self.imports.items()}

    # ---- helpers ----
    def section(self, seg, name):
        for s in self.sections:
            if s['seg'] == seg and s['name'] == name:
                return s
        return None

    def sec_at(self, addr):
        i = bisect.bisect_right(self._sec_starts, addr) - 1
        if i >= 0:
            s = self.secs_by_addr[i]
            if addr < s['addr'] + max(s['size'], 1):
                return s
        return None

    def read(self, addr, n):
        s = self.sec_at(addr)
        if not s or s['type'] in (1, 0xc):  # zerofill
            return None
        o = s['off'] + addr - s['addr']
        return self.buf[o:o + n]

    def u32(self, addr):
        d = self.read(addr, 4)
        return struct.unpack('<I', d)[0] if d and len(d) == 4 else None

    def data_sym_at(self, addr):
        i = bisect.bisect_right(self._dsa, addr) - 1
        if i >= 0:
            return self.data_syms[i]
        return None

    def _parse_vtables(self):
        """Return list of dicts: cls, addr (of first slot), offset (subobject), slots[(addr|None, bindname|None)]."""
        out = []
        for idx, (a, n, d) in enumerate(self.data_syms):
            if not d.startswith('vtable for '):
                continue
            cls = d[len('vtable for '):]
            end = self.data_syms[idx + 1][0] if idx + 1 < len(self.data_syms) else a + 4096
            sec = self.sec_at(a)
            end = min(end, sec['addr'] + sec['size'])
            p = a
            while p + 8 <= end:
                ott = struct.unpack('<i', self.read(p, 4))[0]
                ti = self.u32(p + 4)
                slots = []
                q = p + 8
                while q + 4 <= end:
                    if q in self.binds:
                        slots.append((None, self.binds[q])); q += 4; continue
                    v = self.u32(q)
                    if v in self.funcs:
                        slots.append((v, None)); q += 4; continue
                    if v == 0 and q + 4 < end and (q + 8 > end or self._looks_ott(q, end)):
                        break
                    if v == 0:
                        slots.append((None, None)); q += 4; continue
                    break
                out.append(dict(cls=cls, base_cls=strip_templates(qualname_cls(cls)), addr=p + 8,
                                offset=-ott, slots=slots, sym=n))
                if q <= p + 8:
                    q = p + 8
                p = q
                # next sub-vtable must start with an offset-to-top (<=0) and a typeinfo ptr
                if p + 8 > end:
                    break
        return out

    def _looks_ott(self, q, end):
        ott = struct.unpack('<i', self.read(q, 4))[0]
        ti = self.u32(q + 4)
        return ott <= 0 and (q + 4 in self.binds or (ti is not None and self.data_sym_at(ti) and
                                                     self.data_sym_at(ti)[2].startswith('typeinfo for')))

    def _parse_typeinfo(self):
        ti = {}
        for a, n, d in self.data_syms:
            if d.startswith('typeinfo for '):
                ti[a] = d[len('typeinfo for '):]
        self.ti_bases = {}
        for a in ti:
            kind = self.binds.get(a, '')
            def base(p):
                if p in self.binds:
                    return ('ext', self.binds[p])
                v = self.u32(p)
                return v if v in ti else None
            if 'si_class_type_info' in kind:
                b = base(a + 8)
                self.ti_bases[a] = [(b, 0, False)] if b is not None else []
            elif 'vmi_class_type_info' in kind:
                n = self.u32(a + 12) or 0
                out = []
                for k in range(min(n, 64)):
                    p = a + 16 + 8 * k
                    of = struct.unpack('<i', self.read(p + 4, 4))[0]
                    out.append((base(p), of >> 8, bool(of & 1)))
                self.ti_bases[a] = out
            else:
                self.ti_bases[a] = []
        self.ti_of_cls = {}
        for a, c in ti.items():
            self.ti_of_cls.setdefault(c, a)
        return ti

    def ptr_runs(self, minlen=3):
        """Runs of consecutive function pointers in data sections, outside vtables."""
        vt = set()
        for v in self.vtables:
            for i in range(len(v['slots']) + 2):
                vt.add(v['addr'] - 8 + 4 * i)
        runs = []
        for s in self.sections:
            if s['seg'] != '__DATA' or s['type'] in (1, 0xc, 6, 7, 8, 9):
                continue
            d = self.read(s['addr'], s['size'])
            n = s['size'] // 4
            i = 0
            while i < n:
                j = i
                while j < n and (s['addr'] + 4 * j) not in vt and struct.unpack_from('<I', d, 4 * j)[0] in self.funcs \
                        and (j == i or (s['addr'] + 4 * j) not in self._dsa_set):
                    j += 1
                if j - i >= minlen:
                    runs.append([struct.unpack_from('<I', d, 4 * k)[0] for k in range(i, j)])
                i = max(j, i + 1)
        return runs

    # ---- feature-extraction interface ----
    def prepare(self):
        from common import printable_str, read_cstr
        self._vtr = sorted(self.vtable_ranges())
        self._vts = [r[0] for r in self._vtr]
        self.imp_key = {}
        for a, d in self.import_dem.items():
            self.imp_key[a] = qualname(d) if '(' in d else d
        cs = self.section('__TEXT', '__cstring')
        self._cstr = (cs['addr'], cs['addr'] + cs['size']) if cs else (0, 0)

    def iter_insns(self, func):
        from feats import MD
        code = self.read(func.start, func.end - func.start)
        return MD.disasm(code, func.start)

    def classify(self, a, size, how):
        if how == 'call':
            if a in self.funcs:
                return ('func', a)
            if a in self.imp_key:
                return ('imp', self.imp_key[a])
            return None
        if a in self.imp_key:
            return ('imp', self.imp_key[a])
        if how == 'callmem':
            return None
        if a in self.funcs:
            return ('func', a)
        lo, hi = self._cstr
        if lo <= a < hi:
            from common import read_cstr
            s = read_cstr(self.buf, self.sec_at(a)['off'] + a - self.sec_at(a)['addr'])
            if s is not None:
                return ('str', s.decode('latin-1'))
            return None
        import bisect as _b
        i = _b.bisect_right(self._vts, a) - 1
        if i >= 0:
            s0, e0, cls, off = self._vtr[i]
            if s0 - 8 <= a < e0 or a == s0:
                return ('vt', (cls, off))
        s = self.sec_at(a)
        if s is None:
            return None
        if s['seg'] == '__TEXT':
            if how == 'mem' and size in (4, 8, 16):
                d = self.read(a, size)
                if s['name'] in ('__literal4', '__literal8', '__literal16', '__const'):
                    return ('k', d.hex())
            if how == 'lea':
                return ('d', ('rodata', a))
            return None
        if how in ('mem', 'lea', 'arr'):
            return ('d', a)
        return None

    def vtable_ranges(self):
        r = []
        for v in self.vtables:
            r.append((v['addr'], v['addr'] + 4 * len(v['slots']), v['cls'], v['offset']))
        return r


def qualname_cls(c):
    return c.replace('(anonymous namespace)::', '')
