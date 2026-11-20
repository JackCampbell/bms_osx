#!/usr/bin/env python3
"""Per-TU match status of the cb-weapons lane against server_srv.so.

usage: tumatch.py [--obj DIR] [--json OUT] [-v] [--miss] [--lane all|kept|released] <tu.cpp|basename|all> [...]

For each TU the manifest-server lane assigns retail functions to (own .text plus the COMDAT
tail it emitted first), the compiled object's function of the same symbol name is compared
with fnmatch_named's relocation masking. Prints per-TU functions/bytes exact; -v lists every
retail function with its status, --miss only the misses. `all` = every file of the lane list.
"""
import argparse, json, os, re, sys, collections

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '../../../..'))
sys.path.insert(0, os.path.join(HERE, '../linux'))
from fnmatch_named import (load_retail, obj_functions, retail_bytes, masked_eq, classify,  # noqa: E402
                           strict_exact, target_misses)

SO = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
LIST = '/Volumes/Storage/sco/bms-survey/briefs/crowbar-server-weapons.txt'
MANIFEST = os.path.join(TREE, 'devtools/bytematch/bms/manifest-server/server.manifest.json')


SPLIT = os.path.join(HERE, 'SPLIT.md')


def released_files():
    txt = open(SPLIT).read()
    block = re.search(r'```released\n(.*?)```', txt, re.S).group(1)
    return {l.strip() for l in block.splitlines() if l.strip()}


def lane_files(lane='all'):
    files = [l.strip() for l in open(LIST) if l.strip()]
    if lane == 'all':
        return files
    rel = released_files()
    return [f for f in files if (f in rel) == (lane == 'released')]


# Manifest boundary corrections: functions whose retail TU differs from the manifest's guess
# (demangled-name prefix -> TU). bms_grstatebase.cpp only has a static-initializer anchor, so its
# text was attributed to the following TU.
MOVE = {
    'CBM_GameRulesStateBase::': 'game/shared/bms/bms_grstatebase.cpp',
    'playerParams_t::': 'game/shared/bms/bm_params_player.cpp',
    'IParamsInstance::': 'game/shared/bms/bm_params_player.cpp',
    'iParamsDefinition::': 'game/shared/bms/bm_params_weapons.cpp',
    'CParamsDefinition<weaponParams_t>::': 'game/shared/bms/bm_params_weapons.cpp',
    'GetActivityFlags(': 'game/shared/bms/BotAIActivityFlags.cpp',
    'INextBotEventResponder::': 'game/shared/bms/BotAIActivityFlags.cpp',
    'CGameMovement::TracePlayerBBox(': 'game/shared/bms/bms_gamemovement.cpp',
    'CBlackMesaSharedGibManager::': 'game/shared/bms/bms_gib_manager_shared.cpp',
    'CUtlMemory<UtlLinkedListElem_t<CHandle<CBaseAnimating>, unsigned short>, unsigned short>::Grow(':
        'game/shared/bms/bms_gib_manager_shared.cpp',
    'CBMS_AmbientGeneric::': 'game/server/bms/bm_ambient_generic.cpp',
    'CEntityFactory<CBMS_AmbientGeneric>::': 'game/server/bms/bm_ambient_generic.cpp',
    'CVoiceGameMgrHelper::': 'game/server/bms/bm_voicemanager.cpp',
    'IVoiceGameMgrHelper::': 'game/server/bms/bm_voicemanager.cpp',
    'CBM_MP_GameRules::Damage_': 'game/shared/bms/bm_mp_coop_gamerules.cpp',
    'CBM_MP_GameRules::IsSavingAllowed(': 'game/shared/bms/bm_mp_coop_gamerules.cpp',
    'CBM_MP_GameRules::FAllowFlashlight(': 'game/shared/bms/bm_mp_coop_gamerules.cpp',
    'CBM_MP_GameRules::GetOverrideColors(': 'game/shared/bms/bm_mp_coop_gamerules.cpp',
    'CBM_MP_GameRules::PlayerThink(': 'game/shared/bms/bm_mp_coop_gamerules.cpp',
    'CBM_MP_Coop_GameRules::IsCoOp(': 'game/shared/bms/bm_mp_coop_gamerules.cpp',
    'CEntityFactory<CBM_MP_Coop_GameRulesProxy>::': 'game/shared/bms/bm_mp_coop_gamerules.cpp',
    'CBM_MP_Coop_GameRulesProxy::~': 'game/shared/bms/bm_mp_coop_gamerules.cpp',
    'CGameRulesProxy::ObjectCaps(': 'game/shared/bms/bm_mp_coop_gamerules.cpp',
}


# GCC numbers .part/.isra/.constprop clones per TU, so ours can carry another number than retail's;
# a missing retail clone is paired with our only same-base, same-kind clone that retail doesn't name.
CLONE = re.compile(r'\.(part|isra|constprop)\.\d+$')


