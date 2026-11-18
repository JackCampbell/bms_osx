# Request from bms-dedicated: CS:GO-era app system headers

Patch: `dedicated-appsystem-csgo.patch` (owners: bms-headers for `public/appframework/`,
`public/interfaces/`, `public/filesystem_passthru.h`, `public/tier2/`, `public/tier3/`; bms-tier for
`public/tier1/tier1.h`; `appframework/sdlmgr.cpp` is unowned).

Evidence from `dedicated_srv.so` (named retail):

- `IAppSystem` has 8 slots: Connect, Disconnect, QueryInterface, Init, Shutdown, **GetDependencies,
  GetTier, Reconnect** (vtable of `CFileSystem_Stdio`, slots 2-9). `CBaseAppSystem<I>::Reconnect` calls
  `ReconnectInterface(factory, name)` from CS:GO's `interfaces.cpp` (also linked; see
  `external/vpc/interfaces/interfaces.cpp` in the leak). This matches the leak's
  `external/vpc/public/appframework/iappsystem.h`.
- No `m_bIsPrimaryAppSystem`: `CTier1AppSystem<IFileSystem,0>::Connect` calls
  `ConnectTier1Libraries(&factory, 1)` unconditionally (48 bytes, no flag test), and every
  `CTier*AppSystem` returns its tier from `GetTier` (`external/vpc/public/tier1/tier1.h`,
  `tier2/tier2.h`). Removing the bool shifts every member of every app system by 4 bytes.
- The stage enum is CS:GO's (`CREATION, LOADING, CONNECTION, PREINITIALIZATION, INITIALIZATION, POSTINITIALIZATION, RUNNING, PRESHUTDOWN, SHUTDOWN, POSTSHUTDOWN, DISCONNECTION, DESTRUCTION, APPSYSTEM_GROUP_STAGE_COUNT, NONE`): launcher.so `LauncherMain` compares the error stage with 4 for `INITIALIZATION`.
- `IAppSystemGroup` has a virtual destructor and `bool PostInit()` / `void PreShutdown()` slots
  (vtable of `CDedicatedAppSystemGroup`: dtor, dtor, Create, PreInit, PostInit, Main, PreShutdown,
  PostShutdown, Destroy, Startup, Shutdown, LoadModuleDLL). `CAppSystemGroup::PostInit` returns true.
- `CAppSystemGroup` is 0x64 bytes: vptr, `m_Modules` +0x04, `m_Systems` +0x18, a
  `CUtlVector<CreateInterfaceFn>` +0x2c (`AddNonAppSystemFactory`), `m_SystemDict` +0x40,
  `m_pParentAppSystem` +0x5c, stage +0x60 (`GetCurrentStage`). `CSteamAppSystemGroup::m_pFileSystem`
  is at +0x64.

Effect, measured on dedicated_srv.so (retail-side functions exact, `ded_report.py`):
dedicated 70.2% -> 81.5%, filesystem 59.0% -> 71.8%, appframework 50.4% -> 68.5%, tier1 78.7% -> 79.8%.

Not done in the patch (left to the owners): the CS:GO `CAppSystemGroup` methods and stage enum
(`ReloadModule`, `LoadDependentSystems`, `SortDependentLibraries`, `ComputeDependencies`, ...), the
real `public/interfaces/interfaces.h` (the patch only declares the three functions) and the
`interfaces` library itself, and the callers that pass the removed `bIsPrimaryAppSystem` argument
outside this lane (`vstdlib/processutils.cpp`, `datacache/mdlcache.cpp`,
`movieobjects/dmemakefileutils.cpp`, `public/tier2/tier2dm.h`, `public/tier3/tier3dm.h`).
bms-dedicated already dropped it from `filesystem/QueuedLoader.cpp`.
