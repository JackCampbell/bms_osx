"""Load an i386 ELF shared object into unicorn and run its static initializers.

GCC builds SendTables, RecvTables, ConVars, ServerClass/ClientClass lists and
entity factories at static-init time, and fills datamap_t::dataDesc there too.
Running the .init_array entries in order reproduces the state the engine sees
after dlopen, which is then read back by extract.py.

Imports are backed by small Python stubs (libc string functions, a bump
allocator behind g_pMemAlloc, cxa guards, interlocked ops). Unknown imports
return 0. An initializer that faults is abandoned and the next one runs.
"""
import struct
import collections

from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
from unicorn import Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EDX, UC_X86_REG_ESP, UC_X86_REG_EBP,
                               UC_X86_REG_EIP, UC_X86_REG_GDTR, UC_X86_REG_CS, UC_X86_REG_DS,
                               UC_X86_REG_ES, UC_X86_REG_SS, UC_X86_REG_GS, UC_X86_REG_FS,
                               UC_X86_REG_CR0, UC_X86_REG_CR4)

BASE = 0x10000000
STUB = 0x0E000000
STUB_SIZE = 0x40000
IDATA = 0x0E100000
IDATA_SIZE = 0x100000
STACK = 0x0C000000
STACK_SIZE = 0x400000
GDT = 0x0BFF0000
TLS = 0x0BFE0000
HEAP = 0x20000000
HEAP_SIZE = 0x10000000
PAGE = 0x1000

FLOAT_RET = {
    'Plat_FloatTime', 'RandomFloat', 'RandomFloatExp', 'strtod', 'strtof', 'atof', '__strtod_internal',
    'sinf', 'cosf', 'tanf', 'atanf', 'cbrtf', 'pow', 'frexp', 'modf', '__pow_finite', '__powf_finite',
    '__acosf_finite', '__asinf_finite', '__atan2f_finite', '__expf_finite', '__log2f_finite',
    '__logf_finite', '_ZN20CUniformRandomStream11RandomFloatEff', '_ZN21CGaussianRandomStream11RandomFloatEff',
}


def page_down(x):
    return x & ~(PAGE - 1)


def page_up(x):
    return (x + PAGE - 1) & ~(PAGE - 1)


def _desc(base, limit, code, dpl):
    lim = limit >> 12
    access = 0x80 | (dpl << 5) | 0x10 | (0x0a if code else 0x02)
    return struct.pack('<Q', (lim & 0xffff) | ((base & 0xffffff) << 16) | (access << 40)
                       | (((lim >> 16) & 0xf) << 48) | (0xc << 52) | ((base >> 24) << 56))


class EmuAbort(Exception):
    pass


