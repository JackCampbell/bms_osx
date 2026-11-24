#!/usr/bin/env python3
"""bms-ccl-world-a lane tool: the lane's client.so TUs, their retail functions, and the metric.

usage: lane.py list                        TUs of the lane (link, path, functions, bytes)
       lane.py fns <link> [...]             retail functions of TUs (addr size name conf)
       lane.py dis <link|0xaddr> [...]      annotated retail disassembly (rdis.py) of TUs/functions
       lane.py metric [--json out] [--tu link] <objdir|obj.o> [...]
       lane.py diff <obj.o> <symbol-regex> [0xaddr] [lines]
                                            ours vs retail; without an address, the retail function
                                            of the same size in the object's TU that differs least

metric: every retail function of the lane's TUs (manifest-client) is "covered" when a compiled
function of the same size passes linux/fnmatch_named.py's strict_exact() at its address (masked
bytes, call/data targets and literals, retail names from client.lnx.map.r3g). The masked-bytes-only
count is printed next to it ("loose"). Reports covered functions/bytes per TU and in total (the
lane's retail-byte coverage), and how many compiled functions are found anywhere in retail .text.
"""
import argparse, collections, difflib, importlib.util, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
BMS = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(BMS, 'client'))
import fnmatch_client as fm  # noqa: E402
_spec = importlib.util.spec_from_file_location('fnmatch_named', os.path.join(BMS, 'linux', 'fnmatch_named.py'))
fnm = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(fnm)
MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map.r3g'

LIST = '/Volumes/Storage/sco/bms-survey/briefs/crowbar-client-world-a.txt'
MANIFEST = os.path.join(BMS, 'manifest-client', 'client.manifest.json')
# TUs given to the lane after the brief was written: (link, path).
# 210: C_BlackMesaPlayer, from bms-ccl-shared (COMMON.md Lanes, 03:05).
# 24: the client side of bm_playeranimstate, from bms-ccl-shared (COMMON.md Lanes, 04:19).
EXTRA = [(24, 'game/shared/bms/bm_playeranimstate.cpp'), (210, 'game/client/bms/c_bms_player.cpp')]
RETAIL = fm_retail = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so'
# shared files (link 24) also compile for the server; SRV=1 makes diff/diffsum compare against it
SRV_RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'


# Manifest boundary errors: retail functions [first, end) the manifest gives to TU `link` that belong
# to TU `to` (None: a TU outside the lane). (link, first, end, to)
MOVED = [
    # RestartMainSequence up to the anim state's first manifest function: the manifest put them at
    # the end of TU 22 (beam_shared); bms-ccl-shared's tumatch.py moves them to 24 too.
    (22, 0x27e0d0, 0x27f420, 24),
    # CDominationMarker::Init and Shutdown follow TU 2's CSteamID COMDATs: TU 3 constructs that
    # game system (bms-ccl-hud's boundaries.txt agrees).
    (2, 0x23fbb0, 0x23fcf0, 3),
    # C_BlackMesaRootPanel and the dual VGUI root panel accessors (0x3a9e90..0x3aa530) belong to
    # TU 205 (init_0205.cpp, replacing hl2/vgui_rootpanel_hl2.cpp); PrecacheHUDPostProcessingEffects
    # and CBlackMesaViewRender::ResetCrossbowScope (0x3aa530..0x3aa640) belong to TU 206 (bms-ccl-hud).
    (204, 0x3a9e90, 0x3aa530, 205),
    (204, 0x3aa530, 0x3aa640, None),
    # CMusicTrackOperator::IsDone, the pitch-up operator's empty OnDone and the music manager's
    # Name() precede its Init: they open TU 240, not C_MusicTrack's TU.
    (239, 0x3d8a50, 0x3d8ab0, 240),
    # PrecacheHitSounds' PrecacheResources and CBlackMesaHitSounds::Init open TU 241.
    (240, 0x3dd730, 0x3dd8b0, 241),
    # The $dtrail_* material reader and its neighbours follow TU 241's implicit destructors and
    # open TU 242.
    (241, 0x3ddd30, 0x3de080, 242),
    # CDlightManager::LevelInitPreEntity (its vtable slot 4) opens TU 238 (bms-ccl-npc-weapons owns 237).
    (237, 0x3d8100, 0x3d8120, 238),
    # CBlackMesaTeamMenu's destructors, OnCommand, slot 286 and OnKeyCodePressed follow
    # CBlackMesaLoadFadePanel's code and open TU 289 (bms-ccl-hud's boundaries.txt).
    (288, 0x425600, 0x425950, 289),
    # CBlackMesaSpectatorGUI's scheme/update/hint members call TU 283's helpers out of line
    # (283 inlines them into its own functions): they are init-only TU 284's code.
    (283, 0x41ffe0, 0x420710, 284),
    # The deathmatch menu follows the spectator panel's COMDATs: init-only TU 286, laid out like
    # the team menu's TU 289.
    (285, 0x421cd0, 0x423500, 286),
    # CBlackMesaLoadFadePanel's out-of-line members (IsVisible ... the base-object destructor) open
    # TU 288 (bms-ccl-hud): the menus call them out of line, and its D2 is not the deathmatch TU's.
    (285, 0x423500, 0x423b50, None),
    # PrecacheOcclusionTracker's client effect and COcclusionTracker's IAppSystem inlines open TU 265.
    (264, 0x3efa00, 0x3efb20, 265),
    # TU 197 (CBaseWorkshopImporter, sorts before beamdraw.cpp) owns only its factory and
    # ReloadResources. beamdraw.cpp (no static init; bms-client-r2's client_base.vpc file) follows
    # with its CVertexBuilder/CIndexBuilder COMDATs.
    (197, 0x39bc00, 0x3a3350, None),
    # The close-caption Arabic helpers and their CUtlVector<wchar_t> COMDATs follow beamdraw.cpp:
    # one of the init-only TUs 198/199 (no code tells which; counted as 198).
    (197, 0x3a3350, 0x3a4120, 198),
    # ClientModeBlackMesaNormal's first out-of-line members (HudElementKeyInput ... InitViewport)
    # run straight into GetViewModelFOV: TU 200's clientmode file (bms-ccl-hud).
    (197, 0x3a4120, 0x3a4360, None),
    # CHudMultiplayer's out-of-line members (Reset, destructors, ApplySchemeSettings, ShouldDraw, ...)
    # follow CLJHudBootUpSequence::LevelShutdown: they open TU 305 (its vtable, slots 0-20).
    (304, 0x44c090, 0x44ce10, 305),
    # CHudLongJump's ApplySchemeSettings (+ thunk), its slot-22 boot-up virtual and Paint (+ thunk)
    # follow CHudDeathNotice::ShouldDraw: TU 303's (its vtable slots 20-22; bms-ccl-npc-weapons agrees).
    (302, 0x446520, 0x446bf0, 303),
]


