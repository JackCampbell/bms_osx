#!/usr/bin/env python3
"""Windows `.w2` name maps: the round-2 `.win` maps re-anchored on bms-win-r1's MSVC 2013 builds.

usage: w2.py build [MODULE ...]      write <module>.win.map.w2 / .win.retail.map.w2 (default: every module)
       w2.py measure                 winmatch.py named/exact/strict, `.win` vs `.w2` (win-r1's module set)
       w2.py labels                  check win-r1's label suspects (win-r1-scratch/labels_*.txt) on `.w2`

Our side (a snapshot of bms-win-r1's outputs in W2_IN): tier0.dll, vstdlib.dll and shaderapidx9.dll with
their PDBs (every procedure, own code and static CRT; statics get their decorated name from the object
file), and the static libraries in LIBS (one function per /Gy section) for every retail module.

A function anchors where its relocation-masked bytes (winmatch.py's masking) occur in retail .text at a
function boundary:
  exact  - one place only and at least MIN_UNIQUE bytes
  order  - DLLs: the hit whose retail-minus-ours offset equals a neighbouring exact anchor's
           (same objects in the same link order), for small or repeated code
  near   - libraries: the only hit within NEAR bytes of an exact anchor from the same object in that module
Two different functions claiming one address keep the old label's if it is one of them, else neither.

Rows: an anchored address keeps its old name when the old name has our function's canonical key
(winmatch.canon), otherwise it gets our decorated MSVC name. An old label naming a function we
anchored elsewhere is dropped (external functions only). Everything else is copied from `.win`.
"""
import bisect, collections, glob, json, os, re, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
WIN_TOOLS = os.environ.get('WIN_TOOLS', '/Users/yashsingh/.t3/worktrees/source-engine/bms-win-r1/devtools/bytematch/bms/win')
sys.path.insert(0, WIN_TOOLS)
sys.path.insert(0, os.path.join(HERE, '..', 'symbols'))
import winmatch as wm  # noqa: E402
import bmscfg  # noqa: E402

IN = os.environ.get('W2_IN', '/Volumes/Expansion/sco/bms-survey/symbols-r3-scratch-cold/w2/in')
MAPS = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286'
OUTD = os.environ.get('W2_OUT', MAPS)
SCR = os.environ.get('W2_SCRATCH', '/Volumes/Storage/sco/bms-survey/symbols-r3-scratch/w2')
TAG = os.environ.get('W2_TAG', 'w2')
LABELS = '/Volumes/Storage/sco/bms-survey/win-r1-scratch'

PE = {'tier0': 'tier0/Release/tier0.dll', 'vstdlib': 'vstdlib/Release/vstdlib.dll',
      'shaderapidx9': 'materialsystem/shaderapidx9/Release/shaderapidx9.dll',
      'datacache': 'datacache/Release/datacache.dll',
      'studiorender': 'studiorender/Release/studiorender.dll',
      'filesystem_stdio': 'filesystem/Release/filesystem_stdio.dll',
      'materialsystem': 'materialsystem/Release/materialsystem.dll',
      'vphysics': 'vphysics/Release/vphysics.dll',
      'inputsystem': 'inputsystem/Release/inputsystem.dll',
      'stdshader_dx9': 'materialsystem/stdshaders/Release/stdshader_dx9.dll',
      'dedicated': 'dedicated/Release/dedicated.dll',
      'replay': 'replay/Release/replay.dll',
      'soundemittersystem': 'soundemittersystem/Release/soundemittersystem.dll',
      'scenefilecache': 'scenefilecache/Release/scenefilecache.dll',
      'stdshader_dbg': 'materialsystem/stdshaders/Release/stdshader_dbg.dll',
      'shaderapiempty': 'materialsystem/shaderapiempty/Release/shaderapiempty.dll',
      'launcher': 'launcher/Release/launcher.dll',
      'vgui2': 'vgui2/src/Release/vgui2.dll',
      'vguimatsurface': 'vguimatsurface/Release/vguimatsurface.dll',
      'ServerBrowser': 'serverbrowser/Release/ServerBrowser.dll',
      'GameUI': 'gameui/Release/GameUI.dll',
      'engine': 'engine/Release/engine.dll',
      'server': 'game/server/Release/server.dll',
      'client': 'game/client/Release/client.dll',
      'bms': 'launcher_main/Release/bms.exe',
      'unitlib': 'unitlib/Release/unitlib.dll',
      'bsppack': 'utils/bsppack/Release/bsppack.dll',
      'unicode': 'unicode/Release/unicode.dll',
      'vvis': 'utils/vvis_launcher/Release/vvis.exe',
      'vrad': 'utils/vrad_launcher/Release/vrad.exe',
      'captioncompiler': 'utils/captioncompiler/Release/captioncompiler.exe',
      'bspzip': 'utils/bspzip/Release/bspzip.exe',
      'vpk': 'utils/vpk/Release/vpk.exe',
      'mdllib': 'mdllib/Release/mdllib.dll'}
