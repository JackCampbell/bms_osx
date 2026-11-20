# cb-npc2 split (2026-11-18, at 9e1268a4)

Lane state: 641/1435 functions exact, 794 left (590,131 bytes). Counts below are retail functions from
`manifest-server` without `_GLOBAL__sub_I_*`; none of the released TUs has any code yet (all 0-line files).

## Released to the new lane

The new lane owns these files from now on; cb-npc2-r2 will not edit them.

| file | functions | bytes | classes (functions) | retail base / dependencies |
|---|---|---|---|---|
| game/server/bms/npc_nihilanth.cpp | 155 | 147,775 | CNPC_Nihilanth (124 + 8 thunks), CInfoNihilanthSummon (4 + 3 factory), NIHIParams_t, summon-node/NPC-type vectors, schedule loader | CAI_BaseFlyer, CEntityWithNihiShield, IMotionEvent, IPsychokinesisEventListener; sizeof 108,492 |
| game/server/bms/npc_nihilanth.h | - | - | header | currently a stub; keep `RegisterPylon` / `UnRegisterPylon( CNPC_NihilanthPylon * )`, which `npc_nihilanth_pylon.cpp` (exact, cb-npc2) calls |
| game/server/bms/npc_nihi_Shield.cpp | 63 | 43,114 | CNihilanth_Shield_Front (18), CPropNihilanthShield (17), CEntityWithNihiShield (4), CUtlVectorFixed<Vector/CNihiBallz*,1000> data ops | CDynamicProp; DT_PropNihilanthShield(_Front) |
| game/server/bms/npc_nihi_Ballz.cpp | 31 | 43,454 | CNihiBallz (22 + thunks, factory) | CDynamicProp; DT_NihiBallz |
| game/server/bms/npc_nihi_animbeam.cpp | 21 | 33,326 | CNihiAnimeBeam (15) | CBaseAnimating; Spawn/MyThink use cb-world's new lights (`CNewLightPoint`, `chLightsSettings_t`, `GodRaysSettings_t`) |
| game/server/bms/npc_nihi_teles.cpp | 47 | 12,402 | CNihiPortalsTeleProp (16), CPhysicsProp_Teleprop (10), Psychokinesis summon vectors | CNihiPortalsBase (`npc_nihi_portals.h`, cb-npc2); cb-ai's `CAttackComponentPsychokinesis` |
| game/server/bms/npc_xortEB.cpp | 94 | 60,842 | CNPC_XortEB (81), CBreakGlassFilter (3); factories `npc_xortEB`, `npc_alien_slave`, `npc_vortigaunt` | CAI_BaseActor, sizeof 5,144; sibling of CNPC_Xort (not derived from it) |
| **total** | **411** | **340,913** | | 52% of remaining functions, 58% of remaining bytes |

## Kept by cb-npc2-r2

| work | functions | bytes |
|---|---|---|
| npc_xontroller.cpp (behavior-tree host, holds `CHandle<CNPC_Xort>`) | 166 | 69,801 |
| npc_xort.cpp | 94 | 65,264 |
| residuals in the 22 started TUs (npc_xen_grunt 42, osprey 11, xentacle 15, xenturret 9, ...) | 123 | 114,153 |
| cb-ai `ai_behaviortreehost.h` bodies (request patch `requests/cb-npc2-cb-ai-behaviortreehost-bodies.patch`) | counted in the xen grunt / xontroller rows | |
| **total** | **383** | **249,218** |

cb-npc2-r2 also keeps `npc_nihilanth_pylon.{cpp,h}` (healing pylons, whole-TU exact), `npc_nihi_portals.{cpp,h}`
and `npc_nihiMortars.cpp`. If the new lane needs changes there (e.g. `CNihiPortalsBase` members for the teles),
put a request patch in `devtools/bytematch/bms/requests/` and cb-npc2-r2 applies it. Requests the other way
(e.g. a `CNPC_Xort` interface for XortEB comparisons) go to the same directory with the new lane's prefix.

`prop_xen_grunt_pod.cpp` (grunt pods) is not on cb-npc2's file list; it is neither lane's under this split.

## Starting material for the new lane

- Ghidra decompiles already made (read-only copies; regenerate in your own worktree):
  `obj_logs/npc2/retail/npc_nihi_animbeam.c`, `npc_nihi_teles.c`, `npc_nihi_portals.c`, `npc_nihilanth_pylon.c`
  in this worktree (/Users/yashsingh/.t3/worktrees/source-engine/t3-cb828737-24b1d2808f7f68ba).
- Tools in this directory, usable after copying to your lane dir: `tu.sh` (per-TU build + bytematch with the
  request-patch overlay), `gdec.sh` (Ghidra per TU; analysed project under
  /Volumes/Expansion/mac-ports/blackmesa-work/cb-npc2, copy it rather than opening it concurrently), `nsc.py`
  (collapses network-var change blocks), `clonefix.py` (normalises `.isra`/`.part` clone numbers), `metric.py
  --list`, `variants.py`.
- Open request for `CNPC_Nihilanth` members: bms-cb-ai-r3 832ed3b7, `requests/cb-ai-notes.md` (members its
  blast-rain component's `Tick` updates); it was addressed to cb-npc2 and passes to the new lane with the header.
- Field lists: `datatables/diff/crowbar_new_classes.md` sections CNPC_Nihilanth, CNihiBallz, CNihiAnimeBeam,
  CNihiPortalsTeleProp, CNihilanth_Shield_Front, CPropNihilanthShield, CNPC_XortEB.
- Lane findings that apply (activity switches with `case 0`, ConVar accessor shapes, `DotProduct` vs `LengthSqr`
  order, network-var constructor blocks): /Volumes/Storage/sco/bms-survey/lane-cb-npc2.md, "Findings worth reusing".