def is_padding(code):
    return (len(code) > 2 and code[0] == 0xeb and code[1] == len(code) - 2
            and all(c == 0x90 for c in code[2:]))


def lane_tus(padding=None):
    out = []
    for line in open(LIST):
        m = re.match(r'(\S+)\s+# link (\d+), stub (\S+)', line)
        if m:
            out.append(dict(path=m.group(1), link=int(m.group(2)), stub=m.group(3)))
    out += [dict(path=p, link=l, stub='None') for l, p in EXTRA]
    out.sort(key=lambda t: t['link'])
    cur = {}
    for line in open(os.path.join(HERE, 'paths.txt')):
        if not line.startswith('#') and line.strip():
            l, p = line.split()
            cur[int(l)] = p
    d = json.load(open(MANIFEST))
    by = {t['link_index']: t for t in d['tus']}
    R = fm.load_retail(RETAIL) if padding is None else None
    for t in out:
        t['path'] = cur.get(t['link'], t['path'])
        t['fns'] = [dict(addr=int(f[0], 16), size=f[1], name=f[2], conf=f[3]) for f in by[t['link']]['functions']]
        t['items'] = by[t['link']].get('items', {})
    links = {t['link']: t for t in out}
    for link, lo, hi, to in MOVED:
        src = links[link]['fns'] if link in links else [
            dict(addr=int(f[0], 16), size=f[1], name=f[2], conf=f[3]) for f in by[link]['functions']]
        moved = [f for f in src if lo <= f['addr'] < hi]
        if link in links:
            links[link]['fns'] = [f for f in src if not lo <= f['addr'] < hi]
        if to is not None:
            links[to]['fns'] = sorted(links[to]['fns'] + moved, key=lambda f: f['addr'])
    if R is not None:
        for t in out:
            # alignment padding the manifest took for a function: "jmp over" + nops
            t['fns'] = [f for f in t['fns'] if not is_padding(fm.retail_bytes(R, f['addr'], f['size']))]
    return out


def obj_name(t):
    return os.path.splitext(os.path.basename(t['path']))[0] + '.o'


def cmd_list(a):
    tot = [0, 0]
    for t in lane_tus():
        n, b = len(t['fns']), sum(f['size'] for f in t['fns'])
        tot[0] += n; tot[1] += b
        print(f"{t['link']:4} {n:4} {b:6}  {t['path']}  {json.dumps(t['items'])[:100]}")
    print(f"total {tot[0]} functions {tot[1]} bytes")