WIN_R2_MODS = {'dedicated', 'replay', 'soundemittersystem', 'scenefilecache', 'stdshader_dbg',
               'shaderapiempty', 'launcher', 'vgui2', 'vguimatsurface', 'ServerBrowser',
               'GameUI', 'engine', 'server', 'client', 'bms', 'unitlib',
               'bsppack', 'unicode', 'vvis', 'vrad', 'captioncompiler', 'bspzip', 'vpk', 'mdllib'}
EXTRA_WIN = {'bms': 'bms.exe', 'unitlib': 'bin/unitlib.dll',
             'bsppack': 'bin/bsppack.dll', 'unicode': 'bin/unicode.dll',
             'vvis': 'bin/vvis.exe', 'vrad': 'bin/vrad.exe',
             'captioncompiler': 'bin/captioncompiler.exe', 'bspzip': 'bin/bspzip.exe',
             'vpk': 'bin/vpk.exe', 'mdllib': 'bin/mdllib.dll'}
LIBS = ['tier1/Release/tier1.lib', 'mathlib/Release/mathlib.lib', 'interfaces/Release/interfaces.lib',
        'tier2/Release/tier2.lib', 'tier3/Release/tier3.lib', 'bitmap/Release/bitmap.lib',
        'appframework/Release/appframework.lib', 'vpklib/Release/vpklib.lib', 'vtf/Release/vtf.lib',
        'materialsystem/shaderlib/Release/shaderlib.lib', 'utils/bzip2/Release/bzip2.lib',
        'vgui2/vgui_controls/Release/vgui_controls.lib', 'vgui2/matsys_controls/Release/matsys_controls.lib',
        'vgui2/vgui_surfacelib/Release/vgui_surfacelib.lib', 'dmxloader/Release/dmxloader.lib',
        'particles/Release/particles.lib', 'choreoobjects/Release/choreoobjects.lib',
        'replay/common/Release/replay_common.lib']
MIN_UNIQUE = 16
NEAR = 0x200
NEAR_MIN = 6
LIMIT = 64
STL = ('std::', 'Concurrency::', 'stdext::')
FUNCLET = ('__ehhandler$', '__unwindfunclet$', '__catch$')
THUNK = re.compile(r'^(_ZT[hvc]|\?.*@@[GHOPWX](?:[0-9]|[A-P]+@)[AB])')
CONF = {('pe', 'exact'): 1.0, ('pe', 'order'): 0.97, ('pe', 'slot'): 0.9, ('pe', 'slot-size'): 0.85,
        ('pe', 'slot-shift'): 0.8, ('lib', 'exact'): 0.99, ('lib', 'near'): 0.95}


# ---------------------------------------------------------------- our functions

def coff_funcs(path, lib=None):
    """winmatch.coff_functions plus the storage class (static or external) of each function."""
    out = []
    for member, d in wm._coff_members(path):
        if len(d) < 20:
            continue
        machine, nsec, _, symptr, nsym, opt, _ = struct.unpack_from('<HHIIIHH', d, 0)
        if machine != 0x14C or nsec == 0xFFFF or not symptr:
            continue
        strtab = symptr + nsym * 18

        def name_of(raw):
            if raw[:4] == b'\0\0\0\0':
                o = struct.unpack_from('<I', raw, 4)[0]
                return d[strtab + o:d.index(b'\0', strtab + o)].decode(errors='replace')
            return raw.rstrip(b'\0').decode(errors='replace')
        secs = []
        for i in range(nsec):
            o = 20 + opt + i * 40
            size, ptr, rptr, _, nrel, _, chr_ = struct.unpack_from('<IIIIHHI', d, o + 16)
            relocs = [struct.unpack_from('<IIH', d, rptr + r * 10) for r in range(nrel)]
            secs.append(dict(size=size, data=d[ptr:ptr + size] if ptr else b'', relocs=relocs, chr=chr_))
        syms, fsym, i = {}, {}, 0
        while i < nsym:
            o = symptr + i * 18
            val, secno, typ, cls, naux = struct.unpack_from('<IhHBB', d, o + 8)
            nm = name_of(d[o:o + 8])
            syms[i] = nm
            if secno > 0 and val == 0 and (typ >> 4) == 2 and cls in (2, 3):
                fsym.setdefault(secno, (nm, cls == 3))
            i += 1 + naux
        for idx, s in enumerate(secs, 1):
            if not (s['chr'] & 0x20) or not s['size'] or idx not in fsym:
                continue
            fields, data = [], bytearray(s['data'])
            for va, si, ty in s['relocs']:
                n = 4 if ty in (6, 7, 0x14, 0xB, 0xA) else 2
                fields.append((va, n, 'rel' if ty == 0x14 else 'abs', syms.get(si, '?')))
                data[va:va + n] = b'\0' * n
            fields.sort()
            nm, local = fsym[idx]
            out.append(dict(name=nm, uname=nm, tu=member.replace('\\', '/').split('/')[-1], size=s['size'],
                            norm=(bytes(data), fields), local=local, src='lib', lib=lib or os.path.basename(path)))
    return out


