# client

Interfaces provided by `client.dll` on Windows and `client.so` on Linux. [Back to the index](README.md).

## IBaseClientDLL

Interface exposed from the client .dll back to the engine

- **Version name:** `VClient018`
- **Declared in:** [public/cdll_int.h](../../public/cdll_int.h#L629)
- **Provided by:** `CHLClient` in [game/client/cdll_client_int.cpp](../../game/client/cdll_client_int.cpp#L765)
- **Version name in the SP SDK:** `VClient017`, which Black Mesa does not have

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `int Connect( CreateInterfaceFn appSystemFactory, CGlobalVarsBase *pGlobals )` | **Added for Black Mesa.** |
| 1 | 1 | `void Disconnect()` | **Added for Black Mesa.** |
| 2 | 2 | `int Init( CreateInterfaceFn appSystemFactory, CGlobalVarsBase *pGlobals )` | **Changed for Black Mesa.** run other init code here |
| 3 | 3 | `void PostInit()` |  |
| 4 | 4 | `void Shutdown( void )` | Called once when the client DLL is being unloaded |
| 5 | 5 | `bool ReplayInit( CreateInterfaceFn replayFactory )` | Called once the client is initialized to setup client-side replay interface pointers |
| 6 | 6 | `bool ReplayPostInit()` |  |
| 7 | 7 | `void LevelInitPreEntity( char const* pMapName )` | Called at the start of each level change |
| 8 | 8 | `void LevelInitPostEntity( )` | Called at the start of a new level, after the entities have been received and created |
| 9 | 9 | `void LevelShutdown( void )` | Called at the end of a level |
| 10 | 10 | `ClientClass *GetAllClasses( void )` | Request a pointer to the list of client datatable classes |
| 11 | 11 | `int HudVidInit( void )` | Called once per level to re-initialize any hud element drawing stuff |
| 12 | 12 | `void HudProcessInput( bool bActive )` | Called by the engine when gathering user input |
| 13 | 13 | `void HudUpdate( bool bActive )` | Called oncer per frame to allow the hud elements to think |
| 14 | 14 | `void HudReset( void )` | Reset the hud elements to their initial states |
| 15 | 15 | `void HudText( const char * message )` | Display a hud text message |
| 16 | 16 | `void IN_ActivateMouse( void )` | Mouse Input Interfaces Activate the mouse (hides the cursor and locks it to the center of the screen) |
| 17 | 17 | `void IN_DeactivateMouse( void )` | Deactivates the mouse (shows the cursor and unlocks it) |
| 18 | 18 | `void IN_Accumulate (void)` | This is only called during extra sound updates and just accumulates mouse x, y offets and recenters the mouse. This call is used to try to prevent the mouse from appearing out of the side of a windowed version of the engine if rendering or other processing is taking too long |
| 19 | 19 | `void IN_ClearStates (void)` | Reset all key and mouse states to their initial, unpressed state |
| 20 | 20 | `bool IN_IsKeyDown( const char *name, bool& isdown )` | If key is found by name, returns whether it's being held down in isdown, otherwise function returns false |
| 21 | 21 | `void IN_OnMouseWheeled( int nDelta )` | Notify the client that the mouse was wheeled while in game - called prior to executing any bound commands. |
| 22 | 22 | `int IN_KeyEvent( int eventcode, ButtonCode_t keynum, const char *pszCurrentBinding )` | Raw keyboard signal, if the client .dll returns 1, the engine processes the key as usual, otherwise, if the client .dll returns 0, the key is swallowed. |
| 23 | 23 | `void CreateMove ( int sequence_number, float input_sample_frametime, bool active )` | True if the player is active (not paused) |
| 24 | 24 | `void ExtraMouseSample( float frametime, bool active )` | If the game is running faster than the tick_interval framerate, then we do extra mouse sampling to avoid jittery input This code path is much like the normal move creation code, except no move is created |
| 25 | 25 | `bool WriteUsercmdDeltaToBuffer( bf_write *buf, int from, int to, bool isnewcommand )` | Encode the delta (changes) between the CUserCmd in slot from vs the one in slot to. The game code will have matching logic to read the delta. |
| 26 | 26 | `void EncodeUserCmdToBuffer( bf_write& buf, int slot )` | Demos need to be able to encode/decode CUserCmds to memory buffers, so these functions wrap that |
| 27 | 27 | `void DecodeUserCmdFromBuffer( bf_read& buf, int slot )` |  |
| 28 | 28 | `void View_Render( vrect_t *rect )` | Set up and render one or more views (e.g., rear view window, etc.). This called into RenderView below |
| 29 | 29 | `void RenderView( const CViewSetup &view, int nClearFlags, int whatToDraw )` | Allow engine to expressly render a view (e.g., during timerefresh) See IVRenderView.h, PushViewFlags_t for nFlags values |
| 30 | 30 | `void View_Fade( ScreenFade_t *pSF )` | Apply screen fade directly from engine |
| 31 | 31 | `void SetCrosshairAngle( const QAngle& angle )` | The engine has parsed a crosshair angle message, this function is called to dispatch the new crosshair angle |
| 32 | 32 | `void InitSprite( CEngineSprite *pSprite, const char *loadname )` | Sprite (.spr) model handling code Load a .spr file by name |
| 33 | 33 | `void ShutdownSprite( CEngineSprite *pSprite )` | Shutdown a .spr file |
| 34 | 34 | `int GetSpriteSize( void ) const` | Returns sizeof( CEngineSprite ) so the engine can allocate appropriate memory |
| 35 | 35 | `void VoiceStatus( int entindex, qboolean bTalking )` | Called when a player starts or stops talking. entindex is -1 to represent the local client talking (before the data comes back from the server). entindex is -2 to represent the local client's voice being acked by the server. entindex is GetPlayer() when the server acknowledges that the local client is talking. |
| 36 | 36 | `void InstallStringTableCallback( char const *tableName )` | Networked string table definitions have arrived, allow client .dll to hook string changes with a callback function ( see INetworkStringTableClient.h ) |
| 37 | 37 | `void FrameStageNotify( ClientFrameStage_t curStage )` | Notification that we're moving into another stage during the frame. |
| 38 | 38 | `bool DispatchUserMessage( int msg_type, bf_read &msg_data )` | The engine has received the specified user message, this code is used to dispatch the message handler |
| 39 | 39 | `CSaveRestoreData *SaveInit( int size )` | Save/restore system hooks |
| 40 | 40 | `void SaveWriteFields( CSaveRestoreData *, const char *, void *, datamap_t *, typedescription_t *, int )` |  |
| 41 | 41 | `void SaveReadFields( CSaveRestoreData *, const char *, void *, datamap_t *, typedescription_t *, int )` |  |
| 42 | 42 | `void PreSave( CSaveRestoreData * )` |  |
| 43 | 43 | `void Save( CSaveRestoreData * )` |  |
| 44 | 44 | `void WriteSaveHeaders( CSaveRestoreData * )` |  |
| 45 | 45 | `void ReadRestoreHeaders( CSaveRestoreData * )` |  |
| 46 | 46 | `void Restore( CSaveRestoreData *, bool )` |  |
| 47 | 47 | `void DispatchOnRestore()` |  |
| 48 | 48 | `CStandardRecvProxies* GetStandardRecvProxies()` | Hand over the StandardRecvProxies in the client DLL's module. |
| 49 | 49 | `void WriteSaveGameScreenshot( const char *pFilename )` | save game screenshot writing |
| 50 | 50 | `void EmitSentenceCloseCaption( char const *tokenstream )` | Given a list of "S(wavname) S(wavname2)" tokens, look up the localized text and emit the appropriate close caption if running with closecaption = 1 |
| 51 | 51 | `void EmitCloseCaption( char const *captionname, float duration )` | Emits a regular close caption by token name |
| 52 | 52 | `bool CanRecordDemo( char *errorMsg, int length ) const` | Returns true if the client can start recording a demo now. If the client returns false, an error message of up to length bytes should be returned in errorMsg. |
| 53 | 53 | `void OnDemoRecordStart( char const* pDemoBaseName )` | Give the Client a chance to do setup/cleanup. |
| 54 | 54 | `void OnDemoRecordStop()` |  |
| 55 | 55 | `void OnDemoPlaybackStart( char const* pDemoBaseName )` |  |
| 56 | 56 | `void OnDemoPlaybackStop()` |  |
| 57 | 57 | `bool ShouldDrawDropdownConsole()` | Draw the console overlay? |
| 58 | 58 | `int GetScreenWidth()` | Get client screen dimensions |
| 59 | 59 | `int GetScreenHeight()` |  |
| 60 | 60 | `void WriteSaveGameScreenshotOfSize( const char *pFilename, int width, int height, bool bCreatePowerOf2Padded = false, bool bWriteVTF = false )` | save game screenshot writing |
| 61 | 61 | `bool GetPlayerView( CViewSetup &playerView )` | Gets the current view |
| 62 | 62 | `void SetupGameProperties( CUtlVector< XUSER_CONTEXT > &contexts, CUtlVector< XUSER_PROPERTY > &properties )` | Matchmaking |
| 63 | 63 | `uint GetPresenceID( const char *pIDName )` |  |
| 64 | 64 | `const char *GetPropertyIdString( const uint id )` |  |
| 65 | 65 | `void GetPropertyDisplayString( uint id, uint value, char *pOutput, int nBytes )` |  |
| 66 | 67 | `void InvalidateMdlCache()` |  |
| 67 | 68 | `void IN_SetSampleTime( float frametime )` |  |
| 68 | 69 | `void ReloadFilesInList( IFileList *pFilesToReload )` | For sv_pure mode. The filesystem figures out which files the client needs to reload to be "pure" ala the server's preferences. |
| 69 | 66 | `void StartStatsReporting( HANDLE handle, bool bArbitrated )` | AR: Same as above win32 defn but down here at the end of the vtable for back compat |
| 70 | 70 | `bool HandleUiToggle()` | Let the client handle UI toggle - if this function returns false, the UI will toggle, otherwise it will not. |
| 71 | 71 | `bool ShouldAllowConsole()` | Allow the console to be shown? |
| 72 | 72 | `CRenamedRecvTableInfo *GetRenamedRecvTableInfos()` | Get renamed recv tables |
| 73 | 73 | `CMouthInfo *GetClientUIMouthInfo()` | Get the mouthinfo for the sound being played inside UI panels |
| 74 | 74 | `void FileReceived( const char * fileName, unsigned int transferID )` | Notify the client that a file has been received from the game server |
| 75 | 75 | `const char* TranslateEffectForVisionFilter( const char *pchEffectType, const char *pchEffectName )` |  |
| 76 | 76 | `void ClientAdjustStartSoundParams( struct StartSoundParams_t& params )` | Give the client a chance to modify sound settings however they want before the sound plays. This is used for things like adjusting pitch of voice lines in Pyroland in TF2. |
| 77 | 77 | `bool DisconnectAttempt( void )` | Returns true if the disconnect command has been handled by the client |
| 78 | 78 | `bool IsConnectedUserInfoChangeAllowed( IConVar *pCvar )` |  |
| 79 | 79 | `void MarkEntitiesAsTouching( IClientEntity *e1, IClientEntity *e2 )` | **Added for Black Mesa.** Called by the engine's client-side trigger code (CL_SolidMoved/CL_TriggerMoved) |
| 80 | 80 | `void Unknown080()` | **Added for Black Mesa.** Purpose not known yet. VClient018 (Black Mesa): slot 80 is not recovered yet (NNN = vtable slot); the engine's ClientDLL_DeleteNetworkedEntity hands the networkable to slot 81 |
| 81 | 81 | `void DeleteNetworkedEntity( IClientNetworkable *pNetworkable )` | **Added for Black Mesa.** |

## ICenterPrint

Engine Center Print Interface

- **Version name:** `VCENTERPRINT002`
- **Declared in:** [public/ivguicenterprint.h](../../public/ivguicenterprint.h#L24)
- **Provided by:** `CCenterPrint` in [game/client/vgui_centerstringpanel.cpp](../../game/client/vgui_centerstringpanel.cpp#L310)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `void SetTextColor( int r, int g, int b, int a )` |  |
| 1 | 2 | `void Print( char *text )` |  |
| 2 | 1 | `void Print( wchar_t *text )` |  |
| 3 | 4 | `void ColorPrint( int r, int g, int b, int a, char *text )` |  |
| 4 | 3 | `void ColorPrint( int r, int g, int b, int a, wchar_t *text )` |  |
| 5 | 5 | `void Clear( void )` |  |

## IClientDLLSharedAppSystems

Interface exposed from the client .dll back to the engine for specifying shared .dll IAppSystems (e.g., ISoundEmitterSystem)

- **Version name:** `VClientDllSharedAppSystems001`
- **Declared in:** [public/cdll_int.h](../../public/cdll_int.h#L854)
- **Provided by:** `CClientDLLSharedAppSystems` in [game/client/cdll_client_int.cpp](../../game/client/cdll_client_int.cpp#L483)

| # | Function | Notes |
|--:|---|---|
| 0 | `int Count()` |  |
| 1 | `char const *GetDllName( int idx )` |  |
| 2 | `char const *GetInterfaceName( int idx )` |  |

## IClientEntityList

Exposes IClientEntity's to engine

- **Version name:** `VClientEntityList003`
- **Declared in:** [public/icliententitylist.h](../../public/icliententitylist.h#L37)
- **Provided by:** `CClientEntityList` in [game/client/cliententitylist.cpp](../../game/client/cliententitylist.cpp#L27)

| # | Function | Notes |
|--:|---|---|
| 0 | `IClientNetworkable* GetClientNetworkable( int entnum )` |  |
| 1 | `IClientNetworkable* GetClientNetworkableFromHandle( CBaseHandle hEnt )` |  |
| 2 | `IClientUnknown* GetClientUnknownFromHandle( CBaseHandle hEnt )` |  |
| 3 | `IClientEntity* GetClientEntity( int entnum )` | NOTE: This function is only a convenience wrapper. It returns GetClientNetworkable( entnum )->GetIClientEntity(). |
| 4 | `IClientEntity* GetClientEntityFromHandle( CBaseHandle hEnt )` |  |
| 5 | `int NumberOfEntities( bool bIncludeNonNetworkable )` | Returns number of entities currently in use |
| 6 | `int GetHighestEntityIndex( void )` | Returns highest index actually used |
| 7 | `void SetMaxEntities( int maxents )` | Sizes entity list to specified size |
| 8 | `int GetMaxEntities( )` |  |
| 9 | `EntityCacheInfo_t *GetClientNetworkableArray()` | **Added for Black Mesa.** |

## IClientLeafSystem

The client leaf system

- **Version name:** `ClientLeafSystem002`
- **Declared in:** [game/client/clientleafsystem.h](../../game/client/clientleafsystem.h#L143)
- **Provided by:** `CClientLeafSystem` in [game/client/clientleafsystem.cpp](../../game/client/clientleafsystem.cpp#L348)

| # | Function | Notes |
|--:|---|---|
| 0 | `void CreateRenderableHandle( IClientRenderable* pRenderable, bool bIsStaticProp = false )` | From `IClientLeafSystemEngine`. |
| 1 | `void RemoveRenderable( ClientRenderHandle_t handle )` | From `IClientLeafSystemEngine`. |
| 2 | `void AddRenderableToLeaves( ClientRenderHandle_t renderable, int nLeafCount, unsigned short *pLeaves )` | From `IClientLeafSystemEngine`. |
| 3 | `void ChangeRenderableRenderGroup( ClientRenderHandle_t handle, RenderGroup_t group )` | From `IClientLeafSystemEngine`. |
| 4 | `void DisableShadowDepthRendering( ClientRenderHandle_t handle, bool bDisable )` | **Added for Black Mesa.** From `IClientLeafSystemEngine`. |
| 5 | `void AddRenderable( IClientRenderable* pRenderable, RenderGroup_t group )` |  |
| 6 | `bool IsRenderableInPVS( IClientRenderable *pRenderable )` | This tells if the renderable is in the current PVS. It assumes you've updated the renderable with RenderableChanged() calls |
| 7 | `void SetSubSystemDataInLeaf( int leaf, int nSubSystemIdx, CClientLeafSubSystemData *pData )` |  |
| 8 | `CClientLeafSubSystemData *GetSubSystemDataInLeaf( int leaf, int nSubSystemIdx )` |  |
| 9 | `void SetDetailObjectsInLeaf( int leaf, int firstDetailObject, int detailObjectCount )` |  |
| 10 | `void GetDetailObjectsInLeaf( int leaf, int& firstDetailObject, int& detailObjectCount )` |  |
| 11 | `void DrawDetailObjectsInLeaf( int leaf, int frameNumber, int& firstDetailObject, int& detailObjectCount )` | Indicates which leaves detail objects should be rendered from, returns the detais objects in the leaf |
| 12 | `bool ShouldDrawDetailObjectsInLeaf( int leaf, int frameNumber )` | Should we draw detail objects (sprites or models) in this leaf (because it's close enough to the view) *and* are there any objects in the leaf? |
| 13 | `void RenderableChanged( ClientRenderHandle_t handle )` | Call this when a renderable origin/angles/bbox parameters has changed |
| 14 | `void SetRenderGroup( ClientRenderHandle_t handle, RenderGroup_t group )` | Set a render group |
| 15 | `void ComputeTranslucentRenderLeaf( int count, const LeafIndex_t *pLeafList, const LeafFogVolume_t *pLeafFogVolumeList, int frameNumber, int viewID )` | Computes which leaf translucent objects should be rendered in |
| 16 | `void BuildRenderablesList( const SetupRenderInfo_t &info )` | Put renderables into their appropriate lists. |
| 17 | `void CollateViewModelRenderables( CUtlVector< IClientRenderable * >& opaqueList, CUtlVector< IClientRenderable * >& translucentList )` | Put renderables in the leaf into their appropriate lists. |
| 18 | `void DrawStaticProps( bool enable )` | Call this to deactivate static prop rendering.. |
| 19 | `void DrawSmallEntities( bool enable )` | Call this to deactivate small object rendering |
| 20 | `ClientLeafShadowHandle_t AddShadow( ClientShadowHandle_t userId, unsigned short flags )` | The following methods are related to shadows... |
| 21 | `void RemoveShadow( ClientLeafShadowHandle_t h )` |  |
| 22 | `void ProjectShadow( ClientLeafShadowHandle_t handle, int nLeafCount, const int *pLeafList )` | Project a shadow |
| 23 | `void ProjectFlashlight( ClientLeafShadowHandle_t handle, int nLeafCount, const int *pLeafList )` | Project a projected texture spotlight |
| 24 | `void EnumerateShadowsInLeaves( int leafCount, LeafIndex_t* pLeaves, IClientLeafShadowEnum* pEnum )` | Find all shadow casters in a set of leaves |
| 25 | `int GetRenderableLeaves( ClientRenderHandle_t handle, int leaves[128] )` | Fill in a list of the leaves this renderable is in. Returns -1 if the handle is invalid. |
| 26 | `bool GetRenderableLeaf ( ClientRenderHandle_t handle, int* pOutLeaf, const int* pInIterator = 0, int* pOutIterator = 0 )` | Get leaves this renderable is in |
| 27 | `void EnableAlternateSorting( ClientRenderHandle_t handle, bool bEnable )` | Use alternate translucent sorting algorithm (draw translucent objects in the furthest leaf they lie in) |

## IClientRenderTargets

Exposes interfaces to the engine which allow the client to setup their own render targets during the proper period of material system's init.

- **Version name:** `ClientRenderTargets001`
- **Declared in:** [public/game/client/iclientrendertargets.h](../../public/game/client/iclientrendertargets.h#L24)
- **Provided by:** `CBlackMesaRenderTargets` in [game/client/bms/init_0204_ClientRenderTargets001.cpp](../../game/client/bms/init_0204_ClientRenderTargets001.cpp#L38)

| # | Function | Notes |
|--:|---|---|
| 0 | `void InitClientRenderTargets( IMaterialSystem* pMaterialSystem, IMaterialSystemHardwareConfig* pHardwareConfig )` |  |
| 1 | `void ShutdownClientRenderTargets( void )` | Call shutdown on every created refrence-- Clients keep track of this themselves and should add shutdown code to this function whenever they add a new render target. |

## IClientTools

Client side tool interace (right now just handles IClientRenderables). In theory could support hooking into client side entities directly

- **Version name:** `VCLIENTTOOLS001`
- **Declared in:** [public/toolframework/itoolentity.h](../../public/toolframework/itoolentity.h#L74)
- **Provided by:** `CClientTools` in [game/client/entity_client_tools.cpp](../../game/client/entity_client_tools.cpp#L165)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `HTOOLHANDLE AttachToEntity( EntitySearchResult entityToAttach )` |  |
| 3 | 2 | `void DetachFromEntity( EntitySearchResult entityToDetach )` |  |
| 4 | 3 | `bool IsValidHandle( HTOOLHANDLE handle )` | Checks whether a handle is still valid. |
| 5 | 4 | `int GetNumRecordables()` | Iterates the list of entities which have been associated with tools |
| 6 | 5 | `HTOOLHANDLE GetRecordable( int index )` |  |
| 7 | 6 | `EntitySearchResult NextEntity( EntitySearchResult currentEnt )` | Iterates through ALL entities (separate list for client vs. server) |
| 8 | 7 | `void SetEnabled( HTOOLHANDLE handle, bool enabled )` | Use this to turn on/off the presence of an underlying game entity |
| 9 | 8 | `void SetRecording( HTOOLHANDLE handle, bool recording )` | Use this to tell an entity to post "state" to all listening tools |
| 10 | 9 | `bool ShouldRecord( HTOOLHANDLE handle )` | Some entities are marked with ShouldRecordInTools false, such as ui entities, etc. |
| 11 | 10 | `HTOOLHANDLE GetToolHandleForEntityByIndex( int entindex )` |  |
| 12 | 11 | `int GetModelIndex( HTOOLHANDLE handle )` |  |
| 13 | 12 | `const char* GetModelName ( HTOOLHANDLE handle )` |  |
| 14 | 13 | `const char* GetClassname ( HTOOLHANDLE handle )` |  |
| 15 | 14 | `void AddClientRenderable( IClientRenderable *pRenderable, int renderGroup )` |  |
| 16 | 15 | `void RemoveClientRenderable( IClientRenderable *pRenderable )` |  |
| 17 | 16 | `void SetRenderGroup( IClientRenderable *pRenderable, int renderGroup )` |  |
| 18 | 17 | `void MarkClientRenderableDirty( IClientRenderable *pRenderable )` |  |
| 19 | 18 | `void UpdateProjectedTexture( ClientShadowHandle_t h, bool bForce )` |  |
| 20 | 19 | `bool DrawSprite( IClientRenderable *pRenderable, float scale, float frame, int rendermode, int renderfx, const Color &color, float flProxyRadius, int *pVisHandle )` |  |
| 21 | 20 | `EntitySearchResult GetLocalPlayer()` |  |
| 22 | 21 | `bool GetLocalPlayerEyePosition( Vector& org, QAngle& ang, float &fov )` |  |
| 23 | 22 | `ClientShadowHandle_t CreateShadow( CBaseHandle handle, int nFlags )` | See ClientShadowFlags_t above |
| 24 | 23 | `void DestroyShadow( ClientShadowHandle_t h )` |  |
| 25 | 24 | `ClientShadowHandle_t CreateFlashlight( const FlashlightState_t &lightState )` |  |
| 26 | 25 | `void DestroyFlashlight( ClientShadowHandle_t h )` |  |
| 27 | 26 | `void UpdateFlashlightState( ClientShadowHandle_t h, const FlashlightState_t &lightState )` |  |
| 28 | 27 | `void AddToDirtyShadowList( ClientShadowHandle_t h, bool force = false )` |  |
| 29 | 28 | `void MarkRenderToTextureShadowDirty( ClientShadowHandle_t h )` |  |
| 30 | 29 | `void EnableRecordingMode( bool bEnable )` | Global toggle for recording |
| 31 | 30 | `bool IsInRecordingMode() const` |  |
| 32 | 31 | `void TriggerTempEntity( KeyValues *pKeyValues )` | Trigger a temp entity |
| 33 | 32 | `int GetOwningWeaponEntIndex( int entindex )` | get owning weapon (for viewmodels) |
| 34 | 33 | `int GetEntIndex( EntitySearchResult entityToAttach )` |  |
| 35 | 34 | `int FindGlobalFlexcontroller( char const *name )` |  |
| 36 | 35 | `char const *GetGlobalFlexControllerName( int idx )` |  |
| 37 | 36 | `EntitySearchResult GetOwnerEntity( EntitySearchResult currentEnt )` | helper for traversing ownership hierarchy |
| 38 | 37 | `bool IsPlayer ( EntitySearchResult currentEnt )` | common and useful types to query for hierarchically |
| 39 | 38 | `bool IsBaseCombatCharacter( EntitySearchResult currentEnt )` |  |
| 40 | 39 | `bool IsNPC ( EntitySearchResult currentEnt )` |  |
| 41 | 40 | `Vector GetAbsOrigin( HTOOLHANDLE handle )` |  |
| 42 | 41 | `QAngle GetAbsAngles( HTOOLHANDLE handle )` |  |
| 43 | 42 | `void ReloadParticleDefintions( const char *pFileName, const void *pBufData, int nLen )` | This reloads a portion or all of a particle definition file. It's up to the client to decide if it cares about this file Use a UtlBuffer to crack the data |
| 44 | 43 | `void PostToolMessage( KeyValues *pKeyValues )` | Sends a mesage from the tool to the client |
| 45 | 44 | `void EnableParticleSystems( bool bEnable )` | Indicates whether the client should render particle systems |
| 46 | 45 | `bool IsRenderingThirdPerson() const` | Is the game rendering in 3rd person mode? |

## IClientVirtualReality

- **Version name:** `ClientVirtualReality001`
- **Declared in:** [public/iclientvirtualreality.h](../../public/iclientvirtualreality.h#L39)
- **Provided by:** `CClientVirtualReality` in [game/client/client_virtualreality.cpp](../../game/client/client_virtualreality.cpp#L29)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `bool Connect( CreateInterfaceFn factory )` | From `IAppSystem`. |
| 1 | 1 | `void Disconnect()` | From `IAppSystem`. |
| 2 | 2 | `void *QueryInterface( const char *pInterfaceName )` | From `IAppSystem`. Here's where systems can access other interfaces implemented by this object Returns NULL if it doesn't implement the requested interface |
| 3 | 3 | `InitReturnVal_t Init()` | From `IAppSystem`. Init, shutdown |
| 4 | 4 | `void Shutdown()` | From `IAppSystem`. |
| 5 | 5 | `const AppSystemInfo_t* GetDependencies()` | From `IAppSystem`. Returns all dependent libraries |
| 6 | 6 | `AppSystemTier_t GetTier()` | From `IAppSystem`. Returns the tier |
| 7 | 7 | `void Reconnect( CreateInterfaceFn factory, const char *pInterfaceName )` | From `IAppSystem`. Reconnect to a particular interface |
| 8 | 8 | `~IClientVirtualReality()` |  |
| 10 | 9 | `void DrawMainMenu()` | Draw the main menu in VR mode |

## IEffects

- **Version name:** `IEffects001`
- **Declared in:** [game/shared/IEffects.h](../../game/shared/IEffects.h#L33)
- **Provided by:** `CEffectsClient` in [game/client/EffectsClient.cpp](../../game/client/EffectsClient.cpp#L74)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IPredictionSystem()` | From `IPredictionSystem`. |
| 2 | 1 | `void Beam( const Vector &Start, const Vector &End, int nModelIndex, int nHaloIndex, unsigned char frameStart, unsigned char frameRate, float flLife, unsigned char width, unsigned char endWidth, unsigned char fadeLength, unsigned char noise, unsigned char red, unsigned char green, unsigned char blue, unsigned char brightness, unsigned char speed)` |  |
| 3 | 2 | `void Smoke( const Vector &origin, int modelIndex, float scale, float framerate )` | Emits smoke sprites. |
| 4 | 3 | `void Sparks( const Vector &position, int nMagnitude = 1, int nTrailLength = 1, const Vector *pvecDir = NULL )` |  |
| 5 | 4 | `void Dust( const Vector &pos, const Vector &dir, float size, float speed )` |  |
| 6 | 5 | `void MuzzleFlash( const Vector &vecOrigin, const QAngle &vecAngles, float flScale, int iType )` |  |
| 7 | 6 | `void MetalSparks( const Vector &position, const Vector &direction )` | like ricochet, but no sound |
| 8 | 7 | `void EnergySplash( const Vector &position, const Vector &direction, bool bExplosive = false )` |  |
| 9 | 8 | `void Ricochet( const Vector &position, const Vector &direction )` |  |
| 10 | 9 | `float Time()` | FIXME: Should these methods remain in this interface? Or go in some other client-server neutral interface? |
| 11 | 10 | `bool IsServer()` |  |
| 12 | 11 | `void SuppressEffectsSounds( bool bSuppress )` | Used by the playback system to suppress sounds |

## IGameClientExports

Exports a set of functions for the GameUI interface to interact with the game client

- **Version name:** `GameClientExports001`
- **Declared in:** [public/game/client/IGameClientExports.h](../../public/game/client/IGameClientExports.h#L19)
- **Provided by:** `CGameClientExports` in [game/client/cdll_client_int.cpp](../../game/client/cdll_client_int.cpp#L448)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `bool IsPlayerGameVoiceMuted(int playerIndex)` |  |
| 3 | 2 | `void MutePlayerGameVoice(int playerIndex)` |  |
| 4 | 3 | `void UnmutePlayerGameVoice(int playerIndex)` |  |
| 5 | 4 | `void OnGameUIActivated()` | notification of gameui state changes |
| 6 | 5 | `void OnGameUIHidden()` |  |
| 7 | 6 | `void CreateAchievementsPanel( vgui::Panel* pParent )` |  |
| 8 | 7 | `void DisplayAchievementPanel( )` |  |
| 9 | 8 | `void ShutdownAchievementPanel( )` |  |
| 10 | 9 | `int GetAchievementsPanelMinWidth( void ) const` |  |
| 11 | 10 | `const char *GetHolidayString()` |  |

## IGameConsole

interface to game/dev console

- **Version name:** `GameConsole004`
- **Declared in:** [common/GameUI/IGameConsole.h](../../common/GameUI/IGameConsole.h#L19)
- **Provided by:** `ProxyGameConsole` in [game/client/bms/init_0277_GameConsole004.cpp](../../game/client/bms/init_0277_GameConsole004.cpp#L40)
- **Not in the SP SDK**; compared with Valve's 2018 engine instead

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `void Activate()` |  |
| 3 | 2 | `void Initialize()` |  |
| 4 | 3 | `void Hide()` | hides the console |
| 5 | 4 | `void Clear()` | clears the console |
| 6 | 5 | `bool IsConsoleVisible()` | return true if the console has focus |
| 7 | 6 | `void SetParent( intp parent )` | a VPANEL |

## IGameMovement

- **Version name:** `GameMovement001`
- **Declared in:** [game/shared/igamemovement.h](../../game/shared/igamemovement.h#L114)
- **Provided by:** `CGameMovement` in [game/shared/bms/bms_gamemovement.cpp](../../game/shared/bms/bms_gamemovement.cpp#L54)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IGameMovement( void )` |  |
| 2 | 1 | `void ProcessMovement( CBasePlayer *pPlayer, CMoveData *pMove )` | Process the current movement command |
| 3 | 2 | `void Reset( void )` | **Added for Black Mesa.** |
| 4 | 3 | `void StartTrackPredictionErrors( CBasePlayer *pPlayer )` |  |
| 5 | 4 | `void FinishTrackPredictionErrors( CBasePlayer *pPlayer )` |  |
| 6 | 5 | `void DiffPrint( PRINTF_FORMAT_STRING char const *fmt, ... )` |  |
| 7 | 6 | `Vector GetPlayerMins( bool ducked ) const` | Allows other parts of the engine to find out the normal and ducked player bbox sizes |
| 8 | 7 | `Vector GetPlayerMaxs( bool ducked ) const` |  |
| 9 | 8 | `Vector GetPlayerViewOffset( bool ducked ) const` |  |
| 10 | 9 | `bool IsMovingPlayerStuck( void ) const` | **Added for Black Mesa.** |
| 11 | 10 | `CBasePlayer *GetMovingPlayer( void ) const` | **Added for Black Mesa.** |
| 12 | 11 | `void UnblockPusher( CBasePlayer *pPlayer, CBaseEntity *pPusher )` | **Added for Black Mesa.** |
| 13 | 12 | `void SetupMovementBounds( CMoveData *pMove )` | **Added for Black Mesa.** |

## IGameUI

contains all the functions that the GameUI dll exports

- **Version name:** `GameUI011`
- **Declared in:** [common/GameUI/IGameUI.h](../../common/GameUI/IGameUI.h#L44)
- **Provided by:** `ProxyGameUI` in [game/client/bms/init_0278_ui_leaveserver.cpp](../../game/client/bms/init_0278_ui_leaveserver.cpp#L33)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IGameUI()` |  |
| 2 | 1 | `void Initialize( CreateInterfaceFn appFactory )` | initialization/shutdown |
| 3 | 2 | `void PostInit()` |  |
| 4 | 3 | `void Connect( CreateInterfaceFn gameFactory )` | connect to other interfaces at the same level (gameui.dll/server.dll/client.dll) |
| 5 | 4 | `void Start()` |  |
| 6 | 5 | `void Shutdown()` |  |
| 7 | 6 | `void RunFrame()` |  |
| 8 | 7 | `void OnGameUIActivated()` | notifications |
| 9 | 8 | `void OnGameUIHidden()` |  |
| 10 | 9 | `void OLD_OnConnectToServer(const char *game, int IP, int port)` | OLD: Use OnConnectToServer2 |
| 11 | 10 | `void OnDisconnectFromServer_OLD( uint8 eSteamLoginFailure, const char *username )` |  |
| 12 | 11 | `void OnLevelLoadingStarted( const char *levelName, bool bLocalServer, bool bShowProgressDialog )` | **Changed for Black Mesa.** |
| 13 | 12 | `void OnLevelLoadingFinished(bool bError, const char *failureReason, const char *extendedReason)` |  |
| 14 | 13 | `bool UpdateProgressBar(float progress, const char *statusText)` | level loading progress, returns true if the screen needs updating |
| 15 | 14 | `bool SetShowProgressText( bool show )` | Shows progress desc, returns previous setting... (used with custom progress bars ) |
| 16 | 15 | `void ShowNewGameDialog( int chapter )` | !!!!!!!!!members added after "GameUI011" initial release!!!!!!!!!!!!!!!!!!! |
| 17 | 16 | `void SessionNotification( const int notification, const int param = 0 )` | Xbox 360 |
| 18 | 17 | `void SystemNotification( const int notification )` |  |
| 19 | 18 | `void ShowMessageDialog( const uint nType, vgui::Panel *pOwner )` |  |
| 20 | 19 | `void UpdatePlayerInfo( uint64 nPlayerId, const char *pName, int nTeam, byte cVoiceState, int nPlayersNeeded, bool bHost )` |  |
| 21 | 20 | `void SessionSearchResult( int searchIdx, void *pHostData, XSESSION_SEARCHRESULT *pResult, int ping )` |  |
| 22 | 21 | `void OnCreditsFinished( void )` |  |
| 23 | 22 | `void SetLoadingBackgroundDialog( vgui::VPANEL panel )` | inserts specified panel as background for level load dialog |
| 24 | 23 | `void BonusMapUnlock( const char *pchFileName = NULL, const char *pchMapName = NULL )` | Bonus maps interfaces |
| 25 | 24 | `void BonusMapComplete( const char *pchFileName = NULL, const char *pchMapName = NULL )` |  |
| 26 | 25 | `void BonusMapChallengeUpdate( const char *pchFileName, const char *pchMapName, const char *pchChallengeName, int iBest )` |  |
| 27 | 26 | `void BonusMapChallengeNames( char *pchFileName, char *pchMapName, char *pchChallengeName )` |  |
| 28 | 27 | `void BonusMapChallengeObjectives( int &iBronze, int &iSilver, int &iGold )` |  |
| 29 | 28 | `void BonusMapDatabaseSave( void )` |  |
| 30 | 29 | `int BonusMapNumAdvancedCompleted( void )` |  |
| 31 | 30 | `void BonusMapNumMedals( int piNumMedals[ 3 ] )` |  |
| 32 | 31 | `void OnConnectToServer2(const char *game, int IP, int connectionPort, int queryPort)` |  |
| 33 | 32 | `bool ValidateStorageDevice( int *pStorageDeviceValidated )` | X360 Storage device validation: returns true right away if storage device has been previously selected. otherwise returns false and will set the variable pointed by pStorageDeviceValidated to 1 once the storage device is selected by user. |
| 34 | 33 | `void SetProgressOnStart()` |  |
| 35 | 34 | `void OnDisconnectFromServer( uint8 eSteamLoginFailure )` |  |
| 36 | 35 | `void OnConfirmQuit( void )` |  |
| 37 | 36 | `bool IsMainMenuVisible( void )` |  |
| 38 | 37 | `void SetMainMenuOverride( vgui::VPANEL panel )` | Client DLL is providing us with a panel that it wants to replace the main menu with |
| 39 | 38 | `void SendMainMenuCommand( const char *pszCommand )` | Client DLL is telling us that a main menu command was issued, probably from its custom main menu panel |

## IOcclusionTracker

- **Version name:** `OcclusionTracker001`
- **Declared in:** [game/client/bms/init_0265_r_occlusion_tracker_enabled.cpp](../../game/client/bms/init_0265_r_occlusion_tracker_enabled.cpp#L30)
- **Provided by:** `COcclusionTracker` in [game/client/bms/init_0265_r_occlusion_tracker_enabled.cpp](../../game/client/bms/init_0265_r_occlusion_tracker_enabled.cpp#L279)
- **New in Black Mesa**

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `bool Connect( CreateInterfaceFn factory )` | From `IAppSystem`. |
| 1 | 1 | `void Disconnect()` | From `IAppSystem`. |
| 2 | 2 | `void *QueryInterface( const char *pInterfaceName )` | From `IAppSystem`. Here's where systems can access other interfaces implemented by this object Returns NULL if it doesn't implement the requested interface |
| 3 | 3 | `InitReturnVal_t Init()` | From `IAppSystem`. Init, shutdown |
| 4 | 4 | `void Shutdown()` | From `IAppSystem`. |
| 5 | 5 | `const AppSystemInfo_t* GetDependencies()` | From `IAppSystem`. Returns all dependent libraries |
| 6 | 6 | `AppSystemTier_t GetTier()` | From `IAppSystem`. Returns the tier |
| 7 | 7 | `void Reconnect( CreateInterfaceFn factory, const char *pInterfaceName )` | From `IAppSystem`. Reconnect to a particular interface |
| 8 | 8 | `~IOcclusionTracker()` |  |
| 10 | 9 | `void LevelInit()` |  |
| 11 | 10 | `void LevelShutdown()` |  |
| 12 | 11 | `void BeginView( short nViewType, int nViewId, const VPlane &plane, bool bAllowNewQueries )` |  |
| 13 | 12 | `void EndView()` |  |
| 14 | 13 | `bool IsBoxVisible( short nType, int nId, const Vector &mins, const Vector &maxs )` |  |

## IParticleSystemQuery

- **Version name:** `VParticleSystemQuery001`
- **Declared in:** [public/particles/particles.h](../../public/particles/particles.h#L220)
- **Provided by:** `CParticleSystemQuery` in [game/shared/particlesystemquery.cpp](../../game/shared/particlesystemquery.cpp#L86)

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
| 8 | `void GetLightingAtPoint( const Vector& vecOrigin, Color &tint )` |  |
| 9 | `void TraceLine( const Vector& vecAbsStart, const Vector& vecAbsEnd, unsigned int mask, const class IHandleEntity *ignore, int collisionGroup, CBaseTrace *ptr )` |  |
| 10 | `bool MovePointInsideControllingObject( CParticleCollection *pParticles, void *pObject, Vector *pPnt )` | given a possible spawn point, tries to movie it to be on or in the source object. returns true if it succeeded |
| 11 | `bool IsPointInControllingObjectHitBox( CParticleCollection *pParticles, int nControlPointNumber, Vector vecPos, bool bBBoxOnly = false )` |  |
| 12 | `int GetCollisionGroupFromName( const char *pszCollisionGroupName )` |  |
| 13 | `void GetRandomPointsOnControllingObjectHitBox( CParticleCollection *pParticles, int nControlPointNumber, int nNumPtsOut, float flBBoxScale, int nNumTrysToGetAPointInsideTheModel, Vector *pPntsOut, Vector vecDirectionBias, Vector *pHitBoxRelativeCoordOut = NULL, int *pHitBoxIndexOut = NULL )` |  |
| 14 | `int GetControllingObjectHitBoxInfo( CParticleCollection *pParticles, int nControlPointNumber, int nBufSize, ModelHitBoxInfo_t *pHitBoxOutputBuffer )` |  |
| 15 | `Vector GetLocalPlayerPos( void )` |  |
| 16 | `void GetLocalPlayerEyeVectors( Vector *pForward, Vector *pRight = NULL, Vector *pUp = NULL )` |  |
| 17 | `float GetPixelVisibility( int *pQueryHandle, const Vector &vecOrigin, float flScale )` |  |
| 18 | `void SetUpLightingEnvironment( const Vector& pos )` |  |

## IPrediction

Engine interface into client side prediction system

- **Version name:** `VClientPrediction002`
- **Declared in:** [public/iprediction.h](../../public/iprediction.h#L29)
- **Provided by:** `CBlackMesaPrediction` in [game/client/bms/init_0203_VClientPrediction002.cpp](../../game/client/bms/init_0203_VClientPrediction002.cpp#L29)
- **Version name in the SP SDK:** `VClientPrediction001`, which Black Mesa does not have

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IPrediction( void )` |  |
| 2 | 1 | `void Init( void )` |  |
| 3 | 2 | `void Shutdown( void )` |  |
| 4 | 3 | `void Update ( int startframe, bool validframe, int incoming_acknowledged, int outgoing_command )` | Run prediction |
| 5 | 4 | `void PreEntityPacketReceived( int commands_acknowledged, int current_world_update_packet, int server_ticks_elapsed )` | **Changed for Black Mesa.** We are about to get a network update from the server. We know the update #, so we can pull any data purely predicted on the client side and transfer it to the new from data state. |
| 6 | 5 | `void PostEntityPacketReceived( void )` |  |
| 7 | 6 | `void PostNetworkDataReceived( int commands_acknowledged )` |  |
| 8 | 7 | `void OnReceivedUncompressedPacket( void )` |  |
| 9 | 8 | `void GetViewOrigin( Vector& org )` | The engine needs to be able to access a few predicted values |
| 10 | 9 | `void SetViewOrigin( Vector& org )` |  |
| 11 | 10 | `void GetViewAngles( QAngle& ang )` |  |
| 12 | 11 | `void SetViewAngles( QAngle& ang )` |  |
| 13 | 12 | `void GetLocalViewAngles( QAngle& ang )` |  |
| 14 | 13 | `void SetLocalViewAngles( QAngle& ang )` |  |

## IWorkshopImporter

- **Version name:** `WorkshopImporter001`
- **Declared in:** [game/client/bms/init_0197_WorkshopImporter001.cpp](../../game/client/bms/init_0197_WorkshopImporter001.cpp#L22)
- **Provided by:** `CBaseWorkshopImporter` in [game/client/bms/init_0197_WorkshopImporter001.cpp](../../game/client/bms/init_0197_WorkshopImporter001.cpp#L36)
- **New in Black Mesa**

| # | Function | Notes |
|--:|---|---|
| 0 | `void ReloadResources()` |  |
