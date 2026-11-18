#!/usr/bin/env python3
"""Recover sizeof(Class) evidence from the Black Mesa Linux modules.

Evidence kinds, strongest first:

  factory   `CEntityFactory<T>::GetEntitySize()` returns sizeof(T)
            (`mov eax, imm32; ret`), i.e. LINK_ENTITY_TO_CLASS.
  new       `operator new(N)` whose result goes straight into a constructor
            (named through symbols, or recognised by the vtable it installs
            at offset 0 in stripped modules) or gets a vptr stored inline.

Writes <scratch>/retail/<module>.sizes.json: {class: {size: {kind: count}}}
plus a `conflicts` list (classes with more than one size). Needs capstone
(devtools/bytematch/setup.sh or any venv with capstone).

Usage: sizes.py [module ...]
"""
import bisect
import collections
import json
import os
import re
import struct
import sys

import capstone
from capstone import x86

import paths

sys.path.insert(0, paths.VTABLES)
import extract_elf  # noqa: E402

CTOR = re.compile(r'^(.*)::(~?)([^:<(]+)\(')


def disasm():
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    return md


class Module:
    def __init__(self, rel):
        self.mod = paths.module_name(rel)
        self.img = extract_elf.ElfImage(os.path.join(paths.DEPOT, rel + '.so'))
        self.retail = json.load(open(os.path.join(paths.RETAIL, self.mod + '.json')))
        gp = self.img.section('.got.plt')
        self.got = gp['addr'] if gp else 0
        self.text = self.img.section('.text')
        self.md = disasm()
        names = dict(self.img.func_name)
        mp = paths.map_for(self.mod)
        if mp:
            for a, n in extract_elf.read_map(mp).items():
                names.setdefault(a, n)
        self.names = names
        dem = extract_elf.demangle(list(names.values()))
        self.dnames = dict(zip(names.keys(), dem))
        # vptr value -> (class, offset_to_top) for every table start
        self.vptr = {}
        for cls, c in self.retail['classes'].items():
            if 'vtable' not in c:
                continue
            a = int(c['vtable'], 16)
            for t in c['tables']:
                a += 4 * len(t.get('vbase_offsets', []))
                self.vptr[a + 8] = (cls, t['offset_to_top'])
                a += 8 + 4 * len(t['slots'])
        self.new_fns = self._find_new()
        self._ctor_cache = {}

    def _find_new(self):
        hits = {a for a, d in self.dnames.items() if re.match(r'^(\S+::)?operator new\(unsigned (int|long)(, |\))', d)}
        if self.img.has_vtable_syms:
            return hits
        # stripped: find memoverride's operator new by masked bytes against server_srv's copy
        ref = extract_elf.ElfImage(os.path.join(paths.DEPOT, 'bms/bin/server_srv.so'))
        ref_new = ['_Znwj', '_ZnwjiPKci']
        sizes = {s[0]: s[2] for s in ref.syms if s[3] == extract_elf.STT_FUNC}
        body = self.img.bytes_at(self.text['addr'], self.text['size'])
        out = set(hits)
        for n in ref_new:
            a = next(v for v, nm in ref.func_name.items() if nm == n)
            pat = self._masked(ref, a, sizes[n])
            rx = re.compile(b''.join(re.escape(bytes([b])) if b is not None else b'.' for b in pat), re.S)
            hits = [self.text['addr'] + m.start() for m in rx.finditer(body)]
            # new, new[] and their nothrow forms share one body
            if len(hits) <= 4:
                out.update(hits)
        return out

    def client_factories(self, ev):
        """IMPLEMENT_CLIENTCLASS: `_C_Foo_CreateObject(int, int)` starts with `new C_Foo`."""
        for a, d in self.dnames.items():
            m = re.match(r'^_(\w+)_CreateObject\(int, int\)$', d)
            if not m:
                continue
            imm = None
            for i, ins in enumerate(self.insns(a, a + 0x60)):
                if ins.id == x86.X86_INS_MOV and len(ins.operands) == 2:
                    dst, src = ins.operands
                    if dst.type == x86.X86_OP_MEM and dst.mem.base == x86.X86_REG_ESP and dst.mem.disp == 0 \
                            and src.type == x86.X86_OP_IMM:
                        imm = src.imm
                if ins.group(capstone.CS_GRP_CALL):
                    if imm:
                        ev[m.group(1)][imm]['factory'] += 1
                    break
                if ins.group(capstone.CS_GRP_RET) or i > 30:
                    break

    def _masked(self, img, addr, size):
        code = img.bytes_at(addr, size)
        out = []
        for ins in self.md.disasm(code, addr):
            b = list(ins.bytes)
            if ins.group(capstone.CS_GRP_CALL) or ins.group(capstone.CS_GRP_JUMP):
                if ins.operands and ins.operands[0].type == x86.X86_OP_IMM:
                    b[-4 if len(b) >= 5 else -1:] = [None] * (4 if len(b) >= 5 else 1)
            else:
                if ins.disp_size == 4:
                    b[ins.disp_offset:ins.disp_offset + 4] = [None] * 4
                if ins.imm_size == 4:
                    b[ins.imm_offset:ins.imm_offset + 4] = [None] * 4
            out.extend(b)
        return out

    def functions(self):
        """(start, end) ranges for every named or vtable-referenced function in .text."""
        if not self.img.has_vtable_syms:
            # stripped: linear sweep over .text covers everything
            return [(self.text['addr'], self.text['addr'] + self.text['size'])]
        starts = set(a for a in self.names if self.text['addr'] <= a < self.text['addr'] + self.text['size'])
        sizes = {s[1]: s[2] for s in self.img.syms if s[3] == extract_elf.STT_FUNC and s[2]}
        return sorted((a, a + sizes[a]) for a in starts if a in sizes)

    def insns(self, start, end):
        """Linear sweep that steps over undecodable bytes."""
        code = self.img.bytes_at(start, end - start)
        pos = 0
        while pos < len(code):
            last = None
            for ins in self.md.disasm(code[pos:], start + pos):
                last = ins
                yield ins
            pos = (last.address + last.size - start) if last else pos
            pos += 1 if pos < len(code) else 0

    def vptr_stores(self, insns):
        """[(class, ott, store_disp)] for `lea r, [gp + d]` ... `mov [base + disp], r` pairs."""
        out, pending = [], {}
        for ins in insns:
            if ins.id == x86.X86_INS_LEA and len(ins.operands) == 2:
                dst, src = ins.operands
                v = (self.got + src.mem.disp) & 0xffffffff
                if src.mem.index == 0 and v in self.vptr:
                    pending[dst.reg] = self.vptr[v]
                    continue
            if ins.id == x86.X86_INS_MOV and len(ins.operands) == 2:
                dst, src = ins.operands
                if dst.type == x86.X86_OP_MEM and src.type == x86.X86_OP_REG and src.reg in pending:
                    if dst.mem.base != x86.X86_REG_ESP:
                        cls, ott = pending[src.reg]
                        out.append((cls, ott, dst.mem.disp))
                    continue
                if dst.type == x86.X86_OP_REG:
                    pending.pop(dst.reg, None)
            if ins.group(capstone.CS_GRP_CALL) or ins.group(capstone.CS_GRP_RET):
                pending = {}
        return out

    def ctor_class(self, target):
        """Class constructed by the function at `target`, from its name or its offset-0 vptr store."""
        if target in self._ctor_cache:
            return self._ctor_cache[target]
        res = None
        d = self.dnames.get(target)
        if d:
            m = CTOR.match(d)
            if m and not m.group(2) and m.group(1).split('::')[-1].split('<')[0] == m.group(3):
                res = m.group(1)
        elif target in self._stripped_ok:
            body = []
            for ins in self.insns(target, min(target + 0x1800, self.text['addr'] + self.text['size'])):
                body.append(ins)
                if ins.group(capstone.CS_GRP_RET) or len(body) > 1500:
                    break
            prim = [c for c, ott, disp in self.vptr_stores(body) if ott == 0 and disp == 0]
            res = prim[-1] if prim else None
        self._ctor_cache[target] = res
        return res

    def scan(self):
        ev = collections.defaultdict(lambda: collections.defaultdict(collections.Counter))
        self._stripped_ok = set() if self.img.has_vtable_syms else _AllAddrs()
        # factories: CEntityFactory<T>::GetEntitySize() is `[push ebp; ]mov eax, imm32; ...; ret`
        for a, d in self.dnames.items():
            m = re.match(r'^CEntityFactory<(.+)>::GetEntitySize\(\)', d)
            if m:
                b = self.img.bytes_at(a, 12)
                k = b.find(b'\xb8')
                if 0 <= k <= 1 and len(b) >= k + 5:
                    ev[m.group(1)][struct.unpack_from('<I', b, k + 1)[0]]['factory'] += 1
        self.client_factories(ev)
        for start, end in self.functions():
            last_imm = None
            w = None
            for ins in self.insns(start, end):
                is_call = ins.group(capstone.CS_GRP_CALL)
                tgt = ins.operands[0].imm if is_call and ins.operands and ins.operands[0].type == x86.X86_OP_IMM else None
                if tgt is not None and tgt in self.new_fns and last_imm and 0 < last_imm < 0x1000000:
                    self._close(w, ev)
                    w = Window(last_imm)
                    last_imm = None
                    continue
                if w is not None:
                    if ins.group(capstone.CS_GRP_RET) or w.n > 160:
                        self._close(w, ev)
                        w = None
                    else:
                        w.step(self, ins, tgt)
                        if not w.alias:
                            self._close(w, ev)
                            w = None
                if ins.id == x86.X86_INS_MOV and len(ins.operands) == 2:
                    dst, src = ins.operands
                    if dst.type == x86.X86_OP_MEM and dst.mem.base == x86.X86_REG_ESP and dst.mem.disp == 0 \
                            and src.type == x86.X86_OP_IMM:
                        last_imm = src.imm
                if ins.id == x86.X86_INS_PUSH and ins.operands and ins.operands[0].type == x86.X86_OP_IMM:
                    last_imm = ins.operands[0].imm
                if is_call:
                    last_imm = None
            self._close(w, ev)
        out = {}
        for cls, sizes in ev.items():
            out[cls] = {str(s): dict(k) for s, k in sorted(sizes.items())}
        return out

    def _close(self, w, ev):
        """The object's dynamic type is the last constructor called on it or the last vptr stored at its offset 0."""
        if w is not None and w.events:
            cls, kind = w.events[-1]
            ev[cls][w.size][kind] += 1


