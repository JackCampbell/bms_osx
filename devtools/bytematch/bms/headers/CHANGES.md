# bms-headers changelog

Shared header changes on branch `bms-headers` (`public/` and `common/`, except
the tier directories). Each entry names the retail evidence and the request
patches other lanes need (`../requests/headers-*.patch`). Metric:
`fnmatch_named.py` against the Linux `_srv` modules of build 26713286, recipe
r3; "fn" is functions exact, "B" bytes exact.

## Integration state

With every change below, the lanes' current branches overlaid for their own
directories (engine `bms-engine-r2`, materialsystem `bms-matsys`, datacache,
studiorender, scenefilecache and soundemittersystem `bms-libs`, tier dirs
`bms-tier` plus `headers-appsystem-tier1.patch`) and the outstanding request
patches applied, the four engine-side modules compile (engine 171/171 TUs) and
measure:

| module | fn exact | fn % | bytes % |
|---|---:|---:|---:|
| engine_srv | 5867 / 6523 | 89.9 | 69.7 |
| datacache | 605 / 659 | 91.8 | 62.2 |
| studiorender | 893 / 931 | 95.9 | 89.0 |
| materialsystem | 3562 / 3625 | 98.3 | 80.2 |

(Baseline at 240f87d5: 71.1, 63.8, 85.4 and 72.4 % of functions.)

## Requests from other lanes

| request | decision | why |
|---|---|---|
| engine-max-edict-bits | already in (2) | identical |
| engine-iappsystem | rejected, superseded by (1) | same slots, but keeps `m_bIsPrimaryAppSystem`; retail `CTier1AppSystem::Connect` has no flag test (libs, dedicated and this lane all show it) |
| engine-netchannel-tempents | applied (5) | found here too |
| engine-spatialpartition | applied (6), replaces this lane's version | superset (adds `PARTITION_CLIENT_TRIGGER_ENTITIES`) |
| engine-staticprops | applied (8) | `ICollideable` part identical to this lane's |
| engine-modelinfo | applied (8) | identical to this lane's |
| engine-sendprop-priority | applied (9) | |
| engine-ray-worldaxis | applied (10) | |
| engine-server-interfaces | applied (11) | bms-server must update `CServerGameClients::ClientActive` |
| engine-bspfile, engine-multiblend-disp | applied (12) | |
| engine-tier1-gettier | not mine (bms-tier); same as `headers-appsystem-tier1.patch` | |
| tier-appsystem | rejected, superseded by (1) | keeps the primary-app-system flag (see above); slots identical |
| tier-icvar-cvar-linkage | applied (4) | needed by bms-tier's `interfaces.h` |
| tier-engine, tier-tier23-interfaces | not mine (engine, tier2/tier3) | applied locally for the integration build |
| bms-tier `public/interfaces/interfaces.h` | adopted byte for byte (4) | avoids an add/add conflict; superset of this lane's file |
| dedicated-appsystem-csgo | `IAppSystem`/tier2/tier3 parts identical to (1); `IAppSystemGroup` part applied (4); `public/tier1/tier1.h` part is bms-tier's (same as `headers-appsystem-tier1.patch`); `appframework/sdlmgr.cpp` is unowned | |
| dedicated-ifilesystem-vpk | applied (13), replaces this lane's version | all six return void |
| dedicated-crypto-cryptopp561, dedicated-zip_utils-memdbgon | applied (16) | byte-exact gains in dedicated_srv |
| dedicated-stringpool | not mine (`public/tier1`) | |
| libs-idatacache, libs-scenefilecache | applied (14), replace this lane's identical versions | |
| libs-istudiorender, libs-soundemitter | applied (14) | |
| libs-shaderapi | applied (15) | |
| libs-iappsystem, libs-tier1-appsystem, libs-tier0-telemetry, libs-tier1-utlmemory, libs-tier1-utlrbtree | superseded / not mine | marked superseded by bms-libs |
| libs-tier1-convar | not mine (`public/tier1`) | |
| matsys-headers | applied (15), replaces this lane's partial `IMaterial`/`ITexture`/CSM version | verified against all 24 materialsystem TUs; measured 82.1 % here vs 90.0 % in bms-matsys |
| matsys-icvar | applied (4) | identical to this lane's |

Saved overlays (`/Volumes/Storage/sco/bms-survey/requests/`): the
public/common parts of `engine-overlay-f1b4b064.patch` are exactly the engine
request patches, and `tier-overlay-e0ca326e.patch` is the tier requests; nothing
extra to take.

## MAX_EDICT_BITS: 12

The datatables lane's 23-bit EHANDLE props do not imply 13. Retail
`SendProxy_EHandleToInt` masks the serial with 0x7ff and shifts it by 12
(`iSerialNum << MAX_EDICT_BITS`), so the 23 bits are 12 index bits plus an
11-bit serial (`NUM_NETWORKED_EHANDLE_SERIAL_NUMBER_BITS` 11). Engine
`g_FreeEdicts` (`CBitVec<MAX_EDICTS>`) is 0x200 bytes (4096 bits), retail
`CClientFrame` is 540 bytes (engine lane), and server code masks handle
indices with 0x1fff and shifts by 13 (`NUM_ENT_ENTRY_BITS` = 12 + 1, about
4,900 sites). With 13, the mask would be 0x3fff.

## Outstanding requests to other lanes

- bms-tier: `headers-appsystem-tier1.patch` (no primary-app-system flag,
  `GetTier`; bms-tier's `tier1.h` still has the flag and does not compile
  against this branch's `CTier0AppSystem`), `headers-cvar-tier.patch` (CCvar
  Vector overload stub).
