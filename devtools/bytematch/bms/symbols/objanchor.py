"""Exact-byte anchors from compiled COFF objects and .lib archives (relocated fields masked).

Every code section is compared at discovered function starts of the retail PE. A hit names every
function symbol inside that section (non-/Gy CRT sections hold several functions)."""
import collections, glob, os, struct

WS = '/Volumes/Storage/sco/byte-match-survey/windows-scratch'
LIBS = [f'{WS}/vs2013/VC/lib/libcmt.lib',
        f'{WS}/ex/vc_libraryDesktop_x86/Program Files/Microsoft Visual Studio 12.0/VC/lib/libcmt.lib',
        f'{WS}/vs2013/VC/lib/libcpmt.lib']
OBJ_DIRS = [f'{WS}/out_tier1'] + sorted(glob.glob(os.path.join('/Volumes/Storage/sco/byte-match-survey/symbols',
                                                                'msvc', 'out', '*')))
REL_SIZE = {6: 4, 7: 4, 0x14: 4, 0xB: 4, 0xA: 2, 0x9: 4}


def parse_coff_bytes(d, label):
    if len(d) < 20:
        return []
    machine, nsec, ts, symptr, nsym, opt, ch = struct.unpack_from('<HHIIIHH', d, 0)
    if machine != 0x14c or nsec == 0 or symptr == 0:
        return []
    strtab = symptr + nsym * 18

    def name_of(raw):
        if raw[:4] == b'\0\0\0\0':
            off = struct.unpack_from('<I', raw, 4)[0]
            e = d.index(b'\0', strtab + off)
            return d[strtab + off:e].decode('latin-1')
        return raw.rstrip(b'\0').decode('latin-1')

    secs = []
    for i in range(nsec):
        o = 20 + opt + i * 40
        nm = d[o:o + 8]
        vs, va, size, ptr, rptr, lptr, nrel, nln, chr_ = struct.unpack_from('<IIIIIIHHI', d, o + 8)
        relocs = [struct.unpack_from('<IIH', d, rptr + r * 10) for r in range(nrel)]
        secs.append(dict(size=size, data=d[ptr:ptr + size] if ptr else b'', relocs=relocs, chr=chr_))
    fsyms = collections.defaultdict(list)
    i = 0
    while i < nsym:
        o = symptr + i * 18
        val, secno, typ, cls, naux = struct.unpack_from('<IhHBB', d, o + 8)
        if secno > 0 and cls in (2, 3) and ((typ >> 4) == 2 or cls == 2):
            nm = name_of(d[o:o + 8])
            if not nm.startswith(('$', '.', '__unwind', '__ehhandler', '__catch')) or nm.startswith('__ehhandler'):
                fsyms[secno].append((val, nm, cls == 2))
        i += 1 + naux
    out = []
    for idx, s in enumerate(secs, 1):
        if not (s['chr'] & 0x20) or s['size'] < 6 or not s['data']:
            continue
        syms = sorted(set(fsyms.get(idx, [])))
        if not syms:
            continue
        mask = bytearray(b'\1' * s['size'])
        for va, si, ty in s['relocs']:
            for k in range(va, min(va + REL_SIZE.get(ty, 4), s['size'])):
                mask[k] = 0
        out.append(dict(src=label, data=s['data'], mask=bytes(mask), syms=syms))
    return out


def iter_lib(path):
    d = open(path, 'rb').read()
    assert d[:8] == b'!<arch>\n'
    o = 8
    longnames = b''
    seen = set()
    while o + 60 <= len(d):
        hdr = d[o:o + 60]
        name = hdr[:16].decode('latin-1').strip()
        size = int(hdr[48:58].decode().strip())
        body = d[o + 60:o + 60 + size]
        if name == '//':
            longnames = body
        elif name not in ('/', '') and not name.startswith('/ ') and name != '/':
            if name.startswith('/') and name[1:].isdigit():
                k = int(name[1:])
                name = longnames[k:longnames.index(b'\0', k) if b'\0' in longnames[k:] else len(longnames)].decode('latin-1')
                name = name.rstrip('/\n')
            if body[:2] == b'\x4c\x01':
                key = (name, len(body))
                if key not in seen:
                    seen.add(key)
                    yield name, body
        o += 60 + size + (size & 1)


def load_sections():
    secs = []
    for lib in LIBS:
        if os.path.exists(lib):
            for name, body in iter_lib(lib):
                secs += parse_coff_bytes(body, os.path.basename(lib) + ':' + name.rsplit('\\', 1)[-1])
    seen = set()
    for dd in OBJ_DIRS:
        tag = 'sdk-tier1' if dd.endswith('out_tier1') else 'msvc-' + os.path.basename(dd)
        for p in sorted(glob.glob(f'{dd}/*.obj')):
            for s in parse_coff_bytes(open(p, 'rb').read(), tag + ':' + os.path.basename(p)):
                k = (s['data'], s['mask'], tuple(n for _, n, _ in s['syms']))
                if k not in seen:
                    seen.add(k)
                    secs.append(s)
    return secs


STATIC_LIBS = {'tier1', 'mathlib', 'tier2', 'tier3', 'bitmap', 'vtf', 'dmxloader', 'appframework',
               'matsys_controls', 'vgui_controls'}


def allowed_for(module):
    def ok(src):
        tag = src.split(':', 1)[0]
        return (tag.startswith(('libcmt', 'libcpmt')) or tag == 'sdk-tier1' or
                (tag.startswith('msvc-') and (tag[5:] in STATIC_LIBS or tag[5:] == module)))
    return ok


def match(W, secs, min_fixed=10, allowed=None):
    """Return {addr: (decorated_name, src, section_size, ambiguous)} for exact masked hits at W function starts.
    ambiguous: the bytes occur at several addresses, or differently named sections hit this address."""
    if allowed:
        secs = [s for s in secs if allowed(s['src'])]
    names_at = collections.defaultdict(set)
    tlo = W.tlo
    text = W.text['data']
    by4 = collections.defaultdict(list)
    for a in W.fstarts:
        by4[text[a - tlo:a - tlo + 4]].append(a)
    hits = {}
    for s in secs:
        n = len(s['data'])
        if sum(s['mask']) < min_fixed:
            continue
        runs, k = [], 0
        while k < n:
            if s['mask'][k]:
                j = k
                while j < n and s['mask'][j]:
                    j += 1
                runs.append((k, s['data'][k:j]))
                k = j
            else:
                k += 1
        cands = by4.get(s['data'][:4], []) if s['mask'][:4] == b'\1\1\1\1' else W.fstarts
        found = [a for a in cands if all(text[a - tlo + o:a - tlo + o + len(b)] == b for o, b in runs)]
        if not found:
            continue
        for a in found:
            for off, nm, glob_ in s['syms']:
                names_at[a + off].add(nm)
                prev = hits.get(a + off)
                if prev is None or n > prev[2]:
                    hits[a + off] = (nm, s['src'], n, len(found) > 1)
    for a, (nm, src, n, amb) in list(hits.items()):
        hits[a] = (nm, src, n, amb or len(names_at[a]) > 1, sorted(names_at[a]))
    return hits
