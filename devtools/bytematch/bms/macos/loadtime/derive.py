#!/usr/bin/env python3
"""Lane bms-r13-loadtime: the files a map load will read, derived from the map alone (prototype of the engine's
pre-load prefetch list). Reads the retail VPKs directly (read only).

usage: derive.py <map> [--out list.tsv]
Prints counts and bytes per kind; --out writes store, archive, offset, size, path for each file found.
"""
import re
import struct
import sys
import zipfile
import io
from pathlib import Path

DEPOT = Path('/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362891/26768221')
STORES = ['bms/bms_maps', 'bms/bms_materials', 'bms/bms_models', 'bms/bms_textures', 'bms/bms_misc',
          'bms/bms_sounds_misc', 'bms/bms_sound_vo_english', 'hl2/hl2_materials', 'hl2/hl2_models', 'hl2/hl2_textures', 'hl2/hl2_misc', 'hl2/hl2_sounds_misc']


def read_cstr(f):
    b = bytearray()
    while True:
        c = f.read(1)
        if c in (b'\0', b''):
            return b.decode('latin-1')
        b += c


class VPK:
    def __init__(self, base):
        self.base = base
        self.files = {}
        path = DEPOT / (base + '_dir.vpk')
        with open(path, 'rb') as f:
            sig, ver, tree = struct.unpack('<III', f.read(12))
            if ver == 2:
                f.read(16)
            self.hdr = (12 if ver == 1 else 28) + tree
            while True:
                ext = read_cstr(f)
                if not ext:
                    break
                while True:
                    d = read_cstr(f)
                    if not d:
                        break
                    while True:
                        n = read_cstr(f)
                        if not n:
                            break
                        crc, pre, arc, off, ln, term = struct.unpack('<IHHIIH', f.read(18))
                        pdata = f.read(pre)
                        full = ((d.strip() + '/') if d.strip() else '') + n + '.' + ext
                        self.files[full.lower()] = (arc, off, ln, pdata)

    def read(self, name):
        arc, off, ln, pre = self.files[name]
        if arc == 0x7fff:
            p, off = DEPOT / (self.base + '_dir.vpk'), off + self.hdr
        else:
            p = DEPOT / ('%s_%03d.vpk' % (self.base, arc))
        with open(p, 'rb') as f:
            f.seek(off)
            return pre + f.read(ln)


def norm(p):
    p = p.replace('\\', '/').lower().strip()
    p = re.sub(r'/+', '/', p)
    return p.lstrip('/')


class Content:
    def __init__(self):
        self.vpks = [VPK(b) for b in STORES if (DEPOT / (b + '_dir.vpk')).exists()]
        self.pak = {}

    def find(self, name):
        name = norm(name)
        if name in self.pak:
            return ('pak', name)
        for v in self.vpks:
            if name in v.files:
                return (v, name)
        return None

    def read(self, name):
        hit = self.find(name)
        if not hit:
            return None
        if hit[0] == 'pak':
            return self.pak[hit[1]]
        return hit[0].read(hit[1])


def tokens(text):
    for m in re.finditer(r'"([^"]*)"|([^\s"{}]+)|([{}])', text):
        yield m.group(1) if m.group(1) is not None else (m.group(2) or m.group(3))


def vmt_refs(text):
    """Texture-like values and patch includes of a VMT."""
    text = re.sub(r'//[^\n]*', '', text)
    toks = list(tokens(text))
    tex, inc = [], []
    for k, v in zip(toks, toks[1:]):
        if k in '{}' or v in '{}':
            continue
        kl = k.lower()
        if kl == 'include':
            inc.append(v)
        elif kl.startswith('$') or kl.startswith('%'):
            if re.match(r'^[\w\-./\\ ]+$', v) and not re.match(r'^[\d.\- ]+$', v):
                tex.append((kl[1:], v))
    return tex, inc


def mdl_refs(data):
    if len(data) < 344 or data[:4] != b'IDST':
        return [], [], []
    def i(o):
        return struct.unpack_from('<i', data, o)[0]
    def s(o):
        e = data.find(b'\0', o)
        return data[o:e].decode('latin-1')
    nt, ti, nc, ci = i(204), i(208), i(212), i(216)
    texs = [s(ti + k * 64 + i(ti + k * 64)) for k in range(nt) if 0 < ti + k * 64 < len(data)]
    cds = [s(i(ci + k * 4)) for k in range(nc)]
    ni, ii = i(336), i(340)
    incs = [s(ii + k * 8 + i(ii + k * 8 + 4)) for k in range(ni)]
    # keyvalues (studiohdr_t 312/316): prop_data's "break" gib models and the like
    kvi, kvn = i(312), i(316)
    if 0 < kvi and 0 < kvn and kvi + kvn <= len(data):
        kv = data[kvi:kvi + kvn].decode('latin-1').lower()
        incs += re.findall(r'"([^"]+\.mdl)"', kv)
    return texs, cds, incs