def cmd_fns(a):
    tus = {t['link']: t for t in lane_tus()}
    for l in a.args:
        t = tus[int(l)]
        print(f"== {t['link']} {t['path']}")
        for f in t['fns']:
            print(f"  {f['addr']:#x} {f['size']:6} {f['conf'] or 0:.2f} {f['name'] or ''}")


def cmd_dis(a):
    import rdis
    R = rdis.Retail(rdis.DEPOT)
    fns, _ = rdis.load()
    tus = {t['link']: t for t in lane_tus()}
    for l in a.args:
        addrs = [int(l, 16)] if l.startswith('0x') else [f['addr'] for f in tus[int(l)]['fns']]
        for ad in addrs:
            if ad not in fns:
                fns[ad] = dict(size=next(f['size'] for t in tus.values() for f in t['fns'] if f['addr'] == ad),
                               demangled='', confidence='')
            rdis.dis(R, fns, ad)


def load_objs(paths, refs=False):
    out = []
    for o in fm.iter_objs(paths):
        try:
            out.append((o, fnm.obj_functions(o, refs=True) if refs else fm.obj_functions(o)))
        except Exception as ex:
            print(f'skipping {o}: {ex}', file=sys.stderr)
    return out


def cmd_metric(a):
    R = fnm.load_retail(RETAIL, maps=[MAP], targets=True)
    tus = lane_tus()
    if a.tu:
        tus = [t for t in tus if t['link'] in set(a.tu)]
    if not a.objs:
        tree = os.path.dirname(os.path.dirname(os.path.dirname(BMS)))
        a.objs = [o for o in (os.path.join(tree, 'game/client/obj_ccl', obj_name(t)) for t in lane_tus())
                  if os.path.exists(o)]
    objs = load_objs(a.objs, refs=True)
    bysize = collections.defaultdict(list)
    for o, fns in objs:
        for fn in fns:
            bysize[fn['size']].append((o, fn))
    # own: matched by a function of the TU's own object; any: by any lane object (shared inline code)
    # The manifest gives a TU's first function (the class's inline YouForgotToImplement...ClientClass,
    # emitted first in .text) to the previous TU, so the last function may also come from the next TU.
    nxt = {t['link']: obj_name(t) for t in lane_tus()}
    covered, anyc, loose = {}, {}, {}
    for t in tus:
        for i, f in enumerate(t['fns']):
            own = {obj_name(t)}
            if i == len(t['fns']) - 1 and t['link'] + 1 in nxt:
                own.add(nxt[t['link'] + 1])
            rb = fnm.retail_bytes(R, f['addr'], f['size'])
            for o, fn in bysize.get(f['size'], ()):
                if not fnm.masked_eq(rb, fn['code'], fn['mask']):
                    continue
                if os.path.basename(o) in own:
                    loose.setdefault(f['addr'], (os.path.basename(o), fn['name']))
                if fnm.strict_exact(R, fn, f['addr'], rb):
                    anyc.setdefault(f['addr'], (os.path.basename(o), fn['name']))
                    if os.path.basename(o) in own:
                        covered[f['addr']] = (os.path.basename(o), fn['name'])
                        break
    rows, T = [], [0, 0, 0, 0, 0, 0]
    L = [sum(1 for t in tus for f in t['fns'] if f['addr'] in loose),
         sum(f['size'] for t in tus for f in t['fns'] if f['addr'] in loose)]
    for t in tus:
        n = len(t['fns']); b = sum(f['size'] for f in t['fns'])
        cn = sum(1 for f in t['fns'] if f['addr'] in covered)
        cb = sum(f['size'] for f in t['fns'] if f['addr'] in covered)
        an = sum(1 for f in t['fns'] if f['addr'] in anyc)
        ab = sum(f['size'] for f in t['fns'] if f['addr'] in anyc)
        T[0] += n; T[1] += b; T[2] += cn; T[3] += cb; T[4] += an; T[5] += ab
        rows.append(dict(link=t['link'], path=t['path'], fns=n, bytes=b, cov_fns=cn, cov_bytes=cb,
                         any_fns=an, any_bytes=ab,
                         missing=[hex(f['addr']) for f in t['fns'] if f['addr'] not in covered],
                         strict_drops=[hex(f['addr']) for f in t['fns']
                                       if f['addr'] in loose and f['addr'] not in covered]))
        if not a.quiet:
            mark = 'FULL' if cn == n else ''
            print(f"{t['link']:4} {cn:4}/{n:<4} {cb:6}/{b:<6} {mark:4} (any {an}/{ab}) {t['path']}")
    found = tot = 0
    if not a.no_search:
        for o, fns in objs:
            for fn in fns:
                tot += 1
                if fnm.find_all(R['text'], fn['code'], fn['mask'], limit=1):
                    found += 1
    full = sum(1 for r in rows if r['cov_fns'] == r['fns'])
    print(f"lane covered (own object, strict): {T[2]}/{T[0]} functions ({100.0*T[2]/max(T[0],1):.1f}%), "
          f"{T[3]}/{T[1]} bytes ({100.0*T[3]/max(T[1],1):.1f}%), full TUs {full}/{len(rows)}; "
          f"loose (masked bytes only) {L[0]} functions, {L[1]} bytes; "
          f"any lane object: {T[4]} functions, {T[5]} bytes ({100.0*T[5]/max(T[1],1):.1f}%)"
          + (f"; compiled functions found anywhere {found}/{tot}" if tot else ''))
    if a.json:
        json.dump(dict(rows=rows, covered={hex(k): v for k, v in covered.items()}), open(a.json, 'w'), indent=0)


