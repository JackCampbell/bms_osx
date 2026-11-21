"""Round-3 post-pass: lane corrections, thunk names, .r3 maps and the diff against the published maps.

usage: python r3post.py <module>... | all   [--no-publish]

Input: the staged round-3 rows ($WORK/out/<mod>.lnx.json from `r3run.py lnx`). Steps:
 1. lane corrections (corrections/*.fix, *.bytes.map, hand.tsv): the name goes to that address at 0.99
    (method lane-fix:<file>) and leaves every other address; '-' removes a published label known wrong.
    Disagreements with byte-proven round-3 names are listed (conflicts) and the correction still wins.
 2. this-adjusting thunks (`sub/add $N,4(%esp); jmp target`, bms-render's thunknames.py) get
    _ZThn<N>_<target> from their jump target's name (method r3-thunk, confidence min(target, 0.97)).
 3. <mod>.lnx.map.r3 / <mod>.lnx.retail.map.r3 next to the published maps (suffix from $R3_TAG, default r3); $WORK/out-r3/<mod>.lnx.json;
    diff/<mod>.tsv.gz (every address whose label changed) and diff/summary.json in this directory."""
import collections, glob, gzip, json, os, re, struct, sys
import r3env
import bmscfg
from elftools.elf.elffile import ELFFile

HERE = r3env.HERE
STAGE = os.environ['BMS_SYMBOLS_OUT']
OUT3 = os.path.join(r3env.WORK, 'out-r3')
PUB = r3env.PUBLISHED
PROVEN = ('cref-exact', 'cref-canon', 'cref-exact-order', 'r3-thunk', 'lane-fix', 'srv-twin', 'srv-pool', 'symbol')
CORR_MOD = {'render-shaderapidx9.fix': 'shaderapidx9', 'render-libtogl.fix': 'libtogl',
            'render-stdshader_dbg.fix': 'stdshader_dbg', 'render-stdshader_dx9.fix': 'stdshader_dx9',
            'render-gb-stdshader_dx9.fix': 'stdshader_dx9', 'dedicated-launcher.bytes.map': 'launcher',
            'dedicated-filesystem_stdio.bytes.map': 'filesystem_stdio'}
# Bulk byte-proven exports from older objects (bms-dedicated f126ca86): they fill gaps but don't override
# a byte-proven round-3 name (e.g. their `_GLOBAL__I_a` initializers predate the current build flags).
BULK = '.bytes.map'
TAG = os.environ.get('R3_TAG', 'r3')          # map suffix: .lnx.map.<TAG> / .lnx.retail.map.<TAG>
TIER = lambda c: 'high' if c >= 0.9 else 'medium' if c >= 0.7 else 'low'


def norm(n):
    """Name identity for the diff: C1/C2 and D1/D2 aliases, GCC clone numbers ignored."""
    n = re.sub(r'([CD])[12](E|I)', r'\1x\2', n or '')
    return re.sub(r'\.(part|isra|constprop|cold|clone)\.\d+', r'.\1', n)


CDTOR = re.compile(r'([CD])([12])(E|I)')


def aliases(n):
    """The name plus its complete/base ctor or dtor twin (C1/C2, D1/D2): objects carry both symbols at
    one address, so a map row with only one leaves the other unnamed for the matcher."""
    m = list(CDTOR.finditer(n))
    if len(m) != 1 or not n.startswith(('_ZN', '_ZTh', '_ZTv')):
        return [n]
    x = m[0]
    return [n, n[:x.start(2)] + ('1' if x.group(2) == '2' else '2') + n[x.end(2):]]


def proven(r):
    return bool(r.get('name')) and r.get('method', '').startswith(PROVEN) and r.get('confidence', 0) >= 0.95


