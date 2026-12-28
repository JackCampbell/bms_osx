# dedicated

Interfaces provided by `dedicated.dll` on Windows and `dedicated.so` on Linux. [Back to the index](README.md).

## IDedicatedExports

- **Version name:** `VENGINE_DEDICATEDEXPORTS_API_VERSION003`
- **Declared in:** [public/idedicatedexports.h](../../public/idedicatedexports.h#L18)
- **Provided by:** `CDedicatedExports` in [dedicated/sys_common.cpp](../../dedicated/sys_common.cpp#L141)

| # | Function | Notes |
|--:|---|---|
| 0 | `bool Connect( CreateInterfaceFn factory )` | From `IAppSystem`. |
| 1 | `void Disconnect()` | From `IAppSystem`. |
| 2 | `void *QueryInterface( const char *pInterfaceName )` | From `IAppSystem`. Here's where systems can access other interfaces implemented by this object Returns NULL if it doesn't implement the requested interface |
| 3 | `InitReturnVal_t Init()` | From `IAppSystem`. Init, shutdown |
| 4 | `void Shutdown()` | From `IAppSystem`. |
| 5 | `const AppSystemInfo_t* GetDependencies()` | **Added for Black Mesa.** From `IAppSystem`. Returns all dependent libraries |
| 6 | `AppSystemTier_t GetTier()` | **Added for Black Mesa.** From `IAppSystem`. Returns the tier |
| 7 | `void Reconnect( CreateInterfaceFn factory, const char *pInterfaceName )` | **Added for Black Mesa.** From `IAppSystem`. Reconnect to a particular interface |
| 8 | `void Sys_Printf( char *text )` |  |
| 9 | `void RunServer()` |  |

## IQueuedLoader

- **Version name:** `QueuedLoaderVersion004`
- **Declared in:** [public/filesystem/IQueuedLoader.h](../../public/filesystem/IQueuedLoader.h#L114)
- **Provided by:** `CQueuedLoader` in [filesystem/QueuedLoader.cpp](../../filesystem/QueuedLoader.cpp#L227)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `bool Connect( CreateInterfaceFn factory )` | From `IAppSystem`. |
| 1 | 1 | `void Disconnect()` | From `IAppSystem`. |
| 2 | 2 | `void *QueryInterface( const char *pInterfaceName )` | From `IAppSystem`. Here's where systems can access other interfaces implemented by this object Returns NULL if it doesn't implement the requested interface |
| 3 | 3 | `InitReturnVal_t Init()` | From `IAppSystem`. Init, shutdown |
| 4 | 4 | `void Shutdown()` | From `IAppSystem`. |
| 5 | 5 | `const AppSystemInfo_t* GetDependencies()` | **Added for Black Mesa.** From `IAppSystem`. Returns all dependent libraries |
| 6 | 6 | `AppSystemTier_t GetTier()` | **Added for Black Mesa.** From `IAppSystem`. Returns the tier |
| 7 | 7 | `void Reconnect( CreateInterfaceFn factory, const char *pInterfaceName )` | **Added for Black Mesa.** From `IAppSystem`. Reconnect to a particular interface |
| 8 | 8 | `void InstallLoader( ResourcePreload_t type, IResourcePreload *pLoader )` |  |
| 9 | 9 | `void InstallProgress( ILoaderProgress *pProgress )` |  |
| 10 | 10 | `bool BeginMapLoading( const char *pMapName, bool bLoadForHDR, bool bOptimizeMapReload )` | Set bOptimizeReload if you want appropriate data (such as static prop lighting) to persist - rather than being purged and reloaded - when going from map A to map A. |
| 11 | 11 | `void EndMapLoading( bool bAbort )` |  |
| 12 | 12 | `bool AddJob( const LoaderJob_t *pLoaderJob )` |  |
| 13 | 13 | `void AddMapResource( const char *pFilename )` | injects a resource into the map's reslist, rejected if not understood |
| 14 | 14 | `void DynamicLoadMapResource( const char *pFilename, DynamicResourceCallback_t pCallback, void *pContext, void *pContext2 )` | dynamically load a map resource |
| 15 | 15 | `void QueueDynamicLoadFunctor( CFunctor* pFunctor )` |  |
| 16 | 16 | `bool CompleteDynamicLoad()` |  |
| 17 | 17 | `void QueueCleanupDynamicLoadFunctor( CFunctor* pFunctor )` |  |
| 18 | 18 | `bool CleanupDynamicLoad()` |  |
| 19 | 20 | `bool ClaimAnonymousJob( const char *pFilename, QueuedLoaderCallback_t pCallback, void *pContext, void *pContext2 = NULL )` | callback is asynchronous |
| 20 | 19 | `bool ClaimAnonymousJob( const char *pFilename, void **pData, int *pDataSize, LoaderError_t *pError = NULL )` | provides data if loaded, caller owns data |
| 21 | 21 | `bool IsMapLoading() const` |  |
| 22 | 22 | `bool IsSameMapLoading() const` |  |
| 23 | 23 | `bool IsFinished() const` |  |
| 24 | 24 | `bool IsBatching() const` | callers can expect that jobs are not immediately started when batching |
| 25 | 25 | `bool IsDynamic() const` |  |
| 26 | 26 | `int GetSpewDetail() const` | callers can conditionalize operational spew |
| 27 | 27 | `void PurgeAll()` |  |