_objs = {}
_obj_by_base = None


def _q(s):
    return re.sub(r"[`']", "'", s)


def obj_funcs(path):
    if path not in _objs:
        _objs[path] = coff_funcs(path) if os.path.exists(path) else []
    return _objs[path]


def _get_obj_index():
    global _obj_by_base
    if _obj_by_base is None:
        idx = collections.defaultdict(list)
        for root, _, files in os.walk(IN):
            for fn in files:
                if fn.lower().endswith('.obj'):
                    idx[fn.lower()].append(os.path.join(root, fn))
        _obj_by_base = idx
    return _obj_by_base


def local_obj(modname):
    """Snapshot path of a PDB module's object (absolute Jenkins path, or a library member Release\\x.obj)."""
    p = modname.replace('\\', '/')
    m = re.search(r'bms_win32/src/(.*)$', p, re.I)
    if m:
        cand = os.path.join(IN, m.group(1))
        if os.path.exists(cand):
            return [cand]
    base = p.split('/')[-1].lower()
    return _get_obj_index().get(base, [])


def pe_funcs(pe_path, namer):
    pdb = os.path.splitext(pe_path)[0] + '.pdb'
    img = wm.Image(pe_path)
    secva = [img.base + s.VirtualAddress for s in img.pe.sections]
    procs, pubs = {}, collections.defaultdict(list)
    mod, pending = None, None
    proc = subprocess.Popen([os.path.join(wm.LLVM, 'llvm-pdbutil'), 'dump', '--publics', '--symbols', pdb],
                            stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, errors='replace')
    for line in proc.stdout:
        line = line.rstrip('\n')
        m = re.match(r'^\s*Mod (\d+) \| `(.*)`:', line)
        if m:
            mod = m.group(2)
            continue
        m = re.search(r'\| S_(GPROC32|LPROC32|PUB32) \[size = \d+\] `(.*)`$', line)
        if m:
            pending = (m.group(1), m.group(2))
            continue
        if pending:
            m = re.search(r'addr = (\d+):(\d+)(?:, code size = (\d+))?', line)
            if m and 1 <= int(m.group(1)) <= len(secva):
                va = secva[int(m.group(1)) - 1] + int(m.group(2))
                if pending[0] == 'PUB32':
                    if 'function' in line or img.in_text(va):
                        pubs[va].append(pending[1])
                elif va not in procs:
                    procs[va] = dict(va=va, size=int(m.group(3) or 0), uname=pending[1], obj=mod or '',
                                     local=pending[0] == 'LPROC32')
            pending = None
    proc.wait()
    funcs = []
    for va, p in sorted(procs.items()):
        if not p['size']:
            continue
        crt = p['obj'].lower().startswith('f:\\')
        if crt or not wm._own_module(p['obj']):
            continue
        p.update(crt=crt, names=list(pubs.get(va, [])), src='pe', tu=re.split(r'[\\/]', p['obj'])[-1],
                 norm=wm.pe_fields(img, va, p['size']), decor='pdb')
        if not p['names'] and not crt:
            raw = img.read(va, p['size'])
            bk = _q(wm.canon(p['uname']))
            cands = [c for o in local_obj(p['obj']) for c in obj_funcs(o) if c['size'] == p['size']]
            ck = namer.keys([c['name'] for c in cands])
            same = [c for c, k in zip(cands, ck) if _q(wm.bare(k)) == bk]

            def eq(c):
                b, fl = c['norm']
                msk = set(o + j for o, n, _, _ in fl for j in range(n))
                return all(raw[j] == b[j] for j in range(len(b)) if j not in msk)
            pick = same if len(same) == 1 else [c for c in (same or cands) if eq(c)]
            if len(pick) == 1:
                p['names'], p['decor'] = [pick[0]['name']], 'obj'
        funcs.append(p)
    allnames = [n for f in funcs for n in f['names']]
    keys = dict(zip(allnames, namer.keys(allnames)))
    for f in funcs:
        f['keys'] = [keys[n] for n in f['names']]
        f['name'] = f['names'][0] if f['names'] else None
    return img, funcs


