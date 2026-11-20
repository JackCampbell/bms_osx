#!/usr/bin/env python3
"""Client link slots of the bms-ccl-shared lane and the lane file list.

usage: slots.py [--list OUT]     prints (or writes) briefs/crowbar-client-shared.txt

Slots 23-97 are game/shared/bms in server_bms.vpc order, which is the client link order: every
init-only slot (one 123-byte initializer, no .text assigned by the manifest's segmentation) is a
server-list file whose code the segmentation folded into a neighbour (32-35 are bms_shareddefs,
bms_shared_utils, bms_usermessages, bm_damage; the server manifest has the same split). Files of
server_bms.vpc missing on the client: entityinfosystem, playercollector. Slot 71 (init-only,
between prop_xen_pushpad and te_bullet) is unplaced. 210 and 237 are client TUs (237 only the
C_Weapon_Gluon part; bms-ccl-npc-weapons keeps the rest).
"""
import json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
MANIFEST = os.path.join(TREE, 'devtools/bytematch/bms/manifest-client/client.manifest.json')

SHARED = {
    23: 'bm_ai_depositions', 24: 'bm_playeranimstate', 25: 'bms_ammodef', 26: 'bms_gamemovement',
    27: 'bms_gamevars_shared', 28: 'bms_gib_manager_shared', 29: 'bms_movedata',
    30: 'bms_player_shared', 31: 'bms_ragdoll_manager', 32: 'bms_shareddefs',
    33: 'bms_shared_utils', 34: 'bms_usermessages', 35: 'bm_damage', 36: 'bm_killstreak_announcer',
    37: 'bm_mp_coop_gamerules', 38: 'bm_mp_gamerules', 39: 'bm_mp_teamplay_gamerules',
    40: 'bm_sp_gamerules', 41: 'BotAIActivityFlags', 42: 'BotAIAnimationLayer', 43: 'camera_death',
    44: 'bm_basecharger', 45: 'bm_healthcharger', 46: 'bm_suitcharger', 47: 'director_common',
    48: 'entity_player_base', 49: 'env_beam_team', 50: 'env_laser_dot', 51: 'env_material_timer',
    52: 'env_sprite_team', 53: 'env_xbow_bolt_trail', 54: 'env_sprite_nointerp',
    55: 'func_simpleladder', 56: 'bms_basedetenator', 57: 'bms_basegrenade',
    58: 'bms_baseprojectile', 59: 'bms_grstatebase', 60: 'bms_intermissionstate',
    61: 'bms_roundstate', 62: 'bms_warmupstate', 63: 'hl_gamemovement',
    64: 'info_teleport_destination', 65: 'lensflare', 66: 'bm_params_manager',
    67: 'bm_params_player', 68: 'bm_params_weapons', 69: 'prop_xen_healingpool',
    70: 'prop_xen_pushpad', 72: 'te_bullet', 73: 'te_tau_beam', 74: 'trigger_gravity',
    75: 'trigger_teleport', 76: 'bms_viewmodel', 77: 'bms_weapon_base',
    78: 'bms_weapon_base_ironsights', 79: 'bms_weapon_base_melee', 80: 'bms_weapon_base_thrown',
    81: 'bms_weapon_parser', 82: 'te_blackmesa_shot', 83: 'weapon_357', 84: 'weapon_crossbow',
    85: 'weapon_crowbar', 86: 'weapon_frag', 87: 'weapon_glock', 88: 'weapon_gluon_shared',
    89: 'weapon_headcrab', 90: 'weapon_hivehand', 91: 'weapon_mp5', 92: 'weapon_rpg',
    93: 'weapon_satchel', 94: 'weapon_shotgun', 95: 'weapon_snark', 96: 'weapon_tau',
    97: 'weapon_tripmine',
}
CLIENT = {210: 'game/client/bms/c_bms_player.cpp',
          237: 'game/client/bms/init_0237_cl_gluon_awesome_dlight.cpp'}


def slots():
    out = {k: f'game/shared/bms/{v}.cpp' for k, v in SHARED.items()}
    out.update(CLIENT)
    return dict(sorted(out.items()))


def stubs():
    """Current client_bms.vpc stub name per slot (init_NNNN*)."""
    st = {}
    for line in open(os.path.join(TREE, 'game/client/client_bms.vpc')):
        if 'init_0' in line:
            name = line.split('"')[1].replace('\\', '/')
            st[int(name.split('init_')[1][:4])] = 'game/client/' + name
    return st


def main():
    man = {t['link_index']: t for t in json.load(open(MANIFEST))['tus']}
    lines = []
    for link, path in slots().items():
        t = man[link]
        names = [f[2] for f in t['functions'] if f[2]][:2]
        dem = os.popen('c++filt ' + ' '.join(names)).read().split('\n')[:len(names)] if names else []
        note = ' (C_Weapon_Gluon part only)' if link == 237 else ''
        lines.append(f"{path}\t# link {link}, {t['n_functions']} fns, {t['bytes']} B{note}; "
                     + ', '.join(d for d in dem if d))
    text = '\n'.join(lines) + '\n'
    if len(sys.argv) > 2 and sys.argv[1] == '--list':
        open(sys.argv[2], 'w').write(text)
    else:
        sys.stdout.write(text)


if __name__ == '__main__':
    main()
