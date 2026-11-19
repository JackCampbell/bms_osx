# cb-npc1 requests

Patches in this directory named `cb-npc1-*.patch` (shared headers; npc1 measured with them applied via
`devtools/bytematch/bms/cb-npc1/overlay.sh`, which skips patches that have landed):

- `cb-npc1-setdamageforce.patch` (game/shared/takedamageinfo.h, for bms-server-r2): retail's inline
  `CTakeDamageInfo::SetDamageForce` validates the vector (`IsValid()` and not all `FLT_MAX`), then stores the
  direction scaled by `MIN( length, 65536 )`; invalid or zero vectors store `vec3_origin`. Seen in
  `CNPC_Gonarch::BecomeRagdollOnClient` (632 of 633 bytes with the patch; the rest is block layout and how GCC
  shares the length-squared terms, so the exact source form may differ slightly).
- Landed and retired: networkvar `!=` and the multiplayer `FL_` block (bms-headers), `COND_HEAR_GRENADE`,
  Black Mesa collision groups 20..31, the `CTakeDamageInfo` +0x64 float and `CLASS_BABYCRAB` (bms-server-r2
  d1b5ee6b).

## Notes for owners (no patches)

- `cb-ai-namesmatch-inline.patch` (bms-cb-ai's request) is in npc1's overlay too: retail inlines the
  wildcard-aware `NamesMatch` into `FClassnameIs` callers (houndeye and bullsquid `Spawn`, boid `FallHack`).
- Hulls (game/server/ai_hull.h, bms-server-r2): Black Mesa appends `HOUNDEYE_HULL` 10, `GARGANTUA_HULL` 11,
  `AGRUNT_HULL` 12, `BULLSQUID_HULL` 13, `NIHILANTH_HULL` 14 after `HULL_MEDIUM_TALL` (retail strings
  `Houndeye_Hull`...; `SetHullType(10)` in `CNPC_Houndeye::Spawn`, 11 gargantua, 13 bullsquid). npc1 uses casts.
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