def clone_partner(name, ours, retail_names):
    if not CLONE.search(name):
        return None
    key = CLONE.sub(r'.\1.', name)
    cands = [n for n in ours if CLONE.search(n) and CLONE.sub(r'.\1.', n) == key and n not in retail_names]
    return ours[cands[0]] if len(cands) == 1 else None


def corrected_tus(m):
    F = m['function_fields']
    di = F.index('dem')
    by = {t['file']: dict(t, functions=[]) for t in m['tus']}
    for t in m['tus']:
        for rec in t['functions']:
            dst = next((v for k, v in MOVE.items() if rec[di].startswith(k)), t['file'])
            by[dst]['functions'].append(rec)
    return by


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--obj', default=os.path.join(TREE, 'game/server/obj_cbw'))
    ap.add_argument('--json')
    ap.add_argument('-v', action='store_true')
    ap.add_argument('--miss', action='store_true')
    ap.add_argument('--list', action='store_true', help='print "0xADDR demangled" for decomp.sh and exit')
    ap.add_argument('--lane', choices=('all', 'kept', 'released'), default='all',
                    help='which part of the SPLIT.md split `all` means (default: the whole brief list)')
    ap.add_argument('--masked-only', action='store_true',
                    help='old metric: relocation-masked bytes only (no target/literal checks)')
    ap.add_argument('tus', nargs='+')
    a = ap.parse_args()
    m = json.load(open(MANIFEST))
    F = m['function_fields']
    by = corrected_tus(m)
    files = lane_files(a.lane)
    want = []
    for t in a.tus:
        if t == 'all':
            want += files
        else:
            hit = [f for f in lane_files() if f == t or os.path.basename(f) in (t, t + '.cpp')]
            want += hit or [t]
    if a.list:
        for f in want:
            for rec in by[f]['functions']:
                r = dict(zip(F, rec))
                print('0x%x %s' % (r['srv'], r['dem']))
        return
    R = load_retail(SO, targets=not a.masked_only)
    tot = [0, 0, 0, 0]
    full = 0
    masked_total = 0
    out = {}
    for f in want:
        t = by[f]
        o = os.path.join(a.obj, os.path.basename(f)[:-4] + '.o')
        ours = {}
        if os.path.exists(o):
            for fn in obj_functions(o, refs=not a.masked_only):
                ours.setdefault(fn['name'], fn)
        rows = []
        retail_names = {dict(zip(F, rec))['name'] for rec in t['functions']}
        for rec in t['functions']:
            r = dict(zip(F, rec))
            name, size = r['name'], r['size']
            fn = ours.get(name) or clone_partner(name, ours, retail_names)
            if fn is None:
                st = 'missing'
            else:
                rb = retail_bytes(R, r['srv'], size)
                masked = fn['size'] == size and masked_eq(rb, fn['code'], fn['mask'])
                masked_total += masked
                if masked and (a.masked_only or strict_exact(R, fn, r['srv'], rb)):
                    st = 'exact'
                elif masked:
                    st = 'wrong_target' if target_misses(R, fn, r['srv'], rb)[0] else 'wrong_literal'
                else:
                    st = ('size%+d ' % (fn['size'] - size) if fn['size'] != size else '') + classify(fn['code'], rb)
            rows.append((st, size, r['phase'], name, r['dem']))
        ne = sum(1 for x in rows if x[0] == 'exact')
        be = sum(x[1] for x in rows if x[0] == 'exact')
        bt = sum(x[1] for x in rows)
        tot[0] += ne; tot[1] += len(rows); tot[2] += be; tot[3] += bt
        full += ne == len(rows)
        out[f] = dict(exact=ne, n=len(rows), bytes_exact=be, bytes=bt,
                      funcs=[dict(status=x[0], size=x[1], phase=x[2], name=x[3]) for x in rows])
        mark = 'FULL' if ne == len(rows) else ''
        print(f"{f}: {ne}/{len(rows)} fns, {be}/{bt} bytes {mark}")
        if a.v or a.miss:
            for st, size, ph, name, dem in rows:
                if a.v or st != 'exact':
                    print(f"   {st:22.22} {size:6d} {ph:6.6} {dem}")
    if len(want) > 1:
        p = lambda x, y: 100.0 * x / y if y else 0
        print(f"TOTAL {tot[0]}/{tot[1]} fns ({p(tot[0], tot[1]):.1f}%), {tot[2]}/{tot[3]} bytes "
              f"({p(tot[2], tot[3]):.1f}%), full TUs {full}/{len(want)}"
              + ('' if a.masked_only else f" (strict; masked-only {masked_total})"))
    if a.json:
        json.dump(dict(total=tot, full=full, tus=out), open(a.json, 'w'), indent=0)


if __name__ == '__main__':
    main()
