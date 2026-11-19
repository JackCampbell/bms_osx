# client.so source manifest (build 26713286)

| class | files | functions | bytes |
|---|---:|---:|---:|
| sdk-modified | 335 | 11925 | 3277151 |
| library-member | 124 | 8174 | 2313875 |
| crowbar-new | 189 | 5115 | 1477599 |
| sdk-unchanged | 84 | 2006 | 541451 |
| init-only | 16 | 16 | 2020 |

Crowbar-new: 124 client-side TUs, 65 game/shared TUs (compiled into the server too; owner = bms-cb-* server lane list).

| group | files | functions | bytes |
|---|---:|---:|---:|
| hud | 24 | 1002 | 290609 |
| npc-weapons | 37 | 828 | 220313 |
| world-a | 51 | 1073 | 285692 |
| world-b | 12 | 450 | 284022 |

## game/shared Crowbar TUs and their server lane

- 24: game/shared/bms/bm_playeranimstate.cpp (weapons), 57 fns, 26658 B
- 25: game/shared/bms/bms_ammodef.cpp (weapons), 2 fns, 3220 B
- 26: game/shared/bms/bms_gamemovement.cpp (weapons), 31 fns, 13414 B
- 27: game/shared/bms/bms_gamevars_shared.cpp (weapons), 16 fns, 2556 B
- 29: game/shared/bms/bms_movedata.cpp (weapons), 10 fns, 1171 B
- 30: game/shared/bms/bms_player_shared.cpp (weapons), 161 fns, 46312 B
- 31: game/shared/bms/bms_ragdoll_manager.cpp (weapons), 24 fns, 9664 B
- 32: game/client/bms/init_0032_dev_bebcrab_block_player_movement_client.cpp (no server list), 17 fns, 5689 B
- 36: game/shared/bms/bm_killstreak_announcer.cpp (weapons), 16 fns, 4248 B
- 37: game/shared/bms/bm_mp_coop_gamerules.cpp (weapons), 52 fns, 2326 B
- 38: game/shared/bms/bm_mp_gamerules.cpp (weapons), 65 fns, 6206 B
- 39: game/shared/bms/bm_mp_teamplay_gamerules.cpp (weapons), 27 fns, 6818 B
- 40: game/shared/bms/bm_sp_gamerules.cpp (weapons), 34 fns, 2848 B
- 42: game/shared/bms/BotAIAnimationLayer.cpp (weapons), 10 fns, 2414 B
- 43: game/shared/bms/camera_death.cpp (weapons), 10 fns, 1027 B
- 44: game/shared/bms/bm_basecharger.cpp (weapons), 20 fns, 2922 B
- 45: game/shared/bms/bm_healthcharger.cpp (weapons), 19 fns, 4470 B
- 46: game/shared/bms/bm_suitcharger.cpp (weapons), 18 fns, 4715 B
- 47: game/shared/bms/director_common.cpp (ai), 1 fns, 243 B
- 48: game/shared/bms/entity_player_base.cpp (weapons), 15 fns, 2122 B
- 49: game/shared/bms/env_beam_team.cpp (weapons), 15 fns, 1800 B
- 50: game/shared/bms/env_laser_dot.cpp (weapons), 21 fns, 3406 B
- 51: game/shared/bms/env_material_timer.cpp (weapons), 16 fns, 2240 B
- 52: game/shared/bms/env_sprite_team.cpp (weapons), 13 fns, 1752 B
- 53: game/shared/bms/env_xbow_bolt_trail.cpp (weapons), 16 fns, 3421 B
- 54: game/shared/bms/env_sprite_nointerp.cpp (weapons), 13 fns, 1083 B
- 55: game/shared/bms/func_simpleladder.cpp (weapons), 16 fns, 1398 B
- 56: game/shared/bms/bms_basedetenator.cpp (weapons), 24 fns, 3734 B
- 57: game/shared/bms/bms_basegrenade.cpp (weapons), 19 fns, 3586 B
- 58: game/shared/bms/bms_baseprojectile.cpp (weapons), 37 fns, 5077 B
- 60: game/shared/bms/bms_intermissionstate.cpp (weapons), 7 fns, 705 B
- 61: game/shared/bms/bms_roundstate.cpp (weapons), 9 fns, 1003 B
- 63: game/shared/bms/hl_gamemovement.cpp (weapons), 24 fns, 10534 B
- 64: game/shared/bms/info_teleport_destination.cpp (weapons), 10 fns, 1027 B
- 65: game/shared/bms/lensflare.cpp (weapons), 66 fns, 27793 B
- 66: game/client/bms/init_0066_params_reload.cpp (no server list), 41 fns, 10012 B
- 68: game/client/bms/init_0068_WeaponParamDef.cpp (no server list), 23 fns, 2164 B
- 69: game/shared/bms/prop_xen_healingpool.cpp (weapons), 31 fns, 3986 B
- 70: game/shared/bms/prop_xen_pushpad.cpp (weapons), 44 fns, 20068 B
- 72: game/shared/bms/te_bullet.cpp (weapons), 38 fns, 20394 B
- 73: game/shared/bms/te_tau_beam.cpp (weapons), 20 fns, 9450 B
- 74: game/shared/bms/trigger_gravity.cpp (weapons), 23 fns, 2457 B
- 75: game/shared/bms/trigger_teleport.cpp (weapons), 21 fns, 2831 B
- 76: game/shared/bms/bms_viewmodel.cpp (weapons), 24 fns, 3194 B
- 77: game/shared/bms/bms_weapon_base.cpp (weapons), 93 fns, 17963 B
- 78: game/shared/bms/bms_weapon_base_ironsights.cpp (weapons), 37 fns, 3978 B
- 79: game/shared/bms/bms_weapon_base_melee.cpp (weapons), 18 fns, 5072 B
- 80: game/shared/bms/bms_weapon_base_thrown.cpp (weapons), 20 fns, 1935 B
- 82: game/shared/bms/te_blackmesa_shot.cpp (weapons), 13 fns, 4204 B
- 83: game/shared/bms/weapon_357.cpp (weapons), 23 fns, 2496 B
- 84: game/shared/bms/weapon_crossbow.cpp (weapons), 41 fns, 6357 B
- 85: game/shared/bms/weapon_crowbar.cpp (weapons), 13 fns, 1200 B
- 86: game/shared/bms/weapon_frag.cpp (weapons), 26 fns, 3282 B
- 87: game/shared/bms/weapon_glock.cpp (weapons), 36 fns, 4243 B
- 88: game/shared/bms/weapon_gluon_shared.cpp (weapons), 25 fns, 6161 B
- 89: game/shared/bms/weapon_headcrab.cpp (weapons), 29 fns, 3236 B
- 90: game/shared/bms/weapon_hivehand.cpp (weapons), 23 fns, 3394 B
- 91: game/shared/bms/weapon_mp5.cpp (weapons), 21 fns, 3052 B
- 92: game/shared/bms/weapon_rpg.cpp (weapons), 25 fns, 4312 B
- 93: game/shared/bms/weapon_satchel.cpp (weapons), 35 fns, 4760 B
- 94: game/shared/bms/weapon_shotgun.cpp (weapons), 24 fns, 3962 B
- 95: game/shared/bms/weapon_snark.cpp (weapons), 19 fns, 2121 B
- 96: game/shared/bms/weapon_tau.cpp (weapons), 36 fns, 14191 B
- 97: game/shared/bms/weapon_tripmine.cpp (weapons), 19 fns, 2731 B
- 138: game/shared/ragdoll_shared.cpp (no server list), 10 fns, 6155 B
