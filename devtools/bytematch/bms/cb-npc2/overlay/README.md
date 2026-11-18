# Measurement-only header overlays (lane bms-cb-npc2)

`tu.sh` mounts these files over the tree inside the compile container, so the lane's
Crowbar NPC files are measured against retail's framework headers before the owning lanes
land them. Nothing here is part of the build; each item is a request to its owner
(see `../../requests/cb-npc2-headers.md`). Pending changes of other lanes are exported by
`../sync_overlay.sh` into `obj_logs/npc2/overlay-lanes/` and mounted underneath these files.

| file | change | evidence (server_srv.so) | owner |
|---|---|---|---|
| `public/const.h` | bms-headers' `MAX_EDICT_BITS` 12 plus the multiplayer `FL_*` block (`FL_ANIMDUCKING` at bit 2, so `FL_SWIM` = `1<<12`, `FL_BASEVELOCITY` = `1<<24`) although `HL2_DLL` is defined | `CNPC_Leech::Spawn` adds `0x1000`, `Touch` adds `0x1000000` | bms-headers |
| `public/networkvar.h` | `CNetworkVarBase::Set` and the array setter compare with `!=` instead of `memcmp` (CS:GO) | `SetGravity`/`m_iHealth`/`SetBaseVelocity` inlines use `comiss`/`cmp` | bms-headers |
| `public/tier1/convar.h` | retail `ConVar`: virtual `GetFloat`/`GetInt`/`GetVector` (slots 11 to 13) whose inline body returns the value XOR `this` for a root convar and calls the parent otherwise; `CVValue_t` with the vector value, callback vector (layout from lane-tier.md) | `ConVar::GetInt` @0xb77840, every `sk_*` read in NPC code | bms-tier |
| `game/shared/npcevent.h` | CS:GO `animevent_t::Event()`: `type & AE_TYPE_NEWEVENTSYSTEM` selects the 16-bit event at offset 2 | `CNPC_Leech::HandleAnimEvent` | bms-server |
| `game/shared/takedamageinfo.h` | `CTakeDamageInfo` is `0x6c` bytes: two ints at `0x64`/`0x68`, zeroed by `Init` | `CTakeDamageInfo::Init` @0x3d4210 | bms-server |
