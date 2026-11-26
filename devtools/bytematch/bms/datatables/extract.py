#!/usr/bin/env python3
"""Extract datamaps, SendTables, RecvTables, ServerClass/ClientClass lists, entity
factories and ConVars/ConCommands from a Black Mesa i386 ELF module.

Pass 1 emulates the static initializers (elfemu) and finds every structure in
memory. Pass 2 repeats the emulation with a write hook on the found objects to
record which initializer (source file) built each one and, for every SendProp /
RecvProp slot, which builder function wrote it and with what arguments.

usage: extract.py <module.so> <out.json>
"""
import re
import sys
import json
import struct
import subprocess
import collections
import shutil

import elfemu
from elfemu import BASE
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EBP, UC_X86_REG_EIP

CXXFILT = (shutil.which('llvm-cxxfilt') or shutil.which('c++filt')
           or '/opt/homebrew/opt/llvm/bin/llvm-cxxfilt')

FIELD_TYPES = ['FIELD_VOID', 'FIELD_FLOAT', 'FIELD_STRING', 'FIELD_VECTOR', 'FIELD_QUATERNION', 'FIELD_INTEGER',
               'FIELD_BOOLEAN', 'FIELD_SHORT', 'FIELD_CHARACTER', 'FIELD_COLOR32', 'FIELD_EMBEDDED', 'FIELD_CUSTOM',
               'FIELD_CLASSPTR', 'FIELD_EHANDLE', 'FIELD_EDICT', 'FIELD_POSITION_VECTOR', 'FIELD_TIME', 'FIELD_TICK',
               'FIELD_MODELNAME', 'FIELD_SOUNDNAME', 'FIELD_INPUT', 'FIELD_FUNCTION', 'FIELD_VMATRIX',
               'FIELD_VMATRIX_WORLDSPACE', 'FIELD_MATRIX3X4_WORLDSPACE', 'FIELD_INTERVAL', 'FIELD_MODELINDEX',
               'FIELD_MATERIALINDEX', 'FIELD_VECTOR2D', 'FIELD_VECTOR4D']
FTYPEDESC = {0x1: 'FTYPEDESC_GLOBAL', 0x2: 'FTYPEDESC_SAVE', 0x4: 'FTYPEDESC_KEY', 0x8: 'FTYPEDESC_INPUT',
             0x10: 'FTYPEDESC_OUTPUT', 0x20: 'FTYPEDESC_FUNCTIONTABLE', 0x40: 'FTYPEDESC_PTR',
             0x80: 'FTYPEDESC_OVERRIDE', 0x100: 'FTYPEDESC_INSENDTABLE', 0x200: 'FTYPEDESC_PRIVATE',
             0x400: 'FTYPEDESC_NOERRORCHECK', 0x800: 'FTYPEDESC_MODELINDEX', 0x1000: 'FTYPEDESC_INDEX',
             0x2000: 'FTYPEDESC_VIEW_OTHER_PLAYER', 0x4000: 'FTYPEDESC_VIEW_OWN_TEAM',
             0x8000: 'FTYPEDESC_VIEW_NEVER'}
DPT = ['DPT_Int', 'DPT_Float', 'DPT_Vector', 'DPT_VectorXY', 'DPT_String', 'DPT_Array', 'DPT_DataTable',
       'DPT_Quaternion', 'DPT_Int64']
SPROP = {1 << 0: 'SPROP_UNSIGNED', 1 << 1: 'SPROP_COORD', 1 << 2: 'SPROP_NOSCALE', 1 << 3: 'SPROP_ROUNDDOWN',
         1 << 4: 'SPROP_ROUNDUP', 1 << 5: 'SPROP_NORMAL', 1 << 6: 'SPROP_EXCLUDE', 1 << 7: 'SPROP_XYZE',
         1 << 8: 'SPROP_INSIDEARRAY', 1 << 9: 'SPROP_PROXY_ALWAYS_YES', 1 << 10: 'SPROP_CHANGES_OFTEN',
         1 << 11: 'SPROP_IS_A_VECTOR_ELEM', 1 << 12: 'SPROP_COLLAPSIBLE', 1 << 13: 'SPROP_COORD_MP',
         1 << 14: 'SPROP_COORD_MP_LOWPRECISION', 1 << 15: 'SPROP_COORD_MP_INTEGRAL',
         1 << 16: 'SPROP_ENCODED_AGAINST_TICKCOUNT'}
