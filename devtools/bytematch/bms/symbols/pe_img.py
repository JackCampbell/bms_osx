"""Windows PE32 loader: relocs, IAT, exports, MSVC RTTI vtables, recursive-descent function discovery."""
import bisect, re, struct
import pefile, capstone
from common import msvc_qualname, read_cstr

MDL = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
_HEX = re.compile(r'^0x([0-9a-f]+)$')
_JT = re.compile(r'dword ptr \[(e[a-z]{2})\*4 \+ 0x([0-9a-f]+)\]$')
_IATCALL = re.compile(r'^dword ptr \[0x([0-9a-f]+)\]$')
COND = {'je', 'jne', 'jb', 'jbe', 'ja', 'jae', 'jl', 'jle', 'jg', 'jge', 'js', 'jns', 'jo', 'jno', 'jp',
        'jnp', 'jecxz', 'jcxz', 'loop', 'loope', 'loopne'}
NORETURN_IMPORTS = {'exit', '_exit', 'abort', 'ExitProcess', '_CxxThrowException', '_invalid_parameter_noinfo_noreturn',
                    'RaiseException', 'TerminateProcess'}


class Func:
    __slots__ = ('start', 'end', 'how', 'runs', 'name', 'mangled', 'q', 'aliases', 'glob')

    def __init__(self, start, end, how):
        self.start, self.end, self.how, self.runs = start, end, how, []
        self.name = self.mangled = self.q = None
        self.aliases, self.glob = [], False

    @property
    def size(self):
        return self.end - self.start