def corrections(mod):
    """[(addr, name or None, source)] in application order (fix files, byte maps, then hand.tsv); within a
    file the last line for an address wins (as in bms-render's mergemap.py)."""
    out = []
    for p in sorted(glob.glob(os.path.join(HERE, 'corrections', '*'))):
        b = os.path.basename(p)
        if CORR_MOD.get(b) != mod:
            continue
        last = {}
        for line in open(p):
            f = line.split('#', 1)[0].split()
            if len(f) >= 2 and f[0].startswith('0x'):
                last[int(f[0], 16)] = f[1]
        out += [(a, n, b) for a, n in last.items()]
    for line in open(os.path.join(HERE, 'corrections', 'hand.tsv')):
        if line.startswith('#') or not line.strip():
            continue
        m, a, n, src = line.rstrip('\n').split('\t')[:4]
        if m == mod:
            out.append((int(a, 16), None if n == '-' else n, 'hand.tsv: ' + src))
    return out


def text_of(path):
    e = ELFFile(open(path, 'rb'))
    t = e.get_section_by_name('.text')
    return t.data(), t['sh_addr']


def thunk(data, base, a, size):
    b = data[a - base:a - base + size]
    if len(b) < 7:
        return None
    if b[:4] == b'\x81\x6c\x24\x04':
        adj, k = struct.unpack('<i', b[4:8])[0], 8
    elif b[:4] == b'\x83\x6c\x24\x04':
        adj, k = struct.unpack('<b', b[4:5])[0], 5
    elif b[:4] == b'\x81\x44\x24\x04':
        adj, k = -struct.unpack('<i', b[4:8])[0], 8
    elif b[:4] == b'\x83\x44\x24\x04':
        adj, k = -struct.unpack('<b', b[4:5])[0], 5
    else:
        return None
    if k + 2 <= len(b) and b[k] == 0xeb and k + 2 == len(b.rstrip(b'\x90')):
        return adj, a + k + 2 + struct.unpack('<b', b[k + 1:k + 2])[0]
    if k + 5 <= len(b) and b[k] == 0xe9:
        return adj, a + k + 5 + struct.unpack('<i', b[k + 1:k + 5])[0]
    return None


def load_old(mod):
    old = {}
    p = os.path.join(PUB, f'{mod}.lnx.map')
    for line in open(p):
        f = line.rstrip('\n').split('\t')
        if len(f) >= 5 and f[0].startswith('0x'):
            old[int(f[0], 16)] = (f[1], float(f[3]), f[4])
    return old


def set_name(r, name, conf, method, ev):
    if r.get('name') and r['name'] != name:
        ev = ev + [f'round-3 pipeline said {r["name"]} ({r.get("method")}, {r.get("confidence")})']
    r.update(name=name, confidence=conf, tier=TIER(conf), method=method, evidence=ev)
    r.pop('hint', None)
    r.pop('demangled', None)


