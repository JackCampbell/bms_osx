# Requests from bms-cb-npc2 (Crowbar NPC files, second half)

The lane measures its files with these patches applied to copies of the tree files
(`devtools/bytematch/bms/cb-npc2/tu.sh`, see `cb-npc2/overlay/README.md`). Each one moves
framework inlines that the NPCs use; without them those functions can't match.

## bms-headers-r2

1. Withdrawn: `cb-npc2-networkvar-array-set.patch`. Retail's `CNetworkArray` setter still calls
   `memcmp` (`CBeam::SetStartAttachment` inlined in `CNPC_XenTurret::Spawn` calls `memcmp@plt`
   on `m_nAttachIndex[0]`); only `CNetworkVarBase::Set` compares with `!=`.

1b. `cb-npc2-networkvar-noconstruct.patch` (`public/networkvar.h`): the generic
   `NetworkVarConstruct( T & )` does nothing in retail (the `color32` overload still zeroes).
   Evidence: retail constructors compare network vars against their uninitialized value before
   assigning (`CNihiPortalsBase::CNihiPortalsBase` reads `m_nState`/`m_bLightNeeded`/`m_fTimeTo*`
   first, 1462 bytes; ours folds to 163 bytes with zero-init). The SDK's `sun.cpp` compiled in
   this tree: `CSun::CSun()` 1555 bytes with zero-init, 1499 with the patch, retail 1508
   (zeroing everything instead, including `color32`, gives 2141). No regression in this lane's TUs.
   Worth a server-wide measurement by bms-server-r2 before landing.

## bms-server-r2

2. `cb-npc2-ai_basenpc.patch` (`game/server/ai_basenpc.h`): declares
   `static int CAI_BaseNPC::GetOrCreateActivityID( const char * )` (retail symbol
   `_ZN11CAI_BaseNPC21GetOrCreateActivityIDEPKc`, defined in `ai_activity.cpp`), used by Crowbar NPC
   schedule setup; makes `Break( CBaseEntity * )` protected (`CNPCPuffballFungus::Event_Killed` calls it).
3. Withdrawn in favour of bms-cb-ai-r2's `cb-ai-util-entities-partitionmask.patch`, which misses one
   function: retail `UTIL_EntitiesAlongRay` takes the partition mask too
   (`_Z21UTIL_EntitiesAlongRayRK5Ray_tP20CFlaggedEntitiesEnumi`, 74 bytes).

4b. `cb-npc2-beam-damagetype.patch` (`game/shared/beam_shared.h/.cpp`): retail
   `CBeam::BeamDamage( trace_t *, int )` takes the damage type (used when > 0, else
   `DMG_ENERGYBEAM`) and has no dissolve-type branch (retail `cmovle` on the argument);
   `CNPC_XenTurret::RunTask` passes `DMG_SHOCK`.

## bms-cb-ai-r2

