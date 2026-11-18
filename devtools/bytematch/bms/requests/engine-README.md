# Request patches from the engine lane (`bms-engine`)

Header changes outside `engine/` that the engine_srv numbers depend on. Each was measured
locally with `devtools/bytematch/bms/engine/apply_requests.sh` (applies all of them to the
working tree; `-R` reverts). Owner lane in brackets.

| Patch | Owner | Change | Evidence |
|---|---|---|---|
| `engine-max-edict-bits.patch` | bms-headers | `MAX_EDICT_BITS` 11 -> 12 (4096 edicts, 8192 ehandle entries) | `CBitVec<MAX_EDICTS>` is 0x200 bytes in retail `CClientFrame::CopyFrame` (ours 0x100); retail `CClientFrame` 540 bytes vs 284. engine_srv +166 exact, 0 regressions |
| `engine-netchannel-tempents.patch` | bms-headers | CS:GO `INetChannelInfo::TEMPENTS` group after `EVENTS`; `SVC_TempEntities::GetGroup` returns it | retail `SVC_GameEvent::GetGroup` = 5, `SVC_TempEntities::GetGroup` = 6, every later group +1; `CNetChan::m_MsgStats` one int longer |
| `engine-iappsystem.patch` | bms-headers | CS:GO `IAppSystem`: `AppSystemInfo_t` (moved from IAppSystemGroup.h), `AppSystemTier_t`, `GetDependencies`/`GetTier`/`Reconnect` with CS:GO default bodies, `ReconnectInterface` declaration; `GetTier` overrides in `CTier2/3AppSystem`; pass-through forwards in `filesystem_passthru.h` | retail `IAppSystem` vtable has 8 slots; `CBaseAppSystem<I>::GetTier` returns 4, `CTierNAppSystem::GetTier` returns N, `Reconnect` calls `ReconnectInterface`. Every IAppSystem-derived virtual call is +0xc |
| `engine-sendprop-priority.patch` | bms-headers | CS:GO send-prop priority: `byte m_priority` after `m_fHighLowMul` (default `SENDPROP_DEFAULT_PRIORITY` 128 set in the ctor), `Get/SetPriority`, trailing `byte priority` parameter on `SendPropFloat/Vector/VectorXY/Angle/QAngles/Int/String/DataTable/Array3` | retail mangled names end in `unsigned char`; `SendProp` is 84 bytes; `SendPropInt` stores 0x80 then the parameter at +0x38; `m_Flags` at 0x3c. Also affects the server lane (every `SendPropInt` call site) |
| `engine-spatialpartition.patch` | bms-headers | CS:GO `IPartitionQueryCallback` (virtual dtor, `OnPreQuery(mask)`, `OnPostQuery(mask)`; no `_V1`), `ISpatialPartition::InstallQueryCallback` back in the `_V1` slot (trailing one removed), `PARTITION_CLIENT_TRIGGER_ENTITIES` (1<<8) in `PARTITION_ALL_CLIENT_EDICTS` | retail `CSpatialPartition` vtable slot 12 is `InstallQueryCallback`, `InvokeQueryCallbacks` calls +8/+0xc, server `IPartitionQueryCallback` vtable = dtor, dtor, pure, pure; `ElementMoved` masks 0x1ac / 0xfe53 |
| `engine-ray-worldaxis.patch` | bms-headers | CS:GO `Ray_t::m_pWorldAxisTransform` after `m_Extents`, NULL in a new default ctor and in both `Init`s | `m_IsRay` at 0x44 (was 0x40); `CM_TraceToDispTree<true>` zeroes ray+0x40 first |
| `engine-staticprops.patch` | bms-headers | BMS `StaticPropLump_t` (80 bytes: `color32 m_DiffuseModulation`, `unsigned int m_FlagsEx` after the lightmap resolution) and CS:GO `STATIC_PROP_FLAGS_EX_*`; `IClientRenderable::GetColorModulationAlpha` (after `GetColorModulation`) and `GetMaterialVarsToColorModulatate` (last, Crowbar's spelling) with `CDefaultClientRenderable` defaults; CS:GO `ICollideable::GetRequiredTriggerFlags`/`GetVPhysicsObject` (last) | retail `UnserializeLump<StaticPropLump_t>` reads 0x50 bytes; `CStaticProp::Init` copies 0x50 bytes and converts lump+0x48..0x4b to floats; `DisableCSMRenderingForStaticProp` ORs 2 into lump+0x4c; retail `CStaticProp` vtables (renderable table has the two new slots, collideable table ends with the two CS:GO slots). Server/client implementers of these interfaces need the same methods |
| `engine-server-interfaces.patch` | bms-headers (eiface.h also bms-server) | `IServer::GetNumHumanPlayers() const` after `DisconnectClient`; `IServerGameClients::ClientActive( edict_t*, bool bLoadGame, bool bIsFakeClient )` | retail `CGameServer` vtable slot after `DisconnectClient`; `CServerPlugin::ClientActive(edict_t*, bool, bool)` passes both bools to `serverGameClients` slot 2; `CBaseServer::CreateFakeClient` passes true, every other `ActivatePlayer` caller false; server_srv has `CServerGameClients::ClientActive(edict_t*, bool, bool)` |
| `engine-worldlights.patch` | bms-headers | CS:GO `dworldlight_t::shadow_cast_offset` after `normal` (100 bytes), `dworldlight_version0_t` (old 88-byte layout), `LUMP_WORLDLIGHTS_VERSION` 1 | retail `Mod_LoadWorldlights` divides version-1 lumps by 100 and converts version-0 lumps (/88), zeroing +0x24..+0x2c; `type` at 0x34, `radius` 0x48 |
| `engine-tier1-gettier.patch` | bms-tier | `CTier1AppSystem::GetTier` returns `APP_SYSTEM_TIER1` | retail `CTier1AppSystem<IDedicatedServerAPI,0>::GetTier` |

The sendprop, spatial partition and Ray_t patches with the engine-side `CSpatialPartition` changes
moved engine_srv from 5077 to 5172 exact, 0 regressions.

The netchannel + IAppSystem patches together with the engine-side `NET_FRAMES_BACKUP` and
`CBaseServer` changes moved engine_srv from 4666 to 5077 exact functions, 0 regressions.

Note: Crowbar's `interfaces/interfaces.h` is not the CS:GO one verbatim (that one redefines
interface version macros such as `VEngineCvar007` that contradict retail's strings), so the
patch declares `ReconnectInterface` in `IAppSystem.h` instead of including it.