def post(mod):
    rows = json.load(open(os.path.join(STAGE, f'{mod}.lnx.json')))
    data, base = text_of(bmscfg.lnx(mod))
    pad15 = b'\xeb\x0d' + b'\x90' * 13
    st = collections.Counter()
    kept = []
    for r in rows:
        a = int(r['address'], 16)
        if r['size'] == 15 and data[a - base:a - base + 15] == pad15:
            st['align-pad-dropped'] += 1
            continue
        kept.append(r)
    rows = kept
    by = {int(r['address'], 16): r for r in rows}
    conflicts = []
    # 1. corrections
    for a, n, src in corrections(mod):
        r = by.get(a)
        if r is None:
            st['corr-no-function'] += 1
            conflicts.append(dict(addr=f'{a:#x}', correction=n, source=src, round3=None, why='no function here'))
            continue
        if n is None:
            if r.get('name'):
                r['hint'] = dict(name=r.pop('name'), method=r.pop('method'), confidence=r.pop('confidence'))
                r.pop('tier', None)
                r['evidence'] = list(r.get('evidence', [])) + [f'label removed by {src}']
            st['corr-removed'] += 1
            continue
        if r.get('name') and norm(r['name']) == norm(n):
            st['corr-agrees'] += 1
            if r['name'] != n or (src.startswith('hand.tsv') and r.get('confidence', 0) < 0.99):
                set_name(r, n, max(r.get('confidence', 0), 0.99), 'lane-fix:' + src.split(':')[0], [f'name from {src}'])
            continue
        if src.endswith(BULK) and (proven(r) or any(r2.get('name') == n and proven(r2) for r2 in by.values())):
            st['corr-bulk-skipped'] += 1
            continue
        if proven(r):
            conflicts.append(dict(addr=f'{a:#x}', correction=n, source=src, round3=r['name'],
                                  round3_method=r['method'], why='byte-proven round-3 name differs'))
        st['corr-applied'] += 1
        for b2, r2 in by.items():
            if b2 != a and r2.get('name') == n:
                r2['hint'] = dict(name=r2.pop('name'), method=r2.pop('method'), confidence=r2.pop('confidence'))
                r2.pop('tier', None)
                r2['evidence'] = list(r2.get('evidence', [])) + [f'name moved to {a:#x} by {src}']
                st['corr-moved-away'] += 1
        set_name(r, n, 0.99, 'lane-fix:' + src.split(':')[0], [f'name from {src}'])
    # 2. thunks
    for a in sorted(by):
        r = by[a]
        if r.get('method', '').startswith('lane-fix'):
            continue
        t = thunk(data, base, a, r['size'])
        if not t:
            continue
        tr = by.get(t[1])
        if not tr or not tr.get('name', '').startswith('_ZN') or tr['name'].startswith('_ZTh'):
            st['thunk-target-unnamed'] += 1
            continue
        n = f'_ZThn{t[0]}_{tr["name"][2:]}'
        if r.get('name') == n:
            st['thunk-same'] += 1
            continue
        st['thunk-renamed' if r.get('name') else 'thunk-added'] += 1
        set_name(r, n, round(min(tr['confidence'], 0.97), 3), 'r3-thunk',
                 [f'this-adjusting thunk (adjust {t[0]}) jumping to {t[1]:#x} {tr["name"]} ({tr["method"]})'])
    # 3. outputs
    os.makedirs(OUT3, exist_ok=True)
    json.dump(rows, open(os.path.join(OUT3, f'{mod}.lnx.json'), 'w'), indent=0)
    target = bmscfg.lnx(mod)
    # With a virtual base (every vgui panel) C1/C2 and D1/D2 are separate functions, so no alias where
    # the twin has its own address.
    home = collections.defaultdict(set)
    for r in rows:
        if r.get('name'):
            home[r['name'].replace('#', '_')].add(r['address'])
    if '--no-publish' not in sys.argv:
        with open(os.path.join(PUB, f'{mod}.lnx.map.{TAG}'), 'w') as fp, \
                open(os.path.join(PUB, f'{mod}.lnx.retail.map.{TAG}'), 'w') as fr:
            fp.write(f'# {target}\n# round 3 (bms-symbols-r3, {TAG}): ADDR NAME SIZE CONFIDENCE METHOD EVIDENCE (tab separated)\n')
            fr.write(f'# {target}\n# round 3 (bms-symbols-r3, {TAG}): ADDR NAME SIZE  (bytematch --retail-map)\n')
            for r in rows:
                if r.get('name'):
                    nm = r['name'].replace('#', '_')
                    ev = '; '.join(r.get('evidence', [])).replace('\t', ' ').replace('\n', ' ')
                    for k, a in enumerate(aliases(nm)):
                        if k and home.get(a, {r['address']}) != {r['address']}:
                            st['alias-skipped'] += 1
                            continue
                        e = ev if not k else f'{nm} alias (GCC emits both at one address)'
                        fp.write(f"{r['address']}\t{a}\t{r['size']}\t{r['confidence']}\t{r['method']}\t{e}\n")
                        fr.write(f"{r['address']} {a} {r['size']}\n")
    return diff(mod, rows, st, conflicts)


