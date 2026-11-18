#!/usr/bin/env python3
"""Function table of the retail ELF: .eh_frame FDE ranges + .symtab names + .text sub-region.

GNU ld 2.22's default script lays .text out as
  .text.unlikely* | .text.exit* | .text.startup* | .text.hot* | .text .text.* (link order)
so `_GLOBAL__sub_I_<file>.cpp` (.text.startup) gives the link order of every TU with a static
initializer, and the main region holds the per-object .text + COMDAT sections in link order.

usage: retail.py [elf] [out.json]   (defaults: server_srv.so -> scratch/retail_srv.json)"""
import bisect, json, struct, subprocess, sys
import lief
import cfg


def uleb(b, o):
    r = s = 0
    while True:
        c = b[o]; o += 1
        r |= (c & 0x7f) << s; s += 7
        if c < 0x80:
            return r, o


def sleb(b, o):
    r = s = 0
    while True:
        c = b[o]; o += 1
        r |= (c & 0x7f) << s; s += 7
        if c < 0x80:
            if c & 0x40:
                r -= 1 << s
            return r, o


def eh_frame_fdes(data, base):
    o, cies, out = 0, {}, []
    while o + 4 <= len(data):
        ln = struct.unpack_from('<I', data, o)[0]
        if ln == 0:
            break
        start = o + 4
        cid = struct.unpack_from('<I', data, start)[0]
        if cid == 0:
            p = start + 4
            ver = data[p]; p += 1
            e = data.index(b'\0', p); aug = data[p:e].decode(); p = e + 1
            _, p = uleb(data, p); _, p = sleb(data, p)
            if ver == 1:
                p += 1
            else:
                _, p = uleb(data, p)
            enc = 0
            if aug.startswith('z'):
                _, p = uleb(data, p)
                q = p
                for ch in aug[1:]:
                    if ch == 'R':
                        enc = data[q]; q += 1
                    elif ch == 'P':
                        q += 5
                    elif ch == 'L':
                        q += 1
            cies[o] = enc
        else:
            enc = cies.get(start - cid, 0x1b)
            p = start + 4
            v = struct.unpack_from('<i', data, p)[0]
            pc = (base + p + v) & 0xffffffff if (enc & 0x70) == 0x10 else v & 0xffffffff
            rng = struct.unpack_from('<I', data, p + 4)[0]
            if rng:
                out.append((pc, pc + rng))
        o = start + ln
    return out


def demangle(names):
    names = list(names)
    if not names:
        return {}
    out = subprocess.run([f'{cfg.LLVM}/bin/llvm-cxxfilt'], input='\n'.join(names) + '\n',
                         capture_output=True, text=True).stdout.splitlines()
    return dict(zip(names, out))


def load(path):
    e = lief.ELF.parse(path)
    sec = {s.name: s for s in e.sections}
    text = sec['.text']
    tlo, thi = text.virtual_address, text.virtual_address + text.size
    ehs = sec['.eh_frame']
    fdes = eh_frame_fdes(bytes(ehs.content), ehs.virtual_address)
    syms = {}
    objs = []
    for s in e.symtab_symbols:
        if s.shndx == 0 or not s.name:
            continue
        if s.type == lief.ELF.Symbol.TYPE.FUNC and tlo <= s.value < thi:
            syms.setdefault(s.value, []).append((s.name, s.size, str(s.binding).split('.')[-1]))
        elif s.type == lief.ELF.Symbol.TYPE.OBJECT:
            objs.append((s.value, s.size, s.name))
    starts = {}
    for a, b in fdes:
        if tlo <= a < thi:
            starts.setdefault(a, b)
    for a, lst in syms.items():
        if a not in starts:
            starts[a] = a + max(x[1] for x in lst) if max(x[1] for x in lst) else None
    st = sorted(starts)
    for i, a in enumerate(st):
        nxt = st[i + 1] if i + 1 < len(st) else thi
        if starts[a] is None or starts[a] > nxt:
            starts[a] = nxt
    allnames = {n for lst in syms.values() for n, _, _ in lst}
    dem = demangle(sorted(allnames))
    fde_starts = {a for a, _ in fdes}
    funcs = []
    for a in st:
        lst = sorted(syms.get(a, []), key=lambda x: (len(x[0]), x[0]))
        names = [n for n, _, _ in lst]
        funcs.append(dict(a=a, size=starts[a] - a, names=names,
                          dem=[dem.get(n, n) for n in names],
                          bind=lst[0][2] if lst else None,
                          symsize=lst[0][1] if lst else None,
                          fde=a in fde_starts))
    # .text sub-regions
    gl = [f['a'] for f in funcs if f['names'] and f['names'][0].startswith('_GLOBAL__sub_I_')]
    s_lo, s_hi = min(gl), max(gl)
    crt_end = None
    for f in funcs:
        if f['a'] > s_hi and f['names'] and f['names'][0] in ('frame_dummy', '__x86.get_pc_thunk.bx'):
            crt_end = f['a'] + f['size']
    for f in funcs:
        a = f['a']
        f['region'] = ('unlikely' if a < s_lo else 'startup' if a <= s_hi else
                       'crt' if crt_end and a < crt_end else 'main')
    # trailing startup-region helpers that aren't _GLOBAL__sub_I (e.g. crtfastmath set_fast_math)
    for f in funcs:
        if f['region'] == 'crt' and f['names'] and f['names'][0].startswith('_GLOBAL__'):
            f['region'] = 'startup'
    info = dict(path=path, text=[tlo, thi], startup=[s_lo, s_hi], main_start=crt_end,
                sections={s.name: [s.virtual_address, s.size] for s in e.sections if s.virtual_address})
    return info, funcs, objs


def main(argv):
    path = argv[0] if argv else cfg.SRV
    out = argv[1] if len(argv) > 1 else cfg.scratch('retail_srv.json')
    info, funcs, objs = load(path)
    json.dump(dict(info=info, funcs=funcs, objects=[list(o) for o in sorted(objs)]), open(out, 'w'))
    from collections import Counter
    c = Counter(f['region'] for f in funcs)
    named = sum(1 for f in funcs if f['names'])
    print(f'{path}: {len(funcs)} functions, {named} named, regions {dict(c)}, {len(objs)} data symbols -> {out}')


if __name__ == '__main__':
    main(sys.argv[1:])