FCVAR = {1 << 0: 'FCVAR_UNREGISTERED', 1 << 1: 'FCVAR_DEVELOPMENTONLY', 1 << 2: 'FCVAR_GAMEDLL',
         1 << 3: 'FCVAR_CLIENTDLL', 1 << 4: 'FCVAR_HIDDEN', 1 << 5: 'FCVAR_PROTECTED', 1 << 6: 'FCVAR_SPONLY',
         1 << 7: 'FCVAR_ARCHIVE', 1 << 8: 'FCVAR_NOTIFY', 1 << 9: 'FCVAR_USERINFO', 1 << 10: 'FCVAR_PRINTABLEONLY',
         1 << 11: 'FCVAR_UNLOGGED', 1 << 12: 'FCVAR_NEVER_AS_STRING', 1 << 13: 'FCVAR_REPLICATED',
         1 << 14: 'FCVAR_CHEAT', 1 << 16: 'FCVAR_DEMO', 1 << 17: 'FCVAR_DONTRECORD',
         1 << 20: 'FCVAR_RELOAD_MATERIALS', 1 << 21: 'FCVAR_RELOAD_TEXTURES', 1 << 22: 'FCVAR_NOT_CONNECTED',
         1 << 23: 'FCVAR_MATERIAL_SYSTEM_THREAD', 1 << 24: 'FCVAR_ARCHIVE_XBOX',
         1 << 25: 'FCVAR_ACCESSIBLE_FROM_THREADS', 1 << 28: 'FCVAR_SERVER_CAN_EXECUTE',
         1 << 29: 'FCVAR_SERVER_CANNOT_QUERY', 1 << 30: 'FCVAR_CLIENTCMD_CAN_EXECUTE'}

TD_SIZE = 56
SENDPROP_SIZE = 0x54
RECVPROP_SIZE = 60
IDENT = re.compile(r'[A-Za-z_][A-Za-z0-9_:<>\[\]\.,\* ]*|[0-9]{1,4}')


def flag_names(v, table):
    out, rest = [], v
    for bit, name in table.items():
        if v & bit:
            out.append(name)
            rest &= ~bit
    if rest:
        out.append('0x%x' % rest)
    return out


def f32(u):
    return struct.unpack('<f', struct.pack('<I', u & 0xffffffff))[0]


def s32(u):
    return u - (1 << 32) if u & 0x80000000 else u


def demangle(names):
    names = sorted(set(n for n in names if n))
    if not names:
        return {}
    out = subprocess.run([CXXFILT], input='\n'.join(names), capture_output=True, text=True).stdout.split('\n')
    return dict(zip(names, out))


class Mem:
    """Read-only snapshot of the emulated image and heap."""

    def __init__(self, m):
        self.m = m
        self.lo, self.hi = m.image_lo, m.image_hi
        self.img = bytes(m.uc.mem_read(self.lo, self.hi - self.lo))
        self.hlo, self.hhi = m.heap_range()
        self.heap = bytes(m.uc.mem_read(self.hlo, max(self.hhi - self.hlo, 4)))
        self.ilo = elfemu.IDATA
        self.idata = bytes(m.uc.mem_read(self.ilo, elfemu.IDATA_SIZE))

    def _buf(self, a):
        if self.lo <= a < self.hi:
            return self.img, a - self.lo
        if self.hlo <= a < self.hhi:
            return self.heap, a - self.hlo
        if self.ilo <= a < self.ilo + elfemu.IDATA_SIZE:
            return self.idata, a - self.ilo
        return None, 0

    def u32(self, a):
        b, o = self._buf(a)
        if b is None or o + 4 > len(b):
            return None
        return struct.unpack_from('<I', b, o)[0]

    def u16(self, a):
        b, o = self._buf(a)
        return None if b is None else struct.unpack_from('<H', b, o)[0]

    def u8(self, a):
        b, o = self._buf(a)
        return None if b is None else b[o]

    def cstr(self, a, limit=2048):
        if not a:
            return None
        b, o = self._buf(a)
        if b is None:
            return None
        e = b.find(b'\0', o, o + limit)
        if e < 0:
            return None
        try:
            s = b[o:e].decode('utf-8')
        except UnicodeDecodeError:
            s = b[o:e].decode('latin-1')
        if any(ord(c) < 32 and c not in '\t\n\r' for c in s):
            return None
        return s

    def ident(self, a):
        s = self.cstr(a, 256)
        return s if s and IDENT.fullmatch(s) else None

    def words(self, lo, hi):
        lo = (lo + 3) & ~3
        n = (hi - lo) // 4
        if n <= 0:
            return lo, ()
        b, o = self._buf(lo)
        return lo, struct.unpack_from('<%dI' % n, b, o)


