# Request patches from the engine lane (`bms-engine`)

Header changes outside `engine/` that the engine_srv numbers depend on. Each was measured
locally with `devtools/bytematch/bms/engine/apply_requests.sh` (applies all of them to the
working tree; `-R` reverts). Owner lane in brackets.

| Patch | Owner | Change | Evidence |
|---|---|---|---|
| `engine-max-edict-bits.patch` | bms-headers | `MAX_EDICT_BITS` 11 -> 12 (4096 edicts, 8192 ehandle entries) | `CBitVec<MAX_EDICTS>` is 0x200 bytes in retail `CClientFrame::CopyFrame` (ours 0x100); retail `CClientFrame` 540 bytes vs 284. engine_srv +166 exact, 0 regressions |
| `engine-netchannel-tempents.patch` | bms-headers | CS:GO `INetChannelInfo::TEMPENTS` group after `EVENTS`; `SVC_TempEntities::GetGroup` returns it | retail `SVC_GameEvent::GetGroup` = 5, `SVC_TempEntities::GetGroup` = 6, every later group +1; `CNetChan::m_MsgStats` one int longer |
| `engine-iappsystem.patch` | bms-headers | CS:GO `IAppSystem`: `AppSystemInfo_t` (moved from IAppSystemGroup.h), `AppSystemTier_t`, `GetDependencies`/`GetTier`/`Reconnect` with CS:GO default bodies, `ReconnectInterface` declaration; `GetTier` overrides in `CTier2/3AppSystem`; pass-through forwards in `filesystem_passthru.h` | retail `IAppSystem` vtable has 8 slots; `CBaseAppSystem<I>::GetTier` returns 4, `CTierNAppSystem::GetTier` returns N, `Reconnect` calls `ReconnectInterface`. Every IAppSystem-derived virtual call is +0xc |
| `engine-tier1-gettier.patch` | bms-tier | `CTier1AppSystem::GetTier` returns `APP_SYSTEM_TIER1` | retail `CTier1AppSystem<IDedicatedServerAPI,0>::GetTier` |

The netchannel + IAppSystem patches together with the engine-side `NET_FRAMES_BACKUP` and
`CBaseServer` changes moved engine_srv from 4666 to 5077 exact functions, 0 regressions.

Note: Crowbar's `interfaces/interfaces.h` is not the CS:GO one verbatim (that one redefines
interface version macros such as `VEngineCvar007` that contradict retail's strings), so the
patch declares `ReconnectInterface` in `IAppSystem.h` instead of including it.
