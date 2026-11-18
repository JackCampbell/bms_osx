# bms-headers changelog

Shared header changes on branch `bms-headers` (`public/` and `common/`, except
the tier directories). Each entry names the retail evidence, the request
patches other lanes must apply with it (`../requests/headers-*.patch`), and the
metric change measured with those patches applied. Metric: `fnmatch_named.py`
against the Linux `_srv` modules of build 26713286, recipe r3; "fn" is
functions exact, "B" bytes exact.

## 1. CS:GO-era app-system framework

- `IAppSystem` gains `GetDependencies()`, `GetTier()` and `Reconnect()` after
  `Shutdown()` (every app-system interface's vtable is 3 slots longer;
  `IDataCache`'s "+0x0c" call offsets). `AppSystemInfo_t` and the new
  `AppSystemTier_t` move into `IAppSystem.h`.
- `CBaseAppSystem` implements them (`NULL`, `APP_SYSTEM_TIER_OTHER`,
  `ReconnectInterface()`); `CTier0AppSystem` is empty (no primary-app-system
  flag); `CTier2AppSystem`/`CTier3AppSystem` (and the dm variants) connect
  unconditionally and override `GetTier()`.
- New `public/interfaces/interfaces.h` declares `ConnectInterfaces`,
  `DisconnectInterfaces` and `ReconnectInterface`.
- `CFileSystemPassThru` forwards the three new methods.
- Evidence: `_ZTV` of every `CBaseAppSystem<...>`/`CTierNAppSystem<...>` in
  the `_srv` modules; retail `CTier1AppSystem::Connect` has no primary check;
  the per-tier `GetTier` overrides; `CMaterialSystem`/`CMDLCache` override all
  three.
- Requests: `headers-appsystem-tier1.patch` (bms-tier, `CTier1AppSystem`),
  `headers-appsystem-engine.patch` (`CToolFrameworkInternal` on
  `CBaseAppSystem`), `headers-appsystem-matsys.patch` (`CMaterialSystem`
  overrides, `CDummyMaterialSystem` on `CBaseAppSystem`),
  `headers-appsystem-libs.patch` (`CMDLCache` overrides, no `BaseClass(false)`),
  `headers-interfaces-lib.md` (the `interfaces` library, needed at link time).
  The tree only compiles with all four patches applied.

## 2. Edict and EHANDLE limits (`const.h`)

- `MAX_EDICT_BITS` 11 -> 12 (4096 edicts, `NUM_ENT_ENTRY_BITS` 13, 8192
  handle entries) and `NUM_NETWORKED_EHANDLE_SERIAL_NUMBER_BITS` 10 -> 11
  (23-bit networked EHANDLEs).
- Evidence: engine `g_FreeEdicts` (`CBitVec<MAX_EDICTS>`) is 0x200 bytes;
  server code masks handles with 0x1fff / shifts by 13 (about 4,900 sites);
  `SendProxy_EHandleToInt` masks the serial with 0x7ff and shifts it by 12;
  the datatables lane's 23-bit `SendPropEHandle`s.
- No requests.

## 3. `IVEngineServer` (VEngineServer023)

- `ManageAddonsForActiveSession( bool, const char *, const char * )` after
  `GetIServer()` (slot 120) and `IWorkshop *GetWorkshop()` after
  `SetPausedForced()` (slot 125).
- Evidence: `CVEngineServer` `_ZTV` (127 slots); retail
  `ManageAddonsForActiveSession` is empty, `GetWorkshop` returns the engine's
  `g_pWorkshop` (a `CBlackMesaWorkshopBase`, derived from `IWorkshop`); the
  server calls slot 125 on `engine` in several `LevelInitPreEntity`s.
- Request: `headers-vengineserver-engine.patch` (implementations; declares
  `extern IWorkshop *g_pWorkshop`, which Crowbar's
  `CBlackMesaWorkshopBase.cpp` defines; not in our tree yet).