def lib_funcs(namer):
    out, seen = [], set()
    for rel in LIBS:
        p = os.path.join(IN, rel)
        if not os.path.exists(p):
            continue
        for f in coff_funcs(p, os.path.basename(p)):
            if f['name'] in seen:
                continue
            seen.add(f['name'])
            out.append(f)
    ks = namer.keys([f['name'] for f in out])
    for f, k in zip(out, ks):
        f['keys'] = [k]
    return [f for f in out if not f['keys'][0].startswith(STL) and not f['name'].startswith(FUNCLET)]


# ---------------------------------------------------------------- search

def bounded(R, va, n):
    pre = R.img.read(va - 1, 1)
    nxt = R.img.read(va + n, 1)
    start = va in R.all_starts or pre in (b'\xcc', b'\x90') or va == R.img.text_va
    end = (va + n) in R.all_starts or nxt in (b'\xcc', b'\x90', b'') or R.all_starts.get(va) == n or \
        (va + n) % 16 == 0
    return start and end


def hits(R, mine):
    b, fl = mine
    nb = len(b)
    if not nb:
        return []
    mask = bytearray(b'\1' * nb)
    for o, n, _, _ in fl:
        mask[o:o + n] = b'\0' * n
    best, cur, bs = (0, 0), 0, 0
    spans = []
    i = 0
    while i < nb:
        if mask[i]:
            j = i + 1
            while j < nb and mask[j]:
                j += 1
            spans.append((i, j, b[i:j]))
            if j - i > best[1]:
                best = (i, j - i)
            i = j
        else:
            i += 1
    a0, alen = best[0], min(best[1], 32)
    text = R.img.text
    tlen = len(text)
    tva = R.img.text_va
    out = []
    if alen < 4:
        for sz in range(nb, nb + 16):
            for va in R.by_size.get(sz, ()):
                st = va - tva
                if 0 <= st and st + nb <= tlen and all(text[st + s0:st + s1] == seg for s0, s1, seg in spans):
                    if wm.compare(mine, R.fields(va, nb)) and wm.padded(R, va, nb, sz):
                        out.append(va)
        return sorted(set(out))[:LIMIT]
    anchor = b[a0:a0 + alen]
    pos, tries = text.find(anchor), 0
    while pos >= 0 and tries < 20000 and len(out) < LIMIT:
        st = pos - a0
        if st >= 0 and st + nb <= tlen:
            va = tva + st
            if bounded(R, va, nb):
                ok = True
                for s0, s1, seg in spans:
                    if text[st + s0:st + s1] != seg:
                        ok = False
                        break
                if ok and wm.compare(mine, wm.pe_fields(R.img, va, nb)):
                    out.append(va)
        pos = text.find(anchor, pos + 1)
        tries += 1
    return out