class Extractor:
    def __init__(self, path):
        self.path = path
        self.m = elfemu.Module(path)
        self.hook_log = []
        self.rtti_static()
        self.install_hooks(self.m)
        self.m.run_inits()
        self.mem = Mem(self.m)
        self.names = {}

    # ------------------------------------------------------------ helpers
    def sec(self, name):
        return self.m.sections.get(name, (0, 0))

    def writable_ranges(self):
        out = []
        for n in ('.data', '.bss'):
            a, sz = self.sec(n)
            if sz:
                out.append((a, a + sz))
        return out

    def in_text(self, a):
        s, n = self.sec('.text')
        return s <= a < s + n

    def is_static(self, a):
        return any(lo <= a < hi for lo, hi in self.writable_ranges())

    def rel(self, a):
        if a is None:
            return None
        if self.m.image_lo <= a < self.m.image_hi:
            return '0x%x' % (a - BASE)
        return None

    def fname(self, a):
        """Name for a code address: symbol, import, or None."""
        if not a:
            return None
        if a in self.m.stub_names:
            return self.m.stub_names[a]
        n = self.m.name_at(a)
        return n

    def func(self, a):
        if not a:
            return None
        n = self.fname(a)
        d = dict(addr=self.rel(a) or ('import' if a in self.m.stub_names else '0x%x' % a))
        if n:
            d['sym'] = n
        return d

    # ------------------------------------------------------------ RTTI
    def rtti_static(self):
        """Typeinfo objects and vtables are static after relocation."""
        m = self.m
        mem = Mem(m)
        kinds = {}
        for n, k in (('_ZTVN10__cxxabiv117__class_type_infoE', 'class'),
                     ('_ZTVN10__cxxabiv120__si_class_type_infoE', 'si'),
                     ('_ZTVN10__cxxabiv121__vmi_class_type_infoE', 'vmi')):
            if n in m.imports:
                kinds[m.imports[n] + 8] = k
        self.typeinfo = {}
        rtti_sections = ['.data.rel.ro', '.data']
        if not self.sec('.data.rel.ro')[1]:
            rtti_sections.append('.rodata')
        for sn in rtti_sections:
            lo, sz = self.sec(sn)
            if not sz:
                continue
            base, ws = mem.words(lo, lo + sz)
            for i, w in enumerate(ws[:-4]):
                k = kinds.get(w)
                if k is None:
                    continue
                a = base + 4 * i
                name = mem.cstr(ws[i + 1]) if i + 1 < len(ws) else None
                if not name:
                    continue
                bases = []
                if k == 'si':
                    bases = [(ws[i + 2], 0)]
                elif k == 'vmi':
                    cnt = ws[i + 3]
                    if cnt > 64:
                        continue
                    bases = [(ws[i + 4 + 2 * j], s32(ws[i + 5 + 2 * j]) >> 8) for j in range(cnt)]
                self.typeinfo[a] = dict(name=name, kind=k, bases=bases)
        for n, a in m.imports.items():
            if n.startswith('_ZTI'):
                self.typeinfo[a] = dict(name=n[4:], kind='import', bases=[])
        self.vtables = {}
        for sn in rtti_sections if '.rodata' in rtti_sections else ['.data.rel.ro']:
            lo, sz = self.sec(sn)
            base, ws = mem.words(lo, lo + sz)
            for i in range(1, len(ws) - 1):
                ti = self.typeinfo.get(ws[i])
                if ti is None:
                    continue
                ott = s32(ws[i - 1])
                if not (-0x100000 < ott <= 0):
                    continue
                nxt = ws[i + 1]
                if not (self.in_text(nxt) or nxt in m.stub_names or nxt == 0):
                    continue
                self.vtables[base + 4 * (i + 1)] = (ti['name'], ott)
        dm = demangle(['_ZTS' + t['name'] for t in self.typeinfo.values()])
        self.class_name = {t['name']: dm.get('_ZTS' + t['name'], t['name']).replace('typeinfo name for ', '')
                           for t in self.typeinfo.values()}
        self.primary_vt = collections.defaultdict(list)
        for a, (n, ott) in self.vtables.items():
            if ott == 0:
                self.primary_vt[self.class_name.get(n, n)].append(a)
        self.ti_by_name = {t['name']: a for a, t in self.typeinfo.items()}

    def ancestors(self, mangled):
        out, todo = set(), [mangled]
        while todo:
            n = todo.pop()
            if n in out:
                continue
            out.add(n)
            a = self.ti_by_name.get(n)
            if a is None:
                continue
            for b, _ in self.typeinfo[a]['bases']:
                t = self.typeinfo.get(b)
                if t:
                    todo.append(t['name'])
        return out

    def class_of_object(self, obj):
        vt = self.mem.u32(obj)
        v = self.vtables.get(vt)
        return self.class_name.get(v[0], v[0]) if v else None

    def vslot(self, cls, slot):
        vts = self.primary_vt.get(cls)
        if not vts:
            return None
        return self.mem.u32(vts[0] + 4 * slot)

    # ------------------------------------------------------------ hooks
    def install_hooks(self, m, log=None, seq=None):
        log = self.hook_log if log is None else log

        def hook_at(addr, tag):
            def cb(uc, a, size, _):
                esp = uc.reg_read(UC_X86_REG_ESP)
                args = [m.r32(esp + 4 + 4 * i) for i in range(6)]
                log.append((tag, m.current_init, args, seq() if seq else None))
            m.uc.hook_add(UC_HOOK_CODE, cb, begin=addr, end=addr)
        for cls, tag in (('CEntityFactoryDictionary', 'install_factory'),):
            fn = self.vslot_static(cls, 0)
            if fn:
                hook_at(fn, tag)
        vts = self.primary_vt.get('CClassMap')
        if vts:
            for slot in range(8):
                fn = self.vslot_static('CClassMap', slot)
                if fn and self.in_text(fn):
                    hook_at(fn, 'classmap:%d' % slot)

    def vslot_static(self, cls, slot):
        vts = self.primary_vt.get(cls)
        if not vts:
            return None
        return self.m.r32(vts[0] + 4 * slot)

    # ------------------------------------------------------------ finders
    def scan(self, fn, ranges=None, heap=False):
        mem = self.mem
        rs = list(ranges or self.writable_ranges())
        if heap and mem.hhi > mem.hlo:
            rs.append((mem.hlo, mem.hhi))
        out = []
        for lo, hi in rs:
            base, ws = mem.words(lo, hi)
            for i in range(len(ws) - 8):
                r = fn(base + 4 * i, ws, i)
                if r is not None:
                    out.append(r)
        return out

    def find_convars(self):
        mem = self.mem
        ccb = {}
        for vt, (n, ott) in self.vtables.items():
            if ott == 0 and '14ConCommandBase' in self.ancestors(n):
                anc = self.ancestors(n)
                ccb[vt] = ('ConVar' if '6ConVar' in anc else 'ConCommand' if '10ConCommand' in anc else 'other',
                           self.class_name.get(n, n))

        def hit(a, ws, i):
            if ws[i] in ccb and mem.cstr(ws[i + 3], 256):
                return a
        objs = self.scan(hit, heap=True)
        objset = set(objs)
        nexts = {mem.u32(o + 4) for o in objs}
        heads = [o for o in objs if o not in nexts and mem.u32(o + 4) in objset]
        order = {}
        for h in heads:
            chain, p = [], h
            while p in objset and p not in order and len(chain) < 100000:
                chain.append(p)
                p = mem.u32(p + 4)
            for k, o in enumerate(reversed(chain)):
                order[o] = (len(order), True)
        out = []
        for o in objs:
            kind, cls = ccb[mem.u32(o)]
            flags = mem.u32(o + 20)
            d = dict(addr=self.rel(o), name=mem.cstr(mem.u32(o + 12)), kind=kind, cls=cls,
                     help=mem.cstr(mem.u32(o + 16)) or '', flags=flags, flag_names=flag_names(flags, FCVAR),
                     registered=o in order, list_index=order.get(o, (None,))[0])
            sym = self.m.name_at(o)
            if sym:
                d['var_sym'] = sym
            if kind == 'ConVar':
                parent = mem.u32(o + 0x1c)
                d['default'] = mem.cstr(mem.u32(o + 0x20))
                if parent != o:
                    d['parent'] = self.rel(parent)
                d['has_min'] = bool(mem.u8(o + 0x40))
                d['min'] = f32(mem.u32(o + 0x44))
                d['has_max'] = bool(mem.u8(o + 0x48))
                d['max'] = f32(mem.u32(o + 0x4c))
                d['has_comp_min'] = bool(mem.u8(o + 0x50))
                d['comp_min'] = f32(mem.u32(o + 0x54))
                d['has_comp_max'] = bool(mem.u8(o + 0x58))
                d['comp_max'] = f32(mem.u32(o + 0x5c))
                d['competitive_restrictions'] = bool(mem.u8(o + 0x60))
                vec, n = mem.u32(o + 0x64), mem.u32(o + 0x70)
                d['callbacks'] = [self.func(mem.u32(vec + 4 * k)) for k in range(min(n or 0, 16))] if vec else []
            elif kind == 'ConCommand':
                bits = mem.u8(o + 0x20)
                d['callback'] = self.func(mem.u32(o + 0x18))
                d['callback_kind'] = ('interface' if bits & 4 else 'CCommand' if bits & 2 else 'void')
                if bits & 1:
                    d['completion'] = self.func(mem.u32(o + 0x1c))
            out.append(d)
        out.sort(key=lambda d: (d['list_index'] is None, d['list_index'] or 0, d['addr'] or ''))
        self.convar_addrs = {int(d['addr'], 16) + BASE: d for d in out if d['addr'] is not None}
        # function-local statics are only constructed on first call; list them from symbols
        for name, (a, size, typ) in self.m.sym_by_name.items():
            if typ == 'STT_OBJECT' and size in (120, 36) and name.startswith('_ZZ') and a not in self.convar_addrs \
                    and not mem.u32(a) and self.is_static(a):
                out.append(dict(addr=self.rel(a), name=None, kind='ConVar' if size == 120 else 'ConCommand',
                                lazy_static=True, note="symbol size match only", var_sym=name, registered=False, list_index=None))
        return out

    def find_sendtables(self):
        mem = self.mem
        vt = self.primary_vt.get('SendProp', [None])[0]
        if vt is None:
            return []

        def hit(a, ws, i):
            p, n = ws[i], ws[i + 1]
            if n == 0 and self.is_static(a) and self.is_static(p) and mem.u32(p - SENDPROP_SIZE) == vt \
                    and mem.ident(ws[i + 2]) \
                    and mem.cstr(mem.u32(p - SENDPROP_SIZE + 0x30)) == 'should_never_see_this':
                return a
            if 0 < n < 5000 and mem.u32(p) == vt and mem.ident(ws[i + 2]):
                if self.is_static(a) and mem.cstr(mem.u32(p - SENDPROP_SIZE + 0x30)) != 'should_never_see_this':
                    return None
                return a
        return self.scan(hit, heap=True)

    def find_recvtables(self):
        mem = self.mem

        def hit(a, ws, i):
            p, n = ws[i], ws[i + 1]
            if n == 0 and self.is_static(a) and self.is_static(p) and ws[i + 2] == 0 and mem.ident(ws[i + 3]) \
                    and mem.cstr(mem.u32(p - RECVPROP_SIZE)) == 'should_never_see_this':
                return a
            if not (0 < n < 5000) or ws[i + 2] != 0 and not mem._buf(ws[i + 2])[0]:
                return None
            name = mem.ident(ws[i + 3])
            if not name or mem._buf(p)[0] is None:
                return None
            if self.is_static(a) and mem.cstr(mem.u32(p - RECVPROP_SIZE)) != 'should_never_see_this':
                return None
            for k in range(n):
                q = p + RECVPROP_SIZE * k
                t = mem.u32(q + 4)
                if not mem.cstr(mem.u32(q), 256) or t is None or t > 8:
                    return None
            return a
        return self.scan(hit, heap=True)

    def find_datamaps(self):
        mem = self.mem

        def hit(a, ws, i):
            d, n = ws[i], ws[i + 1]
            if not (0 < n < 5000) or not self.is_static(d):
                return None
            if not mem.ident(ws[i + 2]):
                return None
            base = ws[i + 3]
            if base and not self.is_static(base):
                return None
            for k in range(n):
                r = d + TD_SIZE * k
                t = mem.u32(r)
                if t is None or t > 64:
                    return None
                nm = mem.u32(r + 4)
                if nm and mem.cstr(nm, 512) is None:
                    return None
                if not nm and t != 0:
                    return None
            if n == 1 and mem.u32(d) == 0 and mem.u32(d + 4) == 0:
                pass
            elif not mem.u32(d + 4):
                return None
            return a
        found = self.scan(hit)
        s = set(found)
        return [a for a in found if not mem.u32(a + 12) or mem.u32(a + 12) in s]

    def find_serverclasses(self, sendtables):
        mem = self.mem
        st = set(sendtables)

        def hit(a, ws, i):
            if ws[i + 1] in st and mem.ident(ws[i]) and (ws[i + 2] == 0 or self.is_static(ws[i + 2])):
                return a
        return self.scan(hit)

    def find_clientclasses(self, recvtables):
        mem = self.mem
        rt = set(recvtables)

        def hit(a, ws, i):
            if ws[i + 3] in rt and mem.ident(ws[i + 2]) and (ws[i + 4] == 0 or self.is_static(ws[i + 4])) \
                    and (ws[i] == 0 or self.in_text(ws[i])):
                return a
        return self.scan(hit)

    # ------------------------------------------------------------ decoders
    def decode_sendprop(self, p, depth=0):
        mem = self.mem
        r = lambda o: mem.u32(p + o)
        t = r(8)
        flags = r(0x3c)
        d = dict(name=mem.cstr(r(0x30)), type=DPT[t] if t < len(DPT) else t, bits=s32(r(0xc)),
                 low=f32(r(0x10)), high=f32(r(0x14)), flags=flags, flag_names=flag_names(flags, SPROP),
                 priority=mem.u8(p + 0x38), offset=s32(r(0x4c)), elements=s32(r(0x20)), stride=s32(r(0x24)))
        if 0 < d['offset'] >> 20 < 0x100:
            d['netvar_flags'] = d['offset'] >> 20
            d['offset'] &= 0xfffff
        if t == 6:
            d['dt_proxy'] = self.func(r(0x44))
            tab = r(0x48)
            d['table'] = mem.cstr(mem.u32(tab + 8)) if tab else None
            if tab and not self.is_static(tab) and depth < 2:
                d['inline_table'] = self.decode_table(tab, depth + 1)
        else:
            d['proxy'] = self.func(r(0x40))
        if r(0x18) and depth < 2:
            d['array_prop'] = self.decode_sendprop(r(0x18), depth + 1)
        if r(0x1c):
            d['array_length_proxy'] = self.func(r(0x1c))
        if r(0x28):
            d['exclude_dt'] = mem.cstr(r(0x28))
        if r(0x2c):
            d['parent_array'] = mem.cstr(r(0x2c))
        if r(0x50):
            d['extra_data'] = self.rel(r(0x50)) or '0x%x' % r(0x50)
        return d

    def decode_recvprop(self, p, depth=0):
        mem = self.mem
        r = lambda o: mem.u32(p + o)
        t = r(4)
        flags = r(8)
        d = dict(name=mem.cstr(r(0)), type=DPT[t] if t < len(DPT) else t, flags=flags,
                 flag_names=flag_names(flags, SPROP), string_size=s32(r(12)), offset=s32(r(44)),
                 stride=s32(r(48)), elements=s32(r(52)))
        if t == 6:
            d['dt_proxy'] = self.func(r(36))
            tab = r(40)
            d['table'] = mem.cstr(mem.u32(tab + 12)) if tab else None
            if tab and not self.is_static(tab) and depth < 2:
                d['inline_table'] = self.decode_table(tab, depth + 1, recv=True)
        else:
            d['proxy'] = self.func(r(32))
        if r(24) and depth < 2:
            d['array_prop'] = self.decode_recvprop(r(24), depth + 1)
        if r(28):
            d['array_length_proxy'] = self.func(r(28))
        if r(56):
            d['parent_array'] = mem.cstr(r(56))
        if r(20):
            d['extra_data'] = self.rel(r(20)) or '0x%x' % r(20)
        if mem.u8(p + 16):
            d['inside_array'] = True
        return d

    def decode_table(self, a, depth=0, recv=False):
        mem = self.mem
        p, n = mem.u32(a), mem.u32(a + 4)
        if recv:
            name = mem.cstr(mem.u32(a + 12))
            props = [self.decode_recvprop(p + RECVPROP_SIZE * k, depth) for k in range(n)]
        else:
            name = mem.cstr(mem.u32(a + 8))
            props = [self.decode_sendprop(p + SENDPROP_SIZE * k, depth) for k in range(n)]
        d = dict(name=name, addr=self.rel(a), nprops=n, props=props)
        if depth == 0:
            sym = self.m.name_at(a)
            if sym:
                d['sym'] = sym
        return d

    def decode_pmf(self, ptr, adj, cls):
        if not ptr:
            return None
        if ptr & 1:
            d = dict(virtual=True, vtable_offset=ptr - 1)
            fn = self.vslot(cls, (ptr - 1) // 4) if cls else None
            if fn:
                d.update(self.func(fn))
        else:
            d = self.func(ptr)
        if adj:
            d['adj'] = s32(adj)
        return d

    def decode_datamap(self, a):
        mem = self.mem
        r = lambda o: mem.u32(a + o)
        desc, n, cls, base = r(0), r(4), mem.cstr(r(8)), r(12)
        fields = []
        if not (n == 1 and mem.u32(desc) == 0 and mem.u32(desc + 4) == 0):
            for k in range(n):
                f = desc + TD_SIZE * k
                q = lambda o: mem.u32(f + o)
                t, flags = q(0), s32(q(16)) >> 16 & 0xffff
                fd = dict(name=mem.cstr(q(4)), type=FIELD_TYPES[t] if t < len(FIELD_TYPES) else 'FIELD_%d' % t,
                          offset=s32(q(8)), count=q(16) & 0xffff, flags=flags,
                          flag_names=flag_names(flags, FTYPEDESC), size=s32(q(40)))
                if q(12):
                    fd['packed_offset'] = s32(q(12))
                if q(20):
                    fd['external'] = mem.cstr(q(20))
                if q(24):
                    ops = q(24)
                    fd['ops'] = dict(addr=self.rel(ops) or '0x%x' % ops, cls=self.class_of_object(ops))
                    sym = self.m.name_at(ops)
                    if sym:
                        fd['ops']['sym'] = sym
                if q(28):
                    fd['func'] = self.decode_pmf(q(28), q(32), cls)
                if q(36):
                    fd['td'] = mem.cstr(mem.u32(q(36) + 8))
                if q(48):
                    fd['override_count'] = s32(q(48))
                if q(52):
                    fd['tolerance'] = f32(q(52))
                fields.append(fd)
        d = dict(cls=cls, addr=self.rel(a), base=mem.cstr(mem.u32(base + 8)) if base else None,
                 base_addr=self.rel(base) if base else None, fields=fields)
        sym = self.m.name_at(a)
        if sym:
            d['sym'] = sym
            d['kind'] = 'pred' if sym.endswith('9m_PredMapE') else 'datadesc' if 'm_DataMap' in sym else 'other'
        return d

    # ------------------------------------------------------------ pass 2
    def pass2(self, sendtables, recvtables, datamaps, serverclasses, clientclasses):
        m2 = elfemu.Module(self.path)
        first = {}
        log2 = []
        self.install_hooks(m2, log2, lambda: len(first))
        watch = {}
        slots = {}

        def add(a, key, size=4):
            for x in range(a & ~3, a + size, 4):
                watch.setdefault(x, key)
        for kind, tabs, sz, recv in (('s', sendtables, SENDPROP_SIZE, False), ('r', recvtables, RECVPROP_SIZE, True)):
            for t in tabs:
                add(t, ('table', t))
                if not self.is_static(t):
                    continue
                p, n = self.mem.u32(t), self.mem.u32(t + 4)
                for k in range(-1, n):
                    s = p + sz * k
                    slots[s] = (t, k)
                    add(s, ('slot', s), sz)
        for a in datamaps:
            add(a, ('datamap', a))
        for a in serverclasses:
            add(a, ('class', a))
        for a in clientclasses:
            add(a + 8, ('class', a))
        for a in self.convar_addrs:
            add(a + 12, ('convar', a))
        builders = {}
        stack_lo, stack_hi = elfemu.STACK, elfemu.STACK + elfemu.STACK_SIZE

        def on_write(uc, access, addr, size, value, _):
            key = watch.get(addr & ~3)
            if key is None or key in first:
                return
            first[key] = (m2.current_init, len(first))
            if key[0] != 'slot':
                return
            slot = key[1]
            ebp = uc.reg_read(UC_X86_REG_EBP)
            frames = []
            for _ in range(10):
                if not (stack_lo <= ebp < stack_hi):
                    break
                ret = m2.r32(ebp + 4)
                frames.append((ret, [m2.r32(ebp + 8 + 4 * i) for i in range(14)]))
                if ret == m2.halt:
                    break
                ebp = m2.r32(ebp)
            outer = None
            for i, (ret, args) in enumerate(frames):
                if args[0] == slot:
                    outer = i
            if outer is None:
                builders[slot] = dict(inline_pc=uc.reg_read(UC_X86_REG_EIP))
                return
            ret, args = frames[outer]
            code = bytes(uc.mem_read(ret - 5, 5))
            entry = (ret + struct.unpack('<i', code[1:])[0]) & 0xffffffff if code[0] == 0xe8 else None
            builders[slot] = dict(entry=entry, args=args[1:], caller=ret)
        lo = min(a for a, _ in self.writable_ranges())
        hi = max(b for _, b in self.writable_ranges())
        m2.uc.hook_add(UC_HOOK_MEM_WRITE, on_write, begin=lo, end=hi - 1)
        m2.run_inits()
        self.first_write = first
        self.slot_builders = {slots[s]: b for s, b in builders.items() if s in slots}
        self.init_names = [l['name'] for l in m2.init_log]
        if len(log2) == len(self.hook_log):
            self.hook_seq = [e[3] for e in log2]
        else:
            self.hook_seq = [None] * len(self.hook_log)

    def tu(self, key):
        i, seq = self.first_write.get(key, (None, None))
        d = self.tu_index(i)
        if d is not None:
            d['seq'] = seq
        return d

    # ------------------------------------------------------------ main
    def run(self):
        mem = self.mem
        convars = self.find_convars()
        sendtables = self.find_sendtables()
        recvtables = self.find_recvtables()
        datamaps = self.find_datamaps()
        serverclasses = self.find_serverclasses(sendtables)
        clientclasses = self.find_clientclasses(recvtables)
        self.pass2(sendtables, recvtables, datamaps, serverclasses, clientclasses)
        factories = []
        classmap = collections.Counter(e[0] for e in self.hook_log
                                       if e[0].startswith('classmap:') and mem.cstr(e[2][1]) and mem.cstr(e[2][2]))
        add_slot = classmap.most_common(1)[0][0] if classmap else None
        for (tag, init, args, _), seq in zip(self.hook_log, self.hook_seq):
            if tag == 'install_factory':
                obj, name = args[1], mem.cstr(args[2])
                cls = self.class_of_object(obj)
                size, err = self.m.call(mem.u32(mem.u32(obj) + 8), [obj], limit=10000)
                f = dict(classname=name, factory_cls=cls, size=None if err else size, addr=self.rel(obj))
                mt = re.match(r'CEntityFactory<(.*)>$', cls or '')
                if mt:
                    f['cls'] = mt.group(1)
            elif tag == add_slot:
                f = dict(classname=mem.cstr(args[1]), cls=mem.cstr(args[2]), size=args[3],
                         create_fn=self.func(args[4]))
            else:
                continue
            f['tu'] = self.tu_index(init)
            if f['tu'] is not None:
                f['tu']['seq'] = seq
            factories.append(f)
        out = dict(module=self.path, base=hex(BASE), has_symtab=self.m.has_symtab,
                   init_count=len(self.m.init_log),
                   init_errors=[l for l in self.m.init_log if l['error']],
                   unknown_imports=dict(self.m.unknown_calls.most_common()))
        out['init_names'] = self.init_names if self.m.has_symtab else None
        tabs = []
        for t in sorted(sendtables):
            if not self.is_static(t):
                continue
            d = self.decode_table(t)
            d['tu'] = self.tu(('table', t))
            self.attach_builders(d, t)
            tabs.append(d)
        out['sendtables'] = tabs
        tabs = []
        for t in sorted(recvtables):
            if not self.is_static(t):
                continue
            d = self.decode_table(t, recv=True)
            d['tu'] = self.tu(('table', t))
            self.attach_builders(d, t)
            tabs.append(d)
        out['recvtables'] = tabs
        maps = []
        for a in sorted(datamaps):
            d = self.decode_datamap(a)
            d['tu'] = self.tu(('datamap', a))
            maps.append(d)
        out['datamaps'] = maps
        sc = []
        for a in serverclasses:
            sc.append(dict(name=mem.cstr(mem.u32(a)), table=mem.cstr(mem.u32(mem.u32(a + 4) + 8)),
                           class_id=s32(mem.u32(a + 12)), addr=self.rel(a), sym=self.m.name_at(a),
                           tu=self.tu(('class', a))))
        out['serverclasses'] = self.order_list(sc, serverclasses, 8)
        cc = []
        for a in clientclasses:
            d = dict(name=mem.cstr(mem.u32(a + 8)), table=mem.cstr(mem.u32(mem.u32(a + 12) + 12)),
                     create_fn=self.func(mem.u32(a)), create_event_fn=self.func(mem.u32(a + 4)),
                     class_id=s32(mem.u32(a + 20)), addr=self.rel(a), tu=self.tu(('class', a)))
            # the C++ class is whatever the create function constructs
            for k, args in (('create_fn', [1, 1]), ('create_event_fn', [])):
                fn = mem.u32(a if k == 'create_fn' else a + 4)
                if fn and self.in_text(fn):
                    obj = (self.m._heap + 15) & ~15
                    ret, err = self.m.call(fn, args, limit=2_000_000)
                    if obj not in self.m.alloc_sizes and not err and ret and self.m.in_image(ret):
                        obj = ret
                    if obj in self.m.alloc_sizes or obj == ret:
                        v = self.vtables.get(self.m.r32(obj))
                        if v:
                            d['cls'] = self.class_name.get(v[0], v[0])
                            if err:
                                d['cls_note'] = 'create function faulted: ' + err[:60]
                                # the fault may hit a base constructor; prefer C_<Name> if it derives from that base
                                guess = 'C_' + d['name'][1:] if d['name'].startswith('C') else 'C_' + d['name']
                                t = next((n for n in self.ti_by_name if self.class_name.get(n) == guess), None)
                                if t and guess != d['cls'] and v[0] in self.ancestors(t):
                                    d['cls_note'] += '; constructor stopped in %s' % d['cls']
                                    d['cls'] = guess
                            break
            cc.append(d)
        out['clientclasses'] = self.order_list(cc, clientclasses, 16)
        out['factories'] = factories
        for c in convars:
            c['tu'] = self.tu(('convar', int(c['addr'], 16) + BASE)) if c['addr'] else None
        out['convars'] = convars
        out['rtti_classes'] = sorted(self.primary_vt)
        self.add_demangled(out)
        return out

    def order_list(self, items, addrs, next_off):
        """Order a linked class list by its links (head first) and record the position."""
        mem = self.mem
        s = set(addrs)
        nexts = {mem.u32(a + next_off) for a in addrs}
        chains = []
        for h in (a for a in addrs if a not in nexts):
            chain, p = [], h
            while p in s and p not in chain:
                chain.append(p)
                p = mem.u32(p + next_off)
            chains.append(chain)
        main = max(chains, key=len) if chains else []
        pos = {a: i for i, a in enumerate(main)}
        keep = [d for d in items if int(d['addr'], 16) + BASE in pos]
        for d in keep:
            d['list_index'] = pos[int(d['addr'], 16) + BASE]
        return sorted(keep, key=lambda d: d['list_index'])

    def tu_index(self, i):
        if i is None or i < 0:
            return None
        d = dict(init=i)
        n = self.init_names[i] if i < len(self.init_names) else None
        if n:
            d['fn'] = n
            if n.startswith('_GLOBAL__sub_I_'):
                d['file'] = n[len('_GLOBAL__sub_I_'):]
        return d

    def attach_builders(self, d, t):
        for k, p in enumerate(d['props']):
            b = self.slot_builders.get((t, k))
            if not b:
                continue
            if 'entry' in b:
                p['builder'] = dict(func=self.func(b['entry']) if b['entry'] else None,
                                    args=['0x%x' % x for x in b['args']],
                                    caller=self.rel(b['caller']))
            else:
                p['builder'] = dict(inline_pc=self.rel(b['inline_pc']))

    def add_demangled(self, out):
        syms = set()

        def walk(o):
            if isinstance(o, dict):
                for k, v in o.items():
                    if k in ('sym', 'var_sym', 'fn') and isinstance(v, str):
                        syms.add(v)
                    else:
                        walk(v)
            elif isinstance(o, list):
                for v in o:
                    walk(v)
        walk(out)
        dm = demangle(syms)

        def put(o):
            if isinstance(o, dict):
                for k in list(o.keys()):
                    v = o[k]
                    if k in ('sym', 'var_sym') and isinstance(v, str) and dm.get(v, v) != v:
                        o[k + '_dm'] = dm[v]
                    else:
                        put(v)
            elif isinstance(o, list):
                for v in o:
                    put(v)
        put(out)


def main():
    path, dst = sys.argv[1], sys.argv[2]
    out = Extractor(path).run()
    with open(dst, 'w') as f:
        json.dump(out, f, indent=1)
    print('%s: sendtables=%d recvtables=%d datamaps=%d serverclasses=%d clientclasses=%d factories=%d convars=%d '
          'init_errors=%d' % (path.split('/')[-1], len(out['sendtables']), len(out['recvtables']),
                              len(out['datamaps']), len(out['serverclasses']), len(out['clientclasses']),
                              len(out['factories']), len(out['convars']), len(out['init_errors'])))


if __name__ == '__main__':
    main()
