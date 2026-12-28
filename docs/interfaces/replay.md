# replay

Interfaces provided by `replay.dll` on Windows and `replay.so` on Linux. [Back to the index](README.md).

## IReplaySystem

- **Version name:** `ReplaySystem001`
- **Declared in:** [common/replay/ireplaysystem.h](../../common/replay/ireplaysystem.h#L23)
- **Provided by:** `CReplaySystem` in [replay/replaysystem.cpp](../../replay/replaysystem.cpp#L418)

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
| 8 | 8 | `void Think()` | To be called client- & server-side |
| 9 | 9 | `bool IsReplayEnabled()` |  |
| 10 | 10 | `bool IsRecording()` |  |
| 11 | 11 | `bool CL_Init( CreateInterfaceFn fnClientFactory )` | To be called client-side only - on dedicated servers, only subs defined |
| 12 | 12 | `void CL_Shutdown()` |  |
| 13 | 13 | `void CL_Render()` |  |
| 14 | 14 | `IClientReplayContext *CL_GetContext()` |  |
| 15 | 15 | `bool SV_Init( CreateInterfaceFn fnFactory )` | To be called server-side only |
| 16 | 16 | `void SV_Shutdown()` |  |
| 17 | 17 | `void SV_EndRecordingSession( bool bForceSynchronousPublish = false )` |  |
| 18 | 19 | `void SV_SendReplayEvent( const char *pEventName, int nClientSlot )` |  |
| 19 | 18 | `void SV_SendReplayEvent( IGameEvent *pEvent, int nClientSlot )` |  |
| 20 | 20 | `bool SV_ShouldBeginRecording( bool bIsInWaitingForPlayers )` |  |
| 21 | 21 | `void SV_NotifyReplayRequested()` |  |
| 22 | 22 | `IServerReplayContext *SV_GetContext()` |  |
