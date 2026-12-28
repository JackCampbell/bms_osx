# vtex_dll

Interfaces provided by `vtex_dll.dll` on Windows and `vtex_dll.so` on Linux. [Back to the index](README.md).

## ILaunchableDLL

vmpi_service can use this to debug worker apps in-process, and some of the launchers (like texturecompile) use this.

- **Version name:** `launchable_dll_1`
- **Declared in:** [public/ilaunchabledll.h](../../public/ilaunchabledll.h#L19)
- **Provided by:** `CVTex` in [utils/vtex/vtex.cpp](../../utils/vtex/vtex.cpp#L3001)

| # | Function | Notes |
|--:|---|---|
| 0 | `int main( int argc, char **argv )` |  |

## IVTex

- **Version name:** `VTEX_003`
- **Declared in:** [public/ivtex.h](../../public/ivtex.h#L19)
- **Provided by:** `CVTex` in [utils/vtex/vtex.cpp](../../utils/vtex/vtex.cpp#L3000)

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
| 8 | 9 | `int VTex( int argc, char **argv )` |  |
| 9 | 8 | `int VTex( CreateInterfaceFn filesystemFactory, const char *pGameDir, int argc, char **argv )` | For use by engine |
