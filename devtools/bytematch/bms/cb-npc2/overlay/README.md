# Measurement-only header overlays (lane bms-cb-npc2)

`tu.sh` mounts changed copies of framework files over the tree inside the compile container,
so the lane's Crowbar NPC files are measured against retail's framework before the owning
lanes land the changes. Nothing here is part of the build. Sources, lowest priority first:

1. `obj_logs/npc2/overlay-lanes/`: unmerged header commits of other lanes, exported by
   `../sync_overlay.sh` (default `bms-headers-r2` public/common headers and `bms-cb-ai-r2`
   `game/server/bms/*.h`, e.g. the drowning/jump behaviors and `ai_basezombie.h`).
2. Patches applied to copies of the current tree files (skipped once the tree contains them):
   `../overlay-patches/*.patch` (copies of other lanes' pending requests, `from-<lane>-*`),
   `../../requests/cb-npc2-*.patch` (this lane's requests, see `../../requests/cb-npc2-headers.md`)
   and `../../requests/server-r2-*.patch` (the server lane's pending requests, which its
   numbers are measured with).
3. Full files under this directory (none at the moment).

`NO_OVERLAY=1 tu.sh ...` measures the plain tree.

| patch | change | evidence (server_srv.so) | owner |
|---|---|---|---|
| `overlay-patches/from-cb-ai-const-mp-flags.patch` | `HL2_DLL` no longer selects the singleplayer `FL_*` block (`FL_ANIMDUCKING` at bit 2, so `FL_SWIM` = `1<<12`, `FL_BASEVELOCITY` = `1<<24`) | `CNPC_Leech::Spawn` adds `0x1000`, `Touch` adds `0x1000000` | bms-headers-r2 (filed by bms-cb-ai-r2) |
| `requests/server-r2-networkvar-set.patch` + `requests/cb-npc2-networkvar-array-set.patch` | `CNetworkVarBase::Set` and the array setter compare with `!=` instead of `memcmp` (CS:GO) | `SetGravity`/`m_iHealth`/`SetBaseVelocity` inlines use `comiss`/`cmp` | bms-headers-r2 |
| `overlay-patches/from-cb-ai-eventlist-animevent.patch` | CS:GO `animevent_t::Event()`: `type & AE_TYPE_NEWEVENTSYSTEM` selects the 16-bit event at offset 2; Black Mesa's shared anim events | `CNPC_Leech::HandleAnimEvent` | bms-server-r2 (filed by bms-cb-ai-r2) |
| `overlay-patches/from-cb-ai-takedamageinfo-float64.patch` | `CTakeDamageInfo` +0x64 is a float | `CNPC_NihilanthPylon::TraceAttack` copies it with `movss` | bms-server-r2 (filed by bms-cb-ai-r2) |
| `requests/cb-npc2-ai_basenpc.patch` | `CAI_BaseNPC::GetOrCreateActivityID`; `Break` protected | `CNPC_Tentacle` schedule setup; `CNPCPuffballFungus::Event_Killed` calls `Break` | bms-server-r2 |
| `requests/cb-npc2-util-partition-mask.patch` | `UTIL_EntitiesInBox`/`AlongRay`/`InSphere` take a partition mask (default `PARTITION_ENGINE_NON_STATIC_EDICTS`), the list wrappers pass it | retail symbols `_Z21UTIL_EntitiesInSphereRK6VectorfP20CFlaggedEntitiesEnumi` etc.; puffball passes 0x10 | bms-server-r2 |
| `overlay-patches/from-cb-ai-util-shared-blood-qangle.patch` | `UTIL_BloodImpact`/`UTIL_BloodDrips` take a trailing `CBaseEntity *` | `CNPC_Snark::SnarkExplode` | bms-server-r2 (filed by bms-cb-ai-r2) |
| `requests/cb-npc2-cb-ai-jump-setters.patch` | inline `SetJumpRange`/`SetJumpSpeed` on cb-ai's `CAI_JumpBehavior` (patched onto the header exported from bms-cb-ai-r2) | `CNPC_Snark::CreateBehaviors` stores +0x14/+0x18 directly | bms-cb-ai-r2 |
| `overlay-patches/from-cb-ai-cond-hear-grenade.patch` | shared `COND_HEAR_GRENADE` (custom conditions start at 72) | puffball/xentacle `COND_*` ids | bms-server-r2 (filed by bms-cb-ai-r2) |

Landed since round 1 and dropped here: retail `ConVar` (bms-tier-r2), 108-byte
`CTakeDamageInfo` (bms-server-r2), `MAX_EDICT_BITS` 12 (bms-headers), Black Mesa `Class_T`
(bms-server-r2; `npc_classify_bms.h` removed).