def diff(mod, rows, st, conflicts):
    old = load_old(mod)
    newnames = collections.defaultdict(list)
    for r in rows:
        if r.get('name'):
            newnames[norm(r['name'])].append(int(r['address'], 16))
    c = collections.Counter()
    cb = collections.Counter()
    by_tier = collections.Counter()
    lines = []
    own = [r for r in rows if not r.get('third_party')]
    for r in own:
        a = int(r['address'], 16)
        o = old.get(a)
        n = r.get('name')
        if o and n and norm(o[0]) == norm(n):
            k = 'same' if o[0] == n else 'same-clone-number'
        elif o and n and o[2] == 'symbol' and r.get('method') == 'symbol':
            k = 'same-symbol-alias'
        elif o and n:
            k = 'renamed-proven' if proven(r) else 'renamed'
        elif n:
            k = 'added-proven' if proven(r) else 'added'
        elif o:
            elsewhere = [b for b in newnames.get(norm(o[0]), []) if b != a]
            k = 'dropped-name-moved' if elsewhere else 'dropped'
            if 'label removed by' in ' '.join(r.get('evidence', [])):
                k = 'dropped-by-correction'
        else:
            continue
        c[k] += 1
        cb[k] += r['size']
        if o and proven(r):
            by_tier[f'{TIER(o[1])}:{"agree" if k.startswith("same") else "wrong"}'] += 1
        if not k.startswith('same'):
            lines.append('\t'.join([r['address'], str(r['size']), k, o[0] if o else '', f'{o[1]}' if o else '',
                                    o[2] if o else '', n or '', str(r.get('confidence', '')), r.get('method', '')]))
    pct = lambda n, d: round(100 * n / d, 1) if d else 0.0
    ob = sum(r['size'] for r in own)
    old_named_b = sum(r['size'] for r in own if int(r['address'], 16) in old)
    new_named_b = sum(r['size'] for r in own if r.get('name'))
    hi_b = sum(r['size'] for r in own if r.get('name') and r['confidence'] >= 0.9)
    old_hi_b = sum(r['size'] for r in own if int(r['address'], 16) in old and old[int(r['address'], 16)][1] >= 0.9)
    wrong = c['renamed-proven'] + c['dropped-by-correction'] + c['dropped-name-moved']
    s = dict(module=mod, own_funcs=len(own), own_bytes=ob,
             old_named=sum(1 for r in own if int(r['address'], 16) in old), new_named=sum(1 for r in own if r.get('name')),
             old_pct_bytes=pct(old_named_b, ob), new_pct_bytes=pct(new_named_b, ob),
             old_pct_bytes_high=pct(old_hi_b, ob), new_pct_bytes_high=pct(hi_b, ob),
             changed=sum(v for k, v in c.items() if not k.startswith('same') and not k.startswith('added')),
             wrong_proven=wrong, classes=dict(c), class_bytes=dict(cb),
             old_label_check_vs_proven=dict(by_tier), post=dict(st), conflicts=conflicts)
    os.makedirs(os.path.join(HERE, 'diff'), exist_ok=True)
    with gzip.open(os.path.join(HERE, 'diff', f'{mod}.tsv.gz'), 'wt') as fp:
        fp.write('address\tsize\tclass\told_name\told_conf\told_method\tnew_name\tnew_conf\tnew_method\n')
        fp.write('\n'.join(lines) + '\n')
    return s


def main(argv):
    mods = [m for m in argv if not m.startswith('--')]
    if mods == ['all']:
        mods = [m for m in r3env.MODULES if os.path.exists(os.path.join(STAGE, f'{m}.lnx.json'))]
    sp = os.path.join(HERE, 'diff', 'summary.json')
    allst = json.load(open(sp)) if os.path.exists(sp) else {}
    for m in mods:
        s = post(m)
        allst[m] = s
        print(json.dumps({k: s[k] for k in ('module', 'old_named', 'new_named', 'old_pct_bytes', 'new_pct_bytes',
                                            'old_pct_bytes_high', 'new_pct_bytes_high', 'changed', 'wrong_proven',
                                            'classes', 'old_label_check_vs_proven', 'post')}), flush=True)
        if s['conflicts']:
            print('   conflicts:', len(s['conflicts']), s['conflicts'][:3], flush=True)
    json.dump(allst, open(sp, 'w'), indent=1)


if __name__ == '__main__':
    main(sys.argv[1:])
