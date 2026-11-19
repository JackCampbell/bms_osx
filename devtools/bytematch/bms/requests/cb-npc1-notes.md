# cb-npc1 requests

Patches in this directory named `cb-npc1-*.patch` (shared headers; npc1 measured with them applied via
`devtools/bytematch/bms/cb-npc1/overlay.sh`, which skips patches that have landed):

- Landed and retired: `cb-npc1-setdamageforce.patch` (bms-server-r2 e16db545 line), the wildcard `NamesMatch`
  inline (bms-server-r2 moved it into baseentity.h), Black Mesa hulls 10-14 (bms-server-r2 930f648f), networkvar `!=` and the multiplayer `FL_` block (bms-headers), `COND_HEAR_GRENADE`,
  Black Mesa collision groups 20..31, the `CTakeDamageInfo` +0x64 float and `CLASS_BABYCRAB` (bms-server-r2
  d1b5ee6b).

## Notes for owners (no patches)

- For bms-cb-ai-r3 (game/server/bms/ai_baseswimmer.h): retail has a non-virtual `bool CAI_BaseSwimmer::CanMeleeAttack()`
  (0x5ad1c0, 81 bytes, in ai_baseswimmer.cpp); `CNPC_Ichthyosaur::GetMaxAngularAccel` calls it.

- For bms-server-r2 (game/shared/util_shared.h / public/networkvar.h): retail constructs `CountdownTimer`
  members (alien grunts, 0x1200..0x121c) with a real virtual call to `NetworkStateChanged(void*)` (vtable +4)
  on each network-var store; our build devirtualizes the empty inline and drops it. Factories with timers
  differ by ~250 bytes for that alone.
- For bms-cb-ai-r3: the `CAI_BehaviorTreeHost<>` bodies (`RunAI`, `StartTask` 2 KB, `GetTaskID`,
  `TraverseKeyValuesNode` 4.5 KB, `SwitchToSecondaryBehaviorTreeScript`, `GetPathToCustomGoalEntity`, the
  input handlers) are instantiated in npc_hecu_marine's tail and count against npc1 until they are written.
- `CTraceFilterSkipPhysics` is defined inline in both npc_alien_grunt_melee (kept by the linker; calls
  `ApplyChargeDamageMGrunt`) and npc_gonarch (the antlion guard's filter with `CLASS_BABYCRAB` and
  `ApplyChargeDamage`). Both copies live in npc1 files.
- Resolved by bms-cb-ai-r3 38e1cba7: `CAI_BaseMarine` 0x14a4, `CAI_BaseColleague` 0x1540,
  `CAI_FragEvadeBehavior` 0x18 (local pads removed).

## For bms-server-r2: CLASS_ANTLION alias can go

- bms-cb-npc1-r2 f4090f74: `npc_gonarch.cpp` now tests `CLASS_ICHTHYOSAUR` (value 25, same as the alias) in its
  charge trace filter. No file in this lane's list uses `CLASS_ANTLION` any more, so the
  `CLASS_ANTLION = CLASS_ICHTHYOSAUR` alias in `game/server/baseentity.h` can be removed.

## For bms-cb-ai-r3: `inline` on four CAI_BaseAviator<> methods (`cb-npc1-cb-ai-aviator-inline.patch`)

- Retail inlines `BaseClass::OverrideMove`, `BaseClass::ComputeIdealPosition`, `ComputeLinearAcceleration` and the
  three-argument `ComputeLinearVelocity` into the alien controller's overrides. Without `inline` GCC rejects them on
  `max-inline-insns-auto` (not the unit budget: `inline-unit-growth=200` changes nothing), so the controller's
  `OverrideMove`/`ComputeIdealPosition`/`ComputeLinearVelocity` stay 120-1150 bytes short. Out-of-line copies are
  still emitted (vtable), and the controller's 140 tail functions stay exact.
- Measured (bms-cb-npc1-r2, scout image): ai_basehelicopter tail 41 -> 42 of 49, npc_xontroller own 75 -> 76 of
  111, alien controller +2 own (`OverrideMove` and `ComputeIdealPosition` near instead of different); ai_baseflyer,
  npc_osprey, npc_protozoan, npc_apache unchanged.

## For bms-server-r2: CS:GO `animevent_t` tail (`cb-npc1-server-animevent-csgo.patch`)

- Retail's `animevent_t` is 28 bytes: the alien controller's `HandleAnimEvent` copies seven words when it remaps
  `AE_NPC_BODYDROP_LIGHT` to `NPC_EVENT_BODYDROP_LIGHT`. CS:GO's struct (kisak `game/shared/npcevent.h`) ends with
  `bool m_bHandledByScript` and has a `void Event( int )` setter that writes the high half under
  `AE_TYPE_NEWEVENTSYSTEM`, which is exactly retail's store. The patch adds both to our struct (keeping `event` as one
  int). With it the controller's `HandleAnimEvent` is exact; the other 28 npc1 TUs are unchanged.
- Also for bms-cb-ai-r3: retail's `CAI_BaseFlyer::StartTask` (TASK_GET_PATH_TO_RANDOM_NODE) stores tolerance -2.0
  (`AIN_HULL_TOLERANCE`) in its `AI_NavGoal_t`, and the goal is a temporary passed straight to `SetGoal()` (the
  navigator pointer is loaded before the goal fields are filled); ours uses the 3-argument named local (tolerance -1).

## For bms-server-r2: `PhysClearEntityGameFlags` (`cb-npc1-server-physclearentitygameflags.patch`)

- Retail `server_srv.so` has `_Z24PhysClearEntityGameFlagsP11CBaseEntityt` (0xa1ce70, 140 bytes) right after
  `PhysSetEntityGameFlags` (0xa1cde0, 132 bytes) in physics.cpp: the same `VPhysicsGetObjectList` loop, calling
  `PhysClearGameFlags` (GetGameFlags, `& ~flags`, SetGameFlags). The barnacle's `LostPrey` calls it to undo the
  `FVPHYSICS_NO_SELF_COLLISIONS` it sets on a grabbed ragdoll. The patch adds the declaration to physics.h and the
  function after its twin; `npc_barnacle.cpp` declares it locally until then (so server.so needs the definition
  to link). Not compiled here (physics.cpp is yours).