def resolve(R, funcs):
    """[(retail_va, func, method)] for one module's candidates."""
    acc = {}
    H = [hits(R, f['norm']) for f in funcs]
    pe = [i for i, f in enumerate(funcs) if f['src'] == 'pe']
    anchors = sorted((funcs[i]['va'], H[i][0] - funcs[i]['va']) for i in pe
                     if len(H[i]) == 1 and funcs[i]['size'] >= MIN_UNIQUE)
    avas = [a for a, _ in anchors]
    for i, f in enumerate(funcs):
        h = H[i]
        if not h:
            continue
        if len(h) == 1 and f['size'] >= MIN_UNIQUE:
            acc[i] = (h[0], 'exact')
            continue
        if f['src'] == 'pe':
            k = bisect.bisect_left(avas, f['va'])
            ds = {anchors[j][1] for j in (k - 1, k) if 0 <= j < len(anchors)}
            m = [x for x in h if x - f['va'] in ds]
            if len(m) == 1:
                acc[i] = (m[0], 'order')
    # prefix/suffix exact-delta walk + slot between consecutive anchors
    starts = sorted(R.all_starts)
    pa = sorted((funcs[i]['va'], va) for i, (va, _) in acc.items() if funcs[i]['src'] == 'pe')
    pva = [funcs[i]['va'] for i in pe]
    def _sz_ok(osz, rsz, mult=1.8, pad=64):
        if not rsz or not osz:
            return True
        return max(osz, rsz) <= max(min(osz, rsz) * mult, min(osz, rsz) + pad)
    def _exact_at(f, va):
        nb = f['size']
        st = va - R.img.text_va
        if st < 0 or st + nb > len(R.img.text) or not bounded(R, va, nb):
            return False
        return wm.compare(f['norm'], wm.pe_fields(R.img, va, nb))
    for (a1, r1), (a2, r2) in zip(pa, pa[1:]):
        if r2 <= r1:
            continue
        ours = [pe[j] for j in range(bisect.bisect_right(pva, a1), bisect.bisect_left(pva, a2))]
        theirs = starts[bisect.bisect_right(starts, r1):bisect.bisect_left(starts, r2)]
        if not ours or not theirs or any(i in acc for i in ours):
            continue
        tset = set(theirs)
        d1, d2 = r1 - a1, r2 - a2
        lo_k, hi_k = 0, len(ours)
        used = set()
        while lo_k < hi_k:
            i = ours[lo_k]
            va = funcs[i]['va'] + d1
            if va in tset and va not in used and _exact_at(funcs[i], va):
                acc[i] = (va, 'order')
                used.add(va)
                lo_k += 1
            else:
                break
        while hi_k > lo_k:
            i = ours[hi_k - 1]
            va = funcs[i]['va'] + d2
            if va in tset and va not in used and _exact_at(funcs[i], va):
                acc[i] = (va, 'order')
                used.add(va)
                hi_k -= 1
            else:
                break
        ours = ours[lo_k:hi_k]
        theirs = [va for va in theirs if va not in used]
        if not ours or len(ours) != len(theirs):
            continue
        how = 'slot' if d1 == d2 else 'slot-shift'
        if len(ours) == 1:
            acc[ours[0]] = (theirs[0], how)
            continue
        rszs = [R.all_starts.get(va) or R.size.get(va) or 0 for va in theirs]
        oszs = [funcs[i]['size'] for i in ours]
        if all(_sz_ok(o, r) for o, r in zip(oszs, rszs)):
            for i, va in zip(ours, theirs):
                acc[i] = (va, how)
        else:
            # Multi-function gap with swapped/rotated source order: accept only a unique tight size bijection
            cands = [[va for va, r in zip(theirs, rszs) if _sz_ok(o, r, 1.25, 32)] for o in oszs]
            if all(len(c) == 1 for c in cands) and len({c[0] for c in cands}) == len(ours):
                for i, c in zip(ours, cands):
                    acc[i] = (c[0], 'slot-size')
    tu_at = collections.defaultdict(list)
    for i, (va, how) in acc.items():
        if funcs[i]['src'] == 'lib' and how == 'exact':
            tu_at[(funcs[i]['lib'], funcs[i]['tu'])].append(va)
    for i, f in enumerate(funcs):
        if i in acc or f['src'] != 'lib' or not H[i] or f['size'] < NEAR_MIN:
            continue
        at = sorted(tu_at.get((f['lib'], f['tu']), ()))
        if not at:
            continue
        m = [x for x in H[i] if any(abs(x - a) <= NEAR for a in at[max(0, bisect.bisect_left(at, x) - 1):][:2])]
        if len(m) == 1:
            acc[i] = (m[0], 'near')
    return [(va, funcs[i], how) for i, (va, how) in acc.items()], H


# ---------------------------------------------------------------- maps

def read_rows(path):
    head, rows = [], collections.OrderedDict()
    for line in open(path, errors='replace'):
        if line.startswith('#'):
            head.append(line.rstrip('\n'))
            continue
        f = line.rstrip('\n').split('\t')
        if len(f) < 3 or not f[0].startswith('0x'):
            continue
        while len(f) < 6:
            f.append('')
        rows.setdefault(int(f[0], 16), []).append(f)
    return head, rows


def keyset(f, namer):
    ks = set(f['keys'])
    if f.get('uname') and not f['keys']:
        ks.add(wm.canon(f['uname']))
    return ks


