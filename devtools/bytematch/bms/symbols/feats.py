"""Per-function x86 features shared by all three platforms.

Each image provides:
  img.kind in ('mac', 'elf', 'pe')
  img.iter_insns(func) -> capstone instructions (detail on)
  img.classify(addr, size, how) -> tuple | None   (how in 'lea', 'mem', 'imm')
  img.pc_thunks: {addr: reg_name}  (elf only)
  img.reloc_in(a, b) -> list of (offset, target)   (pe only)
"""
import capstone
from capstone import x86 as X

MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
MD.detail = True
MD.skipdata = False

_R32 = {}
for full, subs in {'eax': ('ax', 'al', 'ah'), 'ebx': ('bx', 'bl', 'bh'), 'ecx': ('cx', 'cl', 'ch'),
                   'edx': ('dx', 'dl', 'dh'), 'esi': ('si', 'sil'), 'edi': ('di', 'dil'),
                   'ebp': ('bp', 'bpl'), 'esp': ('sp', 'spl')}.items():
    _R32[full] = full
    for s in subs:
        _R32[s] = full

CALLS = {'call'}
JMPS = {'jmp'}
COND = {'je', 'jne', 'jb', 'jbe', 'ja', 'jae', 'jl', 'jle', 'jg', 'jge', 'js', 'jns', 'jo', 'jno', 'jp',
        'jnp', 'jecxz', 'jcxz', 'loop', 'loope', 'loopne'}


class Feat:
    __slots__ = ('calls', 'icalls', 'frefs', 'strs', 'consts', 'vts', 'data', 'dimps', 'imms', 'ninsn',
                 'size', 'tail', 'jtargets', 'ncalls_ind', 'vcalls', 'disps', 'groups')

    def __init__(self):
        self.vcalls, self.disps, self.groups = [], [], []
        self.calls, self.icalls, self.frefs, self.strs = [], [], [], []
        self.consts, self.vts, self.data, self.dimps, self.imms = [], [], [], [], []
        self.ninsn = self.size = self.ncalls_ind = 0
        self.tail = []
        self.jtargets = []

    def to_json(self):
        return {k: getattr(self, k) for k in self.__slots__}


def regname(r):
    return _R32.get(MD.reg_name(r))