4. `cb-npc2-cb-ai-jump-setters.patch` (`game/server/bms/ai_behavior_jump.h`, your header): inline
   `SetJumpRange( float )`/`SetJumpSpeed( float )` for `m_flJumpRange`/`m_flJumpSpeed`;
   `CNPC_Snark::CreateBehaviors` sets both from `sk_weapon_snark_jumprange`/`jumpspeed`
   (stores to the behavior's +0x14/+0x18, inlined).

5. `CAI_BaseZombie` layout (`ai_basezombie.h` at bms-cb-ai-r2 5c8759f8, no patch: the cause is
   upstream of these fields): retail has `m_fIsTorso` at 0xe56 and `m_fIsHeadless` at 0xe57
   (`CNPC_Zombie_*::SetZombieModel`), the header gives 0xe55/0xe56; retail
   `sizeof(CNPC_Zombie_Security)` = `sizeof(CAI_BaseZombie)` = 0xf34, the header gives 0xf38.
   Since the merge of bms-cb-ai-r2 dfd486a1 the field offsets match; only the size (0xf38) is
   left, which costs each zombie TU its factory `GetEntitySize`/`Create`.

6. `CAI_BaseAviator<>` (`ai_baseaviator.h`): retail has a constructor setting +0x10/+0x14 to
   200.0f/1200.0f (`CEntityFactory<CNPCXenProtozoan>::Create`), and `UpdateAnimations()` is not
   empty (109 bytes: if the activity is `ACT_IDLE` and the navigator's goal is active, set the
   ideal activity to the navigator's movement activity; protozoan's override inlines it).
   `CAI_BaseFlyer` has no `NEXT_CONDITION/NEXT_TASK/NEXT_SCHEDULE`; derived classes use
   `LAST_SHARED_* + 1/+1/+3` (one condition, one task, three schedules) until it has them.
7. `cb-npc2-util-spherequery-partitionmask.patch` (bms-server-r2, on top of
   `cb-ai-util-entities-partitionmask.patch`): retail `CEntitySphereQuery` takes a partition
   mask (`_ZN18CEntitySphereQueryC1ERK6Vectorfii`; protozoan passes 0x10).

Also needed here, filed by bms-cb-ai-r2 (this lane measures with them applied by `cb-npc2/tu.sh`): `cb-ai-const-mp-flags.patch` (the `FL_*`
block; `CNPC_Leech::Spawn`/`Touch` use `FL_SWIM` 0x1000, `FL_BASEVELOCITY` 0x1000000),
`cb-ai-eventlist-animevent.patch` (`animevent_t::Event()`), `cb-ai-cond-hear-grenade.patch`
(custom `COND_*` start at 72 in puffball and xentacle), `cb-ai-util-shared-blood-qangle.patch`
(`CNPC_Snark::SnarkExplode` calls the 5-argument `UTIL_BloodImpact`), `cb-ai-takedamageinfo-float64.patch`
(`CNPC_NihilanthPylon::TraceAttack` copies +0x64 with `movss`). This lane's earlier
`cb-npc2-const-fl-block.patch` and `cb-npc2-npcevent-event.patch` are withdrawn in their favour.

Landed and withdrawn: retail `ConVar` getters (bms-tier-r2), 108-byte `CTakeDamageInfo`
and the 27-entry Black Mesa `Class_T` (bms-server-r2), `MAX_EDICT_BITS` 12 (bms-headers).

## Notes (round 4)

- bms-cb-ai-r3 dbbd03b0 commits `requests/cb-ai-behaviorhost-no-debugflag.patch` as an empty file. cb-npc2 measures with
  `cb-npc2/overlay-patches/behaviorhost-no-debugflag.patch` (same intent: `CAI_BehaviorHost::m_fDebugInCreateBehaviors`
  back under `#ifdef DEBUG`); without it the four zombie TUs drop from whole-TU exact (the zombie base shifts by 1 byte).
- bms-cb-ai-r3: `cb-npc2-cb-ai-aviator-anglelimits-inline.patch` declares `CAI_BaseAviator<>::GetAngleLimits` `inline`
  (the osprey's override inlines the base call; the aviator copies in osprey/protozoan stay exact).
- `BreakOrDropPlayerHeldItem( CBaseEntity *, CBaseEntity *, CTakeDamageInfo *, float )` (player_pickup.cpp) has no header
  declaration yet; npc_xen_grunt.cpp declares it locally (bms-server-r2: player_pickup.h would be the place).

## cb-npc2-cb-ai-basesentry-loader-first.patch (for bms-cb-ai-r3)

`ai_basesentry.h` from 53adeb5d puts `DEFINE_CUSTOM_AI` last (loader at 0xec8, sizeof 0xecc). Retail has the
`CDefaultPlayerPickupVPhysics` base of `CNPC_Sentry_Ground` at 3784 = 0xec8
(`_ZThn3784_N18CNPC_Sentry_Ground13OnPhysGunDropEP11CBasePlayer13PhysGunDrop_t`), and the factories say
`npc_sentry_ground` 3808 / `npc_sentry_ceiling` 3812, so `CAI_BaseSentry` is 0xec8 with the loader in the padding
at 0xe35 (first member, as in the earlier request). With the patch: npc_sentry_ground 33 -> 44/50,
npc_sentry_ceiling 31 -> 32/35. The rest of the earlier `cb-npc2-cb-ai-basesentry.patch` is superseded by 53adeb5d.

## cb-npc2-cb-ai-behaviortreehost-bodies.patch, round 5 (for bms-cb-ai-r3)

The host is now complete apart from layout-level differences. Changes a host user must know:
- The task enum is inside `CAI_BehaviorTreeHost<>` and starts at `BaseClass::NEXT_TASK` (retail
  Xontroller `GetTaskID` returns 0x97.. because `CAI_BaseFlyer` adds `TASK_FLYER_UNKNOWN`; the Xen grunt's
  start at 0x96). `LAST_BEHAVIORTREEHOST_TASK` is gone; derived classes use `BaseClass::NEXT_TASK`.
- New host constructor allocates the root node with the host as outer (`CBehaviorTreeNodeNPCRootBase( HOST * )`);
  the root's default constructor is `= default` so the factory value-initialises (CBehaviorTreeNodeNPCRootCreate exact).
- `CBehaviorTreeNodeNPCTaskBase` gets a value constructor used by `TraverseKeyValuesNode`.
- `TraverseKeyValuesNode`, `GetTaskID`, tree-name getters, secondary-script switch, Assault/ControlPointSet inputs,
  `SetScriptedScheduleIgnoreConditions` written from retail; the static `g_BehaviorTreeParserCapabilityEntries`
  table (30 entries) lives in the header as in retail (one copy per host TU).
- Needs `cb-npc2-ai_schedule-parsehelpers-public.patch` (bms-server-r2): `CAI_SchedulesManager::GetMemoryID`,
  `GetPathID`, `GetGoalID` public.
Measured on npc_xen_grunt 82 -> 103/124 and npc_xontroller 0 -> 88/166.
