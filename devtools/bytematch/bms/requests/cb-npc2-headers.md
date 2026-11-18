# Requests from bms-cb-npc2 (Crowbar NPC files, second half)

The lane measures its files with these patches applied to copies of the tree files
(`devtools/bytematch/bms/cb-npc2/tu.sh`, see `cb-npc2/overlay/README.md`). Each one moves
framework inlines that the NPCs use; without them those functions can't match.

## bms-headers-r2

1. `cb-npc2-networkvar-array-set.patch` (`public/networkvar.h`): the `CNetworkArray` setter
   compares with `m_Value[i] != val` instead of `memcmp` (CS:GO), like
   `server-r2-networkvar-set.patch` does for `CNetworkVarBase::Set`.

## bms-server-r2

2. `cb-npc2-ai_basenpc.patch` (`game/server/ai_basenpc.h`): declares
   `static int CAI_BaseNPC::GetOrCreateActivityID( const char * )` (retail symbol
   `_ZN11CAI_BaseNPC21GetOrCreateActivityIDEPKc`, defined in `ai_activity.cpp`), used by Crowbar NPC
   schedule setup; makes `Break( CBaseEntity * )` protected (`CNPCPuffballFungus::Event_Killed` calls it).
3. `cb-npc2-util-partition-mask.patch` (`game/server/util.h`, `util.cpp`): `UTIL_EntitiesInBox`,
   `UTIL_EntitiesAlongRay` and `UTIL_EntitiesInSphere` take a trailing `int nPartitionMask`
   (CS:GO; retail symbols end in `...CFlaggedEntitiesEnumi` and pass it as the first argument of
   `EnumerateElements*`); the inline list wrappers take it too, defaulting to
   `PARTITION_ENGINE_NON_STATIC_EDICTS` (0x10, what `CNPCPuffballFungus::GatherConditions` passes).

## bms-cb-ai-r2

4. `cb-npc2-cb-ai-jump-setters.patch` (`game/server/bms/ai_behavior_jump.h`, your header): inline
   `SetJumpRange( float )`/`SetJumpSpeed( float )` for `m_flJumpRange`/`m_flJumpSpeed`;
   `CNPC_Snark::CreateBehaviors` sets both from `sk_weapon_snark_jumprange`/`jumpspeed`
   (stores to the behavior's +0x14/+0x18, inlined).

5. `CAI_BaseZombie` layout (`ai_basezombie.h` at bms-cb-ai-r2 5c8759f8, no patch: the cause is
   upstream of these fields): retail has `m_fIsTorso` at 0xe56 and `m_fIsHeadless` at 0xe57
   (`CNPC_Zombie_*::SetZombieModel`), the header gives 0xe55/0xe56; retail
   `sizeof(CNPC_Zombie_Security)` = `sizeof(CAI_BaseZombie)` = 0xf34, the header gives 0xf38.
   With those fixed, `npc_zombie_security/scientist/grunt.cpp` gain their last 3/6/6 functions
   (factory `GetEntitySize`/`Create`, `SetZombieModel`, torso `Spawn`), all same instructions today.

Also needed here, filed by bms-cb-ai-r2 (this lane measures with copies in
`cb-npc2/overlay-patches/from-cb-ai-*.patch`): `cb-ai-const-mp-flags.patch` (the `FL_*`
block; `CNPC_Leech::Spawn`/`Touch` use `FL_SWIM` 0x1000, `FL_BASEVELOCITY` 0x1000000),
`cb-ai-eventlist-animevent.patch` (`animevent_t::Event()`), `cb-ai-cond-hear-grenade.patch`
(custom `COND_*` start at 72 in puffball and xentacle), `cb-ai-util-shared-blood-qangle.patch`
(`CNPC_Snark::SnarkExplode` calls the 5-argument `UTIL_BloodImpact`), `cb-ai-takedamageinfo-float64.patch`
(`CNPC_NihilanthPylon::TraceAttack` copies +0x64 with `movss`). This lane's earlier
`cb-npc2-const-fl-block.patch` and `cb-npc2-npcevent-event.patch` are withdrawn in their favour.

Landed and withdrawn: retail `ConVar` getters (bms-tier-r2), 108-byte `CTakeDamageInfo`
and the 27-entry Black Mesa `Class_T` (bms-server-r2), `MAX_EDICT_BITS` 12 (bms-headers).
