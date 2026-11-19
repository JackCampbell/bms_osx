# cb-weapons split (2026-11-18, at cb89a664)

The coordinator is adding a second weapons lane. This file lists the files the first lane (`bms-cb-weapons-r3`) releases to it.
From this commit on, `bms-cb-weapons-r3` doesn't edit these files. It sends changes it needs as patches in
`devtools/bytematch/bms/requests/cb-weapons-<topic>.patch`.

Lane metric at cb89a664, before the split: 1160 of 3,460 functions exact, 151,332 of 927,237 bytes, 28 TUs whole-file exact
(`tumatch.py all`; the brief's file list is `/Volumes/Storage/sco/bms-survey/briefs/crowbar-server-weapons.txt`).
That leaves 2,300 functions (775,905 bytes) unmatched. The release is **47 TUs, 1,195 functions, 384,465 bytes**, all at 0 exact.
`bms-cb-weapons-r3` keeps 79 TUs with 1,105 unmatched functions (391,440 bytes).

Baselines with `tumatch.py --lane kept all` / `--lane released all`: kept 1160/2265 functions (51.2%), 151,332/542,772 bytes
(27.9%), 28/79 full TUs; released 0/1195, 0/384,465, 0/47.

Every released `.cpp` is still an empty file in the tree, so no work in progress changes hands. Released headers are listed per
group. Counts are retail functions per TU from the server manifest (own `.text` plus the COMDAT tail the TU emitted first).

## Released files

### A. Projectiles and explosives: 19 TUs, 417 functions, 139,087 bytes

| TU | functions | bytes |
|---|---:|---:|
| `game/shared/bms/bms_basedetenator.cpp` | 64 | 19,279 |
| `game/shared/bms/bms_basegrenade.cpp` | 22 | 6,310 |
| `game/shared/bms/bms_baseprojectile.cpp` | 15 | 2,935 |
| `game/server/bms/grenade_apache_rpg.cpp` | 16 | 3,328 |
| `game/server/bms/grenade_bolt.cpp` | 19 | 10,243 |
| `game/server/bms/grenade_electrocluster.cpp` | 23 | 10,415 |
| `game/server/bms/grenade_energy.cpp` | 24 | 4,543 |
| `game/server/bms/grenade_frag.cpp` | 24 | 5,259 |
| `game/server/bms/grenade_hornet.cpp` | 29 | 15,665 |
| `game/server/bms/grenade_mortar.cpp` | 40 | 8,764 |
| `game/server/bms/grenade_mp5.cpp` | 9 | 1,450 |
| `game/server/bms/grenade_nuke.cpp` | 15 | 7,592 |
| `game/server/bms/grenade_rpg.cpp` | 18 | 5,522 |
| `game/server/bms/grenade_satchel.cpp` | 18 | 1,912 |
| `game/server/bms/grenade_spit.cpp` | 11 | 1,642 |
| `game/server/bms/grenade_tank_shell.cpp` | 13 | 2,002 |
| `game/server/bms/grenade_thunderball.cpp` | 20 | 14,087 |
| `game/server/bms/grenade_tow.cpp` | 15 | 2,242 |
| `game/server/bms/grenade_tripmine.cpp` | 22 | 15,897 |

Header: `game/shared/bms/bms_basedetenator.h` (`CBlackMesaBaseDetonator`, `CBlackMesaBaseProjectile` and their client twins;
retail layout, sizeof 1300, written in round 2). Any new `grenade_*.h`, `bms_basegrenade.h` or `bms_baseprojectile.h` belongs
to the new lane too. `bms_basedetenator.h` is also included by `weapon_crossbow.cpp`, `weapon_satchel.cpp` and
`weapon_tripmine.cpp` (kept here), cb-world's `func_tow.cpp`/`func_tow_mp.cpp` and `ai_basemarine.cpp`, so keep its member
layout and vtable order stable, or send those owners a note.

### B. Server props: 13 TUs, 407 functions, 137,828 bytes

| TU | functions | bytes |
|---|---:|---:|
| `game/server/bms/prop_bonemerge.cpp` | 21 | 3,089 |
| `game/server/bms/prop_breakable_ragdoll.cpp` | 35 | 12,412 |
| `game/server/bms/prop_flare.cpp` | 29 | 6,659 |
| `game/server/bms/prop_hev_charger.cpp` | 70 | 20,872 |
| `game/server/bms/prop_physics_psychokinesis.cpp` | 17 | 2,294 |
| `game/server/bms/prop_qe_surgerybot.cpp` | 21 | 11,466 |
| `game/server/bms/prop_retinalscanner.cpp` | 21 | 3,561 |
| `game/server/bms/prop_soda.cpp` | 13 | 1,591 |
| `game/server/bms/prop_trains.cpp` | 55 | 26,218 |
| `game/server/bms/prop_xen_barrel.cpp` | 24 | 24,996 |
| `game/server/bms/prop_xen_grunt_pod.cpp` | 57 | 14,355 |
| `game/server/bms/prop_xen_int_barrel.cpp` | 24 | 5,128 |
| `game/server/bms/prop_xen_web_burning.cpp` | 20 | 5,187 |

`prop_scalable.cpp` (10/22, written) stays with `bms-cb-weapons-r3`.

### C. Chargers and Xen pools: 5 TUs, 128 functions, 36,973 bytes

| TU | functions | bytes |
|---|---:|---:|
| `game/shared/bms/bm_basecharger.cpp` | 35 | 15,235 |
| `game/shared/bms/bm_healthcharger.cpp` | 18 | 2,221 |
| `game/shared/bms/bm_suitcharger.cpp` | 19 | 2,400 |
| `game/shared/bms/prop_xen_healingpool.cpp` | 37 | 6,444 |
| `game/shared/bms/prop_xen_pushpad.cpp` | 19 | 10,673 |

### D. World env and trigger entities: 7 TUs, 157 functions, 52,171 bytes

| TU | functions | bytes |
|---|---:|---:|
| `game/shared/bms/env_beam_team.cpp` | 16 | 2,568 |
| `game/shared/bms/env_material_timer.cpp` | 20 | 5,642 |
| `game/shared/bms/env_sprite_team.cpp` | 17 | 2,687 |
| `game/shared/bms/lensflare.cpp` | 42 | 27,473 |
| `game/shared/bms/func_simpleladder.cpp` | 20 | 3,341 |
| `game/shared/bms/trigger_gravity.cpp` | 22 | 3,326 |
| `game/shared/bms/trigger_teleport.cpp` | 20 | 7,134 |

`env_laser_dot.cpp` (RPG/TOW laser) stays with the weapons.

### E. Nav and heatmap: 3 TUs, 86 functions, 18,406 bytes

| TU | functions | bytes |
|---|---:|---:|
| `game/server/bms/bm_nav_area.cpp` | 60 | 14,054 |
| `game/server/bms/bm_nav_mesh.cpp` | 1 | 203 |
| `game/server/bms/bm_heatmap.cpp` | 25 | 4,149 |

Headers: `game/server/bms/bm_nav_area.h`, `game/server/bms/bm_nav_mesh.h` (retail members, written for bms-cb-ai-r3's
director, which includes them). `bm_nav_file.cpp` and `bm_nav_mesh_edit.cpp` are already exact and stay here.

Machine-readable list (one path per line; `tumatch.py --lane` reads this block):

```released
game/shared/bms/bms_basedetenator.cpp
game/shared/bms/bms_basegrenade.cpp
game/shared/bms/bms_baseprojectile.cpp
game/server/bms/grenade_apache_rpg.cpp
game/server/bms/grenade_bolt.cpp
game/server/bms/grenade_electrocluster.cpp
game/server/bms/grenade_energy.cpp
game/server/bms/grenade_frag.cpp
game/server/bms/grenade_hornet.cpp
game/server/bms/grenade_mortar.cpp
game/server/bms/grenade_mp5.cpp
game/server/bms/grenade_nuke.cpp
game/server/bms/grenade_rpg.cpp
game/server/bms/grenade_satchel.cpp
game/server/bms/grenade_spit.cpp
game/server/bms/grenade_tank_shell.cpp
game/server/bms/grenade_thunderball.cpp
game/server/bms/grenade_tow.cpp
game/server/bms/grenade_tripmine.cpp
game/server/bms/prop_bonemerge.cpp
game/server/bms/prop_breakable_ragdoll.cpp
game/server/bms/prop_flare.cpp
game/server/bms/prop_hev_charger.cpp
game/server/bms/prop_physics_psychokinesis.cpp
game/server/bms/prop_qe_surgerybot.cpp
game/server/bms/prop_retinalscanner.cpp
game/server/bms/prop_soda.cpp
game/server/bms/prop_trains.cpp
game/server/bms/prop_xen_barrel.cpp
game/server/bms/prop_xen_grunt_pod.cpp
game/server/bms/prop_xen_int_barrel.cpp
game/server/bms/prop_xen_web_burning.cpp
game/shared/bms/bm_basecharger.cpp
game/shared/bms/bm_healthcharger.cpp
game/shared/bms/bm_suitcharger.cpp
game/shared/bms/prop_xen_healingpool.cpp
game/shared/bms/prop_xen_pushpad.cpp
game/shared/bms/env_beam_team.cpp
game/shared/bms/env_material_timer.cpp
game/shared/bms/env_sprite_team.cpp
game/shared/bms/lensflare.cpp
game/shared/bms/func_simpleladder.cpp
game/shared/bms/trigger_gravity.cpp
game/shared/bms/trigger_teleport.cpp
game/server/bms/bm_nav_area.cpp
game/server/bms/bm_nav_mesh.cpp
game/server/bms/bm_heatmap.cpp
```

## Kept by bms-cb-weapons-r3

Everything else in the brief's list: the weapon base classes and all `weapon_*` TUs, `te_bullet`, `te_tau_beam`,
`te_blackmesa_shot`, `env_laser_dot`, `env_xbow_bolt_trail`, `bms_viewmodel`, items (`item_*`), game rules and round states,
params, movement (`bms_gamemovement`, `hl_gamemovement`, `bms_movedata`), `bms_player_shared`, `bm_playeranimstate`,
`BotAIAnimationLayer`, the gib and ragdoll managers, `bm_killstreak_announcer`, `entity_player_base`, `camera_death`,
`prop_scalable`, and the small already-exact TUs.

## Notes for the new lane

- Tools in this directory work for any file list: `cc.sh <tu>...` compiles TUs into `game/server/obj_cbw` (use your own variant
  name), `tumatch.py [--lane released] <tu|all>` measures, `tucmp.py OLD.json NEW.json` lists functions won or lost,
  `dectu.sh <tu>` decompiles a whole TU with headless Ghidra (about 30 s; reuse bms-cb-npc1's project, see the lane report),
  `fdc.sh <tu> <mangled>...` counts differing lines per function. Setup steps are in the Handoff section of
  `/Volumes/Storage/sco/bms-survey/lane-cb-weapons.md`.
- Field lists for the Crowbar classes are in `devtools/bytematch/bms/datatables/` (`diff/crowbar_new_classes.md`) and
  sizeof/vtables in `devtools/bytematch/bms/layouts/`.
- Round 2 and 3 findings that apply to entity code are in the lane report's Findings sections (static-init order of
  `IMPLEMENT_SERVERCLASS_ST` around the factory, `GetForModify().Init()` for zeroed network vectors, out-of-line
  network-state blocks, `DidHit()`).

## Coordinator notes for the new lane (2026-11-19)

- bms-cb-ai-r3's damage-radius request is fixed in 340dc45e: it adds three inline accessors to
  `bms_basedetenator.h`. Use that version; the older two-accessor copy
  (`requests/cb-ai-detonator-damage-radius.patch` as first written) is superseded.
- bms-cb-ai-r3 wrote psychokinesis code (34/50) against a minimal `CPropPhysicsPsychokinesis`.
  `prop_physics_psychokinesis.cpp` is released above: check cb-ai's requests for the members it needs.