def extract(img, func, insns=None):
    f = Feat()
    f.size = func.end - func.start
    known = {}   # reg -> concrete value (PIC base / GOT)
    slots = {}   # (basereg, disp) -> value
    pending_pop = None
    insns = insns if insns is not None else img.iter_insns(func)
    kind = img.kind
    gs = gf = 0  # call-site group start indices into strs / frefs
    for ins in insns:
        f.ninsn += 1
        mn = ins.mnemonic
        ops = ins.operands
        nxt = ins.address + ins.size

        # --- control flow ---
        if mn == 'call':
            if len(f.frefs) > gf and len(f.strs) > gs:
                f.groups.append((tuple(f.strs[gs:]), tuple(f.frefs[gf:])))
            gs, gf = len(f.strs), len(f.frefs)
        if mn in CALLS or mn in JMPS:
            op = ops[0] if ops else None
            if op is not None and op.type == X.X86_OP_IMM:
                tgt = op.imm & 0xffffffff
                if mn == 'call' and tgt == nxt:
                    pending_pop = nxt
                    continue
                if mn == 'call' and kind == 'elf' and tgt in img.pc_thunks:
                    known[img.pc_thunks[tgt]] = nxt
                    for r in ('eax', 'ecx', 'edx'):
                        if r != img.pc_thunks[tgt]:
                            known.pop(r, None)
                    continue
                c = img.classify(tgt, 0, 'call')
                if mn == 'call':
                    if c and c[0] == 'imp':
                        f.icalls.append(c[1])
                    elif c and c[0] == 'func':
                        f.calls.append(c[1])
                    for r in ('eax', 'ecx', 'edx'):
                        known.pop(r, None)
                else:
                    if func.start <= tgt < func.end:
                        pass
                    elif c and c[0] == 'imp':
                        f.icalls.append(c[1]); f.tail.append(('imp', c[1]))
                    elif c and c[0] == 'func':
                        f.calls.append(c[1]); f.tail.append(('func', c[1]))
                continue
            if op is not None and op.type == X.X86_OP_MEM:
                if op.mem.base and not op.mem.index and regname(op.mem.base) not in ('esp', 'ebp') \
                        and regname(op.mem.base) not in known and 0 <= op.mem.disp < 0x2000:
                    f.vcalls.append(op.mem.disp)
                a = _memaddr(img, ins, op, known)
                if a is not None and op.mem.index == 0:
                    c = img.classify(a, 4, 'callmem')
                    if c and c[0] == 'imp':
                        f.icalls.append(c[1])
                        if mn == 'jmp':
                            f.tail.append(('imp', c[1]))
                    else:
                        f.ncalls_ind += 1
                else:
                    f.ncalls_ind += 1
                if mn == 'call':
                    for r in ('eax', 'ecx', 'edx'):
                        known.pop(r, None)
                continue
            if mn == 'call':
                f.ncalls_ind += 1
                for r in ('eax', 'ecx', 'edx'):
                    known.pop(r, None)
            continue
        if mn in COND:
            continue

        if pending_pop is not None:
            if mn == 'pop' and ops and ops[0].type == X.X86_OP_REG:
                known[regname(ops[0].reg)] = pending_pop
            pending_pop = None
            continue

        # --- register value tracking (PIC bases) ---
        dst = None
        if ops and ops[0].type == X.X86_OP_REG:
            dst = regname(ops[0].reg)
        if mn == 'mov' and len(ops) == 2:
            s, d = ops[1], ops[0]
            if d.type == X.X86_OP_REG and s.type == X.X86_OP_REG:
                v = known.get(regname(s.reg))
                if v is not None and d.size == 4:
                    known[dst] = v
                else:
                    known.pop(dst, None)
            elif d.type == X.X86_OP_MEM and s.type == X.X86_OP_REG and d.mem.base and not d.mem.index:
                bn = regname(d.mem.base)
                if bn in ('ebp', 'esp'):
                    v = known.get(regname(s.reg))
                    if v is not None:
                        slots[(bn, d.mem.disp)] = v
                    else:
                        slots.pop((bn, d.mem.disp), None)
            elif d.type == X.X86_OP_REG and s.type == X.X86_OP_MEM and s.mem.base and not s.mem.index \
                    and regname(s.mem.base) in ('ebp', 'esp') and (regname(s.mem.base), s.mem.disp) in slots:
                known[dst] = slots[(regname(s.mem.base), s.mem.disp)]
                continue
        elif mn == 'add' and dst and len(ops) == 2 and ops[1].type == X.X86_OP_IMM and dst in known:
            known[dst] = (known[dst] + ops[1].imm) & 0xffffffff
            continue

        # --- operand references ---
        for op in ops:
            if op.type == X.X86_OP_MEM:
                a = _memaddr(img, ins, op, known)
                if a is None:
                    m_ = op.mem
                    if m_.base and regname(m_.base) not in ('esp', 'ebp') and regname(m_.base) not in known \
                            and 0x40 <= m_.disp < 0x10000:
                        f.disps.append(m_.disp)
                    continue
                if op.mem.index:
                    f.jtargets.append(a)
                    c = img.classify(a, 0, 'arr')
                    if c and c[0] in ('d', 'k'):
                        f.data.append(c[1] if c[0] == 'd' else ('arr', a))
                    continue
                how = 'lea' if mn == 'lea' else 'mem'
                c = img.classify(a, op.size, how)
                _record(f, c)
                if mn == 'lea' and dst:
                    known[dst] = a  # pointer into image; harmless for PIC tracking
                    dst = '__done'
            elif op.type == X.X86_OP_IMM and kind == 'pe':
                if img.has_reloc(ins.address, ins.size):
                    a = op.imm & 0xffffffff
                    c = img.classify(a, 0, 'imm')
                    _record(f, c)
                elif abs(op.imm) >= 0x100 and op.imm not in (0xffffffff,):
                    f.imms.append(op.imm & 0xffffffff)
            elif op.type == X.X86_OP_IMM:
                if abs(op.imm) >= 0x100 and op.imm not in (0xffffffff,):
                    f.imms.append(op.imm & 0xffffffff)
        if dst and dst != '__done':
            if mn not in ('cmp', 'test', 'push') and dst in known and not (mn == 'lea'):
                known.pop(dst, None)
        if mn == 'pop' and dst:
            known.pop(dst, None)
    return f


def _memaddr(img, ins, op, known):
    m = op.mem
    if img.kind == 'pe':
        if m.base == 0 or m.index != 0 or True:
            if img.has_reloc(ins.address, ins.size) and m.disp:
                d = m.disp & 0xffffffff
                if img.in_image(d):
                    return d
        return None
    if m.base == 0:
        return None
    v = known.get(regname(m.base))
    if v is None:
        return None
    return (v + m.disp) & 0xffffffff


def _record(f, c):
    if not c:
        return
    t = c[0]
    if t == 'str':
        f.strs.append(c[1])
    elif t == 'k':
        f.consts.append(c[1])
    elif t == 'vt':
        f.vts.append(c[1])
    elif t == 'func':
        f.frefs.append(c[1])
    elif t == 'imp':
        f.dimps.append(c[1])
    elif t == 'd':
        f.data.append(c[1])
