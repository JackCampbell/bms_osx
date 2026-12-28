# datacache

Interfaces provided by `datacache.dll` on Windows and `datacache.so` on Linux. [Back to the index](README.md).

## IDataCache

IDataCache The global shared cache. Manages sections and overall budgets.

- **Version name:** `VDataCache003`
- **Declared in:** [public/datacache/idatacache.h](../../public/datacache/idatacache.h#L370)
- **Provided by:** `CDataCache` in [datacache/datacache.cpp](../../datacache/datacache.cpp#L39)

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
| 8 | `void SetSize( int nMaxBytes )` |  |
| 9 | `void SetOptions( unsigned options )` |  |
| 10 | `void SetSectionLimits( const char *pszSectionName, const DataCacheLimits_t &limits )` |  |
| 11 | `void GetStatus( DataCacheStatus_t *pStatus, DataCacheLimits_t *pLimits = NULL )` | Get the current state of the cache |
| 12 | `IDataCacheSection *AddSection( IDataCacheClient *pClient, const char *pszSectionName, const DataCacheLimits_t &limits = DataCacheLimits_t(), bool bSupportFastFind = false )` | Add a section to the cache |
| 13 | `void RemoveSection( const char *pszClientName, bool bCallFlush = true )` | Remove a section from the cache |
| 14 | `IDataCacheSection *FindSection( const char *pszClientName )` | Find a section of the cache |
| 15 | `unsigned Purge( unsigned nBytes )` | Dump the oldest items to free the specified amount of memory. Returns amount actually freed |
| 16 | `unsigned Flush( bool bUnlockedOnly = true, bool bNotify = true )` | Empty the cache. Returns bytes released, will remove locked items if force specified |
| 17 | `void OutputReport( DataCacheReportType_t reportType = DC_SUMMARY_REPORT, const char *pszSection = NULL )` | Output the state of the cache |

## IMDLCache

- **Version name:** `MDLCache004`
- **Declared in:** [public/datacache/imdlcache.h](../../public/datacache/imdlcache.h#L179)
- **Provided by:** `CMDLCache` in [datacache/mdlcache.cpp](../../datacache/mdlcache.cpp#L580)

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
| 8 | 8 | `void SetCacheNotify( IMDLCacheNotify *pNotify )` |  |
| 9 | 9 | `MDLHandle_t FindMDL( const char *pMDLRelativePath )` | NOTE: This assumes the "GAME" path if you don't use the UNC method of specifying files. This will also increment the reference count of the MDL |
| 10 | 10 | `int AddRef( MDLHandle_t handle )` | Reference counting |
| 11 | 11 | `int Release( MDLHandle_t handle )` |  |
| 12 | 12 | `int GetRef( MDLHandle_t handle )` |  |
| 13 | 13 | `studiohdr_t *GetStudioHdr( MDLHandle_t handle )` | Gets at the various data associated with a MDL |
| 14 | 14 | `studiohwdata_t *GetHardwareData( MDLHandle_t handle )` |  |
| 15 | 15 | `vcollide_t *GetVCollide( MDLHandle_t handle )` |  |
| 16 | 16 | `unsigned char *GetAnimBlock( MDLHandle_t handle, int nBlock )` |  |
| 17 | 17 | `virtualmodel_t *GetVirtualModel( MDLHandle_t handle )` |  |
| 18 | 18 | `int GetAutoplayList( MDLHandle_t handle, unsigned short **pOut )` |  |
| 19 | 19 | `vertexFileHeader_t *GetVertexData( MDLHandle_t handle )` |  |
| 20 | 20 | `void TouchAllData( MDLHandle_t handle )` | Brings all data associated with an MDL into memory |
| 21 | 21 | `void SetUserData( MDLHandle_t handle, void* pData )` | Gets/sets user data associated with the MDL |
| 22 | 22 | `void *GetUserData( MDLHandle_t handle )` |  |
| 23 | 23 | `bool IsErrorModel( MDLHandle_t handle )` | Is this MDL using the error model? |
| 24 | 25 | `void Flush( MDLCacheFlush_t nFlushFlags = MDLCACHE_FLUSH_ALL )` | Flushes the cache, force a full discard |
| 25 | 24 | `void Flush( MDLHandle_t handle, int nFlushFlags = MDLCACHE_FLUSH_ALL )` | Flushes a particular model out of memory |
| 26 | 26 | `const char *GetModelName( MDLHandle_t handle )` | Returns the name of the model (its relative path) |
| 27 | 27 | `virtualmodel_t *GetVirtualModelFast( const studiohdr_t *pStudioHdr, MDLHandle_t handle )` | faster access when you already have the studiohdr |
| 28 | 28 | `void BeginLock()` | all cache entries that subsequently allocated or successfully checked are considered "locked" and will not be freed when additional memory is needed |
| 29 | 29 | `void EndLock()` | reset all protected blocks to normal |
| 30 | 30 | `int *GetFrameUnlockCounterPtrOLD()` | returns a pointer to a counter that is incremented every time the cache has been out of the locked state (EVIL) |
| 31 | 31 | `void FinishPendingLoads()` | Finish all pending async operations |
| 32 | 32 | `vcollide_t *GetVCollideEx( MDLHandle_t handle, bool synchronousLoad = true )` |  |
| 33 | 33 | `bool GetVCollideSize( MDLHandle_t handle, int *pVCollideSize )` |  |
| 34 | 34 | `bool GetAsyncLoad( MDLCacheDataType_t type )` |  |
| 35 | 35 | `bool SetAsyncLoad( MDLCacheDataType_t type, bool bAsync )` |  |
| 36 | 36 | `void BeginMapLoad()` |  |
| 37 | 37 | `void EndMapLoad()` |  |
| 38 | 38 | `void MarkAsLoaded( MDLHandle_t handle )` |  |
| 39 | 39 | `void InitPreloadData( bool rebuild )` |  |
| 40 | 40 | `void ShutdownPreloadData()` |  |
| 41 | 41 | `bool IsDataLoaded( MDLHandle_t handle, MDLCacheDataType_t type )` |  |
| 42 | 42 | `int *GetFrameUnlockCounterPtr( MDLCacheDataType_t type )` |  |
| 43 | 43 | `studiohdr_t *LockStudioHdr( MDLHandle_t handle )` |  |
| 44 | 44 | `void UnlockStudioHdr( MDLHandle_t handle )` |  |
| 45 | 45 | `bool PreloadModel( MDLHandle_t handle )` |  |
| 46 | 46 | `void ResetErrorModelStatus( MDLHandle_t handle )` | Hammer uses this. If a model has an error loading in GetStudioHdr, then it is flagged as an error model and any further attempts to load it will just get the error model. That is, until you call this function. Then it will load the correct model. |
| 47 | 47 | `void MarkFrame()` |  |

## IPrecacheSystem

IResourceAccessControl Maintains lists of resources to use them as filters to prevent access to ensure proper precache behavior in game code

- **Version name:** `VPrecacheSystem001`
- **Declared in:** [public/datacache/iprecachesystem.h](../../public/datacache/iprecachesystem.h#L31)
- **Provided by:** `CPrecacheSystem` in [datacache/precachesystem.cpp](../../datacache/precachesystem.cpp#L62)
- **New in Black Mesa**

| # | Function | Notes |
|--:|---|---|
| 0 | `bool Connect( CreateInterfaceFn factory )` | From `IAppSystem`. |
| 1 | `void Disconnect()` | From `IAppSystem`. |
| 2 | `void *QueryInterface( const char *pInterfaceName )` | From `IAppSystem`. Here's where systems can access other interfaces implemented by this object Returns NULL if it doesn't implement the requested interface |
| 3 | `InitReturnVal_t Init()` | From `IAppSystem`. Init, shutdown |
| 4 | `void Shutdown()` | From `IAppSystem`. |
| 5 | `const AppSystemInfo_t* GetDependencies()` | From `IAppSystem`. Returns all dependent libraries |
| 6 | `AppSystemTier_t GetTier()` | From `IAppSystem`. Returns the tier |
| 7 | `void Reconnect( CreateInterfaceFn factory, const char *pInterfaceName )` | From `IAppSystem`. Reconnect to a particular interface |
| 8 | `void Cache( IPrecacheHandler *pPrecacheHandler, PrecacheSystem_t nSystem, const char *pName, bool bPrecache, ResourceList_t hResourceList, bool bBuildResourceList )` |  |
| 9 | `void UncacheAll( IPrecacheHandler *pPrecacheHandler )` |  |
| 10 | `void Register( IResourcePrecacher *pResourcePrecacherFirst, PrecacheSystem_t nSystem )` |  |
| 11 | `void LimitResourceAccess( PrecacheSystem_t nSystem, const char *pName )` | Limits resource access to only resources used by this particular system Use GLOBAL system, and NULL name to disable limited resource access |
| 12 | `void EndLimitedResourceAccess()` |  |

## IResourceAccessControl

IResourceAccessControl Maintains lists of resources to use them as filters to prevent access to ensure proper precache behavior in game code

- **Version name:** `VResourceAccessControl001`
- **Declared in:** [public/datacache/iresourceaccesscontrol.h](../../public/datacache/iresourceaccesscontrol.h#L31)
- **Provided by:** `CResourceAccessControl` in [datacache/resourceaccesscontrol.cpp](../../datacache/resourceaccesscontrol.cpp#L74)
- **New in Black Mesa**

| # | Function | Notes |
|--:|---|---|
| 0 | `bool Connect( CreateInterfaceFn factory )` | From `IAppSystem`. |
| 1 | `void Disconnect()` | From `IAppSystem`. |
| 2 | `void *QueryInterface( const char *pInterfaceName )` | From `IAppSystem`. Here's where systems can access other interfaces implemented by this object Returns NULL if it doesn't implement the requested interface |
| 3 | `InitReturnVal_t Init()` | From `IAppSystem`. Init, shutdown |
| 4 | `void Shutdown()` | From `IAppSystem`. |
| 5 | `const AppSystemInfo_t* GetDependencies()` | From `IAppSystem`. Returns all dependent libraries |
| 6 | `AppSystemTier_t GetTier()` | From `IAppSystem`. Returns the tier |
| 7 | `void Reconnect( CreateInterfaceFn factory, const char *pInterfaceName )` | From `IAppSystem`. Reconnect to a particular interface |
| 8 | `ResourceList_t CreateResourceList( const char *pDebugName )` |  |
| 9 | `void DestroyAllResourceLists( )` |  |
| 10 | `void AddResource( ResourceList_t hResourceList, ResourceTypeOld_t nType, const char *pResourceName )` | Adds a resource to a resource list |
| 11 | `void LimitAccess( ResourceList_t hResourceList )` | Prevents access to anything except the specified resource list Pass RESOURCE_LIST_INVALID to allow access to all resources |
| 12 | `bool IsAccessAllowed( ResourceTypeOld_t nType, const char *pResource )` | Is access to this resource allowed? |

## IStudioDataCache

- **Version name:** `VStudioDataCache005`
- **Declared in:** [public/istudiorender.h](../../public/istudiorender.h#L265)
- **Provided by:** `CMDLCache` in [datacache/mdlcache.cpp](../../datacache/mdlcache.cpp#L581)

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
| 8 | `bool VerifyHeaders( studiohdr_t *pStudioHdr )` |  |
| 9 | `vertexFileHeader_t *CacheVertexData( studiohdr_t *pStudioHdr )` |  |