class Module:
    def __init__(self, path):
        self.path = path
        self.raw = open(path, 'rb').read()
        self.elf = ELFFile(open(path, 'rb'))
        self.uc = Uc(UC_ARCH_X86, UC_MODE_32)
        self.sections = {s.name: (BASE + s['sh_addr'], s['sh_size']) for s in self.elf.iter_sections()
                         if s['sh_addr']}
        self._map_image()
        self._load_symbols()
        self.imports = {}       # name -> address (stub code or data block)
        self.stub_names = {}    # stub address -> name
        self.stub_calls = collections.Counter()
        self.unknown_calls = collections.Counter()
        self._next_stub = STUB
        self._next_idata = IDATA
        self._heap = HEAP
        self.alloc_sizes = {}
        self._setup_runtime()
        self._relocate()
        self.uc.hook_add(UC_HOOK_CODE, self._on_stub, begin=STUB, end=STUB + STUB_SIZE - 1)
        self.init_log = []
        self.current_init = -1

    # ---------------------------------------------------------------- loading
    def _map_image(self):
        segs = [s for s in self.elf.iter_segments() if s['p_type'] == 'PT_LOAD']
        lo = page_down(min(s['p_vaddr'] for s in segs))
        hi = page_up(max(s['p_vaddr'] + s['p_memsz'] for s in segs))
        self.image_lo, self.image_hi = BASE + lo, BASE + hi
        self.uc.mem_map(self.image_lo, hi - lo)
        for s in segs:
            data = self.raw[s['p_offset']:s['p_offset'] + s['p_filesz']]
            self.uc.mem_write(BASE + s['p_vaddr'], data)
        self.segs = [(BASE + s['p_vaddr'], s['p_memsz'], s['p_flags']) for s in segs]

    def _load_symbols(self):
        self.dynsym = list(self.elf.get_section_by_name('.dynsym').iter_symbols())
        self.sym_by_name = {}
        self.sym_at = collections.defaultdict(list)
        tabs = [self.elf.get_section_by_name('.dynsym'), self.elf.get_section_by_name('.symtab')]
        for tab in tabs:
            if tab is None:
                continue
            for sym in tab.iter_symbols():
                if sym['st_shndx'] == 'SHN_UNDEF' or not sym.name or sym['st_value'] == 0:
                    continue
                if sym['st_info']['type'] not in ('STT_FUNC', 'STT_OBJECT'):
                    continue
                a = BASE + sym['st_value']
                self.sym_by_name.setdefault(sym.name, (a, sym['st_size'], sym['st_info']['type']))
                if sym.name not in self.sym_at[a]:
                    self.sym_at[a].append(sym.name)
        self.has_symtab = tabs[1] is not None and tabs[1].num_symbols() > 1000

    def _new_stub(self, name, code=b'\xc3'):
        a = self._next_stub
        self._next_stub += 16
        self.uc.mem_write(a, code)
        self.stub_names[a] = name
        return a

    def _new_idata(self, size=0x400):
        a = self._next_idata
        self._next_idata += (size + 15) & ~15
        return a

    def _setup_runtime(self):
        u = self.uc
        u.mem_map(STUB, STUB_SIZE)
        u.mem_map(IDATA, IDATA_SIZE)
        u.mem_map(STACK, STACK_SIZE)
        u.mem_map(HEAP, HEAP_SIZE)
        u.mem_map(TLS, 0x10000)
        u.mem_map(GDT, 0x1000)
        gdt = bytearray(0x100)
        gdt[14 * 8:15 * 8] = _desc(0, 0xfffff000, True, 3)
        gdt[15 * 8:16 * 8] = _desc(0, 0xfffff000, False, 3)
        gdt[16 * 8:17 * 8] = _desc(TLS, 0xfffff000, False, 3)
        gdt[17 * 8:18 * 8] = _desc(0, 0xfffff000, False, 0)
        u.mem_write(GDT, bytes(gdt))
        u.reg_write(UC_X86_REG_GDTR, (0, GDT, len(gdt) - 1, 0))
        u.reg_write(UC_X86_REG_SS, 17 << 3)
        u.reg_write(UC_X86_REG_CS, (14 << 3) | 3)
        u.reg_write(UC_X86_REG_DS, (15 << 3) | 3)
        u.reg_write(UC_X86_REG_ES, (15 << 3) | 3)
        u.reg_write(UC_X86_REG_FS, (15 << 3) | 3)
        u.reg_write(UC_X86_REG_GS, (16 << 3) | 3)
        u.mem_write(TLS, struct.pack('<I', TLS) + b'\0' * 16 + struct.pack('<I', 0x5a5a5a00))
        u.reg_write(UC_X86_REG_CR0, (u.reg_read(UC_X86_REG_CR0) & ~4) | 2)
        u.reg_write(UC_X86_REG_CR4, u.reg_read(UC_X86_REG_CR4) | 0x600)
        self.halt = self._new_stub('<halt>', b'\xf4')
        self.ret0 = self._new_stub('<ret0>')
        # generic object: every virtual returns 0
        self.null_vt = self._new_idata(0x400)
        for i in range(256):
            self.w32(self.null_vt + 4 * i, self.ret0)
        self.null_obj = self._new_idata(0x400)
        self.w32(self.null_obj, self.null_vt)
        # IMemAlloc
        vt = self._new_idata(0x400)
        for i in range(64):
            self.w32(vt + 4 * i, self._new_stub('<memalloc:%d>' % i))
        self.memalloc_obj = self._new_idata(0x40)
        self.w32(self.memalloc_obj, vt)
        # IKeyValuesSystem: slot 1 AllocKeyValuesMemory, slot 2 FreeKeyValuesMemory
        vt = self._new_idata(0x400)
        for i in range(256):
            self.w32(vt + 4 * i, self.ret0)
        self.w32(vt + 4, self._new_stub('<memalloc:0>'))
        self.kvs_obj = self._new_idata(0x40)
        self.w32(self.kvs_obj, vt)
        # Shader initializers select their math functions before registering ConVars.
        # Supply the i386 CPUInformation header with baseline x86 features.
        self.cpu_info = self._new_idata(36)
        u.mem_write(self.cpu_info, struct.pack('<IBBBB', 36, 0x5f, 1, 1, 0))
        self.errno = self._new_idata(16)
        self.ctype_b = self._build_ctype()

    def _build_ctype(self):
        def bit(b):
            return ((1 << b) << 8) if b < 8 else ((1 << b) >> 8)
        tab = []
        for c in range(-128, 256):
            ch = c & 0xff if c >= 0 else -1
            v = 0
            if 0 <= ch < 128:
                s = chr(ch)
                if s.isupper(): v |= bit(0)
                if s.islower(): v |= bit(1)
                if s.isalpha(): v |= bit(2)
                if s.isdigit(): v |= bit(3)
                if s in '0123456789abcdefABCDEF': v |= bit(4)
                if s in ' \t\n\v\f\r': v |= bit(5)
                if 32 <= ch < 127: v |= bit(6)
                if 32 < ch < 127: v |= bit(7)
                if s in ' \t': v |= bit(8)
                if ch < 32 or ch == 127: v |= bit(9)
                if 32 < ch < 127 and not s.isalnum(): v |= bit(10)
                if s.isalnum(): v |= bit(11)
            tab.append(v)
        b = self._new_idata(len(tab) * 2)
        self.uc.mem_write(b, struct.pack('<%dH' % len(tab), *tab))
        self.ctype_b_ptr = self._new_idata(4)
        self.w32(self.ctype_b_ptr, b + 128 * 2)
        lo = [(c + 32 if 65 <= c <= 90 else c) for c in range(-128, 256)]
        up = [(c - 32 if 97 <= c <= 122 else c) for c in range(-128, 256)]
        bl = self._new_idata(len(lo) * 4)
        bu = self._new_idata(len(up) * 4)
        self.uc.mem_write(bl, struct.pack('<%di' % len(lo), *lo))
        self.uc.mem_write(bu, struct.pack('<%di' % len(up), *up))
        self.ctype_lo_ptr = self._new_idata(4)
        self.ctype_up_ptr = self._new_idata(4)
        self.w32(self.ctype_lo_ptr, bl + 128 * 4)
        self.w32(self.ctype_up_ptr, bu + 128 * 4)

    def _import(self, sym, is_func):
        name = sym.name
        if name in self.imports:
            return self.imports[name]
        if is_func:
            code = b'\xd9\xee\xc3' if name in FLOAT_RET else b'\xc3'
            a = self._new_stub(name, code)
        else:
            a = self._new_idata(0x400)
            if name == 'g_pMemAlloc':
                self.w32(a, self.memalloc_obj)
            elif name in ('g_pVCR', 'g_pThreadPool'):
                self.w32(a, self.null_obj)
            elif name in ('stdout', 'stderr', 'stdin'):
                self.w32(a, self.null_obj)
        self.imports[name] = a
        return a

    def _relocate(self):
        lo, hi = self.image_lo, self.image_hi
        img = bytearray(self.uc.mem_read(lo, hi - lo))
        get = lambda a: struct.unpack_from('<I', img, a - lo)[0]
        put = lambda a, v: struct.pack_into('<I', img, a - lo, v & 0xffffffff)
        skip = ('__gmon_start__', '_Jv_RegisterClasses', '_ITM_deregisterTMCloneTable', '_ITM_registerTMCloneTable')
        for sec in self.elf.iter_sections():
            if not isinstance(sec, RelocationSection) or sec['sh_flags'] & 2 == 0:
                continue
            for r_off, r_info in struct.iter_unpack('<II', sec.data()):
                t, off = r_info & 0xff, BASE + r_off
                if t == 8:
                    put(off, get(off) + BASE)
                    continue
                if t not in (1, 2, 6, 7):
                    continue
                sym = self.dynsym[r_info >> 8]
                if sym['st_shndx'] != 'SHN_UNDEF':
                    s = BASE + sym['st_value']
                elif not sym.name or sym.name in skip:
                    s = 0
                else:
                    s = self._import(sym, t == 7 or sym['st_info']['type'] == 'STT_FUNC')
                if t == 1:
                    put(off, s + get(off))
                elif t == 2:
                    put(off, s + get(off) - off)
                else:
                    put(off, s)
        self.uc.mem_write(lo, bytes(img))

    # ---------------------------------------------------------------- memory
    def r32(self, a):
        return struct.unpack('<I', self.uc.mem_read(a, 4))[0]

    def ri32(self, a):
        return struct.unpack('<i', self.uc.mem_read(a, 4))[0]

    def w32(self, a, v):
        self.uc.mem_write(a, struct.pack('<I', v & 0xffffffff))

    def cstr(self, a, limit=4096):
        if not a:
            return None
        out = bytearray()
        try:
            while len(out) < limit:
                chunk = self.uc.mem_read(a + len(out), 64)
                i = chunk.find(b'\0')
                if i >= 0:
                    out += chunk[:i]
                    break
                out += chunk
        except UcError:
            return None
        return out.decode('latin-1')

    def alloc(self, n):
        n = max(int(n), 1)
        a = (self._heap + 15) & ~15
        if a + n > HEAP + HEAP_SIZE:
            raise EmuAbort('heap exhausted')
        self._heap = a + n
        self.alloc_sizes[a] = n
        return a

    def heap_range(self):
        return HEAP, self._heap

    # ---------------------------------------------------------------- stubs
    def _arg(self, i):
        return self.r32(self.uc.reg_read(UC_X86_REG_ESP) + 4 + 4 * i)

    def _ret(self, v):
        self.uc.reg_write(UC_X86_REG_EAX, v & 0xffffffff)

    def _on_stub(self, uc, addr, size, _):
        name = self.stub_names.get(addr)
        if name is None:
            return
        if name == '<halt>':
            uc.emu_stop()
            return
        self.stub_calls[name] += 1
        try:
            h = getattr(self, 'h_' + name, None)
            if h is not None:
                h()
            elif name.startswith('<memalloc:'):
                self._memalloc(int(name[10:-1]))
            elif name in ('Error', '__stack_chk_fail', 'abort', '__cxa_pure_virtual', '__cxa_throw',
                          '_ExitOnFatalAssert', 'exit', '_exit', 'Plat_ExitProcess', 'qsort',
                          '__cxa_rethrow', '_ZSt9terminatev'):
                self.abort_reason = name
                uc.emu_stop()
            else:
                if name not in ('<ret0>',):
                    self.unknown_calls[name] += 1
                self._ret(0)
        except UcError as e:
            self.abort_reason = '%s: %s' % (name, e)
            uc.emu_stop()

    def _memalloc(self, slot):
        a = lambda i: self.r32(self.uc.reg_read(UC_X86_REG_ESP) + 8 + 4 * i)  # skip this
        if slot in (0, 4):
            self._ret(self.alloc(a(0)))
        elif slot in (1, 5):
            p, n = a(0), a(1)
            q = self.alloc(n)
            if p:
                old = self.alloc_sizes.get(p, 0)
                self.uc.mem_write(q, bytes(self.uc.mem_read(p, min(old, n))))
            self._ret(q)
        elif slot == 8:
            self._ret(self.alloc_sizes.get(a(0), 0))
        else:
            self._ret(0)

    def _read(self, a, n):
        return bytes(self.uc.mem_read(a, n))

    def h_malloc(self): self._ret(self.alloc(self._arg(0)))
    h__ZnwjRKSt9nothrow_t = h_malloc
    h_MemAllocScratch = h_malloc

    def h_calloc(self):
        n = self._arg(0) * self._arg(1)
        self._ret(self.alloc(n))

    def h_realloc(self):
        p, n = self._arg(0), self._arg(1)
        q = self.alloc(n)
        if p:
            self.uc.mem_write(q, self._read(p, min(self.alloc_sizes.get(p, 0), n)))
        self._ret(q)

    def h_malloc_usable_size(self): self._ret(self.alloc_sizes.get(self._arg(0), 0))

    def h_strlen(self): self._ret(len(self.cstr(self._arg(0), 1 << 20) or ''))

    def _cmp(self, a, b, n=None, fold=False):
        s, t = self.cstr(a, 1 << 20) or '', self.cstr(b, 1 << 20) or ''
        if n is not None:
            s, t = s[:n], t[:n]
        if fold:
            s, t = s.lower(), t.lower()
        return (s > t) - (s < t)

    def h_strcmp(self): self._ret(self._cmp(self._arg(0), self._arg(1)))
    def h_strcasecmp(self): self._ret(self._cmp(self._arg(0), self._arg(1), fold=True))
    def h_strncmp(self): self._ret(self._cmp(self._arg(0), self._arg(1), self._arg(2)))
    def h_strncasecmp(self): self._ret(self._cmp(self._arg(0), self._arg(1), self._arg(2), True))

    def h_memcmp(self):
        a, b = self._read(self._arg(0), self._arg(2)), self._read(self._arg(1), self._arg(2))
        self._ret((a > b) - (a < b))

    def h_memcpy(self):
        d, s, n = self._arg(0), self._arg(1), self._arg(2)
        if n:
            self.uc.mem_write(d, self._read(s, n))
        self._ret(d)
    h_memmove = h_memcpy
    h___memcpy_chk = h_memcpy
    h___memmove_chk = h_memcpy

    def h_memset(self):
        d, c, n = self._arg(0), self._arg(1), self._arg(2)
        if n:
            self.uc.mem_write(d, bytes([c & 0xff]) * n)
        self._ret(d)
    h___memset_chk = h_memset

    def h_strcpy(self):
        d, s = self._arg(0), self.cstr(self._arg(1), 1 << 20)
        self.uc.mem_write(d, s.encode('latin-1') + b'\0')
        self._ret(d)
    h___strcpy_chk = h_strcpy

    def h_stpcpy(self):
        d, s = self._arg(0), self.cstr(self._arg(1), 1 << 20)
        self.uc.mem_write(d, s.encode('latin-1') + b'\0')
        self._ret(d + len(s))
    h___stpcpy_chk = h_stpcpy

    def h_strncpy(self):
        d, s, n = self._arg(0), self.cstr(self._arg(1), 1 << 20).encode('latin-1'), self._arg(2)
        self.uc.mem_write(d, (s + b'\0' * n)[:n])
        self._ret(d)

    def h_strcat(self):
        d = self._arg(0)
        cur = self.cstr(d, 1 << 20)
        self.uc.mem_write(d + len(cur), self.cstr(self._arg(1), 1 << 20).encode('latin-1') + b'\0')
        self._ret(d)
    h___strcat_chk = h_strcat

    def h_strncat(self):
        d, n = self._arg(0), self._arg(2)
        cur = self.cstr(d, 1 << 20)
        self.uc.mem_write(d + len(cur), self.cstr(self._arg(1), 1 << 20)[:n].encode('latin-1') + b'\0')
        self._ret(d)

    def h_strdup(self):
        s = self.cstr(self._arg(0), 1 << 20).encode('latin-1') + b'\0'
        a = self.alloc(len(s))
        self.uc.mem_write(a, s)
        self._ret(a)

    def _find(self, a, sub, rev=False):
        s = self.cstr(a, 1 << 20)
        i = s.rfind(sub) if rev else s.find(sub)
        self._ret(0 if i < 0 else a + i)

    def h_strchr(self):
        c = self._arg(1) & 0xff
        if c == 0:
            a = self._arg(0)
            self._ret(a + len(self.cstr(a, 1 << 20)))
        else:
            self._find(self._arg(0), chr(c))

    def h_strrchr(self): self._find(self._arg(0), chr(self._arg(1) & 0xff), True)
    def h_strstr(self): self._find(self._arg(0), self.cstr(self._arg(1)))

    def h_tolower(self):
        c = self.ri32(self.uc.reg_read(UC_X86_REG_ESP) + 4)
        self._ret(c + 32 if 65 <= c <= 90 else c)

    def h_toupper(self):
        c = self.ri32(self.uc.reg_read(UC_X86_REG_ESP) + 4)
        self._ret(c - 32 if 97 <= c <= 122 else c)

    def h_isspace(self): self._ret(int(chr(self._arg(0) & 0x7f) in ' \t\n\v\f\r'))
    def h_isalnum(self): self._ret(int(chr(self._arg(0) & 0x7f).isalnum()))

    def h_strtol(self):
        s = self.cstr(self._arg(0)) or ''
        t = s.strip()
        try:
            v = int(t.split()[0], self._arg(2) or 0) if t else 0
        except ValueError:
            v = 0
        if self._arg(1):
            self.w32(self._arg(1), self._arg(0) + len(s))
        self._ret(v)
    h_strtoul = h_strtol

    def h___ctype_b_loc(self): self._ret(self.ctype_b_ptr)
    def h___ctype_tolower_loc(self): self._ret(self.ctype_lo_ptr)
    def h___ctype_toupper_loc(self): self._ret(self.ctype_up_ptr)
    def h___errno_location(self): self._ret(self.errno)
    def h_GetCPUInformation(self): self._ret(self.cpu_info)
    def h_CommandLine_Tier0(self): self._ret(self.null_obj)
    def h_KeyValuesSystem(self): self._ret(self.kvs_obj)
    def h_ThreadGetCurrentId(self): self._ret(1)

    def h___cxa_guard_acquire(self):
        g = self._arg(0)
        self._ret(0 if self.uc.mem_read(g, 1)[0] else 1)

    def h___cxa_guard_release(self):
        self.uc.mem_write(self._arg(0), b'\x01')

    def h_ThreadInterlockedIncrement(self):
        p = self._arg(0)
        v = (self.r32(p) + 1) & 0xffffffff
        self.w32(p, v)
        self._ret(v)

    def h_ThreadInterlockedDecrement(self):
        p = self._arg(0)
        v = (self.r32(p) - 1) & 0xffffffff
        self.w32(p, v)
        self._ret(v)

    def h_ThreadInterlockedExchange(self):
        p = self._arg(0)
        old = self.r32(p)
        self.w32(p, self._arg(1))
        self._ret(old)
    h_ThreadInterlockedExchangePointer = h_ThreadInterlockedExchange

    def h_ThreadInterlockedExchangeAdd(self):
        p = self._arg(0)
        old = self.r32(p)
        self.w32(p, old + self._arg(1))
        self._ret(old)

    def h_ThreadInterlockedCompareExchangePointer(self):
        p, v, c = self._arg(0), self._arg(1), self._arg(2)
        old = self.r32(p)
        if old == c:
            self.w32(p, v)
        self._ret(old)

    def h_ThreadInterlockedAssignIf(self):
        p, v, c = self._arg(0), self._arg(1), self._arg(2)
        if self.r32(p) == c:
            self.w32(p, v)
            self._ret(1)
        else:
            self._ret(0)

    def h_ThreadInterlockedAssignIf64(self):
        p = self._arg(0)
        v = self._arg(1) | (self._arg(2) << 32)
        c = self._arg(3) | (self._arg(4) << 32)
        cur = struct.unpack('<Q', self._read(p, 8))[0]
        if cur == c:
            self.uc.mem_write(p, struct.pack('<Q', v))
            self._ret(1)
        else:
            self._ret(0)

    def h_sincosf(self):
        for i in (1, 2):
            if self._arg(i):
                self.w32(self._arg(i), 0)

    def _format(self, fmt, ap):
        out, i = [], 0
        while i < len(fmt):
            c = fmt[i]
            if c != '%':
                out.append(c)
                i += 1
                continue
            j = i + 1
            while j < len(fmt) and fmt[j] in '-+ #0123456789.*hlLqjzt':
                j += 1
            if j >= len(fmt):
                break
            spec, conv = fmt[i + 1:j].replace('h', '').replace('l', '').replace('z', '').replace('j', ''), fmt[j]
            i = j + 1
            if conv == '%':
                out.append('%')
                continue
            if '*' in spec:
                spec = spec.replace('*', str(struct.unpack('<i', self._read(ap, 4))[0]), 1)
                ap += 4
            if conv in 'fgeGE':
                v = struct.unpack('<d', self._read(ap, 8))[0]
                ap += 8
                out.append(('%' + spec + conv) % v)
                continue
            v = self.r32(ap)
            ap += 4
            if conv == 's':
                out.append(('%' + spec + 's') % (self.cstr(v) or '(null)'))
            elif conv in 'di':
                out.append(('%' + spec + 'd') % struct.unpack('<i', struct.pack('<I', v))[0])
            elif conv in 'uxXo':
                out.append(('%' + spec + conv) % v)
            elif conv == 'c':
                out.append(chr(v & 0xff))
            elif conv == 'p':
                out.append('0x%x' % v)
        return ''.join(out)

    def _snprintf(self, buf, n, fmt, ap):
        s = self._format(self.cstr(fmt) or '', ap).encode('latin-1', 'replace')
        if n:
            self.uc.mem_write(buf, s[:n - 1] + b'\0')
        self._ret(len(s))

    def h_vsnprintf(self): self._snprintf(self._arg(0), self._arg(1), self._arg(2), self._arg(3))
    def h___vsnprintf_chk(self): self._snprintf(self._arg(0), self._arg(1), self._arg(4), self._arg(5))

    def h___snprintf_chk(self):
        esp = self.uc.reg_read(UC_X86_REG_ESP)
        self._snprintf(self._arg(0), self._arg(1), self._arg(4), esp + 4 + 20)

    def h_snprintf(self):
        esp = self.uc.reg_read(UC_X86_REG_ESP)
        self._snprintf(self._arg(0), self._arg(1), self._arg(2), esp + 4 + 12)

    def h_sprintf(self):
        esp = self.uc.reg_read(UC_X86_REG_ESP)
        self._snprintf(self._arg(0), 1 << 16, self._arg(1), esp + 4 + 8)

    def h___sprintf_chk(self):
        esp = self.uc.reg_read(UC_X86_REG_ESP)
        self._snprintf(self._arg(0), 1 << 16, self._arg(3), esp + 4 + 16)

    # ---------------------------------------------------------------- running
    def init_functions(self):
        a, n = self.sections.get('.init_array', (0, 0))
        return [self.r32(a + 4 * i) for i in range(n // 4)]

    def call(self, fn, args=(), limit=50_000_000):
        """Call fn(cdecl) with 32-bit args; returns (eax, error or None)."""
        u = self.uc
        sp = STACK + STACK_SIZE - 0x1000
        sp -= 4 * len(args)
        for i, v in enumerate(args):
            self.w32(sp + 4 * i, v)
        sp -= 4
        self.w32(sp, self.halt)
        u.reg_write(UC_X86_REG_ESP, sp)
        u.reg_write(UC_X86_REG_EBP, 0)
        self.abort_reason = None
        err = None
        try:
            u.emu_start(fn, self.halt, timeout=60_000_000, count=limit)
        except UcError as e:
            err = '%s at 0x%x' % (e, u.reg_read(UC_X86_REG_EIP))
        except EmuAbort as e:
            err = str(e)
        if err is None and self.abort_reason:
            err = 'stub %s at 0x%x' % (self.abort_reason, u.reg_read(UC_X86_REG_EIP))
        if err is None and u.reg_read(UC_X86_REG_EIP) != self.halt:
            err = 'did not return (0x%x)' % u.reg_read(UC_X86_REG_EIP)
        return u.reg_read(UC_X86_REG_EAX), err

    def run_inits(self, on_init=None):
        for i, fn in enumerate(self.init_functions()):
            self.current_init = i
            _, err = self.call(fn)
            self.init_log.append(dict(index=i, fn=fn, name=self.name_at(fn), error=err))
            if on_init:
                on_init(i)
        self.current_init = -1

    # ---------------------------------------------------------------- names
    def name_at(self, a):
        names = self.sym_at.get(a)
        return names[0] if names else None

    def in_image(self, a):
        return self.image_lo <= a < self.image_hi

    def section_of(self, a):
        for n, (s, sz) in self.sections.items():
            if s <= a < s + sz:
                return n
        return None