CALLER_SAVED = {x86.X86_REG_EAX, x86.X86_REG_ECX, x86.X86_REG_EDX}


class Window:
    """Follows the registers that hold a freshly allocated object (starting with eax)."""

    def __init__(self, size):
        self.size = size
        self.alias = {x86.X86_REG_EAX}
        self.vptr_reg = {}
        self.arg0 = False
        self.events = []
        self.n = 0

    def step(self, m, ins, tgt):
        self.n += 1
        ops = ins.operands
        if ins.id == x86.X86_INS_LEA and len(ops) == 2:
            dst, src = ops
            v = (m.got + src.mem.disp) & 0xffffffff
            self.alias.discard(dst.reg)
            if src.mem.index == 0 and v in m.vptr and m.vptr[v][1] == 0:
                self.vptr_reg[dst.reg] = m.vptr[v][0]
            else:
                self.vptr_reg.pop(dst.reg, None)
            return
        if ins.id == x86.X86_INS_MOV and len(ops) == 2:
            dst, src = ops
            if dst.type == x86.X86_OP_REG:
                if src.type == x86.X86_OP_REG and src.reg in self.alias:
                    self.alias.add(dst.reg)
                else:
                    self.alias.discard(dst.reg)
                self.vptr_reg[dst.reg] = self.vptr_reg[src.reg] if src.type == x86.X86_OP_REG and src.reg in self.vptr_reg else None
                if self.vptr_reg[dst.reg] is None:
                    del self.vptr_reg[dst.reg]
                return
            if dst.type == x86.X86_OP_MEM and dst.mem.index == 0:
                if dst.mem.base == x86.X86_REG_ESP and dst.mem.disp == 0:
                    self.arg0 = src.type == x86.X86_OP_REG and src.reg in self.alias
                elif dst.mem.base in self.alias and dst.mem.disp == 0 and src.type == x86.X86_OP_REG \
                        and src.reg in self.vptr_reg:
                    self.events.append((self.vptr_reg[src.reg], 'new-inline'))
            return
        if ins.group(capstone.CS_GRP_CALL):
            if tgt is not None and self.arg0:
                cls = m.ctor_class(tgt)
                if cls:
                    self.events.append((cls, 'new'))
            self.arg0 = False
            self.alias -= CALLER_SAVED
            for r in CALLER_SAVED:
                self.vptr_reg.pop(r, None)
            return
        # any other write to a register drops it
        for r in ins.regs_access()[1]:
            self.alias.discard(r)
            self.vptr_reg.pop(r, None)


