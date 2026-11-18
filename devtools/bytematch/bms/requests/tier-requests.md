# bms-tier request patches

Apply all three together with the bms-tier commit that adds `interfaces/interfaces.cpp`
(BMS uses CS:GO's appframework/interfaces layer: `ConnectTier1Libraries()` only calls
`ConnectInterfaces()`, which owns every interface global).

| Patch | Owner | Why (retail evidence) |
|---|---|---|
| `tier-icvar-cvar-linkage.patch` | bms-headers (`public/icvar.h`) | Required to compile: bms-tier's `tier1.h`/`interfaces.h` declare `extern ICvar *cvar` (C++ linkage). Retail `cvar` is a hidden local (`b` in engine_srv/vstdlib), not a `DLL_EXPORT` C symbol; default visibility also forces GOT instead of GOTOFF access. |
| `tier-appsystem.patch` | bms-headers (`public/appframework/IAppSystem.h`, `IAppSystemGroup.h`, `public/filesystem_passthru.h`) | Retail vtables have 8 IAppSystem slots: `CBaseAppSystem<ICvar>::GetDependencies/GetTier/Reconnect` (GetTier returns 4 = `APP_SYSTEM_TIER_OTHER`, Reconnect calls `ReconnectInterface`). Additions are the leak's `external/vpc` (CS:GO) versions, with `AppSystemInfo_t` moved from `IAppSystemGroup.h` as CS:GO does; the leak's `CTier0AppSystem` primary-system logic is kept. Pass-throughs match `external/vpc/public/filesystem_passthru.h`. tier1 +8 functions, vstdlib +21, 0 lost. Every class that implements an `IAppSystem` interface by hand must now derive from `CBaseAppSystem<>` or add the three methods (engine: see next row; other modules will hit the same compile error). |
| `tier-engine-toolframework-appsystem.patch` | bms-engine (`engine/toolframework.cpp`) | Retail `CToolFrameworkInternal` vtable slots 5-7 are `CBaseAppSystem<IToolFrameworkInternal>` defaults, so the class derives from `CBaseAppSystem< IToolFrameworkInternal >`. Needed to compile with `tier-appsystem.patch`. |
| `tier-tier23-interfaces.patch` | unowned (`tier2/`, `tier3/`) | Avoids duplicate definitions of the globals now in `interfaces.cpp`. Retail `ConnectTier3Libraries`/`DisconnectTier3Libraries`/`DisconnectTier2Libraries` are empty (5 bytes). Retail `ConnectTier2Libraries` registers CS:GO resource precachers (`CBaseResourcePrecacher::RegisterAll`, `s_bPrecachesRegistered`, 5 systems via `g_pPrecacheSystem`); no local source, not reconstructed. |
