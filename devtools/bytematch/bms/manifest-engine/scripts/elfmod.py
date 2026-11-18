"""Retail Linux i386 module loader: functions (.symtab + .eh_frame), sections, `/workspace/src/` string refs.

Function boundaries come from .eh_frame FDEs, with .symtab FUNC symbols added where no FDE starts
(the same scheme as the symbol survey's elf_img.py). Names are the shortest symbol at an address.
"""
import bisect, re, struct, subprocess
from elftools.elf.elffile import ELFFile

import shutil
# GNU c++filt understands GCC 4.8's old variadic-pack mangling (`I...E` packs) that llvm-cxxfilt rejects.
CXXFILT = shutil.which('arm-none-eabi-c++filt') or shutil.which('c++filt') or '/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'
GCC_SUFFIX = re.compile(r'(\.(part|isra|constprop|clone|cold|lto_priv)\.\d+)+$|(\.(cold|part|isra|constprop))$')


def strip_suffix(name):
    return GCC_SUFFIX.sub('', name) if name else name


def demangle(names):
    names = list(names)
    if not names:
        return {}
    p = subprocess.run([CXXFILT], input='\n'.join(names) + '\n', capture_output=True, text=True)
    out = p.stdout.split('\n')
    return {n: (out[i] if i < len(out) else n) for i, n in enumerate(names)}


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


class Func:
    __slots__ = ('start', 'end', 'how', 'names', 'name', 'dem', 'files', 'glob')

    def __init__(self, start, end, how):
        self.start, self.end, self.how = start, end, how
        self.names, self.name, self.dem, self.files, self.glob = [], None, None, [], False

    @property
    def size(self):
        return self.end - self.start


class Module:
    def __init__(self, path):
        self.path = path
        self.buf = open(path, 'rb').read()
        import io
        self.elf = ELFFile(io.BytesIO(self.buf))
        self.secs = {}
        self.seclist = []
        for s in self.elf.iter_sections():
            if s['sh_addr']:
                d = dict(name=s.name, addr=s['sh_addr'], size=s['sh_size'], off=s['sh_offset'],
                         nobits=s['sh_type'] == 'SHT_NOBITS')
                self.secs[s.name] = d
                self.seclist.append(d)
        self.seclist.sort(key=lambda d: d['addr'])
        self._ss = [d['addr'] for d in self.seclist]
        self.text = self.secs['.text']
        self.got = self.secs.get('.got.plt', self.secs.get('.got'))['addr']
        self._symbols()
        self._funcs()

    def sec_at(self, a):
        i = bisect.bisect_right(self._ss, a) - 1
        if i >= 0 and a < self.seclist[i]['addr'] + self.seclist[i]['size']:
            return self.seclist[i]
        return None

    def read(self, a, n):
        s = self.sec_at(a)
        if not s or s['nobits']:
            return b''
        o = s['off'] + a - s['addr']
        return self.buf[o:o + n]

    def _symbols(self):
        self.fsyms = {}     # addr -> {names}
        self.globsyms = set()
        self.osyms = {}     # data objects
        for secname in ('.symtab', '.dynsym'):
            st = self.elf.get_section_by_name(secname)
            if st is None:
                continue
            for s in st.iter_symbols():
                t = s['st_info']['type']
                if not s['st_value'] or s['st_shndx'] in ('SHN_UNDEF', 'SHN_ABS'):
                    continue
                if t == 'STT_FUNC':
                    self.fsyms.setdefault(s['st_value'], set()).add(s.name)
                    if s['st_info']['bind'] != 'STB_LOCAL':
                        self.globsyms.add(s['st_value'])
                elif t == 'STT_OBJECT' and s.name:
                    self.osyms.setdefault(s['st_value'], (s.name, s['st_size']))

    def _fdes(self):
        s = self.secs.get('.eh_frame')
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
                            q += 5
                        elif ch == 'L':
                            q += 1
                cies[o] = enc
            else:
                enc = cies.get(start - cid, 0x1b)
                p = start + 4
                v = struct.unpack_from('<i', b, p)[0]
                pc = (base + p + v) & 0xffffffff if (enc & 0x70) == 0x10 else v & 0xffffffff
                rng = struct.unpack_from('<I', b, p + 4)[0]
                if rng:
                    out.append((pc, pc + rng))
            o = start + ln
        return out

    def _funcs(self):
        tlo, thi = self.text['addr'], self.text['addr'] + self.text['size']
        self.funcs = {}
        for a, e in self._fdes():
            if tlo <= a < thi:
                self.funcs.setdefault(a, Func(a, e, 'fde'))
        for a in self.fsyms:
            if tlo <= a < thi and a not in self.funcs:
                self.funcs[a] = Func(a, a + 1, 'sym')
        st = sorted(self.funcs)
        for k, a in enumerate(st):
            f = self.funcs[a]
            nxt = st[k + 1] if k + 1 < len(st) else thi
            if f.how == 'sym' or f.end > nxt:
                f.end = nxt
        allnames = {n for v in self.fsyms.values() for n in v}
        dem = demangle(sorted(allnames))
        for a, f in self.funcs.items():
            if a in self.fsyms:
                ns = sorted(self.fsyms[a], key=lambda n: (len(n), n))
                f.names = ns
                f.name = ns[0]
                f.dem = dem.get(ns[0], ns[0])
                f.glob = a in self.globsyms
        self.starts = sorted(self.funcs)

    def func_at(self, a):
        i = bisect.bisect_right(self.starts, a) - 1
        if i >= 0:
            f = self.funcs[self.starts[i]]
            if a < f.end:
                return f
        return None

    def source_strings(self, root='/workspace/src/'):
        """addr -> path for every NUL-terminated string containing the build root (incl. tails)."""
        out = {}
        pat = re.compile(re.escape(root.encode()) + rb'[^\0]*\0')
        for s in self.seclist:
            if not s['name'].startswith('.rodata') or s['nobits']:
                continue
            d = self.read(s['addr'], s['size'])
            for m in pat.finditer(d):
                txt = m.group()[:-1].decode('latin-1')
                # back up to the start of the containing string (merged strings may prefix the root)
                k = m.start()
                while k > 0 and d[k - 1] != 0:
                    k -= 1
                out[s['addr'] + m.start()] = txt[len(root):]
                if k != m.start():
                    out[s['addr'] + k] = txt[len(root):]
        return out

    def string_refs(self, strings):
        """func start -> [paths] from GOT-relative disp32 references (i386 PIC) to `strings`."""
        bydisp = {}
        for a, p in strings.items():
            bydisp[struct.pack('<i', (a - self.got) if a - self.got < 0x80000000 else a - self.got - (1 << 32))] = p
        refs = {}
        tlo = self.text['addr']
        text = self.read(tlo, self.text['size'])
        # find every 4-byte window equal to a known displacement
        keys = sorted(bydisp)
        rx = re.compile(b'|'.join(re.escape(k) for k in keys)) if keys else None
        if rx is None:
            return refs
        pos = 0
        while True:
            m = rx.search(text, pos)
            if not m:
                break
            a = tlo + m.start()
            f = self.func_at(a)
            if f is not None:
                p = bydisp[m.group()]
                lst = refs.setdefault(f.start, [])
                if p not in lst:
                    lst.append(p)
            pos = m.start() + 1
        return refs