def same_name(f, oldk):
    """Our function carries one of the old labels' names: same key, or for a static we could only name
    from the PDB (no parameters), the same qualified name."""
    if set(f['keys']) & oldk:
        return True
    return not f['keys'] and _q(wm.canon(f['uname'])) in {_q(wm.bare(k)) for k in oldk}


def win_path(mod):
    if mod in EXTRA_WIN:
        return f'{bmscfg.WIN_ROOT}/{EXTRA_WIN[mod]}'
    return bmscfg.win(mod)


def _head_desc():
    parts = []
    for fn, label in (('WIN_R1_HEAD.txt', 'bms-win-r1'), ('WIN_R2_HEAD.txt', 'bms-win-r2')):
        p = os.path.join(IN, fn)
        if os.path.exists(p):
            parts.append(f'{label} {open(p).read().strip()}')
    return ' + '.join(parts) or 'bms-win'


def build(mod, libs, namer, log):
    dll = win_path(mod)
    old = os.path.join(MAPS, f'{mod}.win.map')
    has_old = os.path.exists(old)
    R = wm.Retail(dll, [old] if has_old else [], namer)
    head, rows = read_rows(old) if has_old else ([], collections.OrderedDict())
    funcs = []
    if mod in PE and os.path.exists(os.path.join(IN, PE[mod])):
        _, pf = pe_funcs(os.path.join(IN, PE[mod]), namer)
        funcs += pf
    else:
        funcs += libs
    acc, H = resolve(R, funcs)
    claims = collections.defaultdict(list)
    for va, f, how in acc:
        claims[va].append((f, how))
    final, conflicts = {}, []
    for va, lst in claims.items():
        byk = {}
        for f, how in lst:
            k = tuple(sorted(keyset(f, namer)))
            if k not in byk or (byk[k][0]['src'] == 'lib' and f['src'] == 'pe'):
                byk[k] = (f, how)
        if len(byk) == 1:
            final[va] = next(iter(byk.values()))
            continue
        oldk = R.key_at.get(va, set())
        agree = [v for v in byk.values() if same_name(v[0], oldk)]
        if len(agree) == 1:
            final[va] = agree[0]
        else:
            conflicts.append((va, [v[0].get('name') or v[0]['uname'] for v in byk.values()]))
    where = collections.defaultdict(set)
    for va, (f, how) in final.items():
        if f['keys'] and not f.get('local') and not THUNK.match(f.get('name') or ''):
            for k in f['keys']:
                where[k].add(va)
    ch = collections.Counter()
    changes = []
    out = collections.OrderedDict((va, [list(r) for r in rs]) for va, rs in rows.items())
    lane = 'win-r2' if mod in WIN_R2_MODS else 'win-r1'
    for va in sorted(final):
        f, how = final[va]
        oldk = R.key_at.get(va, set())
        conf = CONF[(f['src'], how)]
        src = (os.path.basename(PE[mod]) if f['src'] == 'pe' else f['lib']) + ':' + f['tu']
        if how.startswith('slot'):
            ev = f"position: only unmatched function between two {lane} {os.path.basename(PE[mod])} anchors ({how}; ours {f['tu']} {f['size']} B)"
        else:
            ev = f"bytes == {lane if f['src'] == 'pe' else 'win'} {src} ({f['size']} B, relocs masked; {how})"
        cls = 'crt' if f.get('crt') else ''
        if same_name(f, oldk):
            for r in out[va]:
                r[3], r[4], r[5] = str(max(conf, float(r[3] or 0))), f'w2-{f["src"]}-{how}', ev + '; was ' + r[4]
            ch[cls or 'agree'] += 1
            continue
        name = f.get('name')
        if not name:
            ch['no-decorated-name'] += 1
            changes.append((va, 'skip-undecorated', ';'.join(r[1] for r in out.get(va, [])), f['uname'], how))
            continue
        sz = R.size.get(va) or R.all_starts.get(va) or f['size']
        prev = out.get(va)
        if how.startswith('slot') and prev and max(float(r[3] or 0) for r in prev) >= 0.9:
            ch['slot-disagree'] += 1
            changes.append((va, 'slot-disagree', ';'.join(r[1] for r in prev), name, how))
            continue
        kind = 'renamed' if prev else 'new'
        ch[(cls + '-' if cls else '') + kind] += 1
        changes.append((va, kind, ';'.join(r[1] for r in prev or []), name, how))
        out[va] = [[f'0x{va:08x}', name.replace(' ', ''), str(sz), str(conf), f'w2-{f["src"]}-{how}',
                    ev + (('; was ' + ' / '.join(f'{r[1]} ({r[3]} {r[4]})' for r in prev)) if prev else '')]]
    for va in list(out):
        if va in final:
            continue
        keep = []
        for r in out[va]:
            k = namer.key(r[1])
            if k in where and va not in where[k] and not THUNK.match(r[1]):
                ch['dropped'] += 1
                changes.append((va, 'dropped', r[1], 'at ' + ','.join(f'0x{x:x}' for x in sorted(where[k])), ''))
                continue
            keep.append(r)
        if keep:
            out[va] = keep
        else:
            del out[va]
    for va, names in conflicts:
        changes.append((va, 'conflict', ';'.join(r[1] for r in rows.get(va, [])), ' | '.join(names), ''))
    ch['conflict'] = len(conflicts)
    # Apply hand-verified Windows corrections (corrections/w2_hand.tsv)
    hp = os.path.join(HERE, 'corrections', 'w2_hand.tsv')
    if os.path.exists(hp):
        hand_rows = []
        for line in open(hp):
            if line.startswith('#') or not line.strip():
                continue
            f = line.rstrip('\n').split('\t')
            if len(f) >= 4 and f[0] == mod:
                hand_rows.append((int(f[1], 16), f[2], f[3]))
        for hva, hname, hwhy in hand_rows:
            hk = namer.key(hname)
            cur = out.get(hva)
            if cur and any(namer.key(r[1]) == hk and r[4] in ('w2-pe-exact', 'w2-pe-order') for r in cur):
                ch['hand-agree'] += 1
                continue
            for ova in list(out):
                if ova == hva:
                    continue
                keep = [r for r in out[ova] if namer.key(r[1]) != hk]
                if len(keep) != len(out[ova]):
                    ch['hand-moved'] += len(out[ova]) - len(keep)
                    if keep:
                        out[ova] = keep
                    else:
                        del out[ova]
            sz = R.size.get(hva) or R.all_starts.get(hva) or (int(cur[0][2]) if cur else 0)
            ev = f'w2_hand.tsv: {hwhy}' + (('; was ' + ' / '.join(f'{r[1]} ({r[3]} {r[4]})' for r in cur)) if cur else '')
            out[hva] = [[f'0x{hva:08x}', hname, str(sz), '0.99', 'w2-hand', ev]]
            ch['hand'] += 1
            changes.append((hva, 'hand', ';'.join(r[1] for r in cur or []), hname, 'w2-hand'))
    mp = os.path.join(OUTD, f'{mod}.win.map.{TAG}')
    rm = os.path.join(OUTD, f'{mod}.win.retail.map.{TAG}')
    with open(mp, 'w') as fp, open(rm, 'w') as fr:
        fp.write(f'# {dll}\n# ADDR NAME SIZE CONFIDENCE METHOD EVIDENCE (tab separated). {TAG}: .win re-anchored on '
                 f'{_head_desc()} PDBs/libs (bms-symbols-r3 w2.py); '
                 f'w2-* rows are byte-exact against our MSVC 2013 build, names are MSVC decorated unless the old '
                 f'Itanium name has the same key\n')
        fr.write(f'# {dll}\n# ADDR NAME SIZE  (bytematch --retail-map; {TAG})\n')
        for va in sorted(out):
            for r in out[va]:
                fp.write('\t'.join(r[:6]) + '\n')
                fr.write(f'{r[0]} {r[1]} {r[2]}\n')
    own = [f for f in funcs if not f.get('crt')]
    st = dict(module=mod, ours=len(funcs), ours_own=len(own), ours_found=sum(1 for i, f in enumerate(funcs) if H[i]),
              anchored=len(final), methods=dict(collections.Counter(how for f, how in final.values())),
              changes=dict(ch), old_rows=sum(len(v) for v in rows.values()), new_rows=sum(len(v) for v in out.values()))
    os.makedirs(SCR, exist_ok=True)
    with open(os.path.join(SCR, f'{mod}.changes.tsv'), 'w') as fp:
        fp.write('addr\tclass\told\tnew\thow\n')
        for c in sorted(changes):
            fp.write(f'0x{c[0]:08x}\t' + '\t'.join(c[1:]) + '\n')
    log(json.dumps(st))
    return st