class PEImage:
    kind = 'pe'

    def __init__(self, path):
        self.path = path
        pe = pefile.PE(path)
        self.pe = pe
        self.base = pe.OPTIONAL_HEADER.ImageBase
        self.size_img = pe.OPTIONAL_HEADER.SizeOfImage
        self.secs = []
        for s in pe.sections:
            nm = s.Name.rstrip(b'\0').decode()
            va = self.base + s.VirtualAddress
            data = s.get_data()
            vsz = max(s.Misc_VirtualSize, 0)
            if len(data) < vsz:
                data = data + b'\0' * (vsz - len(data))
            self.secs.append(dict(name=nm, addr=va, size=vsz, data=data[:vsz] if vsz else data,
                                  ch=s.Characteristics))
        self.text = [s for s in self.secs if s['name'] == '.text'][0]
        self.tlo, self.thi = self.text['addr'], self.text['addr'] + self.text['size']
        # relocs
        rel = []
        if hasattr(pe, 'DIRECTORY_ENTRY_BASERELOC'):
            for blk in pe.DIRECTORY_ENTRY_BASERELOC:
                for e in blk.entries:
                    if e.type == 3:
                        rel.append(self.base + e.rva)
        self.relocs = sorted(rel)
        self.relset = set(rel)
        # imports
        self.iat = {}
        if hasattr(pe, 'DIRECTORY_ENTRY_IMPORT'):
            for d in pe.DIRECTORY_ENTRY_IMPORT:
                dll = d.dll.decode().lower()
                for imp in d.imports:
                    nm = imp.name.decode() if imp.name else f'{dll}#{imp.ordinal}'
                    self.iat[imp.address] = (dll, nm)
        self.imp_key = {a: msvc_qualname(n) for a, (d, n) in self.iat.items()}
        # exports
        self.exports = {}
        if hasattr(pe, 'DIRECTORY_ENTRY_EXPORT'):
            for e in pe.DIRECTORY_ENTRY_EXPORT.symbols:
                if e.name:
                    self.exports.setdefault(self.base + e.address, []).append(e.name.decode())
        self.secs_by_addr = sorted(self.secs, key=lambda s: s['addr'])
        self._ss = [s['addr'] for s in self.secs_by_addr]
        self._parse_rtti()

    # ---- raw access ----
    def sec_at(self, a):
        i = bisect.bisect_right(self._ss, a) - 1
        if i >= 0 and a < self.secs_by_addr[i]['addr'] + self.secs_by_addr[i]['size']:
            return self.secs_by_addr[i]
        return None

    def read(self, a, n):
        s = self.sec_at(a)
        if not s:
            return None
        o = a - s['addr']
        return s['data'][o:o + n]

    def u32(self, a):
        d = self.read(a, 4)
        return struct.unpack('<I', d)[0] if d and len(d) == 4 else None

    def in_image(self, a):
        return self.base <= a < self.base + self.size_img

    def has_reloc(self, a, n):
        i = bisect.bisect_left(self.relocs, a)
        return i < len(self.relocs) and self.relocs[i] < a + n

    def relocs_in(self, a, b):
        i = bisect.bisect_left(self.relocs, a)
        j = bisect.bisect_left(self.relocs, b)
        return self.relocs[i:j]

    def in_text(self, a):
        return self.tlo <= a < self.thi

    # ---- RTTI ----
    def _td_name(self, td):
        d = self.read(td + 8, 512)
        if not d:
            return None
        s = read_cstr(d, 0)
        if not s or not s.startswith(b'.?A'):
            return None
        return s.decode('latin-1')

    def _parse_rtti(self):
        self.cols = {}
        rdata = [s for s in self.secs if s['name'] == '.rdata']
        self.vtables = []
        if not rdata:
            return
        rd = rdata[0]
        lo, hi = rd['addr'], rd['addr'] + rd['size']
        for L in self.relocs_in(lo, hi):
            t = self.u32(L)
            if t is None or not (lo <= t < hi) or t in self.cols:
                continue
            d = self.read(t, 20)
            if not d or len(d) < 20:
                continue
            sig, off, cdoff, ptd, pchd = struct.unpack('<5I', d)
            if sig != 0 or not self.has_reloc(t + 12, 4):
                continue
            name = self._td_name(ptd)
            if not name:
                continue
            self.cols[t] = dict(offset=off, cdoff=cdoff, td=ptd, chd=pchd, name=name)
        col_ptr_locs = set()
        for L in self.relocs_in(lo, hi):
            t = self.u32(L)
            if t in self.cols:
                col_ptr_locs.add(L)
        for L in sorted(col_ptr_locs):
            col = self.cols[self.u32(L)]
            slots = []
            q = L + 4
            while q in self.relset and q not in col_ptr_locs:
                v = self.u32(q)
                if not self.in_text(v):
                    break
                slots.append(v)
                q += 4
            if not slots:
                continue
            self.vtables.append(dict(addr=L + 4, col=self.u32(L), cls_raw=col['name'], cls=msvc_type_name(col['name']),
                                     offset=col['offset'], slots=slots, bases=self._bases(col['chd'])))
        self.vt_by_addr = {v['addr']: v for v in self.vtables}

    def _bases(self, chd):
        d = self.read(chd, 16)
        if not d:
            return []
        sig, attr, nb, pbca = struct.unpack('<4I', d)
        out = []
        for i in range(min(nb, 64)):
            b = self.u32(pbca + 4 * i)
            if b is None:
                break
            bd = self.read(b, 24)
            if not bd or len(bd) < 24:
                break
            ptd, ncont, mdisp, pdisp, vdisp, battr = struct.unpack('<IIiiiI', bd)
            nm = self._td_name(ptd)
            out.append(dict(name=msvc_type_name(nm) if nm else None, ncont=ncont, mdisp=mdisp, pdisp=pdisp))
        return out

    # ---- function discovery ----
    def discover(self):
        tlo, thi = self.tlo, self.thi
        tdata = self.text['data']
        n = thi - tlo
        cmap = bytearray(n)  # 0 unknown, 1 insn start, 2 insn tail, 3 data (jump table)
        starts = {}  # addr -> how
        work = []

        def add_start(a, how):
            if tlo <= a < thi and a not in starts:
                starts[a] = how
                work.append(a)

        ep = self.base + self.pe.OPTIONAL_HEADER.AddressOfEntryPoint
        add_start(ep, 'entry')
        for a in self.exports:
            add_start(a, 'export')
        for v in self.vtables:
            for s in v['slots']:
                add_start(s, 'vtable')
        text_reloc_locs = []
        for L in self.relocs:
            t = self.u32(L)
            if t is None or not (tlo <= t < thi):
                continue
            if tlo <= L < thi:
                text_reloc_locs.append(L)
            else:
                add_start(t, 'dataref')

        def descend():
            while work:
                a = work.pop()
                stack = [a]
                while stack:
                    pc = stack.pop()
                    while tlo <= pc < thi and cmap[pc - tlo] == 0:
                        if tdata[pc - tlo] == 0xcc:
                            break
                        ins = next(MDL.disasm_lite(tdata[pc - tlo:pc - tlo + 16], pc, 1), None)
                        if ins is None:
                            break
                        addr, size, mn, ops = ins
                        if any(cmap[pc - tlo + k] for k in range(1, size) if pc - tlo + k < n):
                            break
                        cmap[pc - tlo] = 1
                        for k in range(1, size):
                            if pc - tlo + k < n:
                                cmap[pc - tlo + k] = 2
                        nxt = pc + size
                        if mn == 'call':
                            m = _HEX.match(ops)
                            if m:
                                add_start(int(m.group(1), 16), 'call')
                            else:
                                m = _IATCALL.match(ops)
                                if m and self.imp_key.get(int(m.group(1), 16)) in NORETURN_IMPORTS:
                                    break
                            pc = nxt
                            continue
                        if mn in COND:
                            m = _HEX.match(ops)
                            if m:
                                stack.append(int(m.group(1), 16))
                            pc = nxt
                            continue
                        if mn == 'jmp':
                            m = _HEX.match(ops)
                            if m:
                                stack.append(int(m.group(1), 16))
                            else:
                                m = _JT.search(ops)
                                if m:
                                    tb = int(m.group(2), 16)
                                    q = tb
                                    while tlo <= q < thi and q in self.relset:
                                        tv = self.u32(q)
                                        if not (tlo <= tv < thi):
                                            break
                                        for k in range(4):
                                            cmap[q - tlo + k] = 3
                                        stack.append(tv)
                                        q += 4
                            break
                        if mn in ('ret', 'retf', 'int3', 'hlt', 'ud2'):
                            break
                        pc = nxt

        descend()
        # operand references from code into code are callbacks/function pointers
        for L in text_reloc_locs:
            if cmap[L - tlo] in (1, 2):
                add_start(self.u32(L), 'coderef')
        descend()
        # unreached gaps after padding -> extra functions
        for rnd in range(4):
            added = 0
            i = 0
            while i < n:
                if cmap[i] == 0 and tdata[i] not in (0xcc,):
                    j = i
                    while j < n and cmap[j] == 0 and tdata[j] != 0xcc:
                        j += 1
                    gap = tdata[i:j]
                    if j - i >= 2 and gap.strip(b'\x00\x90') and (i == 0 or tdata[i - 1] in (0xcc, 0xc3) or cmap[i - 1] == 3
                                                                    or (tlo + i) % 16 == 0):
                        if cmap[i - 1] == 3 if i else False:
                            pass  # byte-index table after a jump table: leave as data
                        else:
                            add_start(tlo + i, 'gap'); added += 1
                    i = j
                else:
                    i += 1
            descend()
            if not added:
                break
        self.cmap = cmap
        self._starts = starts
        self._add_start, self._descend = add_start, descend
        return self._build()

    def add_starts(self, addrs, how):
        for a in addrs:
            self._add_start(a, how)
        self._descend()
        return self._build()

    def _build(self):
        tlo, thi, cmap, tdata, starts = self.tlo, self.thi, self.cmap, self.text['data'], self._starts
        st = sorted(starts)
        funcs = {}
        for k, a in enumerate(st):
            lim = st[k + 1] if k + 1 < len(st) else thi
            # extent: last decoded byte before lim
            e = a
            p = a
            while p < lim:
                c = cmap[p - tlo]
                if c in (1, 2, 3):
                    e = p + 1
                elif c == 0 and tdata[p - tlo] != 0xcc:
                    pass
                p += 1
            f = Func(a, max(e, a + 1), starts[a])
            if a in getattr(self, 'funcs', {}) and self.funcs[a].name:
                f.name = self.funcs[a].name
            funcs[a] = f
        self.funcs = funcs
        self.fstarts = st
        return funcs

    def iter_insns(self, func):
        from feats import MD
        tlo = self.tlo
        cmap, tdata = self.cmap, self.text['data']
        p = func.start
        while p < func.end:
            if cmap[p - tlo] != 1:
                p += 1
                continue
            q = p
            while q < func.end and cmap[q - tlo] in (1, 2):
                q += 1
            yield from MD.disasm(tdata[p - tlo:q - tlo], p)
            p = q

    def code_bytes(self, func):
        tlo = self.tlo
        return sum(1 for p in range(func.start, func.end) if self.cmap[p - tlo] in (1, 2))

    def ptr_runs(self, minlen=3):
        vt = set()
        for v in self.vtables:
            for i in range(-1, len(v['slots'])):
                vt.add(v['addr'] + 4 * i)
        runs = []
        for s in self.secs:
            if s['name'] not in ('.rdata', '.data'):
                continue
            lo, hi = s['addr'], s['addr'] + s['size']
            cur = []
            prev = None
            for L in self.relocs_in(lo, hi):
                t = self.u32(L)
                ok = L not in vt and t in self.funcs
                if ok and prev is not None and L == prev + 4:
                    cur.append(t)
                else:
                    if len(cur) >= minlen:
                        runs.append(cur)
                    cur = [t] if ok else []
                prev = L if ok else None
            if len(cur) >= minlen:
                runs.append(cur)
        # tables filled at run time by dynamic initializers: mov dword ptr [abs32], offset func
        import re as _re
        td = self.text['data']
        stores = {}
        for mo in _re.finditer(rb'\xc7\x05', td):
            a = self.tlo + mo.start()
            if self.cmap[mo.start()] == 1 and (a + 2) in self.relset and (a + 6) in self.relset:
                dst, val = struct.unpack_from('<II', td, mo.start() + 2)
                if val in self.funcs and not self.in_text(dst):
                    stores[dst] = val
        cur, prev = [], None
        for dst in sorted(stores):
            if prev is not None and dst == prev + 4:
                cur.append(stores[dst])
            else:
                if len(cur) >= minlen:
                    runs.append(cur)
                cur = [stores[dst]]
            prev = dst
        if len(cur) >= minlen:
            runs.append(cur)
        return runs

    # ---- classification ----
    def prepare(self):
        self._vt = {v['addr']: (v['cls'], v['offset']) for v in self.vtables}
        self.thunk_imp = {}
        for a, f in self.funcs.items():
            d = self.read(a, 6)
            if d and d[:2] == b'\xff\x25':
                slot = struct.unpack('<I', d[2:6])[0]
                if slot in self.imp_key:
                    self.thunk_imp[a] = self.imp_key[slot]

    def classify(self, a, size, how):
        if how == 'call':
            if a in self.thunk_imp:
                return ('imp', self.thunk_imp[a])
            if a in self.funcs:
                return ('func', a)
            return None
        if a in self.imp_key:
            return ('imp', self.imp_key[a])
        if how == 'callmem':
            return None
        if a in self.funcs:
            return ('func', a)
        if a in self._vt:
            return ('vt', self._vt[a])
        s = self.sec_at(a)
        if s is None:
            return None
        if s['name'] == '.rdata':
            if how in ('imm', 'lea'):
                st = self._string_at(a)
                if st is not None:
                    return ('str', st)
                return ('d', ('rodata', a))
            if how == 'mem' and size in (4, 8, 16):
                return ('k', self.read(a, size).hex())
            return ('d', ('rodata', a))
        if s['name'] in ('.data', '.tls'):
            return ('d', a)
        return None

    def _string_at(self, a):
        d = self.read(a, 2048)
        if not d:
            return None
        e = d.find(b'\0')
        if e >= 1:
            b = d[:e]
            if all(32 <= c < 127 or c in (9, 10, 13) or c >= 0x80 for c in b):
                if sum(1 for c in b if c >= 0x80) * 4 <= len(b):
                    return b.decode('latin-1')
        if e == 1 and d[1:2] == b'\0':
            pass
        # UTF-16LE
        if len(d) >= 4 and d[1] == 0 and 32 <= d[0] < 127:
            out = []
            for k in range(0, len(d) - 1, 2):
                ch = d[k] | (d[k + 1] << 8)
                if ch == 0:
                    break
                if not (32 <= ch < 127 or ch in (9, 10, 13)):
                    return None
                out.append(chr(ch))
            if len(out) >= 2:
                return 'L:' + ''.join(out)
        return None


def msvc_type_name(td):
    """'.?AVCFoo@NS@@' -> 'NS::CFoo'; template args dropped ('.?AV?$CUtlVector@H...' -> 'CUtlVector')."""
    s = td[4:] if td.startswith('.?A') else td
    if s.startswith('?$'):
        j = s.find('@', 2)
        head = s[2:j]
        # namespaces after template args are hard to recover; keep head only
        return head + '<>'
    if s.endswith('@@'):
        s = s[:-2]
    parts = [p for p in s.split('@') if p]
    parts.reverse()
    return '::'.join(parts)