class _AllAddrs:
    def __contains__(self, x):
        return True


def best_size(sizes):
    """{size: {kind: n}} -> (size, kind, confident) choosing factory > new > new-inline, then counts."""
    rank = {'factory': 3, 'new': 2, 'new-inline': 1}
    best = max(sizes.items(), key=lambda kv: (max(rank[k] for k in kv[1]), sum(kv[1].values())))
    kinds = best[1]
    top = max(kinds, key=lambda k: rank[k])
    return int(best[0]), top, len(sizes) == 1


def main():
    want = sys.argv[1:]
    mods = [m for m in paths.MODULES if not want or paths.module_name(m) in want]
    for rel in mods:
        m = Module(rel)
        if not m.new_fns:
            print(f'{m.mod:24} no operator new found', file=sys.stderr)
            continue
        ev = m.scan()
        conflicts = sorted(c for c, s in ev.items() if len(s) > 1)
        json.dump({'module': m.mod, 'classes': ev, 'conflicts': conflicts},
                  open(os.path.join(paths.RETAIL, m.mod + '.sizes.json'), 'w'), indent=0, sort_keys=True)
        nf = sum(1 for s in ev.values() if any('factory' in k for k in s.values()))
        print(f'{m.mod:24} {len(ev):5} classes with sizes ({nf} factories, {len(conflicts)} conflicting)', file=sys.stderr)


if __name__ == '__main__':
    main()