- bms-engine: `headers-vengineserver-engine.patch` (`ManageAddonsForActiveSession`,
  `GetWorkshop`), `headers-enginetrace-engine.patch` (EngineTrace004 stubs and
  the `GetPointContents` caller), `headers-matsys-engine.patch`
  (`BindLocalCubemap` origin argument), and tier's `tier-engine.patch`.
- bms-server: `headers-ifaces-server.patch` (`CAI_MoveProbe` trace list via
  `enginetrace`, `CCollisionProperty` without `OnPreQuery_V1`, with
  `GetRequiredTriggerFlags`/`GetVPhysicsObject`), and the three-argument
  `CServerGameClients::ClientActive( edict_t *, bool bLoadGame, bool bIsFakeClient )`.
- bms-client: `IClientRenderable::GetColorModulationAlpha` /
  `GetMaterialVarsToColorModulatate` on its implementers, `ICollideable` as above.

## Entries

### 1. CS:GO-era app-system framework (48aa4ac8)

- `IAppSystem` gains `GetDependencies()`, `GetTier()` and `Reconnect()` after
  `Shutdown()` (every app-system interface's vtable is 3 slots longer;
  `IDataCache`'s "+0x0c" call offsets). `AppSystemInfo_t` and the new
  `AppSystemTier_t` move into `IAppSystem.h`.
- `CBaseAppSystem` implements them (`NULL`, `APP_SYSTEM_TIER_OTHER`,
  `ReconnectInterface()`); `CTier0AppSystem` is empty (no primary-app-system
  flag); `CTier2AppSystem`/`CTier3AppSystem` (and the dm variants) connect
  unconditionally and override `GetTier()`. `CFileSystemPassThru` forwards
  the new methods.
- Evidence: `_ZTV` of every `CBaseAppSystem<...>`/`CTierNAppSystem<...>` in
  the `_srv` modules; retail `CTier1AppSystem::Connect` has no primary check.
- Metric: engine_srv 71.1 -> 73.8 %, datacache 63.8 -> 74.8 %, studiorender
  85.4 -> 89.2 %, materialsystem 72.4 -> 73.3 %, server_srv 9571 -> 9645 of
  19,409 (49.3 -> 49.7 %; the commit message's 9632 came from a build with
  stale objects and is corrected here).

### 2. Edict and EHANDLE limits (bb918d77)

- `MAX_EDICT_BITS` 12 and `NUM_NETWORKED_EHANDLE_SERIAL_NUMBER_BITS` 11, see
  above. engine_srv 73.8 -> 76.5 % (+167). The server number in the commit
  message (9632 -> 9743) is from a build with stale objects and was not
  re-measured.

### 3. `IVEngineServer` (41470a5d)

- `ManageAddonsForActiveSession( bool, const char *, const char * )` after
  `GetIServer()` (slot 120) and `IWorkshop *GetWorkshop()` after
  `SetPausedForced()` (slot 125). Retail `ManageAddonsForActiveSession` is
  empty, `GetWorkshop` returns the engine's `g_pWorkshop`; the server calls
  slot 125 on `engine`. engine_srv +4. The server number in the commit message
  (+91) is from a build with stale objects.

### 4. App-system follow-ups (510db395)

bms-tier's `interfaces.h`, bms-dedicated's `IAppSystemGroup.h`, `icvar.h`
linkage and Vector overload.

### 5. `INetChannelInfo::TEMPENTS` (94757f79)

### 6. Spatial partition callbacks (e4e2bc44)

### 7. CS:GO `IEngineTrace` (de1c1ee6)

`GetPointContents( pos, contentsMask, ppEntity )`, `GetPointContents_WorldOnly`
at slot 1, `ITraceListData *`, `CBrushQuery &`, CS:GO `GetBrushInfo` and seven
new methods; `ITraceListData`, `CBrushQuery`, `BrushSideInfo_t`,
`DebugTraceCounterBehavior_t`. engine_srv +17 with the stubs.

### 8. Static props, `IClientRenderable`, `ICollideable`, `IVModelInfo` (5092d26f)

### 9. Send-prop priority (86a309f1)

### 10. `Ray_t::m_pWorldAxisTransform` (4811efbb)

### 11. `IServer::GetNumHumanPlayers`, three-argument `ClientActive` (7594c509)

### 12. World lights v1, multiblend displacements (2ab34c47)

### 13. `IFileSystem` VPK slots (5b6f4104)

### 14. bms-libs headers (6f912a2f)

### 15. Material system and shader API (90209237)

### 16. `crypto.cpp` on Crypto++ 5.6.1, `zip_utils.cpp` without memdbgon (8d1ac18b)

## Not done

- `CDispCollTree` is 0xf8 bytes in retail (ours 256 after the multiblend
  change's `m_nSurfaceProps[4]`): a new dword at 0x24 and smaller vectors.
- `vgui::Panel` (215 retail slots, 212 ours) and the VGUI family: the three
  extra slots have no names in any module yet.
- `IVEngineClient` (VEngineClient015, +18), `IBaseClientDLL` (VClient018),
  `IPrediction` (002), `IInputSystem` (+4).
- `IVEfx`: the stripped client engine suggests retail drops
  `CL_GetActiveDLights` and `Draw_DecalNameFromIndex`; left alone (low
  confidence, SDK client code calls both).
- A local copy of the 2018 CS:GO source leak exists in the HL2 project's
  scratch (`byte-match-survey/lane-togl-scratch/cand/`); it was not used.