def dis(code, base=0):
    return [f"{i.mnemonic} {i.op_str}" for i in fm._cs_plain.disasm(code, base)]


def cmd_diff(a):
    srv = bool(os.environ.get('SRV'))
    R = fm.load_retail(SRV_RETAIL if srv else RETAIL)
    fns = fm.obj_functions(a.obj)
    rx = re.compile(a.sym)
    cands = [fn for fn in fns if rx.search(fn['name'])]
    if not cands:
        sys.exit('no such symbol')
    fn = cands[0]
    if a.addr:
        addr = int(a.addr, 16)
        if srv:
            size = next((s for ad, s in R['conf'] if ad == addr), None)
        else:
            size = next((f['size'] for t in lane_tus() for f in t['fns'] if f['addr'] == addr), None)
        if size is None:
            size = int(a.size or fn['size'])
    else:
        base = os.path.basename(a.obj)
        t = next((t for t in lane_tus() if obj_name(t) == base), None)
        pool = t['fns'] if t else [f for t in lane_tus() for f in t['fns']]
        ours = dis(fn['code'])
        best = max(pool, key=lambda f: difflib.SequenceMatcher(
            None, [x.split()[0] for x in ours],
            [x.split()[0] for x in dis(fm.retail_bytes(R, f['addr'], f['size']))]).ratio())
        addr, size = best['addr'], best['size']
    rb = fm.retail_bytes(R, addr, size)
    eq = size == fn['size'] and fm.masked_eq(rb, fn['code'], fn['mask'])
    print(f"== {fn['name']} ours={fn['size']} retail={size} @{addr:#x} {'EXACT' if eq else ''}")
    x, y = dis(fn['code']), dis(rb, addr)
    sm = difflib.SequenceMatcher(None, [norm(s) for s in x], [norm(s) for s in y], autojunk=False)
    n = 0
    nd = 0
    for op, i1, i2, j1, j2 in sm.get_opcodes():
        for k in range(max(i2 - i1, j2 - j1)):
            l = x[i1 + k] if i1 + k < i2 else ''
            r = y[j1 + k] if j1 + k < j2 else ''
            same = norm(l) == norm(r)
            nd += not same
            if a.lines and n < a.lines:
                print(f"{'  ' if same else '* '}{l:50.50} | {r}")
            n += 1
    print(f"-- {nd} differing lines")


def norm(s):
    s = re.sub(r'^(call|j\w+) (0x[0-9a-f]+|\d+)$', r'\1 X', s)
    s = re.sub(r'\[ebx( [+-] 0x[0-9a-f]+)?\]', '[ebx+G]', s)
    return re.sub(r'^add ebx, (0x[0-9a-f]+|\d+)$', 'add ebx, G', s)


def main():
    ap = argparse.ArgumentParser()
    sp = ap.add_subparsers(dest='cmd', required=True)
    sp.add_parser('list')
    p = sp.add_parser('fns'); p.add_argument('args', nargs='+')
    p = sp.add_parser('dis'); p.add_argument('args', nargs='+')
    p = sp.add_parser('metric'); p.add_argument('--json'); p.add_argument('--quiet', action='store_true')
    p.add_argument('--no-search', action='store_true'); p.add_argument('--tu', type=int, action='append')
    p.add_argument('objs', nargs='*', help='default: the lane objects in game/client/obj_ccl')
    p = sp.add_parser('diff'); p.add_argument('obj'); p.add_argument('sym'); p.add_argument('addr', nargs='?')
    p.add_argument('--size'); p.add_argument('--lines', type=int, default=400)
    a = ap.parse_args()
    globals()['cmd_' + a.cmd](a)


if __name__ == '__main__':
    main()
