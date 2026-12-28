# engine

Interfaces provided by `engine.dll` on Windows and `engine.so` on Linux. [Back to the index](README.md).

## IClientEngineTools

Exported from engine to client .dll to marshall tool framework calls into IToolSystems

- **Version name:** `VCLIENTENGINETOOLS001`
- **Declared in:** [public/toolframework/iclientenginetools.h](../../public/toolframework/iclientenginetools.h#L27)
- **Provided by:** `CClientEngineTools` in [engine/toolframework.cpp](../../engine/toolframework.cpp#L1034)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `void LevelInitPreEntityAllTools()` |  |
| 3 | 2 | `void LevelInitPostEntityAllTools()` | entities are created / spawned / precached here |
| 4 | 3 | `void LevelShutdownPreEntityAllTools()` |  |
| 5 | 4 | `void LevelShutdownPostEntityAllTools()` | Entities are deleted / released here... |
| 6 | 5 | `void PreRenderAllTools()` |  |
| 7 | 6 | `void PostRenderAllTools()` |  |
| 8 | 7 | `void PostToolMessage( HTOOLHANDLE hEntity, KeyValues *msg )` |  |
| 9 | 8 | `void AdjustEngineViewport( int& x, int& y, int& width, int& height )` |  |
| 10 | 9 | `bool SetupEngineView( Vector &origin, QAngle &angles, float &fov )` |  |
| 11 | 10 | `bool SetupAudioState( AudioState_t &audioState )` |  |
| 12 | 11 | `void VGui_PreRenderAllTools( int paintMode )` | Paintmode is an enum declared in ienginevgui.h |
| 13 | 12 | `void VGui_PostRenderAllTools( int paintMode )` |  |
| 14 | 13 | `bool IsThirdPersonCamera( )` |  |
| 15 | 14 | `bool InToolMode()` |  |

## IClientSessionManager

- **Version name:** `ClientSessionManager001`
- **Declared in:** [engine/cl_sessionmanager.h](../../engine/cl_sessionmanager.h#L17)
- **Provided by:** `CClientSessionManager` in [engine/cl_sessionmanager.cpp](../../engine/cl_sessionmanager.cpp#L62)
- **New in Black Mesa**

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IClientSessionManager()` |  |
| 2 | 1 | `KeyValues *GetData( int eType )` |  |
| 3 | 2 | `void MergeData( KeyValues *pKV, int eType, KeyValues::MergeKeyValuesOp_t eOp )` |  |

## ICvarQuery

- **Version name:** `VCvarQuery001`
- **Declared in:** [public/icvar.h](../../public/icvar.h#L45)
- **Provided by:** `CCvarQuery` in [engine/cvar.cpp](../../engine/cvar.cpp#L215)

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
| 8 | `bool AreConVarsLinkable( const ConVar *child, const ConVar *parent )` |  |

## IDedicatedServerAPI

This is the interface exported by the engine.dll to allow a dedicated server front end application to host it.

- **Version name:** `VENGINE_HLDS_API_VERSION002`
- **Declared in:** [public/engine_hlds_api.h](../../public/engine_hlds_api.h#L35)
- **Provided by:** `CDedicatedServerAPI` in [engine/sys_dll2.cpp](../../engine/sys_dll2.cpp#L2182)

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
| 8 | `bool ModInit( ModInfo_t &info )` | Functions |
| 9 | `void ModShutdown( void )` | Shutdown the engine |
| 10 | `bool RunFrame( void )` | Run a frame |
| 11 | `void AddConsoleText( char *text )` | Insert text into console |
| 12 | `void UpdateStatus(float *fps, int *nActive, int *nMaxPlayers, char *pszMap, int maxlen )` | Get current status to display in the hlds UI (console window title bar, e.g. ) |
| 13 | `void UpdateHostname(char *pszHostname, int maxlen)` | Get current Hostname to display in the hlds UI (console window title bar, e.g. ) |

## IDownloadSystem

- **Version name:** `DownloadSystem001`
- **Declared in:** [common/engine/idownloadsystem.h](../../common/engine/idownloadsystem.h#L32)
- **Provided by:** `CDownloadSystem` in [engine/download.cpp](../../engine/download.cpp#L1090)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `DWORD CreateDownloadThread( RequestContext_t *pContext )` |  |

## IEngineAPI

- **Version name:** `VENGINE_LAUNCHER_API_VERSION004`
- **Declared in:** [common/engine_launcher_api.h](../../common/engine_launcher_api.h#L56)
- **Provided by:** `CEngineAPI` in [engine/sys_dll2.cpp](../../engine/sys_dll2.cpp#L1009)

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
| 8 | `void SetStartupInfo( StartupInfo_t &info )` | Functions |
| 9 | `int Run( )` | Run the engine |
| 10 | `void SetEngineWindow( void *hWnd )` | Sets the engine to run in a particular editor window |
| 11 | `void PostConsoleCommand( const char *pConsoleCommand )` | Sets the engine to run in a particular editor window |
| 12 | `bool IsRunningSimulation( ) const` | Are we running the simulation? |
| 13 | `void ActivateSimulation( bool bActive )` | Start/stop running the simulation |
| 14 | `void SetMap( const char *pMapName )` | Reset the map we're on |

## IEngineClientReplay

- **Version name:** `EngineClientReplay001`
- **Declared in:** [common/replay/ienginereplay.h](../../common/replay/ienginereplay.h#L81)
- **Provided by:** `CEngineClientReplay` in [engine/engine_replay_int.cpp](../../engine/engine_replay_int.cpp#L349)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `INetChannel *GetNetChannel()` |  |
| 3 | 2 | `bool IsConnected()` |  |
| 4 | 3 | `bool IsListenServer()` |  |
| 5 | 4 | `float GetLastServerTickTime()` |  |
| 6 | 5 | `const char *GetLevelName()` |  |
| 7 | 6 | `const char *GetLevelNameShort()` |  |
| 8 | 7 | `int GetPlayerSlot()` |  |
| 9 | 8 | `bool IsPlayingReplayDemo()` |  |
| 10 | 9 | `IClientEntityList *GetClientEntityList()` |  |
| 11 | 10 | `IClientReplay *GetClientReplayInt()` |  |
| 12 | 11 | `uint32 GetClientSteamID()` |  |
| 13 | 12 | `void Con_NPrintf( int nPos, PRINTF_FORMAT_STRING const char *pFormat, ... )` |  |
| 14 | 13 | `CGlobalVarsBase *GetClientGlobalVars()` |  |
| 15 | 14 | `void VGui_PlaySound( const char *pSound )` |  |
| 16 | 15 | `void EngineVGui_ConfirmQuit()` |  |
| 17 | 16 | `int GetScreenWidth()` |  |
| 18 | 17 | `int GetScreenHeight()` |  |
| 19 | 18 | `bool IsDemoPlayingBack()` |  |
| 20 | 19 | `bool IsGamePathValidAndSafeForDownload( const char *pGamePath )` |  |
| 21 | 20 | `bool IsInGame()` |  |
| 22 | 21 | `void InitSoundRecord()` |  |
| 23 | 22 | `void Wave_CreateTmpFile( const char *pFilename )` |  |
| 24 | 23 | `void Wave_AppendTmpFile( const char *pFilename, void *pBuffer, int nNumSamples )` |  |
| 25 | 24 | `void Wave_FixupTmpFile( const char *pFilename )` |  |

## IEngineMixerClient

- **Version name:** `IEngineMixerClient001`
- **Declared in:** [public/engine/IEngineMixer.h](../../public/engine/IEngineMixer.h#L35)
- **Provided by:** `CEngineMixerClient` in [engine/EngineMixerClient.cpp](../../engine/EngineMixerClient.cpp#L98)
- **New in Black Mesa**

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IEngineMixerClient()` |  |
| 2 | 1 | `IEngineMixerChannel *GetChannel( int nChannel )` |  |
| – | 2 | `IEngineMixerChannel *GetChannelByName( const char *pszSound, int nStartChannel )` |  |
| 3 | – | `IEngineMixerChannel *FindChannel( const char *pszSound, int nStartChannel )` |  |
| – | 3 | `void FreeChannel( IEngineMixerChannel *pChannel )` |  |
| 4 | – | `void ReleaseChannel( IEngineMixerChannel *pChannel )` |  |

## IEngineReplay

Allows the replay, client & server DLL's to talk to the engine

- **Version name:** `EngineReplay001`
- **Declared in:** [common/replay/ienginereplay.h](../../common/replay/ienginereplay.h#L40)
- **Provided by:** `CEngineReplay` in [engine/engine_replay_int.cpp](../../engine/engine_replay_int.cpp#L344)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `bool IsSupportedModAndPlatform()` |  |
| 3 | 2 | `float GetHostTime()` |  |
| 4 | 3 | `int GetHostTickCount()` |  |
| 5 | 4 | `int TimeToTicks( float flTime )` |  |
| 6 | 5 | `float TicksToTime( int nTick )` |  |
| 7 | 6 | `bool ReadDemoHeader( const char *pFilename, demoheader_t &header )` |  |
| 8 | 7 | `const char *GetGameDir()` |  |
| 9 | 8 | `void Cbuf_AddText( const char *pCmd )` |  |
| 10 | 9 | `void Cbuf_Execute()` |  |
| 11 | 10 | `void Host_Disconnect( bool bShowMainMenu )` |  |
| 12 | 11 | `void HostState_Shutdown()` |  |
| 13 | 12 | `const char *GetModDir()` |  |
| 14 | 13 | `bool CopyFile( const char *pSource, const char *pDest )` |  |
| 15 | 14 | `bool LZSS_Compress( char *pDest, unsigned int *pDestLen, const char *pSource, unsigned int nSourceLen )` |  |
| 16 | 15 | `bool LZSS_Decompress( char *pDest, unsigned int *pDestLen, const char *pSource, unsigned int nSourceLen )` |  |
| 17 | 16 | `bool MD5_HashBuffer( unsigned char pDigest[16], const unsigned char *pBuffer, int nSize, unsigned int pSeed[4] )` |  |
| 18 | 17 | `IReplayServer *GetReplayServer()` | Server-specific |
| 19 | 18 | `IServer *GetReplayServerAsIServer()` |  |
| 20 | 19 | `IServer *GetGameServer()` |  |
| 21 | 20 | `bool GetSessionRecordBuffer( uint8 **ppSessionBuffer, int *pSize )` |  |
| 22 | 21 | `bool IsDedicated()` |  |
| 23 | 22 | `void ResetReplayRecordBuffer()` |  |
| 24 | 23 | `demoheader_t *GetReplayDemoHeader()` |  |
| 25 | 24 | `void RecalculateTags()` |  |
| 26 | 25 | `bool NET_GetHostnameAsIP( const char *pHostname, char *pOut, int nOutSize )` |  |

## IEngineSound

- **Version name:** `IEngineSoundClient003`
- **Declared in:** [public/engine/IEngineSound.h](../../public/engine/IEngineSound.h#L56)
- **Provided by:** `CEngineSoundClient` in [engine/EngineSoundClient.cpp](../../engine/EngineSoundClient.cpp#L96)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `bool PrecacheSound( const char *pSample, bool bPreload = false, bool bIsUISound = false )` |  |
| 1 | 1 | `bool IsSoundPrecached( const char *pSample )` |  |
| 2 | 2 | `void PrefetchSound( const char *pSample )` |  |
| 3 | 3 | `float GetSoundDuration( const char *pSample )` | Just loads the file header and checks for duration (not hooked up for .mp3's yet) Is accessible to server and client though |
| 4 | 5 | `void EmitSound( IRecipientFilter& filter, int iEntIndex, int iChannel, const char *pSample, float flVolume, float flAttenuation, int iFlags = 0, int iPitch = PITCH_NORM, int iSpecialDSP = 0, const Vector *pOrigin = NULL, const Vector *pDirection = NULL, CUtlVector< Vector >* pUtlVecOrigins = NULL, bool bUpdatePositions = true, float soundtime = 0.0f, int speakerentity = -1 )` | NOTE: setting iEntIndex to -1 will cause the sound to be emitted from the local player (client-side only) |
| 5 | 4 | `void EmitSound( IRecipientFilter& filter, int iEntIndex, int iChannel, const char *pSample, float flVolume, soundlevel_t iSoundlevel, int iFlags = 0, int iPitch = PITCH_NORM, int iSpecialDSP = 0, const Vector *pOrigin = NULL, const Vector *pDirection = NULL, CUtlVector< Vector >* pUtlVecOrigins = NULL, bool bUpdatePositions = true, float soundtime = 0.0f, int speakerentity = -1 )` |  |
| 6 | 6 | `void EmitSentenceByIndex( IRecipientFilter& filter, int iEntIndex, int iChannel, int iSentenceIndex, float flVolume, soundlevel_t iSoundlevel, int iFlags = 0, int iPitch = PITCH_NORM,int iSpecialDSP = 0, const Vector *pOrigin = NULL, const Vector *pDirection = NULL, CUtlVector< Vector >* pUtlVecOrigins = NULL, bool bUpdatePositions = true, float soundtime = 0.0f, int speakerentity = -1 )` |  |
| 7 | 7 | `void StopSound( int iEntIndex, int iChannel, const char *pSample )` |  |
| 8 | 8 | `void StopAllSounds(bool bClearBuffers)` | stop all active sounds (client only) |
| 9 | 9 | `void SetRoomType( IRecipientFilter& filter, int roomType )` | Set the room type for a player (client only) |
| 10 | 10 | `void SetPlayerDSP( IRecipientFilter& filter, int dspType, bool fastReset )` | Set the dsp preset for a player (client only) |
| 11 | 11 | `int EmitAmbientSound( const char *pSample, float flVolume, int iPitch = PITCH_NORM, int flags = 0, float soundtime = 0.0f )` | emit an "ambient" sound that isn't spatialized only available on the client, assert on server |
| 12 | 12 | `float GetDistGainFromSoundLevel( soundlevel_t soundlevel, float dist )` |  |
| 13 | 13 | `int GetGuidForLastSoundEmitted()` | Client .dll only functions |
| 14 | 14 | `bool IsSoundStillPlaying( int guid )` |  |
| 15 | 15 | `void StopSoundByGuid( int guid )` |  |
| 16 | 16 | `void SetVolumeByGuid( int guid, float fvol )` | Set's master volume (0.0->1.0) |
| 17 | 17 | `void GetActiveSounds( CUtlVector< SndInfo_t >& sndlist )` | Retrieves list of all active sounds |
| 18 | 18 | `void PrecacheSentenceGroup( const char *pGroupName )` |  |
| 19 | 19 | `void NotifyBeginMoviePlayback()` |  |
| 20 | 20 | `void NotifyEndMoviePlayback()` |  |

## IEngineSound

- **Version name:** `IEngineSoundServer003`
- **Declared in:** [public/engine/IEngineSound.h](../../public/engine/IEngineSound.h#L56)
- **Provided by:** `CEngineSoundServer` in [engine/EngineSoundServer.cpp](../../engine/EngineSoundServer.cpp#L129)

Same functions as [IEngineSound](#ienginesound).

## IEngineTool

Exposed from engine to tools via, more involved version of above

- **Version name:** `VENGINETOOL003`
- **Declared in:** [public/toolframework/ienginetool.h](../../public/toolframework/ienginetool.h#L66)
- **Provided by:** `CEngineTool` in [engine/enginetool.cpp](../../engine/enginetool.cpp#L1080)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `int GetToolCount() const` | From `IEngineToolFramework`. |
| 3 | 2 | `char const *GetToolName( int index ) const` | From `IEngineToolFramework`. |
| 4 | 3 | `void SwitchToTool( int index )` | From `IEngineToolFramework`. |
| 5 | 4 | `bool IsTopmostTool( const IToolSystem *sys ) const` | From `IEngineToolFramework`. |
| 6 | 5 | `const IToolSystem *GetToolSystem( int index ) const` | From `IEngineToolFramework`. |
| 7 | 6 | `IToolSystem *GetTopmostTool()` | From `IEngineToolFramework`. |
| 8 | 7 | `void ShowCursor( bool show )` | From `IEngineToolFramework`. Take over input |
| 9 | 8 | `bool IsCursorVisible() const` | From `IEngineToolFramework`. |
| 10 | 9 | `void GetServerFactory( CreateInterfaceFn& factory )` |  |
| 11 | 10 | `void GetClientFactory( CreateInterfaceFn& factory )` |  |
| 12 | 12 | `float GetSoundDuration( const char *pszName )` |  |
| 13 | 13 | `bool IsSoundStillPlaying( int guid )` |  |
| 14 | 14 | `int StartSound( int iUserData, bool staticsound, int iEntIndex, int iChannel, const char *pSample, float flVolume, soundlevel_t iSoundlevel, const Vector& origin, const Vector& direction, int iFlags = 0, int iPitch = PITCH_NORM, bool bUpdatePositions = true, float delay = 0.0f, int speakerentity = -1 )` | Returns the guid of the sound |
| 15 | 15 | `void StopSoundByGuid( int guid )` |  |
| 16 | 11 | `float GetSoundDuration( int guid )` | Returns how long the sound is |
| 17 | 16 | `bool IsLoopingSound( int guid )` | Returns if the sound is looping |
| 18 | 17 | `void ReloadSound( const char *pSample )` |  |
| 19 | 18 | `void StopAllSounds( )` |  |
| 20 | 19 | `float GetMono16Samples( const char *pszName, CUtlVector< short >& sampleList )` |  |
| 21 | 20 | `void SetAudioState( const AudioState_t &audioState )` |  |
| 22 | 21 | `void Command( char const *cmd )` | Issue a console command |
| 23 | 22 | `void Execute()` | Flush console command buffer right away |
| 24 | 23 | `char const *GetCurrentMap()` |  |
| 25 | 24 | `void ChangeToMap( char const *mapname )` |  |
| 26 | 25 | `bool IsMapValid( char const *mapname )` |  |
| 27 | 26 | `void RenderView( CViewSetup &view, int nFlags, int whatToRender )` | Method for causing engine to call client to render scene with no view model or overlays See cdll_int.h for enum RenderViewInfo_t for specifying whatToRender |
| 28 | 27 | `bool IsInGame()` | Returns true if the player is fully connected and active in game (i.e, not still loading) |
| 29 | 28 | `bool IsConnected()` | Returns true if the player is connected, but not necessarily active in game (could still be loading) |
| 30 | 29 | `int GetMaxClients()` | Tools might want to ensure single player, e.g. |
| 31 | 30 | `bool IsGamePaused()` |  |
| 32 | 31 | `void SetGamePaused( bool paused )` |  |
| 33 | 32 | `float GetTimescale()` | Could do this via ConVar system, too |
| 34 | 33 | `void SetTimescale( float scale )` |  |
| 35 | 34 | `float GetRealTime()` | Real time is unscaled, but is updated once per frame |
| 36 | 35 | `float GetRealFrameTime()` | unscaled |
| 37 | 36 | `float Time()` | Get high precision timer (for profiling?) |
| 38 | 37 | `float HostFrameTime()` | host_frametime |
| 39 | 38 | `float HostTime()` | host_time |
| 40 | 39 | `int HostTick()` | host_tickcount |
| 41 | 40 | `int HostFrameCount()` | total famecount |
| 42 | 41 | `float ServerTime()` | gpGlobals->curtime on server |
| 43 | 42 | `float ServerFrameTime()` | gpGlobals->frametime on server |
| 44 | 43 | `int ServerTick()` | gpGlobals->tickcount on server |
| 45 | 44 | `float ServerTickInterval()` | tick interval on server |
| 46 | 45 | `float ClientTime()` | gpGlobals->curtime on client |
| 47 | 46 | `float ClientFrameTime()` | gpGlobals->frametime on client |
| 48 | 47 | `int ClientTick()` | gpGlobals->tickcount on client |
| 49 | 48 | `void SetClientFrameTime( float frametime )` | gpGlobals->frametime on client |
| 50 | 49 | `void ForceUpdateDuringPause()` | Currently the engine doesn't like to do networking when it's paused, but if a tool changes entity state, it can be useful to force a network update to get that state over to the client |
| 51 | 50 | `model_t *GetModel( HTOOLHANDLE hEntity )` | Maybe through modelcache??? |
| 52 | 51 | `studiohdr_t *GetStudioModel( HTOOLHANDLE hEntity )` | Get the .mdl file used by entity (if it's a cbaseanimating) |
| 53 | 52 | `void Con_NPrintf( int pos, PRINTF_FORMAT_STRING const char *fmt, ... )` | SINGLE PLAYER/LISTEN SERVER ONLY (just matching the client .dll api for this) Prints the formatted string to the notification area of the screen ( down the right hand edge numbered lines starting at position 0 |
| 54 | 53 | `void Con_NXPrintf( const struct con_nprint_s *info, PRINTF_FORMAT_STRING const char *fmt, ... )` | SINGLE PLAYER/LISTEN SERVER ONLY(just matching the client .dll api for this) Similar to Con_NPrintf, but allows specifying custom text color and duration information |
| 55 | 54 | `void GetGameDir( char *szGetGameDir, int maxlength )` | Get the current game directory (hl2, tf2, hl1, cstrike, etc.) |
| 56 | 55 | `void GetScreenSize( int& width, int &height )` | Do we need separate rects for the 3d "viewport" vs. the tools surface??? and can we control viewports from |
| 57 | 56 | `void SetMainView( const Vector &vecOrigin, const QAngle &angles )` | Sets the location of the main view |
| 58 | 57 | `bool GetPlayerView( CViewSetup &playerView, int x, int y, int w, int h )` | Gets the player view |
| 59 | 58 | `void CreatePickingRay( const CViewSetup &viewSetup, int x, int y, Vector& org, Vector& forward )` | From a location on the screen, figure out the vector into the world |
| 60 | 59 | `bool PrecacheSound( const char *pName, bool bPreload = false )` | precache methods |
| 61 | 60 | `bool PrecacheModel( const char *pName, bool bPreload = false )` |  |
| 62 | 61 | `void InstallQuitHandler( void *pvUserData, FnQuitHandler func )` |  |
| 63 | 62 | `void TakeTGAScreenShot( char const *filename, int width, int height )` |  |
| 64 | 63 | `void ForceSend()` | Even if game is paused, force networking to update to get new server state down to client |
| 65 | 64 | `bool IsRecordingMovie()` |  |
| 66 | 65 | `void StartMovieRecording( KeyValues *pMovieParams )` | NOTE: Params can contain file name, frame rate, output avi, output raw, and duration |
| 67 | 66 | `void EndMovieRecording()` |  |
| 68 | 67 | `void CancelMovieRecording()` |  |
| 69 | 68 | `IVideoRecorder *GetActiveVideoRecorder()` |  |
| 70 | 69 | `void StartRecordingVoiceToFile( char const *filename, char const *pPathID = 0 )` |  |
| 71 | 70 | `void StopRecordingVoiceToFile()` |  |
| 72 | 71 | `bool IsVoiceRecording()` |  |
| 73 | 72 | `void TraceRay( const Ray_t &ray, unsigned int fMask, ITraceFilter *pTraceFilter, CBaseTrace *pTrace )` | client version |
| 74 | 73 | `void TraceRayServer( const Ray_t &ray, unsigned int fMask, ITraceFilter *pTraceFilter, CBaseTrace *pTrace )` |  |
| 75 | 74 | `bool IsConsoleVisible()` |  |
| 76 | 75 | `int GetPointContents( const Vector &vecPosition )` |  |
| 77 | 76 | `int GetActiveDLights( dlight_t *pList[MAX_DLIGHTS] )` |  |
| 78 | 77 | `int GetLightingConditions( const Vector &vecPosition, Vector *pColors, int nMaxLocalLights, LightDesc_t *pLocalLights )` |  |
| 79 | 78 | `void GetWorldToScreenMatrixForView( const CViewSetup &view, VMatrix *pVMatrix )` |  |
| 80 | 79 | `SpatialPartitionHandle_t CreatePartitionHandle( IHandleEntity *pEntity, SpatialPartitionListMask_t listMask, const Vector& mins, const Vector& maxs )` | Collision support |
| 81 | 80 | `void DestroyPartitionHandle( SpatialPartitionHandle_t hPartition )` |  |
| 82 | 81 | `void InstallPartitionQueryCallback( IPartitionQueryCallback *pQuery )` |  |
| 83 | 82 | `void RemovePartitionQueryCallback( IPartitionQueryCallback *pQuery )` |  |
| 84 | 83 | `void ElementMoved( SpatialPartitionHandle_t handle, const Vector& mins, const Vector& maxs )` |  |

## IEngineToolFramework

Exposed from engine to all tools, simplest interface

- **Version name:** `VENGINETOOLFRAMEWORK003`
- **Declared in:** [public/toolframework/ienginetool.h](../../public/toolframework/ienginetool.h#L35)
- **Provided by:** `CEngineTool` in [engine/enginetool.cpp](../../engine/enginetool.cpp#L1082)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `int GetToolCount() const` |  |
| 3 | 2 | `char const *GetToolName( int index ) const` |  |
| 4 | 3 | `void SwitchToTool( int index )` |  |
| 5 | 4 | `bool IsTopmostTool( const IToolSystem *sys ) const` |  |
| 6 | 5 | `const IToolSystem *GetToolSystem( int index ) const` |  |
| 7 | 6 | `IToolSystem *GetTopmostTool()` |  |
| 8 | 7 | `void ShowCursor( bool show )` | Take over input |
| 9 | 8 | `bool IsCursorVisible() const` |  |

## IEngineTrace

- **Version name:** `EngineTraceClient004`
- **Declared in:** [public/engine/IEngineTrace.h](../../public/engine/IEngineTrace.h#L192)
- **Provided by:** `CEngineTraceClient` in [engine/enginetrace.cpp](../../engine/enginetrace.cpp#L220)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `int GetPointContents( const Vector &vecAbsPosition, int contentsMask = MASK_ALL, IHandleEntity** ppEntity = NULL )` | **Changed for Black Mesa.** |
| 1 | 1 | `int GetPointContents_WorldOnly( const Vector &vecAbsPosition, int contentsMask = MASK_ALL )` | **Added for Black Mesa.** Returns the contents mask of the world only at a world-space position (static props are ignored) |
| 2 | 2 | `int GetPointContents_Collideable( ICollideable *pCollide, const Vector &vecAbsPosition )` | Get the point contents, but only test the specific entity. This works on static props and brush models. If the entity isn't a static prop or a brush model, it returns CONTENTS_EMPTY and sets bFailed to true if bFailed is non-null. |
| 3 | 3 | `void ClipRayToEntity( const Ray_t &ray, unsigned int fMask, IHandleEntity *pEnt, trace_t *pTrace )` | Traces a ray against a particular entity |
| 4 | 4 | `void ClipRayToCollideable( const Ray_t &ray, unsigned int fMask, ICollideable *pCollide, trace_t *pTrace )` | Traces a ray against a particular entity |
| 5 | 5 | `void TraceRay( const Ray_t &ray, unsigned int fMask, ITraceFilter *pTraceFilter, trace_t *pTrace )` | A version that simply accepts a ray (can work as a traceline or tracehull) |
| 6 | 6 | `void SetupLeafAndEntityListRay( const Ray_t &ray, ITraceListData *pTraceData )` | **Changed for Black Mesa.** A version that sets up the leaf and entity lists and allows you to pass those in for collision. |
| 7 | 7 | `void SetupLeafAndEntityListBox( const Vector &vecBoxMin, const Vector &vecBoxMax, ITraceListData *pTraceData )` | **Changed for Black Mesa.** |
| 8 | 8 | `void TraceRayAgainstLeafAndEntityList( const Ray_t &ray, ITraceListData *pTraceData, unsigned int fMask, ITraceFilter *pTraceFilter, trace_t *pTrace )` | **Changed for Black Mesa.** |
| 9 | 9 | `void SweepCollideable( ICollideable *pCollide, const Vector &vecAbsStart, const Vector &vecAbsEnd, const QAngle &vecAngles, unsigned int fMask, ITraceFilter *pTraceFilter, trace_t *pTrace )` | A version that sweeps a collideable through the world abs start + abs end represents the collision origins you want to sweep the collideable through vecAngles represents the collision angles of the collideable during the sweep |
| 10 | 11 | `void EnumerateEntities( const Ray_t &ray, bool triggers, IEntityEnumerator *pEnumerator )` | Enumerates over all entities along a ray If triggers == true, it enumerates all triggers along a ray |
| 11 | 10 | `void EnumerateEntities( const Vector &vecAbsMins, const Vector &vecAbsMaxs, IEntityEnumerator *pEnumerator )` | Same thing, but enumerate entitys within a box |
| 12 | 12 | `ICollideable *GetCollideable( IHandleEntity *pEntity )` | Convert a handle entity to a collideable. Useful inside enumer |
| 13 | 13 | `int GetStatByIndex( int index, bool bClear )` | HACKHACK: Temp for performance measurments |
| 14 | 14 | `void GetBrushesInAABB( const Vector &vMins, const Vector &vMaxs, CBrushQuery &BrushQuery, int iContentsMask = 0xFFFFFFFF, int cmodelIndex = 0 )` | **Changed for Black Mesa.** finds brushes in an AABB, prone to some false positives |
| 15 | 15 | `CPhysCollide* GetCollidableFromDisplacementsInAABB( const Vector& vMins, const Vector& vMaxs )` | Creates a CPhysCollide out of all displacements wholly or partially contained in the specified AABB |
| 16 | 16 | `int GetNumDisplacements()` | **Added for Black Mesa.** Number of displacements in the world, and one displacement's mesh |
| 17 | 17 | `void GetDisplacementMesh( int nIndex, virtualmeshlist_t *pMeshTriList )` | **Added for Black Mesa.** |
| 18 | 18 | `int GetBrushInfo( int iBrush, int &ContentsOut, BrushSideInfo_t *pBrushSideInfoOut, int iBrushSideInfoArraySize )` | **Changed for Black Mesa.** retrieve brush planes and contents, returns true if data is being returned in the output pointers, false if the brush doesn't exist |
| 19 | 19 | `bool PointOutsideWorld( const Vector &ptTest )` | Tests a point to see if it's outside any playable area |
| 20 | 20 | `int GetLeafContainingPoint( const Vector &ptTest )` | Walks bsp to find the leaf containing the specified point |
| 21 | 21 | `ITraceListData *AllocTraceListData()` | **Added for Black Mesa.** |
| 22 | 22 | `void FreeTraceListData( ITraceListData *pTraceData )` | **Added for Black Mesa.** |
| 23 | 23 | `int GetSetDebugTraceCounter( int value, DebugTraceCounterBehavior_t behavior )` | **Added for Black Mesa.** Debugging only: get, set or increment the trace counter |
| 24 | 24 | `int GetMeshesFromDisplacementsInAABB( const Vector& vMins, const Vector& vMaxs, virtualmeshlist_t *pOutputMeshes, int iMaxOutputMeshes )` | **Added for Black Mesa.** Like GetCollidableFromDisplacementsInAABB, but returns the meshes |
| 25 | 25 | `void GetBrushesInCollideable( ICollideable *pCollideable, CBrushQuery &BrushQuery )` | **Added for Black Mesa.** |

## IEngineTrace

- **Version name:** `EngineTraceServer004`
- **Declared in:** [public/engine/IEngineTrace.h](../../public/engine/IEngineTrace.h#L192)
- **Provided by:** `CEngineTraceServer` in [engine/enginetrace.cpp](../../engine/enginetrace.cpp#L216)

Same functions as [IEngineTrace](#ienginetrace).

## IEngineVGui

- **Version name:** `VEngineVGui001`
- **Declared in:** [public/ienginevgui.h](../../public/ienginevgui.h#L44)
- **Provided by:** `CEngineVGui` in [engine/vgui_baseui_interface.cpp](../../engine/vgui_baseui_interface.cpp#L463)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IEngineVGui( void )` |  |
| 2 | 1 | `vgui::VPANEL GetPanel( VGuiPanel_t type )` |  |
| 3 | 2 | `bool IsGameUIVisible()` |  |

## IGameEventManager

- **Version name:** `GAMEEVENTSMANAGER001`
- **Declared in:** [public/igameevents.h](../../public/igameevents.h#L151)
- **Provided by:** `CGameEventManagerOld` in [engine/GameEventManagerOld.cpp](../../engine/GameEventManagerOld.cpp#L46)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `int LoadEventsFromFile( const char * filename )` | load game event descriptions from a file eg "resource\gameevents.res" |
| 3 | 2 | `void Reset()` | removes all and anything |
| 4 | 3 | `KeyValues *GetEvent(const char * name)` | returns keys for event |
| 5 | 5 | `bool AddListener( IGameEventListener * listener, const char * event, bool bIsServerSide )` | adds a listener for a particular event |
| 6 | 4 | `bool AddListener( IGameEventListener * listener, bool bIsServerSide )` | registers for all known events |
| 7 | 6 | `void RemoveListener( IGameEventListener * listener)` | removes a listener |
| 8 | 7 | `bool FireEvent( KeyValues * event )` | fires an global event, specific event data is stored in KeyValues local listeners will receive the event instantly a network message will be send to all connected clients to invoke the same event there |
| 9 | 8 | `bool FireEventServerOnly( KeyValues * event )` | fire a side server event, that it wont be broadcasted to player clients |
| 10 | 9 | `bool FireEventClientOnly( KeyValues * event )` | fires an event only on this local client can be used to fake events coming over the network |
| 11 | 10 | `bool SerializeKeyValues( KeyValues *event, bf_write *buf, CGameEvent *eventtype = NULL )` | write/read event to/from bitbuffer |
| 12 | 11 | `KeyValues *UnserializeKeyValue( bf_read *msg )` | create new KeyValues, must be deleted |

## IGameEventManager2

- **Version name:** `GAMEEVENTSMANAGER002`
- **Declared in:** [public/igameevents.h](../../public/igameevents.h#L98)
- **Provided by:** `CGameEventManager` in [engine/GameEventManager.cpp](../../engine/GameEventManager.cpp#L42)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `int LoadEventsFromFile( const char *filename )` | load game event descriptions from a file eg "resource\gameevents.res" |
| 3 | 2 | `void Reset()` | removes all and anything |
| 4 | 3 | `bool AddListener( IGameEventListener2 *listener, const char *name, bool bServerSide )` | adds a listener for a particular event |
| 5 | 4 | `bool FindListener( IGameEventListener2 *listener, const char *name )` | returns true if this listener is listens to given event |
| 6 | 5 | `void RemoveListener( IGameEventListener2 *listener)` | removes a listener |
| 7 | 6 | `IGameEvent *CreateEvent( const char *name, bool bForce = false )` | create an event by name, but doesn't fire it. returns NULL is event is not known or no listener is registered for it. bForce forces the creation even if no listener is active |
| 8 | 7 | `bool FireEvent( IGameEvent *event, bool bDontBroadcast = false )` | fires a server event created earlier, if bDontBroadcast is set, event is not send to clients |
| 9 | 8 | `bool FireEventClientSide( IGameEvent *event )` | fires an event for the local client only, should be used only by client code |
| 10 | 9 | `IGameEvent *DuplicateEvent( IGameEvent *event )` | create a new copy of this event, must be free later |
| 11 | 10 | `void FreeEvent( IGameEvent *event )` | if an event was created but not fired for some reason, it has to bee freed, same UnserializeEvent |
| 12 | 11 | `bool SerializeEvent( IGameEvent *event, bf_write *buf )` | write/read event to/from bitbuffer |
| 13 | 12 | `IGameEvent *UnserializeEvent( bf_read *buf )` | create new KeyValues, must be deleted |

## IGameServerData

interface for the dedicated server UI to access the game server data designed to be a simple data parsing interface so that the implementation can be as similar to remote administration as possible

- **Version name:** `GameServerData001`
- **Declared in:** [common/igameserverdata.h](../../common/igameserverdata.h#L26)
- **Provided by:** `CServerRemoteAccess` in [engine/sv_remoteaccess.cpp](../../engine/sv_remoteaccess.cpp#L28)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `void WriteDataRequest( ra_listener_id listener, const void *buffer, int bufferSize)` |  |
| 3 | 2 | `int ReadDataResponse( ra_listener_id listener, void *buffer, int bufferSize)` | returns the number of bytes read |
| 4 | 3 | `ra_listener_id GetNextListenerID( bool authConnection = true, const netadr_t *adr = NULL )` | get a handle to refer to this connection to the gameserver data interface is authConnection is true the SERVERDATA_AUTH command needs to succeed before other commands |
| 5 | 4 | `void RegisterAdminUIID( ra_listener_id listener )` | tell the remote access class that this ID is the special dedicated server UI callback (and not an rcon one) |

## IGameTypes

- **Version name:** `VENGINE_GAMETYPES_VERSION001`
- **Declared in:** [public/engine/igametypes.h](../../public/engine/igametypes.h#L19)
- **Provided by:** `CGameTypes` in [engine/gametype.cpp](../../engine/gametype.cpp#L51)
- **New in Black Mesa**

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IGameTypes()` |  |
| 2 | 1 | `bool Initialize( bool force = false )` | Loads the game type definitions; force reloads them |
| 3 | 2 | `bool IsInitialized() const` |  |
| 4 | 3 | `KeyValues *GetAllCampaigns()` | Black Mesa: the "Campaigns" section of the metadata |

## IGameUIFuncs

- **Version name:** `VENGINE_GAMEUIFUNCS_VERSION005`
- **Declared in:** [public/IGameUIFuncs.h](../../public/IGameUIFuncs.h#L16)
- **Provided by:** `CGameUIFuncs` in [engine/sys_dll2.cpp](../../engine/sys_dll2.cpp#L2553)

| # | Function | Notes |
|--:|---|---|
| 0 | `bool IsKeyDown( const char *keyname, bool& isdown )` |  |
| 1 | `const char *GetBindingForButtonCode( ButtonCode_t code )` |  |
| 2 | `ButtonCode_t GetButtonCodeForBind( const char *pBind )` |  |
| 3 | `void GetVideoModes( struct vmode_s **liststart, int *count )` |  |
| 4 | `void SetFriendsID( uint friendsID, const char *friendsName )` |  |
| 5 | `void GetDesktopResolution( int &width, int &height )` |  |
| 6 | `bool IsConnectedToVACSecureServer()` |  |

## IMatchmaking

- **Version name:** `VENGINE_MATCHMAKING_VERSION001`
- **Declared in:** [public/engine/imatchmaking.h](../../public/engine/imatchmaking.h#L79)
- **Provided by:** `CMatchmaking` in [engine/matchmakingshared.cpp](../../engine/matchmakingshared.cpp#L37)

| # | Function | Notes |
|--:|---|---|
| 0 | `void SessionNotification( const SESSION_NOTIFY notification, const int param = 0 )` |  |
| 1 | `void AddSessionProperty( const uint nType, const char *pID, const char *pValue, const char *pValueType )` |  |
| 2 | `void SetSessionProperties( KeyValues *pPropertyKeys )` |  |
| 3 | `void SelectSession( uint idx )` |  |
| 4 | `void ModifySession()` |  |
| 5 | `void UpdateMuteList()` |  |
| 6 | `void StartHost( bool bSystemLink = false )` |  |
| 7 | `void StartClient( bool bSystemLink = false )` |  |
| 8 | `bool StartGame()` |  |
| 9 | `bool CancelStartGame()` |  |
| 10 | `void ChangeTeam( const char *pTeamName )` |  |
| 11 | `void TellClientsToConnect()` |  |
| 12 | `void CancelCurrentOperation()` |  |
| 13 | `void KickPlayerFromSession( uint64 id )` |  |
| 14 | `void JoinInviteSession( XSESSION_INFO *pHostInfo )` |  |
| 15 | `void JoinInviteSessionByID( XNKID nSessionID )` |  |
| 16 | `void EndStatsReporting()` |  |
| 17 | `KeyValues *GetSessionProperties()` | For Gameui |
| 18 | `uint64 PlayerIdToXuid( int playerId )` | For voice chat |
| 19 | `bool IsPlayerMuted( int iUserId, XUID id )` |  |
| 20 | `MM_QOS_t GetQosWithLIVE()` | To determine host Quality-of-Service |
| 21 | `bool PreventFullServerStartup()` | Used by non-'host' local machines which are starting a map to "prime" the caches. Will sit at near completion indefinitely -- the client is waiting for a TellClientsToConnect message |

## INetworkStringTableContainer

- **Version name:** `VEngineClientStringTable001`
- **Declared in:** [public/networkstringtabledefs.h](../../public/networkstringtabledefs.h#L61)
- **Provided by:** `CNetworkStringTableContainer` in [engine/networkstringtableclient.cpp](../../engine/networkstringtableclient.cpp#L19)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~INetworkStringTableContainer( void )` |  |
| 2 | 1 | `INetworkStringTable *CreateStringTable( const char *tableName, int maxentries, int userdatafixedsize = 0, int userdatanetworkbits = 0 )` | table creation/destruction |
| 3 | 2 | `void RemoveAllTables( void )` |  |
| 4 | 3 | `INetworkStringTable *FindTable( const char *tableName ) const` | table infos |
| 5 | 4 | `INetworkStringTable *GetTable( TABLEID stringTable ) const` |  |
| 6 | 5 | `int GetNumTables( void ) const` |  |
| 7 | 6 | `INetworkStringTable *CreateStringTableEx( const char *tableName, int maxentries, int userdatafixedsize = 0, int userdatanetworkbits = 0, bool bIsFilenames = false )` |  |
| 8 | 7 | `void SetAllowClientSideAddString( INetworkStringTable *table, bool bAllowClientSideAddString )` |  |

## INetworkStringTableContainer

- **Version name:** `VEngineServerStringTable001`
- **Declared in:** [public/networkstringtabledefs.h](../../public/networkstringtabledefs.h#L61)
- **Provided by:** `CNetworkStringTableContainerServer` in [engine/networkstringtableserver.cpp](../../engine/networkstringtableserver.cpp#L28)

Same functions as [INetworkStringTableContainer](#inetworkstringtablecontainer).

## IReplayDemoPlayer

Interface for replay demo player

- **Version name:** `ReplayDemoPlayer001`
- **Declared in:** [common/replay/ireplaydemoplayer.h](../../common/replay/ireplaydemoplayer.h#L25)
- **Provided by:** `CReplayDemoPlayer` in [engine/replaydemoplayer.cpp](../../engine/replaydemoplayer.cpp#L45)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `void PlayReplay( ReplayHandle_t hReplay, int iPerformance )` |  |
| 3 | 2 | `void PlayNextReplay()` |  |
| 4 | 3 | `void ClearReplayList()` |  |
| 5 | 4 | `void AddReplayToList( ReplayHandle_t hReplay, int iPerformance )` |  |
| 6 | 5 | `CReplay *GetCurrentReplay()` |  |
| 7 | 6 | `CReplayPerformance *GetCurrentPerformance()` | The playing replay, or NULL if playing the original replay |
| 8 | 7 | `void PauseReplay()` |  |
| 9 | 8 | `bool IsReplayPaused()` |  |
| 10 | 9 | `void ResumeReplay()` |  |
| 11 | 10 | `void OnSignonStateFull()` |  |

## IServerEngineTools

exposed from engine to game .dll

- **Version name:** `VSERVERENGINETOOLS001`
- **Declared in:** [public/toolframework/iserverenginetools.h](../../public/toolframework/iserverenginetools.h#L18)
- **Provided by:** `CServerEngineTools` in [engine/toolframework.cpp](../../engine/toolframework.cpp#L1170)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `void LevelInitPreEntityAllTools()` |  |
| 3 | 2 | `void LevelInitPostEntityAllTools()` | entities are created / spawned / precached here |
| 4 | 3 | `void LevelShutdownPreEntityAllTools()` |  |
| 5 | 4 | `void LevelShutdownPostEntityAllTools()` | Entities are deleted / released here... |
| 6 | 5 | `void FrameUpdatePreEntityThinkAllTools()` | Called each frame before entities think |
| 7 | 6 | `void FrameUpdatePostEntityThinkAllTools()` | called after entities think |
| 8 | 7 | `void PreClientUpdateAllTools()` |  |
| 9 | 8 | `const char* GetEntityData( const char *pActualEntityData )` | The server uses this to call into the tools to get the actual entities to spawn on startup |
| 10 | 9 | `void PreSetupVisibilityAllTools()` |  |
| 11 | 10 | `bool InToolMode()` |  |

## IServerPluginHelpers

functions that only 3rd party plugins need

- **Version name:** `ISERVERPLUGINHELPERS001`
- **Declared in:** [public/engine/iserverplugin.h](../../public/engine/iserverplugin.h#L135)
- **Provided by:** `CServerPlugin` in [engine/sv_plugin.cpp](../../engine/sv_plugin.cpp#L27)

| # | Function | Notes |
|--:|---|---|
| 0 | `void CreateMessage( edict_t *pEntity, DIALOG_TYPE type, KeyValues *data, IServerPluginCallbacks *plugin )` |  |
| 1 | `void ClientCommand( edict_t *pEntity, const char *cmd )` |  |
| 2 | `QueryCvarCookie_t StartQueryCvarValue( edict_t *pEntity, const char *pName )` | Call this to find out the value of a cvar on the client. It is an asynchronous query, and it will call IServerPluginCallbacks::OnQueryCvarValueFinished when the value comes in from the client. Store the return value if you want to match this specific query to the OnQueryCvarValueFinished call. Returns InvalidQueryCvarCookie if the entity is invalid. |

## IShadowMgr

The engine's interface to the shadow manager

- **Version name:** `VEngineShadowMgr002`
- **Declared in:** [public/engine/ishadowmgr.h](../../public/engine/ishadowmgr.h#L103)
- **Provided by:** `CShadowMgr` in [engine/shadowmgr.cpp](../../engine/shadowmgr.cpp#L505)

| # | Function | Notes |
|--:|---|---|
| 0 | `ShadowHandle_t CreateShadow( IMaterial* pMaterial, IMaterial* pModelMaterial, void* pBindProxy, int creationFlags )` |  |
| 1 | `void DestroyShadow( ShadowHandle_t handle )` |  |
| 2 | `void SetShadowMaterial( ShadowHandle_t handle, IMaterial* pMaterial, IMaterial* pModelMaterial, void* pBindProxy )` | Resets the shadow material (useful for shadow LOD.. doing blobby at distance) |
| 3 | `void ProjectShadow( ShadowHandle_t handle, const Vector &origin, const Vector& projectionDir, const VMatrix& worldToShadow, const Vector2D& size, int nLeafCount, const int *pLeafList, float maxHeight, float falloffOffset, float falloffAmount, const Vector &vecCasterOrigin )` | The shadow matrix specifies a world-space transform for the shadow the shadow is projected down the z direction, and the origin of the shadow matrix is the origin of the projection ray. The size indicates the shadow size measured in the space of the shadow matrix; the shadow goes from +/- size.x/2 along the x axis of the shadow matrix and +/- size.y/2 along the y axis of the shadow matrix. |
| 4 | `void ProjectFlashlight( ShadowHandle_t handle, const VMatrix &worldToShadow, int nLeafCount, const int *pLeafList )` |  |
| 5 | `const ShadowInfo_t &GetInfo( ShadowHandle_t handle )` | Gets at information about a particular shadow |
| 6 | `const Frustum_t &GetFlashlightFrustum( ShadowHandle_t handle )` |  |
| 7 | `void AddShadowToBrushModel( ShadowHandle_t handle, model_t* pModel, const Vector& origin, const QAngle& angles )` | Methods related to shadows on brush models |
| 8 | `void RemoveAllShadowsFromBrushModel( model_t* pModel )` | Removes all shadows from a brush model |
| 9 | `void SetShadowTexCoord( ShadowHandle_t handle, float x, float y, float w, float h )` | Sets the texture coordinate range for a shadow... |
| 10 | `void AddShadowToModel( ShadowHandle_t shadow, ModelInstanceHandle_t instance )` | Methods related to shadows on studio models |
| 11 | `void RemoveAllShadowsFromModel( ModelInstanceHandle_t instance )` |  |
| 12 | `void ClearExtraClipPlanes( ShadowHandle_t shadow )` | Set extra clip planes related to shadows... These are used to prevent pokethru and back-casting |
| 13 | `void AddExtraClipPlane( ShadowHandle_t shadow, const Vector& normal, float dist )` |  |
| 14 | `void EnableShadow( ShadowHandle_t shadow, bool bEnable )` | Allows us to disable particular shadows |
| 15 | `void SetFalloffBias( ShadowHandle_t shadow, unsigned char ucBias )` | Set the darkness falloff bias |
| 16 | `void UpdateFlashlightState( ShadowHandle_t shadowHandle, const FlashlightState_t &lightState )` | Update the state for a flashlight. |
| 17 | `void DrawFlashlightDepthTexture( )` |  |
| 18 | `void AddFlashlightRenderable( ShadowHandle_t shadow, IClientRenderable *pRenderable )` |  |
| 19 | `ShadowHandle_t CreateShadowEx( IMaterial* pMaterial, IMaterial* pModelMaterial, void* pBindProxy, int creationFlags )` |  |
| 20 | `void SetFlashlightDepthTexture( ShadowHandle_t shadowHandle, ITexture *pFlashlightDepthTexture, unsigned char ucShadowStencilBit )` |  |
| 21 | `const FlashlightState_t &GetFlashlightState( ShadowHandle_t handle )` |  |
| 22 | `void SetFlashlightRenderState( ShadowHandle_t handle )` |  |

## ISpatialPartition

- **Version name:** `SpatialPartition001`
- **Declared in:** [public/ispatialpartition.h](../../public/ispatialpartition.h#L115)
- **Provided by:** `CSpatialPartition` in [engine/spatialpartition.cpp](../../engine/spatialpartition.cpp#L2696)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~ISpatialPartition()` |  |
| 2 | 2 | `SpatialPartitionHandle_t CreateHandle( IHandleEntity *pHandleEntity )` | Create/destroy a handle for this dude in our system. Destroy will also remove it from all lists it happens to be in |
| 3 | 1 | `SpatialPartitionHandle_t CreateHandle( IHandleEntity *pHandleEntity, SpatialPartitionListMask_t listMask, const Vector& mins, const Vector& maxs )` | A fast method of creating a handle + inserting into the tree in the right place |
| 4 | 3 | `void DestroyHandle( SpatialPartitionHandle_t handle )` |  |
| 5 | 4 | `void Insert( SpatialPartitionListMask_t listMask, SpatialPartitionHandle_t handle )` | Adds, removes an handle from a particular spatial partition list There can be multiple partition lists; each has a unique id |
| 6 | 6 | `void Remove( SpatialPartitionListMask_t listMask, SpatialPartitionHandle_t handle )` |  |
| 7 | 7 | `void RemoveAndInsert( SpatialPartitionListMask_t removeMask, SpatialPartitionListMask_t insertMask, SpatialPartitionHandle_t handle )` | Same as calling Remove() then Insert(). For performance-sensitive areas where you want to save a call. |
| 8 | 5 | `void Remove( SpatialPartitionHandle_t handle )` | This will remove a particular handle from all lists |
| 9 | 8 | `void ElementMoved( SpatialPartitionHandle_t handle, const Vector& mins, const Vector& maxs )` | Call this when an entity moves... |
| 10 | 9 | `SpatialTempHandle_t HideElement( SpatialPartitionHandle_t handle )` | A fast method to insert + remove a handle from the tree... This is used to suppress collision of a single model.. |
| 11 | 10 | `void UnhideElement( SpatialPartitionHandle_t handle, SpatialTempHandle_t tempHandle )` |  |
| 12 | 11 | `void InstallQueryCallback( IPartitionQueryCallback *pCallback )` | Installs callbacks to get called right before a query occurs |
| 13 | 12 | `void RemoveQueryCallback( IPartitionQueryCallback *pCallback )` |  |
| 14 | 13 | `void EnumerateElementsInBox( SpatialPartitionListMask_t listMask, const Vector& mins, const Vector& maxs, bool coarseTest, IPartitionEnumerator* pIterator )` | Gets all entities in a particular volume... if coarseTest == true, it'll return all elements that are in spatial partitions that intersect the box if coarseTest == false, it'll return only elements that truly intersect |
| 15 | 14 | `void EnumerateElementsInSphere( SpatialPartitionListMask_t listMask, const Vector& origin, float radius, bool coarseTest, IPartitionEnumerator* pIterator )` |  |
| 16 | 15 | `void EnumerateElementsAlongRay( SpatialPartitionListMask_t listMask, const Ray_t& ray, bool coarseTest, IPartitionEnumerator* pIterator )` |  |
| 17 | 16 | `void EnumerateElementsAtPoint( SpatialPartitionListMask_t listMask, const Vector& pt, bool coarseTest, IPartitionEnumerator* pIterator )` |  |
| 18 | 17 | `void SuppressLists( SpatialPartitionListMask_t nListMask, bool bSuppress )` | For debugging.... suppress queries on particular lists |
| 19 | 18 | `SpatialPartitionListMask_t GetSuppressedLists()` |  |
| 20 | 19 | `void RenderAllObjectsInTree( float flTime )` |  |
| 21 | 20 | `void RenderObjectsInPlayerLeafs( const Vector &vecPlayerMin, const Vector &vecPlayerMax, float flTime )` |  |
| 22 | 21 | `void RenderLeafsForRayTraceStart( float flTime )` |  |
| 23 | 22 | `void RenderLeafsForRayTraceEnd( void )` |  |
| 24 | 23 | `void RenderLeafsForHullTraceStart( float flTime )` |  |
| 25 | 24 | `void RenderLeafsForHullTraceEnd( void )` |  |
| 26 | 25 | `void RenderLeafsForBoxStart( float flTime )` |  |
| 27 | 26 | `void RenderLeafsForBoxEnd( void )` |  |
| 28 | 27 | `void RenderLeafsForSphereStart( float flTime )` |  |
| 29 | 28 | `void RenderLeafsForSphereEnd( void )` |  |
| 30 | 29 | `void RenderObjectsInBox( const Vector &vecMin, const Vector &vecMax, float flTime )` |  |
| 31 | 30 | `void RenderObjectsInSphere( const Vector &vecCenter, float flRadius, float flTime )` |  |
| 32 | 31 | `void RenderObjectsAlongRay( const Ray_t& ray, float flTime )` |  |
| 33 | 32 | `void ReportStats( const char *pFileName )` |  |

## IStaticPropMgrClient

- **Version name:** `StaticPropMgrClient004`
- **Declared in:** [public/engine/IStaticPropMgr.h](../../public/engine/IStaticPropMgr.h#L57)
- **Provided by:** `CStaticPropMgr` in [engine/staticpropmgr.cpp](../../engine/staticpropmgr.cpp#L471)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `void CreateVPhysicsRepresentations( IPhysicsEnvironment *physenv, IVPhysicsKeyHandler *pDefaults, void *pGameData )` | From `IStaticPropMgr`. |
| 1 | 1 | `void TraceRayAgainstStaticProp( const Ray_t& ray, int staticPropIndex, trace_t& tr )` | From `IStaticPropMgr`. Trace a ray against the specified static Prop. Returns point of intersection in trace_t |
| 2 | 3 | `bool IsStaticProp( IHandleEntity *pHandleEntity ) const` | From `IStaticPropMgr`. Is a base handle a static prop? |
| 3 | 2 | `bool IsStaticProp( CBaseHandle handle ) const` | From `IStaticPropMgr`. |
| 4 | 4 | `ICollideable *GetStaticPropByIndex( int propIndex )` | From `IStaticPropMgr`. returns a collideable interface to static props |
| 5 | 5 | `void ComputePropOpacity( const Vector &viewOrigin, float factor )` |  |
| 6 | 6 | `void AddDecalToStaticProp( const Vector& rayStart, const Vector& rayEnd, int staticPropIndex, int decalIndex, bool doTrace, trace_t& tr )` | Adds decals to static props, returns point of decal in trace_t |
| 7 | 7 | `void AddShadowToStaticProp( unsigned short shadowHandle, IClientRenderable* pRenderable )` | Adds/removes shadows from static props |
| 8 | 8 | `void RemoveAllShadowsFromStaticProp( IClientRenderable* pRenderable )` |  |
| 9 | 9 | `void GetStaticPropMaterialColorAndLighting( trace_t* pTrace, int staticPropIndex, Vector& lighting, Vector& matColor )` | Gets the lighting + material color of a static prop |
| 10 | 10 | `void GetAllStaticProps( CUtlVector<ICollideable *> *pOutput )` | testing function that will eventually be removed |
| 11 | 11 | `void GetAllStaticPropsInAABB( const Vector &vMins, const Vector &vMaxs, CUtlVector<ICollideable *> *pOutput )` | get all static props that exist wholly or partially in an AABB |
| 12 | 12 | `void GetAllStaticPropsInOBB( const Vector &ptOrigin, const Vector &vExtent1, const Vector &vExtent2, const Vector &vExtent3, CUtlVector<ICollideable *> *pOutput )` | get all static props that exist wholly or partially in an OBB |
| 13 | 13 | `void DrawStaticProps( IClientRenderable **pProps, int count, bool bShadowDepth, bool drawVCollideWireframe )` |  |
| 14 | 14 | `void AddColorDecalToStaticProp( Vector const& rayStart, Vector const& rayEnd, int staticPropIndex, int decalIndex, bool doTrace, trace_t& tr, bool bUseColor, Color cColor )` |  |

## IStaticPropMgrServer

- **Version name:** `StaticPropMgrServer002`
- **Declared in:** [public/engine/IStaticPropMgr.h](../../public/engine/IStaticPropMgr.h#L86)
- **Provided by:** `CStaticPropMgr` in [engine/staticpropmgr.cpp](../../engine/staticpropmgr.cpp#L472)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `void CreateVPhysicsRepresentations( IPhysicsEnvironment *physenv, IVPhysicsKeyHandler *pDefaults, void *pGameData )` | From `IStaticPropMgr`. |
| 1 | 1 | `void TraceRayAgainstStaticProp( const Ray_t& ray, int staticPropIndex, trace_t& tr )` | From `IStaticPropMgr`. Trace a ray against the specified static Prop. Returns point of intersection in trace_t |
| 2 | 3 | `bool IsStaticProp( IHandleEntity *pHandleEntity ) const` | From `IStaticPropMgr`. Is a base handle a static prop? |
| 3 | 2 | `bool IsStaticProp( CBaseHandle handle ) const` | From `IStaticPropMgr`. |
| 4 | 4 | `ICollideable *GetStaticPropByIndex( int propIndex )` | From `IStaticPropMgr`. returns a collideable interface to static props |
| 5 | 5 | `void GetAllStaticProps( CUtlVector<ICollideable *> *pOutput )` | testing function that will eventually be removed |
| 6 | 6 | `void GetAllStaticPropsInAABB( const Vector &vMins, const Vector &vMaxs, CUtlVector<ICollideable *> *pOutput )` | get all static props that exist wholly or partially in an AABB |
| 7 | 7 | `void GetAllStaticPropsInOBB( const Vector &ptOrigin, const Vector &vExtent1, const Vector &vExtent2, const Vector &vExtent3, CUtlVector<ICollideable *> *pOutput )` | get all static props that exist wholly or partially in an OBB |

## IToolFrameworkInternal

This interface lives in the engine and handles loading up/unloading all available tools

- **Version name:** `VTOOLFRAMEWORKVERSION002`
- **Declared in:** [public/toolframework/itoolframework.h](../../public/toolframework/itoolframework.h#L168)
- **Provided by:** `CToolFrameworkInternal` in [engine/toolframework.cpp](../../engine/toolframework.cpp#L1010)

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
| 8 | 8 | `bool ClientInit( CreateInterfaceFn clientFactory )` |  |
| 9 | 9 | `void ClientShutdown()` |  |
| 10 | 10 | `void ClientLevelInitPreEntityAllTools()` | Level init, shutdown |
| 11 | 11 | `void ClientLevelInitPostEntityAllTools()` | entities are created / spawned / precached here |
| 12 | 12 | `void ClientLevelShutdownPreEntityAllTools()` |  |
| 13 | 13 | `void ClientLevelShutdownPostEntityAllTools()` | Entities are deleted / released here... |
| 14 | 14 | `void ClientPreRenderAllTools()` |  |
| 15 | 15 | `void ClientPostRenderAllTools()` |  |
| 16 | 16 | `bool IsThirdPersonCamera()` | Should we render with a thirdperson camera? |
| 17 | 17 | `bool IsToolRecording()` | is the current tool recording? |
| 18 | 18 | `bool ServerInit( CreateInterfaceFn serverFactory )` |  |
| 19 | 19 | `void ServerShutdown()` |  |
| 20 | 20 | `void ServerLevelInitPreEntityAllTools()` |  |
| 21 | 21 | `void ServerLevelInitPostEntityAllTools()` | entities are created / spawned / precached here |
| 22 | 22 | `void ServerLevelShutdownPreEntityAllTools()` |  |
| 23 | 23 | `void ServerLevelShutdownPostEntityAllTools()` | Entities are deleted / released here... |
| 24 | 24 | `void ServerFrameUpdatePreEntityThinkAllTools()` | Called each frame before entities think |
| 25 | 25 | `void ServerFrameUpdatePostEntityThinkAllTools()` | called after entities think |
| 26 | 26 | `void ServerPreClientUpdateAllTools()` |  |
| 27 | 27 | `void ServerPreSetupVisibilityAllTools()` |  |
| 28 | 28 | `bool CanQuit()` |  |
| 29 | 29 | `bool PostInit()` | Called at end of Host_Init |
| 30 | 30 | `void Think( bool finalTick )` |  |
| 31 | 31 | `void PostMessage( KeyValues *msg )` |  |
| 32 | 32 | `bool GetSoundSpatialization( int iUserData, int guid, SpatializationInfo_t& info )` |  |
| 33 | 33 | `void HostRunFrameBegin()` |  |
| 34 | 34 | `void HostRunFrameEnd()` |  |
| 35 | 35 | `void RenderFrameBegin()` |  |
| 36 | 36 | `void RenderFrameEnd()` |  |
| 37 | 37 | `void VGui_PreRenderAllTools( int paintMode )` | Paintmode is an enum declared in enginevgui.h |
| 38 | 38 | `void VGui_PostRenderAllTools( int paintMode )` |  |
| 39 | 39 | `void VGui_PreSimulateAllTools()` |  |
| 40 | 40 | `void VGui_PostSimulateAllTools()` |  |
| 41 | 41 | `bool InToolMode()` | Are we using tools? |
| 42 | 42 | `bool ShouldGameRenderView()` | Should the game be allowed to render the world? |
| 43 | 43 | `IMaterialProxy *LookupProxy( const char *proxyName )` |  |
| 44 | 44 | `int GetToolCount()` |  |
| 45 | 45 | `char const *GetToolName( int index )` |  |
| 46 | 47 | `void SwitchToTool( int index )` |  |
| 47 | 46 | `IToolSystem *SwitchToTool( const char *pToolName )` |  |
| 48 | 48 | `bool IsTopmostTool( const IToolSystem *sys )` |  |
| 49 | 49 | `const IToolSystem *GetToolSystem( int index ) const` |  |
| 50 | 50 | `IToolSystem *GetTopmostTool()` |  |

## IUniformRandomStream

A generator of uniformly distributed random numbers

- **Version name:** `VEngineRandom001`
- **Declared in:** [public/vstdlib/random.h](../../public/vstdlib/random.h#L25)
- **Provided by:** `CEngineUniformRandomStream` in [engine/randomstream.cpp](../../engine/randomstream.cpp#L48)

| # | Function | Notes |
|--:|---|---|
| 0 | `void SetSeed( int iSeed )` |  |
| 1 | `float RandomFloat( float flMinVal = 0.0f, float flMaxVal = 1.0f )` | Generates random numbers |
| 2 | `int RandomInt( int iMinVal, int iMaxVal )` |  |
| 3 | `float RandomFloatExp( float flMinVal = 0.0f, float flMaxVal = 1.0f, float flExponent = 1.0f )` |  |

## IUploadGameStats

- **Version name:** `ServerUploadGameStats001`
- **Declared in:** [public/eiface.h](../../public/eiface.h#L755)
- **Provided by:** `CUploadGameStats` in [engine/sv_uploadgamestats.cpp](../../engine/sv_uploadgamestats.cpp#L520)

| # | Function | Notes |
|--:|---|---|
| 0 | `bool UploadGameStats( char const *mapname, unsigned int blobversion, unsigned int blobsize, const void *pvBlobData )` | Pointer to the blob data. |
| 1 | `void InitConnection( void )` | Call when created to init the CSER connection |
| 2 | `void UpdateConnection( void )` | Call periodically to poll steam for a CSER connection |
| 3 | `bool IsGameStatsLoggingEnabled()` | If user has disabled stats tracking, do nothing |
| 4 | `void GetPseudoUniqueId( char *buf, size_t bufsize )` | Gets a non-personally identifiable unique ID for this steam user, used for tracking total gameplay time across multiple stats sessions, but isn't trackable back to their Steam account or id. Buffer should be 16 bytes, ID will come back as a hexadecimal string version of a GUID |
| 5 | `bool IsCyberCafeUser( void )` | For determining general % of users running using cyber cafe accounts... |
| 6 | `bool IsHDREnabled( void )` | Only works in single player |

## IVDebugOverlay

- **Version name:** `VDebugOverlay003`
- **Declared in:** [public/engine/ivdebugoverlay.h](../../public/engine/ivdebugoverlay.h#L32)
- **Provided by:** `CIVDebugOverlay` in [engine/debugoverlay.cpp](../../engine/debugoverlay.cpp#L1311)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `void AddEntityTextOverlay(int ent_index, int line_offset, float duration, int r, int g, int b, int a, PRINTF_FORMAT_STRING const char *format, ...)` |  |
| 1 | 1 | `void AddBoxOverlay(const Vector& origin, const Vector& mins, const Vector& max, QAngle const& orientation, int r, int g, int b, int a, float duration)` |  |
| 2 | 2 | `void AddTriangleOverlay(const Vector& p1, const Vector& p2, const Vector& p3, int r, int g, int b, int a, bool noDepthTest, float duration)` |  |
| 3 | 3 | `void AddLineOverlay(const Vector& origin, const Vector& dest, int r, int g, int b,bool noDepthTest, float duration)` |  |
| 4 | 5 | `void AddTextOverlay(const Vector& origin, float duration, PRINTF_FORMAT_STRING const char *format, ...)` |  |
| 5 | 4 | `void AddTextOverlay(const Vector& origin, int line_offset, float duration, PRINTF_FORMAT_STRING const char *format, ...)` |  |
| 6 | 7 | `void AddScreenTextOverlay(float flXPos, float flYPos,float flDuration, int r, int g, int b, int a, const char *text)` |  |
| 7 | 6 | `void AddScreenTextOverlay(float flXPos, float flYPos, int iLine, float flDuration, int r, int g, int b, int a, const char *text)` | **Changed for Black Mesa.** |
| 8 | 8 | `void AddSweptBoxOverlay(const Vector& start, const Vector& end, const Vector& mins, const Vector& max, const QAngle & angles, int r, int g, int b, int a, float flDuration)` |  |
| 9 | 9 | `void AddGridOverlay(const Vector& origin)` |  |
| 10 | 11 | `int ScreenPosition(const Vector& point, Vector& screen)` |  |
| 11 | 10 | `int ScreenPosition(float flXPos, float flYPos, Vector& screen)` |  |
| 12 | 12 | `OverlayText_t *GetFirst( void )` |  |
| 13 | 13 | `OverlayText_t *GetNext( OverlayText_t *current )` |  |
| 14 | 14 | `void ClearDeadOverlays( void )` |  |
| 15 | 15 | `void ClearAllOverlays()` |  |
| 16 | 17 | `void AddTextOverlayRGB(const Vector& origin, int line_offset, float duration, float r, float g, float b, float alpha, PRINTF_FORMAT_STRING const char *format, ...)` |  |
| 17 | 16 | `void AddTextOverlayRGB(const Vector& origin, int line_offset, float duration, int r, int g, int b, int a, PRINTF_FORMAT_STRING const char *format, ...)` |  |
| 18 | 18 | `void AddLineOverlayAlpha(const Vector& origin, const Vector& dest, int r, int g, int b, int a, bool noDepthTest, float duration)` |  |
| 19 | 19 | `void AddBoxOverlay2( const Vector& origin, const Vector& mins, const Vector& max, QAngle const& orientation, const Color& faceColor, const Color& edgeColor, float duration )` |  |

## IVEfx

Exposes effects api to client .dll

- **Version name:** `VEngineEffects001`
- **Declared in:** [public/iefx.h](../../public/iefx.h#L27)
- **Provided by:** `CVEfx` in [engine/r_efx.cpp](../../engine/r_efx.cpp#L170)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `int Draw_DecalIndexFromName ( char *name )` |  |
| 1 | 1 | `void DecalShoot ( int textureIndex, int entity, const model_t *model, const Vector& model_origin, const QAngle& model_angles, const Vector& position, const Vector *saxis, int flags )` | Apply decal |
| 2 | 2 | `void DecalColorShoot ( int textureIndex, int entity, const model_t *model, const Vector& model_origin, const QAngle& model_angles, const Vector& position, const Vector *saxis, int flags, const color32 &rgbaColor )` | Apply colored decal |
| 3 | 3 | `void PlayerDecalShoot( IMaterial *material, void *userdata, int entity, const model_t *model, const Vector& model_origin, const QAngle& model_angles, const Vector& position, const Vector *saxis, int flags, const color32 &rgbaColor )` |  |
| 4 | 4 | `int CL_GetActiveDLights( dlight_t *pList[MAX_DLIGHTS] )` | Get a list of the currently-active dynamic lights. |
| 5 | 5 | `const char *Draw_DecalNameFromIndex( int nIndex )` | Retrieve decal texture name from decal by index |
| 6 | 6 | `dlight_t *GetElightByKey( int key )` | Given an elight key, find it. Does not search ordinary dlights. May return NULL. |
| 7 | – | `dlight_t *CL_AllocDlight ( int key )` | The Black Mesa Win32 effects interface ends at GetElightByKey. Allocate a dynamic world light ( key is the entity to whom it is associated ) |
| 8 | – | `dlight_t *CL_AllocElight ( int key )` | Allocate a dynamic entity light ( key is the entity to whom it is associated ) |

## IVEngineClient

- **Version name:** `VEngineClient015`
- **Declared in:** [public/cdll_int.h](../../public/cdll_int.h#L579)
- **Provided by:** `CEngineClient` in [engine/cdll_engine_int.cpp](../../engine/cdll_engine_int.cpp#L614)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `int GetIntersectingSurfaces( const model_t *model, const Vector &vCenter, const float radius, const bool bOnlyVisibleSurfaces, SurfInfo *pInfos, const int nMaxInfos)` | From `IVEngineClient013`. |
| 1 | 1 | `Vector GetLightForPoint(const Vector &pos, bool bClamp)` | From `IVEngineClient013`. Get the lighting intensivty for a specified point If bClamp is specified, the resulting Vector is restricted to the 0.0 to 1.0 for each element |
| 2 | 2 | `IMaterial *TraceLineMaterialAndLighting( const Vector &start, const Vector &end, Vector &diffuseLightColor, Vector& baseColor )` | From `IVEngineClient013`. Traces the line and reports the material impacted as well as the lighting information for the impact point |
| 3 | 3 | `const char *ParseFile( const char *data, char *token, int maxlen )` | From `IVEngineClient013`. Given an input text buffer data pointer, parses a single token into the variable token and returns the new reading position |
| 4 | 4 | `bool CopyLocalFile( const char *source, const char *destination )` | From `IVEngineClient013`. |
| 5 | 5 | `void GetScreenSize( int& width, int& height )` | From `IVEngineClient013`. Gets the dimensions of the game window |
| 6 | 6 | `void ServerCmd( const char *szCmdString, bool bReliable = true )` | From `IVEngineClient013`. Forwards szCmdString to the server, sent reliably if bReliable is set |
| 7 | 7 | `void ClientCmd( const char *szCmdString )` | From `IVEngineClient013`. Inserts szCmdString into the command buffer as if it was typed by the client to his/her console. Note: Calls to this are checked against FCVAR_CLIENTCMD_CAN_EXECUTE (if that bit is not set, then this function can't change it). Call ClientCmd_Unrestricted to have access to FCVAR_CLIENTCMD_CAN_EXECUTE vars. |
| 8 | 8 | `bool GetPlayerInfo( int ent_num, player_info_t *pinfo )` | From `IVEngineClient013`. Fill in the player info structure for the specified player index (name, model, etc.) |
| 9 | 9 | `int GetPlayerForUserID( int userID )` | From `IVEngineClient013`. Retrieve the player entity number for a specified userID |
| 10 | 10 | `client_textmessage_t *TextMessageGet( const char *pName )` | From `IVEngineClient013`. Retrieves text message system information for the specified message by name |
| 11 | 11 | `bool Con_IsVisible( void )` | From `IVEngineClient013`. Returns true if the console is visible |
| 12 | 12 | `int GetLocalPlayer( void )` | From `IVEngineClient013`. Get the entity index of the local player |
| 13 | 13 | `const model_t *LoadModel( const char *pName, bool bProp = false )` | From `IVEngineClient013`. Client DLL is hooking a model, loads the model into memory and returns pointer to the model_t |
| 14 | 14 | `float Time( void )` | From `IVEngineClient013`. Get accurate, sub-frame clock ( profiling use ) |
| 15 | 15 | `float GetLastTimeStamp( void )` | From `IVEngineClient013`. Get the exact server timesstamp ( server time ) from the last message received from the server |
| 16 | 16 | `CSentence *GetSentence( CAudioSource *pAudioSource )` | From `IVEngineClient013`. Given a CAudioSource (opaque pointer), retrieve the underlying CSentence object ( stores the words, phonemes, and close captioning data ) |
| 17 | 17 | `float GetSentenceLength( CAudioSource *pAudioSource )` | From `IVEngineClient013`. Given a CAudioSource, determines the length of the underlying audio file (.wav, .mp3, etc.) |
| 18 | 18 | `bool IsStreaming( CAudioSource *pAudioSource ) const` | From `IVEngineClient013`. Returns true if the sound is streaming off of the hard disk (instead of being memory resident) |
| 19 | 19 | `void GetViewAngles( QAngle& va )` | From `IVEngineClient013`. Copy current view orientation into va |
| 20 | 20 | `void SetViewAngles( QAngle& va )` | From `IVEngineClient013`. Set current view orientation from va |
| 21 | 21 | `int GetMaxClients( void )` | From `IVEngineClient013`. Retrieve the current game's maxclients setting |
| 22 | 22 | `const char *Key_LookupBinding( const char *pBinding )` | From `IVEngineClient013`. Given the string pBinding which may be bound to a key, returns the string name of the key to which this string is bound. Returns NULL if no such binding exists |
| 23 | 23 | `void Key_LookupBindingList( const char *pBinding, char *pszOut, int nOutLen )` | **Added for Black Mesa.** From `IVEngineClient013`. Writes every key bound to the command into pszOut |
| 24 | 24 | `const char *Key_BindingForKey( ButtonCode_t code )` | From `IVEngineClient013`. Given the name of the key "mouse1", "e", "tab", etc., return the string it is bound to "+jump", "impulse 50", etc. |
| 25 | 25 | `void StartKeyTrapMode( void )` | From `IVEngineClient013`. key trapping (for binding keys) |
| 26 | 26 | `bool CheckDoneKeyTrapping( ButtonCode_t &code )` | From `IVEngineClient013`. |
| 27 | 27 | `bool IsInGame( void )` | From `IVEngineClient013`. Returns true if the player is fully connected and active in game (i.e, not still loading) |
| 28 | 28 | `bool IsConnected( void )` | From `IVEngineClient013`. Returns true if the player is connected, but not necessarily active in game (could still be loading) |
| 29 | 29 | `bool IsDrawingLoadingImage( void )` | From `IVEngineClient013`. Returns true if the loading plaque should be drawn |
| 30 | 30 | `void Con_NPrintf( int pos, PRINTF_FORMAT_STRING const char *fmt, ... )` | From `IVEngineClient013`. Prints the formatted string to the notification area of the screen ( down the right hand edge numbered lines starting at position 0 |
| 31 | 31 | `void Con_NXPrintf( const struct con_nprint_s *info, PRINTF_FORMAT_STRING const char *fmt, ... )` | From `IVEngineClient013`. Similar to Con_NPrintf, but allows specifying custom text color and duration information |
| 32 | 32 | `int IsBoxVisible( const Vector& mins, const Vector& maxs )` | From `IVEngineClient013`. Is the specified world-space bounding box inside the view frustum? |
| 33 | 33 | `int IsBoxInViewCluster( const Vector& mins, const Vector& maxs )` | From `IVEngineClient013`. Is the specified world-space boudning box in the same PVS cluster as the view origin? |
| 34 | 34 | `bool CullBox( const Vector& mins, const Vector& maxs )` | From `IVEngineClient013`. Returns true if the specified box is outside of the view frustum and should be culled |
| 35 | 35 | `void Sound_ExtraUpdate( void )` | From `IVEngineClient013`. Allow the sound system to paint additional data (during lengthy rendering operations) to prevent stuttering sound. |
| 36 | 36 | `const char *GetGameDirectory( void )` | From `IVEngineClient013`. Get the current game directory ( e.g., hl2, tf2, cstrike, hl1 ) |
| 37 | 37 | `const VMatrix& WorldToScreenMatrix()` | From `IVEngineClient013`. Get access to the world to screen transformation matrix |
| 38 | 38 | `const VMatrix& WorldToViewMatrix()` | From `IVEngineClient013`. Get the matrix to move a point from world space into view space (translate and rotate so the camera is at the origin looking down X). |
| 39 | 39 | `int GameLumpVersion( int lumpId ) const` | From `IVEngineClient013`. Get mod-specified lump version id for the specified game data lump |
| 40 | 40 | `int GameLumpSize( int lumpId ) const` | From `IVEngineClient013`. Get the raw size of the specified game data lump. |
| 41 | 41 | `bool LoadGameLump( int lumpId, void* pBuffer, int size )` | From `IVEngineClient013`. Loads a game lump off disk, writing the data into the buffer pointed to bye pBuffer Returns false if the data can't be read or the destination buffer is too small |
| 42 | 42 | `int LevelLeafCount() const` | From `IVEngineClient013`. Returns the number of leaves in the level |
| 43 | 43 | `ISpatialQuery* GetBSPTreeQuery()` | From `IVEngineClient013`. Gets a way to perform spatial queries on the BSP tree |
| 44 | 44 | `void LinearToGamma( float* linear, float* gamma )` | From `IVEngineClient013`. Convert texlight to gamma... |
| 45 | 45 | `float LightStyleValue( int style )` | From `IVEngineClient013`. Get the lightstyle value |
| 46 | 46 | `void ComputeDynamicLighting( const Vector& pt, const Vector* pNormal, Vector& color )` | From `IVEngineClient013`. Computes light due to dynamic lighting at a point If the normal isn't specified, then it'll return the maximum lighting |
| 47 | 47 | `void GetAmbientLightColor( Vector& color )` | From `IVEngineClient013`. Returns the color of the ambient light |
| 48 | 48 | `int GetDXSupportLevel()` | From `IVEngineClient013`. Returns the dx support level |
| 49 | 49 | `bool SupportsHDR()` | From `IVEngineClient013`. GR - returns the HDR support status |
| 50 | 50 | `void Mat_Stub( IMaterialSystem *pMatSys )` | From `IVEngineClient013`. Replace the engine's material system pointer. |
| 51 | 51 | `void GetChapterName( char *pchBuff, int iMaxLength )` | From `IVEngineClient013`. Get the name of the current map |
| 52 | 52 | `char const *GetLevelName( void )` | From `IVEngineClient013`. |
| 53 | 53 | `char const *GetLevelNameShort( void )` | **Added for Black Mesa.** From `IVEngineClient013`. "dedicated" on a dedicated server, else the map name without path and extension |
| 54 | 54 | `int GetLevelVersion( void )` | From `IVEngineClient013`. |
| 55 | 55 | `struct IVoiceTweak_s *GetVoiceTweakAPI( void )` | From `IVEngineClient013`. Obtain access to the voice tweaking API |
| 56 | 56 | `void EngineStats_BeginFrame( void )` | From `IVEngineClient013`. Tell engine stats gathering system that the rendering frame is beginning/ending |
| 57 | 57 | `void EngineStats_EndFrame( void )` | From `IVEngineClient013`. |
| 58 | 58 | `void FireEvents()` | From `IVEngineClient013`. This tells the engine to fire any events (temp entity messages) that it has queued up this frame. It should only be called once per frame. |
| 59 | 59 | `int GetLeavesArea( int *pLeaves, int nLeaves )` | From `IVEngineClient013`. Returns an area index if all the leaves are in the same area. If they span multple areas, then it returns -1. |
| 60 | 60 | `bool DoesBoxTouchAreaFrustum( const Vector &mins, const Vector &maxs, int iArea )` | From `IVEngineClient013`. Returns true if the box touches the specified area's frustum. |
| 61 | 61 | `void SetAudioState( const AudioState_t& state )` | From `IVEngineClient013`. Sets the hearing origin (i.e., the origin and orientation of the listener so that the sound system can spatialize sound appropriately ). |
| 62 | 62 | `int SentenceGroupPick( int groupIndex, char *name, int nameBufLen )` | From `IVEngineClient013`. Sentences / sentence groups |
| 63 | 63 | `int SentenceGroupPickSequential( int groupIndex, char *name, int nameBufLen, int sentenceIndex, int reset )` | From `IVEngineClient013`. |
| 64 | 64 | `int SentenceIndexFromName( const char *pSentenceName )` | From `IVEngineClient013`. |
| 65 | 65 | `const char *SentenceNameFromIndex( int sentenceIndex )` | From `IVEngineClient013`. |
| 66 | 66 | `int SentenceGroupIndexFromName( const char *pGroupName )` | From `IVEngineClient013`. |
| 67 | 67 | `const char *SentenceGroupNameFromIndex( int groupIndex )` | From `IVEngineClient013`. |
| 68 | 68 | `float SentenceLength( int sentenceIndex )` | From `IVEngineClient013`. |
| 69 | 69 | `void ComputeLighting( const Vector& pt, const Vector* pNormal, bool bClamp, Vector& color, Vector *pBoxColors=NULL )` | From `IVEngineClient013`. Computes light due to dynamic lighting at a point If the normal isn't specified, then it'll return the maximum lighting If pBoxColors is specified (it's an array of 6), then it'll copy the light contribution at each box side. |
| 70 | 70 | `void ActivateOccluder( int nOccluderIndex, bool bActive )` | From `IVEngineClient013`. Activates/deactivates an occluder... |
| 71 | 71 | `bool IsOccluded( const Vector &vecAbsMins, const Vector &vecAbsMaxs )` | From `IVEngineClient013`. |
| 72 | 72 | `void *SaveAllocMemory( size_t num, size_t size )` | From `IVEngineClient013`. The save restore system allocates memory from a shared memory pool, use this allocator to allocate/free saverestore memory. |
| 73 | 73 | `void SaveFreeMemory( void *pSaveMem )` | From `IVEngineClient013`. |
| 74 | 74 | `INetChannelInfo *GetNetChannelInfo( void )` | From `IVEngineClient013`. returns info interface for client netchannel |
| 75 | 75 | `void DebugDrawPhysCollide( const CPhysCollide *pCollide, IMaterial *pMaterial, matrix3x4_t& transform, const color32 &color )` | From `IVEngineClient013`. Debugging functionality: Very slow routine to draw a physics model |
| 76 | 76 | `void CheckPoint( const char *pName )` | From `IVEngineClient013`. This can be used to notify test scripts that we're at a particular spot in the code. |
| 77 | 77 | `void DrawPortals()` | From `IVEngineClient013`. Draw portals if r_DrawPortals is set (Debugging only) |
| 78 | 78 | `bool IsPlayingDemo( void )` | From `IVEngineClient013`. Determine whether the client is playing back or recording a demo |
| 79 | 79 | `bool IsRecordingDemo( void )` | From `IVEngineClient013`. |
| 80 | 80 | `bool IsPlayingTimeDemo( void )` | From `IVEngineClient013`. |
| 81 | 81 | `int GetDemoRecordingTick( void )` | From `IVEngineClient013`. |
| 82 | 82 | `int GetDemoPlaybackTick( void )` | From `IVEngineClient013`. |
| 83 | 83 | `int GetDemoPlaybackStartTick( void )` | From `IVEngineClient013`. |
| 84 | 84 | `float GetDemoPlaybackTimeScale( void )` | From `IVEngineClient013`. |
| 85 | 85 | `int GetDemoPlaybackTotalTicks( void )` | From `IVEngineClient013`. |
| 86 | 86 | `bool IsPaused( void )` | From `IVEngineClient013`. Is the game paused? |
| 87 | 87 | `bool IsTakingScreenshot( void )` | From `IVEngineClient013`. Is the game currently taking a screenshot? |
| 88 | 88 | `bool IsHLTV( void )` | From `IVEngineClient013`. Is this a HLTV broadcast ? |
| 89 | 89 | `bool IsLevelMainMenuBackground( void )` | From `IVEngineClient013`. is this level loaded as just the background to the main menu? (active, but unplayable) |
| 90 | 90 | `void GetMainMenuBackgroundName( char *dest, int destlen )` | From `IVEngineClient013`. returns the name of the background level |
| 91 | 91 | `void GetVideoModes( int &nCount, vmode_s *&pModes )` | From `IVEngineClient013`. Get video modes |
| 92 | 92 | `void SetOcclusionParameters( const OcclusionParams_t &params )` | From `IVEngineClient013`. Occlusion system control |
| 93 | 93 | `void GetUILanguage( char *dest, int destlen )` | From `IVEngineClient013`. What language is the user expecting to hear .wavs in, "english" or another... |
| 94 | 94 | `SkyboxVisibility_t IsSkyboxVisibleFromPoint( const Vector &vecPoint )` | From `IVEngineClient013`. Can skybox be seen from a particular point? |
| 95 | 95 | `const char* GetMapEntitiesString()` | From `IVEngineClient013`. Get the pristine map entity lump string. (e.g., used by CS to reload the map entities when restarting a round.) |
| 96 | 96 | `bool IsInEditMode( void )` | From `IVEngineClient013`. Is the engine in map edit mode ? |
| 97 | 97 | `float GetScreenAspectRatio()` | From `IVEngineClient013`. current screen aspect ratio (eg. 4.0f/3.0f, 16.0f/9.0f) |
| 98 | 98 | `bool REMOVED_SteamRefreshLogin( const char *password, bool isSecure )` | From `IVEngineClient013`. allow the game UI to login a user |
| 99 | 99 | `bool REMOVED_SteamProcessCall( bool & finished )` | From `IVEngineClient013`. |
| 100 | 100 | `unsigned int GetEngineBuildNumber()` | From `IVEngineClient013`. engines build |
| 101 | 101 | `const char * GetProductVersionString()` | From `IVEngineClient013`. mods version number (steam.inf) |
| 102 | 102 | `void GrabPreColorCorrectedFrame( int x, int y, int width, int height )` | From `IVEngineClient013`. Communicates to the color correction editor that it's time to grab the pre-color corrected frame Passes in the actual size of the viewport |
| 103 | 103 | `bool IsHammerRunning( ) const` | From `IVEngineClient013`. |
| 104 | 104 | `void ExecuteClientCmd( const char *szCmdString )` | From `IVEngineClient013`. Inserts szCmdString into the command buffer as if it was typed by the client to his/her console. And then executes the command string immediately (vs ClientCmd() which executes in the next frame) Note: this is NOT checked against the FCVAR_CLIENTCMD_CAN_EXECUTE vars. |
| 105 | 105 | `bool MapHasHDRLighting(void)` | From `IVEngineClient013`. returns if the loaded map was processed with HDR info. This will be set regardless of what HDR mode the player is in. |
| 106 | 106 | `bool MapHasLightMapAlphaData(void)` | **Added for Black Mesa.** From `IVEngineClient013`. |
| 107 | 107 | `int GetAppID()` | From `IVEngineClient013`. |
| 108 | 108 | `Vector GetLightForPointFast(const Vector &pos, bool bClamp)` | From `IVEngineClient013`. Just get the leaf ambient light - no caching, no samples |
| 109 | 109 | `void ClientCmd_Unrestricted( const char *szCmdString )` | From `IVEngineClient013`. This version does NOT check against FCVAR_CLIENTCMD_CAN_EXECUTE. |
| 110 | 110 | `void SetRestrictServerCommands( bool bRestrict )` | From `IVEngineClient013`. This used to be accessible through the cl_restrict_server_commands cvar. By default, Valve games restrict the server to only being able to execute commands marked with FCVAR_SERVER_CAN_EXECUTE. By default, mods are allowed to execute any server commands, and they can restrict the server's ability to execute client commands with this function. |
| 111 | 111 | `void SetRestrictClientCommands( bool bRestrict )` | From `IVEngineClient013`. If set to true (defaults to true for Valve games and false for others), then IVEngineClient::ClientCmd can only execute things marked with FCVAR_CLIENTCMD_CAN_EXECUTE. |
| 112 | 112 | `void SetOverlayBindProxy( int iOverlayID, void *pBindProxy )` | From `IVEngineClient013`. Sets the client renderable for an overlay's material proxy to bind to |
| 113 | 113 | `bool CopyFrameBufferToMaterial( const char *pMaterialName )` | From `IVEngineClient013`. |
| 114 | 114 | `void ChangeTeam( const char *pTeamName )` | From `IVEngineClient013`. Matchmaking |
| 115 | 115 | `void ReadConfiguration( const bool readDefault = false )` | From `IVEngineClient013`. Causes the engine to read in the user's configuration on disk |
| 116 | 116 | `void SetAchievementMgr( IAchievementMgr *pAchievementMgr )` | From `IVEngineClient013`. |
| 117 | 117 | `IAchievementMgr *GetAchievementMgr()` | From `IVEngineClient013`. |
| 118 | 118 | `bool MapLoadFailed( void )` | From `IVEngineClient013`. |
| 119 | 119 | `void SetMapLoadFailed( bool bState )` | From `IVEngineClient013`. |
| 120 | 120 | `bool IsLowViolence()` | From `IVEngineClient013`. |
| 121 | 121 | `const char *GetMostRecentSaveGame( void )` | From `IVEngineClient013`. |
| 122 | 122 | `void SetMostRecentSaveGame( const char *lpszFilename )` | From `IVEngineClient013`. |
| 123 | 123 | `void StartXboxExitingProcess()` | From `IVEngineClient013`. |
| 124 | 124 | `bool IsSaveInProgress()` | From `IVEngineClient013`. |
| 125 | 125 | `uint OnStorageDeviceAttached( void )` | From `IVEngineClient013`. |
| 126 | 126 | `void OnStorageDeviceDetached( void )` | From `IVEngineClient013`. |
| 127 | 127 | `void ResetDemoInterpolation( void )` | From `IVEngineClient013`. |
| 128 | 128 | `void SetGamestatsData( CGamestatsData *pGamestatsData )` | From `IVEngineClient013`. Methods to set/get a gamestats data container so client & server running in same process can send combined data |
| 129 | 129 | `CGamestatsData *GetGamestatsData()` | From `IVEngineClient013`. |
| 130 | – | `void GetMouseDelta( int &x, int &y, bool bIgnoreNextMouseDelta = false )` | From `IVEngineClient013`. we need to pull delta's from the cocoa mgr, the engine vectors this for us |
| 131 | 130 | `void ServerCmdKeyValues( KeyValues *pKeyValues )` | From `IVEngineClient013`. Sends a key values server command, not allowed from scripts execution Params: pKeyValues - key values to be serialized and sent to server the pointer is deleted inside the function: pKeyValues->deleteThis() |
| 132 | 131 | `bool IsSkippingPlayback( void )` | From `IVEngineClient013`. |
| 133 | 132 | `bool IsLoadingDemo( void )` | From `IVEngineClient013`. |
| 134 | 133 | `bool IsPlayingDemoALocallyRecordedDemo()` | From `IVEngineClient013`. Returns true if the engine is playing back a "locally recorded" demo, which includes both SourceTV and replay demos, since they're recorded locally (on servers), as opposed to a client recording a demo while connected to a remote server. |
| 135 | 134 | `const char *Key_LookupBindingExact( const char *pBinding )` | From `IVEngineClient013`. Given the string pBinding which may be bound to a key, returns the string name of the key to which this string is bound. Returns NULL if no such binding exists Unlike Key_LookupBinding, leading '+' characters are not stripped from bindings. |
| 136 | 135 | `void Key_LookupBindingListExact( const char *pBinding, char *pszOut, int nOutLen )` | **Added for Black Mesa.** From `IVEngineClient013`. |
| 137 | 136 | `void AddPhonemeFile( const char *pszPhonemeFile )` | From `IVEngineClient013`. |
| 138 | 137 | `float GetPausedExpireTime( void )` | From `IVEngineClient013`. |
| 139 | 138 | `bool StartDemoRecording( const char *pszFilename, const char *pszFolder = NULL )` | From `IVEngineClient013`. |
| 140 | 139 | `void StopDemoRecording( void )` | From `IVEngineClient013`. |
| 141 | 140 | `void TakeScreenshot( const char *pszFilename, const char *pszFolder = NULL )` | From `IVEngineClient013`. |
| 142 | 141 | `uint GetProtocolVersion()` |  |
| 143 | 142 | `bool IsWindowedMode()` |  |
| 144 | 143 | `void FlashWindow()` | Flash the window (os specific) |
| 145 | 144 | `int GetClientVersion() const` | engines build |
| 146 | 145 | `bool IsActiveApp()` | Is App Active |
| 147 | 146 | `void DisconnectInternal()` |  |
| 148 | 147 | `int GetInstancesRunningCount( )` |  |
| 149 | 148 | `void SolidMoved( IClientEntity *pSolidEnt, ICollideable *pSolidCollide, const Vector *pPrevAbsOrigin, bool accurateBboxTriggerChecks )` | **Added for Black Mesa.** VEngineClient015 (Black Mesa). Names in brackets are the engine functions the slot wraps; UnknownNNN are slots whose purpose is not recovered yet (NNN = vtable slot). |
| 150 | 149 | `void TriggerMoved( IClientEntity *pTriggerEnt, bool accurateBboxTriggerChecks )` | **Added for Black Mesa.** |
| – | 150 | `CSteam3Client &GetSteam3Client()` | **Added for Black Mesa.** VC12 sorts these bodies by name. Keep the VEngineClient015 slots in place. |
| 151 | – | `bool IsConnectedToVACSecureServer()` | **Added for Black Mesa.** [Steam3Client()] |
| – | 151 | `void M_Unknown152( unsigned, unsigned, unsigned )` | **Added for Black Mesa.** Purpose not known yet. The empty Win32 slot pops 12 bytes. Its parameter types are unknown. |
| 152 | – | `void Unknown152()` | **Added for Black Mesa.** Purpose not known yet. empty |
| – | 152 | `void UpdateLights()` | **Added for Black Mesa.** |
| 153 | – | `void DecayLights()` | **Added for Black Mesa.** [CL_DecayLights] |
| 154 | 153 | `bool DoesLevelContainWater() const` | **Added for Black Mesa.** Is there water anywhere in the level? |
| 155 | 154 | `bool IsTransitioningToLoad()` | **Added for Black Mesa.** [HostState_IsTransitioningToLoad] |
| 156 | 155 | `void GetStartupImage( char *pOutBuffer, int nOutBufferSize )` | **Added for Black Mesa.** "console/startup%s" + widescreen suffix |
| – | 156 | `void GetBackgroundImage( char *pOutBuffer, int nOutBufferSize )` | **Added for Black Mesa.** |
| 157 | – | `void GetMainMenuBackgroundImage( char *pOutBuffer, int nOutBufferSize )` | **Added for Black Mesa.** "console/%s%s" from CL_GetBackgroundLevelName |
| 158 | 157 | `const char * GetSaveDirName()` | **Added for Black Mesa.** get a pointer to the path where saves should go (with a trailing slash already added) |
| 159 | 158 | `bool IsSecureServerAllowed()` | **Added for Black Mesa.** [Host_IsSecureServerAllowed] |
| 160 | 159 | `IWorkshop *GetWorkshop()` | **Added for Black Mesa.** CBlackMesaWorkshopBase; same object as IVEngineServer::GetWorkshop |
| – | 160 | `bool NoWindowBorder()` | **Added for Black Mesa.** |
| 161 | – | `bool IsWindowedBorderlessMode()` | **Added for Black Mesa.** |
| 162 | 161 | `const char *GetBaseDirectory()` | **Added for Black Mesa.** com_basedir |

## IVEngineServer

Interface the engine exposes to the game DLL

- **Version name:** `VEngineServer023`
- **Declared in:** [public/eiface.h](../../public/eiface.h#L91)
- **Provided by:** `CVEngineServer` in [engine/vengineserver_impl.cpp](../../engine/vengineserver_impl.cpp#L1793)

| # | Function | Notes |
|--:|---|---|
| 0 | `void ChangeLevel( const char *s1, const char *s2 )` |  |
| 1 | `int IsMapValid( const char *filename )` | Ask engine whether the specified map is a valid map file (exists and has valid version number). |
| 2 | `bool IsDedicatedServer( void )` | Is this a dedicated server? |
| 3 | `int IsInEditMode( void )` | Is in Hammer editing mode? |
| 4 | `int PrecacheModel( const char *s, bool preload = false )` | Add to the server/client lookup/precache table, the specified string is given a unique index NOTE: The indices for PrecacheModel are 1 based a 0 returned from those methods indicates the model or sound was not correctly precached However, generic and decal are 0 based If preload is specified, the file is loaded into the server/client's cache memory before level startup, otherwise it'll only load when actually used (which can cause a disk i/o hitch if it occurs during play of a level). |
| 5 | `int PrecacheSentenceFile( const char *s, bool preload = false )` |  |
| 6 | `int PrecacheDecal( const char *name, bool preload = false )` |  |
| 7 | `int PrecacheGeneric( const char *s, bool preload = false )` |  |
| 8 | `bool IsModelPrecached( char const *s ) const` | Check's if the name is precached, but doesn't actually precache the name if not... |
| 9 | `bool IsDecalPrecached( char const *s ) const` |  |
| 10 | `bool IsGenericPrecached( char const *s ) const` |  |
| 11 | `int GetClusterForOrigin( const Vector &org )` | Special purpose PVS checking Get the cluster # for the specified position |
| 12 | `int GetPVSForCluster( int cluster, int outputpvslength, unsigned char *outputpvs )` | Get the PVS bits for a specified cluster and copy the bits into outputpvs. Returns the number of bytes needed to pack the PVS |
| 13 | `bool CheckOriginInPVS( const Vector &org, const unsigned char *checkpvs, int checkpvssize )` | Check whether the specified origin is inside the specified PVS |
| 14 | `bool CheckBoxInPVS( const Vector &mins, const Vector &maxs, const unsigned char *checkpvs, int checkpvssize )` | Check whether the specified worldspace bounding box is inside the specified PVS |
| 15 | `int GetPlayerUserId( const edict_t *e )` | Returns the server assigned userid for this player. Useful for logging frags, etc. returns -1 if the edict couldn't be found in the list of players. |
| 16 | `const char *GetPlayerNetworkIDString( const edict_t *e )` |  |
| 17 | `int GetEntityCount( void )` | Return the current number of used edict slots |
| 18 | `int IndexOfEdict( const edict_t *pEdict )` | Given an edict, returns the entity index |
| 19 | `edict_t *PEntityOfEntIndex( int iEntIndex )` | Given and entity index, returns the corresponding edict pointer |
| 20 | `INetChannelInfo* GetPlayerNetInfo( int playerIndex )` | Get stats info interface for a client netchannel |
| 21 | `edict_t *CreateEdict( int iForceEdictIndex = -1 )` | Allocate space for string and return index/offset of string in global string list If iForceEdictIndex is not -1, then it will return the edict with that index. If that edict index is already used, it'll return null. |
| 22 | `void RemoveEdict( edict_t *e )` | Remove the specified edict and place back into the free edict list |
| 23 | `void *PvAllocEntPrivateData( long cb )` | Memory allocation for entity class data |
| 24 | `void FreeEntPrivateData( void *pEntity )` |  |
| 25 | `void *SaveAllocMemory( size_t num, size_t size )` | Save/restore uses a special memory allocator (which zeroes newly allocated memory, etc.) |
| 26 | `void SaveFreeMemory( void *pSaveMem )` |  |
| 27 | `void EmitAmbientSound( int entindex, const Vector &pos, const char *samp, float vol, soundlevel_t soundlevel, int fFlags, int pitch, float delay = 0.0f )` | Emit an ambient sound associated with the specified entity |
| 28 | `void FadeClientVolume( const edict_t *pEdict, float fadePercent, float fadeOutSeconds, float holdTime, float fadeInSeconds )` | Fade out the client's volume level toward silence (or fadePercent) |
| 29 | `int SentenceGroupPick( int groupIndex, char *name, int nameBufLen )` | Sentences / sentence groups |
| 30 | `int SentenceGroupPickSequential( int groupIndex, char *name, int nameBufLen, int sentenceIndex, int reset )` |  |
| 31 | `int SentenceIndexFromName( const char *pSentenceName )` |  |
| 32 | `const char *SentenceNameFromIndex( int sentenceIndex )` |  |
| 33 | `int SentenceGroupIndexFromName( const char *pGroupName )` |  |
| 34 | `const char *SentenceGroupNameFromIndex( int groupIndex )` |  |
| 35 | `float SentenceLength( int sentenceIndex )` |  |
| 36 | `void ServerCommand( const char *str )` | Issue a command to the command parser as if it was typed at the server console. |
| 37 | `void ServerExecute( void )` | Execute any commands currently in the command parser immediately (instead of once per frame) |
| 38 | `void ClientCommand( edict_t *pEdict, PRINTF_FORMAT_STRING const char *szFmt, ... )` | Issue the specified command to the specified client (mimics that client typing the command at the console). |
| 39 | `void LightStyle( int style, const char *val )` | Set the lightstyle to the specified value and network the change to any connected clients. Note that val must not change place in memory (use MAKE_STRING) for anything that's not compiled into your mod. |
| 40 | `void StaticDecal( const Vector &originInEntitySpace, int decalIndex, int entityIndex, int modelIndex, bool lowpriority )` | Project a static decal onto the specified entity / model (for level placed decals in the .bsp) |
| 41 | `void Message_DetermineMulticastRecipients( bool usepas, const Vector& origin, CBitVec< ABSOLUTE_PLAYER_LIMIT >& playerbits )` | Given the current PVS(or PAS) and origin, determine which players should hear/receive the message |
| 42 | `bf_write *EntityMessageBegin( int ent_index, ServerClass * ent_class, bool reliable )` | Begin a message from a server side entity to its client side counterpart (func_breakable glass, e.g.) |
| 43 | `bf_write *UserMessageBegin( IRecipientFilter *filter, int msg_type )` | Begin a usermessage from the server to the client .dll |
| 44 | `void MessageEnd( void )` | Finish the Entity or UserMessage and dispatch to network layer |
| 45 | `void ClientPrintf( edict_t *pEdict, const char *szMsg )` | Print szMsg to the client console. |
| 46 | `void Con_NPrintf( int pos, PRINTF_FORMAT_STRING const char *fmt, ... )` | SINGLE PLAYER/LISTEN SERVER ONLY (just matching the client .dll api for this) Prints the formatted string to the notification area of the screen ( down the right hand edge numbered lines starting at position 0 |
| 47 | `void Con_NXPrintf( const struct con_nprint_s *info, PRINTF_FORMAT_STRING const char *fmt, ... )` | SINGLE PLAYER/LISTEN SERVER ONLY(just matching the client .dll api for this) Similar to Con_NPrintf, but allows specifying custom text color and duration information |
| 48 | `void SetView( const edict_t *pClient, const edict_t *pViewent )` | Change a specified player's "view entity" (i.e., use the view entity position/orientation for rendering the client view) |
| 49 | `float Time( void )` | Get a high precision timer for doing profiling work |
| 50 | `void CrosshairAngle( const edict_t *pClient, float pitch, float yaw )` | Set the player's crosshair angle |
| 51 | `void GetGameDir( char *szGetGameDir, int maxlength )` | Get the current game directory (hl2, tf2, hl1, cstrike, etc.) |
| 52 | `int CompareFileTime( const char *filename1, const char *filename2, int *iCompare )` | Used by AI node graph code to determine if .bsp and .ain files are out of date |
| 53 | `bool LockNetworkStringTables( bool lock )` | Locks/unlocks the network string tables (.e.g, when adding bots to server, this needs to happen). Be sure to reset the lock after executing your code!!! |
| 54 | `edict_t *CreateFakeClient( const char *netname )` | Create a bot with the given name. Returns NULL if fake client can't be created |
| 55 | `const char *GetClientConVarValue( int clientIndex, const char *name )` | Get a convar keyvalue for s specified client |
| 56 | `const char *ParseFile( const char *data, char *token, int maxlen )` | Parse a token from a file |
| 57 | `bool CopyFile( const char *source, const char *destination )` | Copies a file |
| 58 | `void ResetPVS( byte *pvs, int pvssize )` | Reset the pvs, pvssize is the size in bytes of the buffer pointed to by pvs. This should be called right before any calls to AddOriginToPVS |
| 59 | `void AddOriginToPVS( const Vector &origin )` | Merge the pvs bits into the current accumulated pvs based on the specified origin ( not that each pvs origin has an 8 world unit fudge factor ) |
| 60 | `void SetAreaPortalState( int portalNumber, int isOpen )` | Mark a specified area portal as open/closed. Use SetAreaPortalStates if you want to set a bunch of them at a time. |
| 61 | `void PlaybackTempEntity( IRecipientFilter& filter, float delay, const void *pSender, const SendTable *pST, int classID )` | Queue a temp entity for transmission |
| 62 | `int CheckHeadnodeVisible( int nodenum, const byte *pvs, int vissize )` | Given a node number and the specified PVS, return with the node is in the PVS |
| 63 | `int CheckAreasConnected( int area1, int area2 )` | Using area bits, cheeck whether area1 flows into area2 and vice versa (depends on area portal state) |
| 64 | `int GetArea( const Vector &origin )` | Given an origin, determine which area index the origin is within |
| 65 | `void GetAreaBits( int area, unsigned char *bits, int buflen )` | Get area portal bit set |
| 66 | `bool GetAreaPortalPlane( Vector const &vViewOrigin, int portalKey, VPlane *pPlane )` | Given a view origin (which tells us the area to start looking in) and a portal key, fill in the plane that leads out of this area (it points into whatever area it leads to). |
| 67 | `bool LoadGameState( char const *pMapName, bool createPlayers )` | Save/restore wrapper - FIXME: At some point we should move this to it's own interface |
| 68 | `void LoadAdjacentEnts( const char *pOldLevel, const char *pLandmarkName )` |  |
| 69 | `void ClearSaveDir()` |  |
| 70 | `const char* GetMapEntitiesString()` | Get the pristine map entity lump string. (e.g., used by CS to reload the map entities when restarting a round.) |
| 71 | `client_textmessage_t *TextMessageGet( const char *pName )` | Text message system -- lookup the text message of the specified name |
| 72 | `void LogPrint( const char *msg )` | Print a message to the server log file |
| 73 | `void BuildEntityClusterList( edict_t *pEdict, PVSInfo_t *pPVSInfo )` | Builds PVS information for an entity |
| 74 | `void SolidMoved( edict_t *pSolidEnt, ICollideable *pSolidCollide, const Vector* pPrevAbsOrigin, bool testSurroundingBoundsOnly )` | A solid entity moved, update spatial partition |
| 75 | `void TriggerMoved( edict_t *pTriggerEnt, bool testSurroundingBoundsOnly )` | A trigger entity moved, update spatial partition |
| 76 | `ISpatialPartition *CreateSpatialPartition( const Vector& worldmin, const Vector& worldmax )` | Create/destroy a custom spatial partition |
| 77 | `void DestroySpatialPartition( ISpatialPartition * )` |  |
| 78 | `void DrawMapToScratchPad( IScratchPad3D *pPad, unsigned long iFlags )` | Draw the brush geometry in the map into the scratch pad. Flags is currently unused. |
| 79 | `const CBitVec<MAX_EDICTS>* GetEntityTransmitBitsForClient( int iClientIndex )` | This returns which entities, to the best of the server's knowledge, the client currently knows about. This is really which entities were in the snapshot that this client last acked. This returns a bit vector with one bit for each entity. USE WITH CARE. Whatever tick the client is really currently on is subject to timing and ordering differences, so you should account for about a quarter-second discrepancy in here. Also, this will return NULL if the client doesn't exist or if this client hasn't acked any frames yet. iClientIndex is the CLIENT index, so if you use pPlayer->entindex(), subtract 1. |
| 80 | `bool IsPaused()` | Is the game paused? |
| 81 | `void ForceExactFile( const char *s )` | Marks the filename for consistency checking. This should be called after precaching the file. |
| 82 | `void ForceModelBounds( const char *s, const Vector &mins, const Vector &maxs )` |  |
| 83 | `void ClearSaveDirAfterClientLoad()` |  |
| 84 | `void SetFakeClientConVarValue( edict_t *pEntity, const char *cvar, const char *value )` | Sets a USERINFO client ConVar for a fakeclient |
| 85 | `void ForceSimpleMaterial( const char *s )` | Marks the material (vmt file) for consistency checking. If the client and server have different contents for the file, the client's vmt can only use the VertexLitGeneric shader, and can only contain $baseTexture and $bumpmap vars. |
| 86 | `int IsInCommentaryMode( void )` | Is the engine in Commentary mode? |
| 87 | `void SetAreaPortalStates( const int *portalNumbers, const int *isOpen, int nPortals )` | Mark some area portals as open/closed. It's more efficient to use this than a bunch of individual SetAreaPortalState calls. |
| 88 | `void NotifyEdictFlagsChange( int iEdict )` | Called when relevant edict state flags change. |
| 89 | `const CCheckTransmitInfo* GetPrevCheckTransmitInfo( edict_t *pPlayerEdict )` | Only valid during CheckTransmit. Also, only the PVS, networked areas, and m_pTransmitInfo are valid in the returned strucutre. |
| 90 | `CSharedEdictChangeInfo* GetSharedEdictChangeInfo()` |  |
| 91 | `void AllowImmediateEdictReuse( )` | Tells the engine we can immdiately re-use all edict indices even though we may not have waited enough time |
| 92 | `bool IsInternalBuild( void )` | Returns true if the engine is an internal build. i.e. is using the internal bugreporter. |
| 93 | `IChangeInfoAccessor *GetChangeAccessor( const edict_t *pEdict )` |  |
| 94 | `char const *GetMostRecentlyLoadedFileName()` | Name of most recently load .sav file |
| 95 | `char const *GetSaveFileName()` |  |
| 96 | `void MultiplayerEndGame()` | Matchmaking |
| 97 | `void ChangeTeam( const char *pTeamName )` |  |
| 98 | `void CleanUpEntityClusterList( PVSInfo_t *pPVSInfo )` | Cleans up the cluster list |
| 99 | `void SetAchievementMgr( IAchievementMgr *pAchievementMgr )` |  |
| 100 | `IAchievementMgr *GetAchievementMgr()` |  |
| 101 | `int GetAppID()` |  |
| 102 | `bool IsLowViolence()` |  |
| 103 | `QueryCvarCookie_t StartQueryCvarValue( edict_t *pPlayerEntity, const char *pName )` | Call this to find out the value of a cvar on the client. It is an asynchronous query, and it will call IServerGameDLL::OnQueryCvarValueFinished when the value comes in from the client. Store the return value if you want to match this specific query to the OnQueryCvarValueFinished call. Returns InvalidQueryCvarCookie if the entity is invalid. |
| 104 | `void InsertServerCommand( const char *str )` |  |
| 105 | `bool GetPlayerInfo( int ent_num, player_info_t *pinfo )` | Fill in the player info structure for the specified player index (name, model, etc.) |
| 106 | `bool IsClientFullyAuthenticated( edict_t *pEdict )` | Returns true if this client has been fully authenticated by Steam |
| 107 | `void SetDedicatedServerBenchmarkMode( bool bBenchmarkMode )` | This makes the host run 1 tick per frame instead of checking the system timer to see how many ticks to run in a certain frame. i.e. it does the same thing timedemo does. |
| 108 | `void SetGamestatsData( CGamestatsData *pGamestatsData )` | Methods to set/get a gamestats data container so client & server running in same process can send combined data |
| 109 | `CGamestatsData *GetGamestatsData()` |  |
| 110 | `const CSteamID *GetClientSteamID( edict_t *pPlayerEdict )` | Returns the SteamID of the specified player. It'll be NULL if the player hasn't authenticated yet. |
| 111 | `const CSteamID *GetGameServerSteamID()` | Returns the SteamID of the game server |
| 112 | `void ClientCommandKeyValues( edict_t *pEdict, KeyValues *pCommand )` | Send a client command keyvalues keyvalues are deleted inside the function |
| 113 | `const CSteamID *GetClientSteamIDByPlayerIndex( int entnum )` | Returns the SteamID of the specified player. It'll be NULL if the player hasn't authenticated yet. |
| 114 | `int GetClusterCount()` | Gets a list of all clusters' bounds. Returns total number of clusters. |
| 115 | `int GetAllClusterBounds( bbox_t *pBBoxList, int maxBBox )` |  |
| 116 | `edict_t *CreateFakeClientEx( const char *netname, bool bReportFakeClient = true )` | Create a bot with the given name. Returns NULL if fake client can't be created |
| 117 | `int GetServerVersion() const` | Server version from the steam.inf, this will be compared to the GC version |
| 118 | `float GetServerTime() const` | Get sv.GetTime() |
| 119 | `IServer *GetIServer()` | Exposed for server plugin authors |
| 120 | `void ManageAddonsForActiveSession( bool bIsAdding, const char *pszAddonName, const char *pszAddonPath )` | **Added for Black Mesa.** |
| 121 | `bool IsPlayerNameLocked( const edict_t *pEdict )` |  |
| 122 | `bool CanPlayerChangeName( const edict_t *pEdict )` |  |
| 123 | `eFindMapResult FindMap( char *pMapName, int nMapNameMax )` |  |
| 124 | `void SetPausedForced( bool bPaused, float flDuration = -1.f )` |  |
| 125 | `IWorkshop *GetWorkshop()` | **Added for Black Mesa.** |

## IVEngineServer021

Interface the engine exposes to the game DLL

- **Version name:** `VEngineServer021`
- **Declared in:** [public/eiface.h](../../public/eiface.h#L91)
- **Provided by:** `CVEngineServer` in [engine/vengineserver_impl.cpp](../../engine/vengineserver_impl.cpp#L1791)
- **Another name for:** `IVEngineServer`

Same functions as [IVEngineServer](#ivengineserver).

## IVEngineServer022

Interface the engine exposes to the game DLL

- **Version name:** `VEngineServer022`
- **Declared in:** [public/eiface.h](../../public/eiface.h#L91)
- **Provided by:** `CVEngineServer` in [engine/vengineserver_impl.cpp](../../engine/vengineserver_impl.cpp#L1792)
- **Another name for:** `IVEngineServer`

Same functions as [IVEngineServer](#ivengineserver).

## IVModelInfo

- **Version name:** `VModelInfoServer004`
- **Declared in:** [public/engine/ivmodelinfo.h](../../public/engine/ivmodelinfo.h#L101)
- **Provided by:** `CModelInfoServer` in [engine/ModelInfo.cpp](../../engine/ModelInfo.cpp#L1012)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IVModelInfo( void )` |  |
| 2 | 1 | `const model_t *GetModel( int modelindex )` | Returns model_t* pointer for a model given a precached or dynamic model index. |
| 3 | 2 | `int GetModelIndex( const char *name ) const` | Returns index of model by name for precached or known dynamic models. Does not adjust reference count for dynamic models. |
| 4 | 3 | `const char *GetModelName( const model_t *model ) const` | Returns name of model |
| 5 | 5 | `vcollide_t *GetVCollide( const model_t *model )` |  |
| 6 | 4 | `vcollide_t *GetVCollide( int modelindex )` |  |
| 7 | 6 | `void GetModelBounds( const model_t *model, Vector& mins, Vector& maxs ) const` |  |
| 8 | 7 | `void GetModelRenderBounds( const model_t *model, Vector& mins, Vector& maxs ) const` |  |
| 9 | 8 | `int GetModelFrameCount( const model_t *model ) const` |  |
| 10 | 9 | `int GetModelType( const model_t *model ) const` |  |
| 11 | 10 | `void *GetModelExtraData( const model_t *model )` |  |
| 12 | 11 | `bool ModelHasMaterialProxy( const model_t *model ) const` |  |
| 13 | 12 | `bool IsTranslucent( model_t const* model ) const` |  |
| 14 | 13 | `bool IsTranslucentTwoPass( const model_t *model ) const` |  |
| 15 | 14 | `void RecomputeTranslucency( const model_t *model, int nSkin, int nBody, void *pClientRenderable, float fInstanceAlphaModulate=1.0f)` |  |
| 16 | 15 | `int GetModelMaterialCount( const model_t* model ) const` |  |
| 17 | 16 | `void GetModelMaterials( const model_t *model, int count, IMaterial** ppMaterial )` |  |
| 18 | 17 | `bool IsModelVertexLit( const model_t *model ) const` |  |
| 19 | 18 | `const char *GetModelKeyValueText( const model_t *model )` |  |
| 20 | 19 | `bool GetModelKeyValue( const model_t *model, CUtlBuffer &buf )` | supports keyvalue blocks in submodels |
| 21 | 20 | `float GetModelRadius( const model_t *model )` |  |
| 22 | 22 | `const studiohdr_t *FindModel( const studiohdr_t *pStudioHdr, void **cache, const char *modelname ) const` |  |
| 23 | 21 | `const studiohdr_t *FindModel( void *cache ) const` |  |
| 24 | 23 | `virtualmodel_t *GetVirtualModel( const studiohdr_t *pStudioHdr ) const` |  |
| 25 | 24 | `byte *GetAnimBlock( const studiohdr_t *pStudioHdr, int iBlock ) const` |  |
| 26 | 25 | `void GetModelMaterialColorAndLighting( const model_t *model, Vector const& origin, QAngle const& angles, trace_t* pTrace, Vector& lighting, Vector& matColor )` | Available on client only!!! |
| 27 | 26 | `void GetIlluminationPoint( const model_t *model, IClientRenderable *pRenderable, Vector const& origin, QAngle const& angles, Vector* pLightingCenter )` |  |
| 28 | 27 | `int GetModelContents( int modelIndex )` |  |
| 29 | 28 | `studiohdr_t *GetStudiomodel( const model_t *mod )` |  |
| 30 | 29 | `int GetModelSpriteWidth( const model_t *model ) const` |  |
| 31 | 30 | `int GetModelSpriteHeight( const model_t *model ) const` |  |
| 32 | 31 | `void SetLevelScreenFadeRange( float flMinSize, float flMaxSize )` | Sets/gets a map-specified fade range (client only) |
| 33 | 32 | `void GetLevelScreenFadeRange( float *pMinArea, float *pMaxArea ) const` |  |
| 34 | 33 | `void SetViewScreenFadeRange( float flMinSize, float flMaxSize )` | Sets/gets a map-specified per-view fade range (client only) |
| 35 | 34 | `unsigned char ComputeLevelScreenFade( const Vector &vecAbsOrigin, float flRadius, float flFadeScale ) const` | Computes fade alpha based on distance fade + screen fade (client only) |
| 36 | 35 | `unsigned char ComputeViewScreenFade( const Vector &vecAbsOrigin, float flRadius, float flFadeScale ) const` |  |
| 37 | 36 | `int GetAutoplayList( const studiohdr_t *pStudioHdr, unsigned short **pAutoplayList ) const` | both client and server |
| 38 | 37 | `CPhysCollide *GetCollideForVirtualTerrain( int index )` |  |
| 39 | 38 | `bool IsUsingFBTexture( const model_t *model, int nSkin, int nBody, void *pClientRenderable ) const` |  |
| 40 | 39 | `const model_t *FindOrLoadModel( const char *name )` | Obsolete methods. These are left in to maintain binary compatibility with clients using the IVModelInfo old version. |
| 41 | 40 | `void InitDynamicModels( )` |  |
| 42 | 41 | `void ShutdownDynamicModels( )` |  |
| 43 | 42 | `void AddDynamicModel( const char *name, int nModelIndex = -1 )` |  |
| 44 | 43 | `void ReferenceModel( int modelindex )` |  |
| 45 | 44 | `void UnreferenceModel( int modelindex )` |  |
| 46 | 45 | `void CleanupDynamicModels( bool bForce = false )` |  |
| 47 | 46 | `MDLHandle_t GetCacheHandle( const model_t *model ) const` |  |
| 48 | 47 | `int GetBrushModelPlaneCount( const model_t *model ) const` | Returns planes of non-nodraw brush model surfaces |
| 49 | 48 | `void GetBrushModelPlane( const model_t *model, int nIndex, cplane_t &plane, Vector *pOrigin ) const` |  |
| 50 | 49 | `int GetSurfacepropsForVirtualTerrain( int index )` |  |
| 51 | 50 | `void OnLevelChange()` | Poked by engine host system |
| 52 | 51 | `int GetModelClientSideIndex( const char *name ) const` |  |
| 53 | 52 | `int RegisterDynamicModel( const char *name, bool bClientSide )` | Returns index of model by name, dynamically registered if not already known. |
| 54 | 53 | `bool IsDynamicModelLoading( int modelIndex )` |  |
| 55 | 54 | `void AddRefDynamicModel( int modelIndex )` |  |
| 56 | 55 | `void ReleaseDynamicModel( int modelIndex )` |  |
| 57 | 56 | `bool RegisterModelLoadCallback( int modelindex, IModelLoadCallback* pCallback, bool bCallImmediatelyIfLoaded = true )` | Registers callback for when dynamic model has finished loading. Automatically adds reference, pair with ReleaseDynamicModel. |
| 58 | 57 | `void UnregisterModelLoadCallback( int modelindex, IModelLoadCallback* pCallback )` |  |
| 59 | 58 | `bool UsesEnvCubemap( const model_t *model ) const` | **Added for Black Mesa.** |
| 60 | 59 | `bool UsesStaticLighting( const model_t *model ) const` | **Added for Black Mesa.** |

## IVModelInfo003

- **Version name:** `VModelInfoServer003`
- **Declared in:** [public/engine/ivmodelinfo.h](../../public/engine/ivmodelinfo.h#L101)
- **Provided by:** `CModelInfoServer` in [engine/ModelInfo.cpp](../../engine/ModelInfo.cpp#L1011)
- **Another name for:** `IVModelInfo`

Same functions as [IVModelInfo](#ivmodelinfo).

## IVModelInfoClient

- **Version name:** `VModelInfoClient006`
- **Declared in:** [public/engine/ivmodelinfo.h](../../public/engine/ivmodelinfo.h#L211)
- **Provided by:** `CModelInfoClient` in [engine/ModelInfo.cpp](../../engine/ModelInfo.cpp#L1325)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IVModelInfo( void )` | From `IVModelInfo`. |
| 2 | 1 | `const model_t *GetModel( int modelindex )` | From `IVModelInfo`. Returns model_t* pointer for a model given a precached or dynamic model index. |
| 3 | 2 | `int GetModelIndex( const char *name ) const` | From `IVModelInfo`. Returns index of model by name for precached or known dynamic models. Does not adjust reference count for dynamic models. |
| 4 | 3 | `const char *GetModelName( const model_t *model ) const` | From `IVModelInfo`. Returns name of model |
| 5 | 5 | `vcollide_t *GetVCollide( const model_t *model )` | From `IVModelInfo`. |
| 6 | 4 | `vcollide_t *GetVCollide( int modelindex )` | From `IVModelInfo`. |
| 7 | 6 | `void GetModelBounds( const model_t *model, Vector& mins, Vector& maxs ) const` | From `IVModelInfo`. |
| 8 | 7 | `void GetModelRenderBounds( const model_t *model, Vector& mins, Vector& maxs ) const` | From `IVModelInfo`. |
| 9 | 8 | `int GetModelFrameCount( const model_t *model ) const` | From `IVModelInfo`. |
| 10 | 9 | `int GetModelType( const model_t *model ) const` | From `IVModelInfo`. |
| 11 | 10 | `void *GetModelExtraData( const model_t *model )` | From `IVModelInfo`. |
| 12 | 11 | `bool ModelHasMaterialProxy( const model_t *model ) const` | From `IVModelInfo`. |
| 13 | 12 | `bool IsTranslucent( model_t const* model ) const` | From `IVModelInfo`. |
| 14 | 13 | `bool IsTranslucentTwoPass( const model_t *model ) const` | From `IVModelInfo`. |
| 15 | 14 | `void RecomputeTranslucency( const model_t *model, int nSkin, int nBody, void *pClientRenderable, float fInstanceAlphaModulate=1.0f)` | From `IVModelInfo`. |
| 16 | 15 | `int GetModelMaterialCount( const model_t* model ) const` | From `IVModelInfo`. |
| 17 | 16 | `void GetModelMaterials( const model_t *model, int count, IMaterial** ppMaterial )` | From `IVModelInfo`. |
| 18 | 17 | `bool IsModelVertexLit( const model_t *model ) const` | From `IVModelInfo`. |
| 19 | 18 | `const char *GetModelKeyValueText( const model_t *model )` | From `IVModelInfo`. |
| 20 | 19 | `bool GetModelKeyValue( const model_t *model, CUtlBuffer &buf )` | From `IVModelInfo`. supports keyvalue blocks in submodels |
| 21 | 20 | `float GetModelRadius( const model_t *model )` | From `IVModelInfo`. |
| 22 | 22 | `const studiohdr_t *FindModel( const studiohdr_t *pStudioHdr, void **cache, const char *modelname ) const` | From `IVModelInfo`. |
| 23 | 21 | `const studiohdr_t *FindModel( void *cache ) const` | From `IVModelInfo`. |
| 24 | 23 | `virtualmodel_t *GetVirtualModel( const studiohdr_t *pStudioHdr ) const` | From `IVModelInfo`. |
| 25 | 24 | `byte *GetAnimBlock( const studiohdr_t *pStudioHdr, int iBlock ) const` | From `IVModelInfo`. |
| 26 | 25 | `void GetModelMaterialColorAndLighting( const model_t *model, Vector const& origin, QAngle const& angles, trace_t* pTrace, Vector& lighting, Vector& matColor )` | From `IVModelInfo`. Available on client only!!! |
| 27 | 26 | `void GetIlluminationPoint( const model_t *model, IClientRenderable *pRenderable, Vector const& origin, QAngle const& angles, Vector* pLightingCenter )` | From `IVModelInfo`. |
| 28 | 27 | `int GetModelContents( int modelIndex )` | From `IVModelInfo`. |
| 29 | 28 | `studiohdr_t *GetStudiomodel( const model_t *mod )` | From `IVModelInfo`. |
| 30 | 29 | `int GetModelSpriteWidth( const model_t *model ) const` | From `IVModelInfo`. |
| 31 | 30 | `int GetModelSpriteHeight( const model_t *model ) const` | From `IVModelInfo`. |
| 32 | 31 | `void SetLevelScreenFadeRange( float flMinSize, float flMaxSize )` | From `IVModelInfo`. Sets/gets a map-specified fade range (client only) |
| 33 | 32 | `void GetLevelScreenFadeRange( float *pMinArea, float *pMaxArea ) const` | From `IVModelInfo`. |
| 34 | 33 | `void SetViewScreenFadeRange( float flMinSize, float flMaxSize )` | From `IVModelInfo`. Sets/gets a map-specified per-view fade range (client only) |
| 35 | 34 | `unsigned char ComputeLevelScreenFade( const Vector &vecAbsOrigin, float flRadius, float flFadeScale ) const` | From `IVModelInfo`. Computes fade alpha based on distance fade + screen fade (client only) |
| 36 | 35 | `unsigned char ComputeViewScreenFade( const Vector &vecAbsOrigin, float flRadius, float flFadeScale ) const` | From `IVModelInfo`. |
| 37 | 36 | `int GetAutoplayList( const studiohdr_t *pStudioHdr, unsigned short **pAutoplayList ) const` | From `IVModelInfo`. both client and server |
| 38 | 37 | `CPhysCollide *GetCollideForVirtualTerrain( int index )` | From `IVModelInfo`. |
| 39 | 38 | `bool IsUsingFBTexture( const model_t *model, int nSkin, int nBody, void *pClientRenderable ) const` | From `IVModelInfo`. |
| 40 | 39 | `const model_t *FindOrLoadModel( const char *name )` | From `IVModelInfo`. Obsolete methods. These are left in to maintain binary compatibility with clients using the IVModelInfo old version. |
| 41 | 40 | `void InitDynamicModels( )` | From `IVModelInfo`. |
| 42 | 41 | `void ShutdownDynamicModels( )` | From `IVModelInfo`. |
| 43 | 42 | `void AddDynamicModel( const char *name, int nModelIndex = -1 )` | From `IVModelInfo`. |
| 44 | 43 | `void ReferenceModel( int modelindex )` | From `IVModelInfo`. |
| 45 | 44 | `void UnreferenceModel( int modelindex )` | From `IVModelInfo`. |
| 46 | 45 | `void CleanupDynamicModels( bool bForce = false )` | From `IVModelInfo`. |
| 47 | 46 | `MDLHandle_t GetCacheHandle( const model_t *model ) const` | From `IVModelInfo`. |
| 48 | 47 | `int GetBrushModelPlaneCount( const model_t *model ) const` | From `IVModelInfo`. Returns planes of non-nodraw brush model surfaces |
| 49 | 48 | `void GetBrushModelPlane( const model_t *model, int nIndex, cplane_t &plane, Vector *pOrigin ) const` | From `IVModelInfo`. |
| 50 | 49 | `int GetSurfacepropsForVirtualTerrain( int index )` | From `IVModelInfo`. |
| 51 | 50 | `void OnLevelChange()` | From `IVModelInfo`. Poked by engine host system |
| 52 | 51 | `int GetModelClientSideIndex( const char *name ) const` | From `IVModelInfo`. |
| 53 | 52 | `int RegisterDynamicModel( const char *name, bool bClientSide )` | From `IVModelInfo`. Returns index of model by name, dynamically registered if not already known. |
| 54 | 53 | `bool IsDynamicModelLoading( int modelIndex )` | From `IVModelInfo`. |
| 55 | 54 | `void AddRefDynamicModel( int modelIndex )` | From `IVModelInfo`. |
| 56 | 55 | `void ReleaseDynamicModel( int modelIndex )` | From `IVModelInfo`. |
| 57 | 56 | `bool RegisterModelLoadCallback( int modelindex, IModelLoadCallback* pCallback, bool bCallImmediatelyIfLoaded = true )` | From `IVModelInfo`. Registers callback for when dynamic model has finished loading. Automatically adds reference, pair with ReleaseDynamicModel. |
| 58 | 57 | `void UnregisterModelLoadCallback( int modelindex, IModelLoadCallback* pCallback )` | From `IVModelInfo`. |
| 59 | 58 | `bool UsesEnvCubemap( const model_t *model ) const` | **Added for Black Mesa.** From `IVModelInfo`. |
| 60 | 59 | `bool UsesStaticLighting( const model_t *model ) const` | **Added for Black Mesa.** From `IVModelInfo`. |
| 61 | 60 | `void OnDynamicModelsStringTableChange( int nStringIndex, const char *pString, const void *pData )` |  |

## IVModelRender

UNDONE: Move this to hud export code, subsume previous functions

- **Version name:** `VEngineModel016`
- **Declared in:** [public/engine/ivmodelrender.h](../../public/engine/ivmodelrender.h#L99)
- **Provided by:** `CModelRender` in [engine/l_studio.cpp](../../engine/l_studio.cpp#L1052)

| # | Function | Notes |
|--:|---|---|
| 0 | `int DrawModel( int flags, IClientRenderable *pRenderable, ModelInstanceHandle_t instance, int entity_index, const model_t *model, Vector const& origin, QAngle const& angles, int skin, int body, int hitboxset, const matrix3x4_t *modelToWorld = NULL, const matrix3x4_t *pLightingOffset = NULL )` |  |
| 1 | `void ForcedMaterialOverride( IMaterial *newMaterial, OverrideType_t nOverrideType = OVERRIDE_NORMAL )` | This causes a material to be used when rendering the model instead of the materials the model was compiled with |
| 2 | `void SetViewTarget( const CStudioHdr *pStudioHdr, int nBodyIndex, const Vector& target )` |  |
| 3 | `ModelInstanceHandle_t CreateInstance( IClientRenderable *pRenderable, LightCacheHandle_t *pCache = NULL )` | Creates, destroys instance data to be associated with the model |
| 4 | `void DestroyInstance( ModelInstanceHandle_t handle )` |  |
| 5 | `void SetStaticLighting( ModelInstanceHandle_t handle, LightCacheHandle_t* pHandle )` | Associates a particular lighting condition with a model instance handle. FIXME: This feature currently only works for static props. To make it work for entities, etc., we must clean up the lightcache handles as the model instances are removed. At the moment, since only the static prop manager uses this, it cleans up all LightCacheHandles at level shutdown. |
| 6 | `LightCacheHandle_t GetStaticLighting( ModelInstanceHandle_t handle )` |  |
| 7 | `bool ChangeInstance( ModelInstanceHandle_t handle, IClientRenderable *pRenderable )` | moves an existing InstanceHandle to a nex Renderable to keep decals etc. Models must be the same |
| 8 | `void AddDecal( ModelInstanceHandle_t handle, Ray_t const& ray, Vector const& decalUp, int decalIndex, int body, bool noPokeThru = false, int maxLODToDecal = ADDDECAL_TO_ALL_LODS )` | Creates a decal on a model instance by doing a planar projection along the ray. The material is the decal material, the radius is the radius of the decal to create. |
| 9 | `void RemoveAllDecals( ModelInstanceHandle_t handle )` | Removes all the decals on a model instance |
| 10 | `void RemoveAllDecalsFromAllModels()` | Remove all decals from all models |
| 11 | `matrix3x4_t* DrawModelShadowSetup( IClientRenderable *pRenderable, int body, int skin, DrawModelInfo_t *pInfo, matrix3x4_t *pCustomBoneToWorld = NULL )` | Shadow rendering, DrawModelShadowSetup returns the address of the bone-to-world array, NULL in case of error |
| 12 | `void DrawModelShadow( IClientRenderable *pRenderable, const DrawModelInfo_t &info, matrix3x4_t *pCustomBoneToWorld = NULL )` |  |
| 13 | `bool RecomputeStaticLighting( ModelInstanceHandle_t handle )` | This gets called when overbright, etc gets changed to recompute static prop lighting. |
| 14 | `void ReleaseAllStaticPropColorData( void )` |  |
| 15 | `void RestoreAllStaticPropColorData( void )` |  |
| 16 | `int DrawModelEx( ModelRenderInfo_t &pInfo )` | Extended version of drawmodel |
| 17 | `int DrawModelExStaticProp( ModelRenderInfo_t &pInfo )` |  |
| 18 | `bool DrawModelSetup( ModelRenderInfo_t &pInfo, DrawModelState_t *pState, matrix3x4_t *pCustomBoneToWorld, matrix3x4_t** ppBoneToWorldOut )` |  |
| 19 | `void DrawModelExecute( const DrawModelState_t &state, const ModelRenderInfo_t &pInfo, matrix3x4_t *pCustomBoneToWorld = NULL )` |  |
| 20 | `void SetupLighting( const Vector &vecCenter )` | Sets up lighting context for a point in space |
| 21 | `int DrawStaticPropArrayFast( StaticPropRenderInfo_t *pProps, int count, bool bShadowDepth )` | doesn't support any debug visualization modes or other model options, but draws static props in the fastest way possible |
| 22 | `void SuppressEngineLighting( bool bSuppress )` | Allow client to override lighting state |
| 23 | `void SetupColorMeshes( int nTotalVerts )` |  |
| 24 | `void AddColoredDecal( ModelInstanceHandle_t handle, Ray_t const& ray, Vector const& decalUp, int decalIndex, int body, Color cColor, bool noPokeThru = false, int maxLODToDecal = ADDDECAL_TO_ALL_LODS )` |  |
| 25 | `void GetMaterialOverride( IMaterial** ppOutForcedMaterial, OverrideType_t* pOutOverrideType )` |  |

## IVoiceServer

- **Version name:** `VoiceServer002`
- **Declared in:** [public/ivoiceserver.h](../../public/ivoiceserver.h#L20)
- **Provided by:** `CVoiceServer` in [engine/voiceserver_impl.cpp](../../engine/voiceserver_impl.cpp#L64)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IVoiceServer()` |  |
| 2 | 1 | `bool GetClientListening(int iReceiver, int iSender)` | Use these to setup who can hear whose voice. Pass in client indices (which are their ent indices - 1). |
| 3 | 2 | `bool SetClientListening(int iReceiver, int iSender, bool bListen)` |  |
| 4 | 3 | `bool SetClientProximity(int iReceiver, int iSender, bool bUseProximity)` |  |

## IVPhysicsDebugOverlay

- **Version name:** `VPhysicsDebugOverlay001`
- **Declared in:** [public/vphysics_interface.h](../../public/vphysics_interface.h#L119)
- **Provided by:** `CIVDebugOverlay` in [engine/debugoverlay.cpp](../../engine/debugoverlay.cpp#L1312)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `void AddEntityTextOverlay(int ent_index, int line_offset, float duration, int r, int g, int b, int a, PRINTF_FORMAT_STRING const char *format, ...)` |  |
| 1 | 1 | `void AddBoxOverlay(const Vector& origin, const Vector& mins, const Vector& max, QAngle const& orientation, int r, int g, int b, int a, float duration)` |  |
| 2 | 2 | `void AddTriangleOverlay(const Vector& p1, const Vector& p2, const Vector& p3, int r, int g, int b, int a, bool noDepthTest, float duration)` |  |
| 3 | 3 | `void AddLineOverlay(const Vector& origin, const Vector& dest, int r, int g, int b,bool noDepthTest, float duration)` |  |
| 4 | 5 | `void AddTextOverlay(const Vector& origin, float duration, PRINTF_FORMAT_STRING const char *format, ...)` |  |
| 5 | 4 | `void AddTextOverlay(const Vector& origin, int line_offset, float duration, PRINTF_FORMAT_STRING const char *format, ...)` |  |
| 6 | 6 | `void AddScreenTextOverlay(float flXPos, float flYPos,float flDuration, int r, int g, int b, int a, const char *text)` |  |
| 7 | 7 | `void AddSweptBoxOverlay(const Vector& start, const Vector& end, const Vector& mins, const Vector& max, const QAngle & angles, int r, int g, int b, int a, float flDuration)` |  |
| 8 | 8 | `void AddTextOverlayRGB(const Vector& origin, int line_offset, float duration, float r, float g, float b, float alpha, PRINTF_FORMAT_STRING const char *format, ...)` |  |

## IVProfExport

- **Version name:** `VProfExport001`
- **Declared in:** [common/ivprofexport.h](../../common/ivprofexport.h#L20)
- **Provided by:** `CVProfExport` in [engine/vprof_engine.cpp](../../engine/vprof_engine.cpp#L997)

| # | Function | Notes |
|--:|---|---|
| 0 | `void AddListener()` |  |
| 1 | `void RemoveListener()` |  |
| 2 | `void PauseProfile()` | Pause/resume profiling so it doesn't capture data we don't want. |
| 3 | `void ResumeProfile()` |  |
| 4 | `void SetBudgetFlagsFilter( int filter )` | Set a combination of BUDGETFLAG_ defines to define what data you're get back. Note: this defines which budget groups to REJECT (ones that have flags that are in filter won't be returned). |
| 5 | `int GetNumBudgetGroups()` | Use budgetFlags to filter out which budget groups you're interested in. |
| 6 | `void GetBudgetGroupInfos( CExportedBudgetGroupInfo *pInfos )` | pInfos must have space to hold the return value from GetNumBudgetGroups(). |
| 7 | `void GetBudgetGroupTimes( float times[MAX_BUDGETGROUP_TIMES] )` |  |

## IVRenderView

- **Version name:** `VEngineRenderView014`
- **Declared in:** [public/ivrenderview.h](../../public/ivrenderview.h#L194)
- **Provided by:** `CVRenderView` in [engine/view.cpp](../../engine/view.cpp#L627)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `void DrawBrushModel( IClientEntity *baseentity, model_t *model, const Vector& origin, const QAngle& angles, bool bUnused )` |  |
| 1 | 1 | `void DrawIdentityBrushModel( IWorldRenderList *pList, model_t *model )` | Draw brush model that has no origin/angles change ( uses identity transform ) FIXME, Material proxy IClientEntity *baseentity is unused right now, use DrawBrushModel for brushes with proxies for now. |
| 2 | 2 | `void TouchLight( struct dlight_t *light )` | Mark this dynamic light as having changed this frame ( so light maps affected will be recomputed ) |
| 3 | 3 | `void Draw3DDebugOverlays( void )` | Draw 3D Overlays |
| 4 | 4 | `void SetBlend( float blend )` | Sets global blending fraction |
| 5 | 5 | `float GetBlend( void )` |  |
| 6 | 6 | `void SetColorModulation( float const* blend )` | Sets global color modulation |
| 7 | 7 | `void GetColorModulation( float* blend )` |  |
| 8 | 8 | `void SceneBegin( void )` | Wrap entire scene drawing |
| 9 | 9 | `void SceneEnd( void )` |  |
| 10 | 10 | `void GetVisibleFogVolume( const Vector& eyePoint, VisibleFogVolumeInfo_t *pInfo )` | Gets the fog volume for a particular point |
| 11 | 11 | `IWorldRenderList * CreateWorldList()` | Wraps world drawing If iForceViewLeaf is not -1, then it uses the specified leaf as your starting area for setting up area portal culling. This is used by water since your reflected view origin is often in solid space, but we still want to treat it as though the first portal we're looking out of is a water portal, so our view effectively originates under the water. |
| 12 | 12 | `void BuildWorldLists( IWorldRenderList *pList, WorldListInfo_t* pInfo, int iForceFViewLeaf, const VisOverrideData_t* pVisData = NULL, int nDepthMode = 0, float *pReflectionWaterHeight = NULL )` | **Changed for Black Mesa.** |
| 13 | 13 | `void DrawWorldLists( IMatRenderContext *pRenderContext, IWorldRenderList *pList, unsigned long flags, float waterZAdjust )` | **Changed for Black Mesa.** |
| 14 | 14 | `void DrawTopView( bool enable )` | Optimization for top view |
| 15 | 15 | `void TopViewNoBackfaceCulling( bool bDisable )` | **Added for Black Mesa.** |
| 16 | 16 | `void TopViewNoVisCheck( bool bDisable )` | **Added for Black Mesa.** |
| 17 | 17 | `void TopViewBounds( Vector2D const& mins, Vector2D const& maxs )` |  |
| 18 | 18 | `void SetTopViewVolumeCuller( const CVolumeCuller *pVolumeCuller )` | **Added for Black Mesa.** |
| 19 | 19 | `void DrawLights( void )` | Draw lights |
| 20 | 20 | `void DrawMaskEntities( void )` | FIXME: This function is a stub, doesn't do anything in the engine right now |
| 21 | 21 | `void DrawTranslucentSurfaces( IMatRenderContext *pRenderContext, IWorldRenderList *pList, int sortIndex, unsigned long flags, bool bShadowDepth )` | **Changed for Black Mesa.** Draw surfaces with alpha |
| 22 | 22 | `void DrawLineFile( void )` | Draw Particles ( just draws the linefine for debugging map leaks ) |
| 23 | 23 | `void DrawLightmaps( IWorldRenderList *pList, int pageId )` | Draw lightmaps |
| 24 | 24 | `void ViewSetupVis( bool novis, int numorigins, const Vector origin[] )` | Wraps view render sequence, sets up a view |
| 25 | 25 | `bool AreAnyLeavesVisible( int *leafList, int nLeaves )` | Return true if any of these leaves are visible in the current PVS. |
| 26 | 26 | `void VguiPaint( void )` |  |
| 27 | 27 | `void ViewDrawFade( byte *color, IMaterial *pMaterial )` | Sets up view fade parameters |
| 28 | 28 | `void OLD_SetProjectionMatrix( float fov, float zNear, float zFar )` | Sets up the projection matrix for the specified field of view |
| 29 | 29 | `colorVec GetLightAtPoint( Vector& pos )` | Determine lighting at specified position |
| 30 | 30 | `int GetViewEntity( void )` | Whose eyes are we looking through? |
| 31 | 31 | `float GetFieldOfView( void )` | Get engine field of view setting |
| 32 | 32 | `unsigned char **GetAreaBits( void )` | 1 == ducking, 0 == not |
| 33 | 33 | `void SetFogVolumeState( int nVisibleFogVolume, bool bUseHeightFog )` | Set up fog for a particular leaf |
| 34 | 34 | `void InstallBrushSurfaceRenderer( IBrushRenderer* pBrushRenderer )` | Installs a brush surface draw override method, null means use normal renderer |
| 35 | 35 | `void DrawBrushModelShadow( IClientRenderable *pRenderable )` | Draw brush model shadow |
| 36 | 36 | `bool LeafContainsTranslucentSurfaces( IWorldRenderList *pList, int sortIndex, unsigned long flags )` | Does the leaf contain translucent surfaces? |
| 37 | 37 | `bool DoesBoxIntersectWaterVolume( const Vector &mins, const Vector &maxs, int leafWaterDataID )` |  |
| 38 | 38 | `void SetAreaState( unsigned char chAreaBits[MAX_AREA_STATE_BYTES], unsigned char chAreaPortalBits[MAX_AREA_PORTAL_STATE_BYTES] )` |  |
| 39 | 39 | `void VGui_Paint( int mode )` | See i |
| 40 | 41 | `void Push3DView( IMatRenderContext *pRenderContext, const CViewSetup &view, int nFlags, ITexture* pRenderTarget, Frustum frustumPlanes )` | **Changed for Black Mesa.** Push, pop views (see PushViewFlags_t above for flags) |
| 41 | 42 | `void Push2DView( IMatRenderContext *pRenderContext, const CViewSetup &view, int nFlags, ITexture* pRenderTarget, Frustum frustumPlanes )` | **Changed for Black Mesa.** |
| 42 | 43 | `void PopView( IMatRenderContext *pRenderContext, Frustum frustumPlanes )` | **Changed for Black Mesa.** |
| 43 | 44 | `void SetMainView( const Vector &vecOrigin, const QAngle &angles )` | Sets the main view |
| 44 | 45 | `void ViewSetupVisEx( bool novis, int numorigins, const Vector origin[], unsigned int &returnFlags )` | Wraps view render sequence, sets up a view |
| 45 | 46 | `void OverrideViewFrustum( Frustum custom )` | replaces the current view frustum with a rhyming replacement of your choice |
| 46 | 47 | `void DrawBrushModelShadowDepth( IClientEntity *baseentity, model_t *model, const Vector& origin, const QAngle& angles, ERenderDepthMode DepthMode )` |  |
| 47 | 48 | `void UpdateBrushModelLightmap( model_t *model, IClientRenderable *pRenderable )` |  |
| 48 | 49 | `void BeginUpdateLightmaps( void )` |  |
| 49 | 50 | `void EndUpdateLightmaps( void )` |  |
| 50 | 51 | `void OLD_SetOffCenterProjectionMatrix( float fov, float zNear, float zFar, float flAspectRatio, float flBottom, float flTop, float flLeft, float flRight )` |  |
| 51 | 52 | `void OLD_SetProjectionMatrixOrtho( float left, float top, float right, float bottom, float zNear, float zFar )` |  |
| 52 | 40 | `void Push3DView( IMatRenderContext *pRenderContext, const CViewSetup &view, int nFlags, ITexture* pRenderTarget, Frustum frustumPlanes, ITexture* pDepthTexture )` | **Changed for Black Mesa.** |
| 53 | 53 | `void GetMatricesForView( const CViewSetup &view, VMatrix *pWorldToView, VMatrix *pViewToProjection, VMatrix *pWorldToProjection, VMatrix *pWorldToPixels )` |  |
| 54 | 54 | `void DrawBrushModelEx( IClientEntity *baseentity, model_t *model, const Vector& origin, const QAngle& angles, DrawBrushModelMode_t mode )` |  |

## IXboxSystem

Xbox system interface

- **Version name:** `XboxSystemInterface001`
- **Declared in:** [public/ixboxsystem.h](../../public/ixboxsystem.h#L32)
- **Provided by:** `CXboxSystem` in [engine/xboxsystem.cpp](../../engine/xboxsystem.cpp#L85)

| # | Function | Notes |
|--:|---|---|
| 0 | `AsyncHandle_t CreateAsyncHandle( void )` |  |
| 1 | `void ReleaseAsyncHandle( AsyncHandle_t handle )` |  |
| 2 | `int GetOverlappedResult( AsyncHandle_t handle, uint *pResultCode, bool bWait )` |  |
| 3 | `void CancelOverlappedOperation( AsyncHandle_t handle )` |  |
| 4 | `void GetModSaveContainerNames( const char *pchModName, const wchar_t **ppchDisplayName, const char **ppchName )` | Save/Load |
| 5 | `uint GetContainerRemainingSpace( void )` |  |
| 6 | `bool DeviceCapacityAdequate( DWORD nStorageID, const char *pModName )` |  |
| 7 | `DWORD DiscoverUserData( DWORD nUserID, const char *pModName )` |  |
| 8 | `bool ShowDeviceSelector( bool bForce, uint *pStorageID, AsyncHandle_t *pHandle )` | XUI |
| 9 | `void ShowSigninUI( uint nPanes, uint nFlags )` |  |
| 10 | `int UserSetContext( uint nUserIdx, uint nContextID, uint nContextValue, bool bAsync = true, AsyncHandle_t *pHandle = NULL )` | Rich Presence and Matchmaking |
| 11 | `int UserSetProperty( uint nUserIndex, uint nPropertyId, uint nBytes, const void *pvValue, bool bAsync = true, AsyncHandle_t *pHandle = NULL )` |  |
| 12 | `int CreateSession( uint nFlags, uint nUserIdx, uint nMaxPublicSlots, uint nMaxPrivateSlots, uint64 *pNonce, void *pSessionInfo, XboxHandle_t *pSessionHandle, bool bAsync, AsyncHandle_t *pAsyncHandle = NULL )` | Matchmaking |
| 13 | `uint DeleteSession( XboxHandle_t hSession, bool bAsync, AsyncHandle_t *pAsyncHandle = NULL )` |  |
| 14 | `uint SessionSearch( uint nProcedureIndex, uint nUserIndex, uint nNumResults, uint nNumUsers, uint nNumProperties, uint nNumContexts, XUSER_PROPERTY *pSearchProperties, XUSER_CONTEXT *pSearchContexts, uint *pcbResultsBuffer, XSESSION_SEARCHRESULT_HEADER *pSearchResults, bool bAsync, AsyncHandle_t *pAsyncHandle = NULL )` |  |
| 15 | `uint SessionStart( XboxHandle_t hSession, uint nFlags, bool bAsync, AsyncHandle_t *pAsyncHandle = NULL )` |  |
| 16 | `uint SessionEnd( XboxHandle_t hSession, bool bAsync, AsyncHandle_t *pAsyncHandle = NULL )` |  |
| 17 | `int SessionJoinLocal( XboxHandle_t hSession, uint nUserCount, const uint *pUserIndexes, const bool *pPrivateSlots, bool bAsync, AsyncHandle_t *pAsyncHandle = NULL )` |  |
| 18 | `int SessionJoinRemote( XboxHandle_t hSession, uint nUserCount, const XUID *pXuids, const bool *pPrivateSlots, bool bAsync, AsyncHandle_t *pAsyncHandle = NULL )` |  |
| 19 | `int SessionLeaveLocal( XboxHandle_t hSession, uint nUserCount, const uint *pUserIndexes, bool bAsync, AsyncHandle_t *pAsyncHandle = NULL )` |  |
| 20 | `int SessionLeaveRemote( XboxHandle_t hSession, uint nUserCount, const XUID *pXuids, bool bAsync, AsyncHandle_t *pAsyncHandle = NULL )` |  |
| 21 | `int SessionMigrate( XboxHandle_t hSession, uint nUserIndex, void *pSessionInfo, bool bAsync, AsyncHandle_t *pAsyncHandle = NULL )` |  |
| 22 | `int SessionArbitrationRegister( XboxHandle_t hSession, uint nFlags, uint64 nonce, uint *pBytes, void *pBuffer, bool bAsync, AsyncHandle_t *pAsyncHandle = NULL )` |  |
| 23 | `int WriteStats( XboxHandle_t hSession, XUID xuid, uint nViews, void* pViews, bool bAsync, AsyncHandle_t *pAsyncHandle = NULL )` | Stats |
| 24 | `int EnumerateAchievements( uint nUserIdx, uint64 xuid, uint nStartingIdx, uint nCount, void *pBuffer, uint nBufferBytes, bool bAsync = true, AsyncHandle_t *pAsyncHandle = NULL )` | Achievements |
| 25 | `void AwardAchievement( uint nUserIdx, uint nAchievementId )` |  |
| 26 | `void FinishContainerWrites( void )` |  |
| 27 | `uint GetContainerOpenResult( void )` |  |
| 28 | `uint OpenContainers( void )` |  |
| 29 | `void CloseContainers( void )` |  |