def modules():
    mods = [m for m in bmscfg.MODULES if os.path.exists(os.path.join(MAPS, f'{m}.win.map'))]
    for m in EXTRA_WIN:
        if m in PE and os.path.exists(os.path.join(IN, PE[m])) and m not in mods:
            mods.append(m)
    return sorted(mods)


def cmd_build(mods):
    namer = wm.Namer()
    libs = lib_funcs(namer)
    os.makedirs(SCR, exist_ok=True)
    allst = {}
    sp = os.path.join(SCR, 'summary.json')
    if os.path.exists(sp):
        allst = json.load(open(sp))
    for m in mods or modules():
        allst[m] = build(m, libs, namer, lambda s: print(s, flush=True))
        json.dump(allst, open(sp, 'w'), indent=1)


# ---------------------------------------------------------------- checks

class _A:
    min_confidence = 0.0
    no_search = True


def cmd_measure(mods=None):
    """Named exact / strict on our PE/lib objects, through W2_PREV (default 'w2b' or 'win') and W2_TAG."""
    prev_tag = os.environ.get('W2_PREV', 'win')
    rows = []
    pe_list = [m for m in PE if (not mods or m in mods) and os.path.exists(os.path.join(IN, PE[m]))]
    jobs = [(m, [os.path.join(IN, PE[m])]) for m in pe_list]
    if not mods:
        libmods = ['client', 'datacache', 'engine', 'filesystem_stdio', 'GameUI', 'materialsystem', 'server',
                   'shaderapidx9', 'studiorender', 'vphysics', 'vstdlib']
        for lib in ('tier1/Release/tier1.lib', 'mathlib/Release/mathlib.lib'):
            for m in libmods:
                jobs.append((m, [os.path.join(IN, lib)]))
    tot = collections.defaultdict(collections.Counter)
    for m, ours in jobs:
        res = {}
        prev_mp = f'{m}.win.map' if prev_tag == 'win' else f'{m}.win.map.{prev_tag}'
        for tag, mp in ((prev_tag, prev_mp), (TAG, f'{m}.win.map.{TAG}')):
            full_mp = os.path.join(MAPS, mp)
            R, img, r = wm.run(win_path(m), ours, [full_mp] if os.path.exists(full_mp) else [], _A())
            res[tag] = wm.summarize(r)
        what = os.path.basename(ours[0])
        grp = what if what.endswith('.lib') else m
        line = (m, what, res[prev_tag]['named'], res[TAG]['named'], res[prev_tag]['exact'], res[TAG]['exact'],
                res[prev_tag]['strict'], res[TAG]['strict'], res[prev_tag]['funcs'])
        print('%-16s %-18s named %5d -> %5d  exact %5d -> %5d  strict %5d -> %5d  of %d' % line, flush=True)
        rows.append(line)
        for t in (prev_tag, TAG):
            for k in ('named', 'exact', 'strict', 'funcs'):
                tot[(grp, t)][k] += res[t][k]
    os.makedirs(SCR, exist_ok=True)
    json.dump(rows, open(os.path.join(SCR, f'measure_{prev_tag}_to_{TAG}.json'), 'w'), indent=0)
    for (g, t), c in sorted(tot.items()):
        print('%-16s %-4s %s' % (g, t, dict(c)))


