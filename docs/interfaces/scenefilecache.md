# scenefilecache

Interfaces provided by `scenefilecache.dll` on Windows and `scenefilecache.so` on Linux. [Back to the index](README.md).

## ISceneFileCache

- **Version name:** `SceneFileCache002`
- **Declared in:** [public/scenefilecache/ISceneFileCache.h](../../public/scenefilecache/ISceneFileCache.h#L24)
- **Provided by:** `CSceneFileCache` in [scenefilecache/SceneFileCache.cpp](../../scenefilecache/SceneFileCache.cpp#L364)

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
| 8 | `size_t GetSceneBufferSize( char const *filename )` |  |
| 9 | `bool GetSceneData( char const *filename, byte *buf, size_t bufsize )` |  |
| 10 | `bool GetSceneCachedData( char const *pFilename, SceneCachedData_t *pData )` | persisted scene data, returns true if valid, false otherwise |
| 11 | `short GetSceneCachedSound( int iScene, int iSound )` |  |
| 12 | `const char *GetSceneString( short stringId )` |  |
| 13 | `void Reload()` | Physically reloads image from disk |
| 14 | `void DynamicAddCache( char const *pFilename, const SceneCachedData_t *pData )` | **Added for Black Mesa.** Adds a scene that is not in the image (loose .vcd) |