def derive(mapname, content):
    bsp_name = 'maps/%s.bsp' % mapname
    bsp = content.read(bsp_name)
    want = {bsp_name}
    lump = lambda n: struct.unpack_from('<iiii', bsp, 8 + 16 * n)
    off, ln, _, _ = lump(40)
    zf = zipfile.ZipFile(io.BytesIO(bsp[off:off + ln]))
    for zi in zf.infolist():
        content.pak[norm(zi.filename)] = zf.read(zi)
    off, ln, _, _ = lump(43)
    sdata = bsp[off:off + ln]
    off2, ln2, _, _ = lump(44)
    mats = set()
    for k in range(ln2 // 4):
        o = struct.unpack_from('<i', bsp, off2 + 4 * k)[0]
        mats.add(sdata[o:sdata.find(b'\0', o)].decode('latin-1'))
    models = set()
    off, ln, _, _ = lump(35)
    n = struct.unpack_from('<i', bsp, off)[0]
    for k in range(n):
        gid, flags, ver, goff, glen = struct.unpack_from('<4sHHii', bsp, off + 4 + 16 * k)
        if gid == b'prps':
            cnt = struct.unpack_from('<i', bsp, goff)[0]
            for j in range(cnt):
                nm = bsp[goff + 4 + 128 * j: goff + 4 + 128 * (j + 1)].split(b'\0')[0].decode('latin-1')
                models.add(nm)
    off, ln, _, _ = lump(0)
    ents = bsp[off:off + ln].decode('latin-1')
    for sky in re.findall(r'"skyname"\s+"([^"]+)"', ents):
        for side in ('rt', 'bk', 'lf', 'ft', 'up', 'dn'):
            mats.add('skybox/%s%s' % (sky, side))
            mats.add('skybox/%s_hdr%s' % (sky, side))
    for v in re.findall(r'"[^"]*"\s+"([^"]+)"', ents):
        vl = v.lower()
        if vl.endswith('.mdl'):
            models.add(v)
        elif vl.endswith('.vmt') or vl.endswith('.spr'):
            mats.add(re.sub(r'\.(vmt|spr)$', '', v))
    done_m, done_t = set(), set()

    def material(m):
        m = norm(m)
        if m.startswith('materials/'):
            m = m[10:]
        m = re.sub(r'\.vmt$', '', m)
        if m in done_m:
            return
        done_m.add(m)
        name = 'materials/%s.vmt' % m
        data = content.read(name)
        if data is None:
            return
        want.add(name)
        tex, inc = vmt_refs(data.decode('latin-1'))
        for key, t in tex:
            t = norm(t)
            t = re.sub(r'\.vtf$', '', t)
            if content.find('materials/%s.vtf' % t):
                want.add('materials/%s.vtf' % t)
                cand = 'materials/%s_hotfix_%s_generated.vtf' % (t, key)
                if content.find(cand):
                    want.add(cand)
            cand = 'materials/%s_hotfix_%s_generated.vtf' % (m, key)
            if content.find(cand):
                want.add(cand)
        for i in inc:
            material(i)

    for m in mats:
        material(m)
    pending = list(models)
    seenmdl = set()
    while pending:
        mdl = norm(pending.pop())
        if mdl in seenmdl or not mdl.endswith('.mdl'):
            continue
        seenmdl.add(mdl)
        data = content.read(mdl)
        if data is None:
            continue
        want.add(mdl)
        base = mdl[:-4]
        for ext in ('.vvd', '.dx90.vtx', '.phy', '.ani'):
            if content.find(base + ext):
                want.add(base + ext)
        # the .phy's break sections: the gib and ragdoll models a breakable prop precaches
        phy = content.read(base + '.phy')
        if phy:
            for sec in re.findall(r'break\s*\{([^}]*)\}', phy.decode('latin-1').lower()):
                for g in re.findall(r'"(?:model|ragdoll)"\s+"([^"]+)"', sec):
                    g = norm(g)
                    if not g.startswith('models/'):
                        g = 'models/' + g
                    if not g.endswith('.mdl'):
                        g += '.mdl'
                    pending.append(g)
        texs, cds, incs = mdl_refs(data)
        for t in texs:
            for cd in cds:
                if content.find('materials/%s.vmt' % norm(cd + '/' + t)):
                    material(norm(cd + '/' + t))
                    break
        pending.extend(incs)
    return want, mats, seenmdl


def main():
    a = sys.argv[1:]
    if not a:
        sys.exit(__doc__)
    c = Content()
    want, mats, models = derive(a[0], c)
    by = {}
    rows = []
    for w in sorted(want):
        hit = c.find(w)
        if not hit or hit[0] == 'pak':
            continue
        v = hit[0]
        arc, off, ln, pre = v.files[w]
        rows.append((v.base, arc, off, ln, w))
        k = w.rsplit('.', 1)[-1]
        by.setdefault(k, [0, 0])
        by[k][0] += 1
        by[k][1] += ln
    print('%s: %d materials named, %d models, %d files in VPKs, %.0f MB' % (a[0], len(mats), len(models), len(rows),
          sum(r[3] for r in rows) / 1e6))
    for k, v in sorted(by.items(), key=lambda kv: -kv[1][1]):
        print('  %-6s %5d files %7.1f MB' % (k, v[0], v[1] / 1e6))
    lines = set()
    for b, arc, off, ln, w in rows:
        for l in range(off >> 20, (off + max(ln, 1) - 1 >> 20) + 1):
            lines.add((b, arc, l))
    print('  1 MiB lines: %d (%.0f MB)' % (len(lines), len(lines) * 1.048576))
    if '--out' in a:
        with open(a[a.index('--out') + 1], 'w') as f:
            for r in rows:
                f.write('%s\t%d\t%d\t%d\t%s\n' % r)


if __name__ == '__main__':
    main()