def cmd_labels():
    namer = wm.Namer()
    tot = collections.Counter()
    bad = []
    for p in sorted(glob.glob(os.path.join(LABELS, 'labels_*.txt'))):
        mod = re.search(r'labels_(.*)\.txt', p).group(1)
        _, rows = read_rows(os.path.join(OUTD, f'{mod}.win.map.{TAG}'))
        for line in open(p):
            m = re.match(r'\s+(0x[0-9a-f]+) (.*?)\s+-> (.*)$', line)
            if not m:
                continue
            va, ours = int(m.group(1), 16), m.group(3).strip()
            new = [r[1] for r in rows.get(va, [])]
            ok_key = namer.key(ours) if not ours.startswith('`') else wm.canon(ours)
            nk = {namer.key(n) for n in new}
            meth = {r[4] for r in rows.get(va, [])}
            ok = bool(nk) and (ok_key in nk or any(x.startswith('w2-') for x in meth))
            tot[(mod, ok)] += 1
            if not ok:
                bad.append((mod, m.group(1), m.group(2), ours, new))
    for k, v in sorted(tot.items()):
        print(k, v)
    for b in bad:
        print('NOT FIXED', *b)


if __name__ == '__main__':
    a = sys.argv[1:]
    if not a or a[0] == 'build':
        cmd_build(a[1:])
    elif a[0] == 'measure':
        cmd_measure(a[1:])
    elif a[0] == 'labels':
        cmd_labels()
