# server

Interfaces provided by `server.dll` on Windows and `server.so` on Linux. [Back to the index](README.md).

## IBotManager

- **Version name:** `BotManager001`
- **Declared in:** [public/game/server/iplayerinfo.h](../../public/game/server/iplayerinfo.h#L187)
- **Provided by:** `CPluginBotManager` in [game/server/playerinfomanager.cpp](../../game/server/playerinfomanager.cpp#L133)

| # | Function | Notes |
|--:|---|---|
| 0 | `IBotController *GetBotController( edict_t *pEdict )` |  |
| 1 | `edict_t *CreateBot( const char *botname )` | create a new bot and spawn it into the server |

## IEffects

- **Version name:** `IEffects001`
- **Declared in:** [game/shared/IEffects.h](../../game/shared/IEffects.h#L33)
- **Provided by:** `CEffectsServer` in [game/server/EffectsServer.cpp](../../game/server/EffectsServer.cpp#L84)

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

## IGameMovement

- **Version name:** `GameMovement001`
- **Declared in:** [game/shared/igamemovement.h](../../game/shared/igamemovement.h#L114)
- **Provided by:** `CGameMovement` in [game/shared/bms/bms_gamemovement.cpp](../../game/shared/bms/bms_gamemovement.cpp#L66)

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

## IHLTVDirector

- **Version name:** `HLTVDirector001`
- **Declared in:** [public/ihltvdirector.h](../../public/ihltvdirector.h#L19)
- **Provided by:** `CHLTVDirector` in [game/server/hltvdirector.cpp](../../game/server/hltvdirector.cpp#L77)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IHLTVDirector()` |  |
| 2 | 1 | `bool IsActive( void )` | true if director is active |
| 3 | 2 | `void SetHLTVServer( IHLTVServer *hltv )` | give the director the engine HLTV interface |
| 4 | 3 | `IHLTVServer* GetHLTVServer( void )` | get current HLTV server interface |
| 5 | 4 | `int GetDirectorTick( void )` | get current broadcast tick from director |
| 6 | 5 | `int GetPVSEntity( void )` | get current view entity (PVS), 0 if coords are used |
| 7 | 6 | `Vector GetPVSOrigin( void )` | get current PVS origin |
| 8 | 7 | `float GetDelay( void )` | returns current delay in seconds |
| 9 | 8 | `const char** GetModEvents()` |  |

## IPlayerInfoManager

- **Version name:** `PlayerInfoManager002`
- **Declared in:** [public/game/server/iplayerinfo.h](../../public/game/server/iplayerinfo.h#L154)
- **Provided by:** `CPlayerInfoManager` in [game/server/playerinfomanager.cpp](../../game/server/playerinfomanager.cpp#L132)

| # | Function | Notes |
|--:|---|---|
| 0 | `IPlayerInfo *GetPlayerInfo( edict_t *pEdict )` |  |
| 1 | `CGlobalVars *GetGlobalVars()` |  |

## IPlayerInfoManager_V1

- **Version name:** `PlayerInfoManager001`
- **Declared in:** [game/server/playerinfomanager.cpp](../../game/server/playerinfomanager.cpp#L45)
- **Provided by:** `CPlayerInfoManager_V1` in [game/server/playerinfomanager.cpp](../../game/server/playerinfomanager.cpp#L74)

| # | Function | Notes |
|--:|---|---|
| 0 | `IPlayerInfo_V1 *GetPlayerInfo( edict_t *pEdict )` |  |

## IPluginHelpersCheck

allows the game dll to control which plugin functions can be run

- **Version name:** `PluginHelpersCheck001`
- **Declared in:** [public/eiface.h](../../public/eiface.h#L791)
- **Provided by:** `CPluginHelpersCheck` in [game/server/plugin_check.cpp](../../game/server/plugin_check.cpp#L23)

| # | Function | Notes |
|--:|---|---|
| 0 | `bool CreateMessage( const char *plugin, edict_t *pEntity, DIALOG_TYPE type, KeyValues *data )` |  |

## IServerChoreoTools

Client side tool interace (right now just handles IClientRenderables). In theory could support hooking into client side entities directly

- **Version name:** `VSERVERCHOREOTOOLS001`
- **Declared in:** [public/toolframework/itoolentity.h](../../public/toolframework/itoolentity.h#L257)
- **Provided by:** `CServerChoreoTools` in [game/server/entity_tools_server.cpp](../../game/server/entity_tools_server.cpp#L513)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `EntitySearchResult NextChoreoEntity( EntitySearchResult currentEnt )` |  |
| 3 | 2 | `const char *GetSceneFile( EntitySearchResult sr )` |  |
| 4 | 3 | `int GetEntIndex( EntitySearchResult sr )` | For interactive editing |
| 5 | 4 | `void ReloadSceneFromDisk( int entindex )` |  |

## IServerDLLSharedAppSystems

Interface exposed from the client .dll back to the engine for specifying shared .dll IAppSystems (e.g., ISoundEmitterSystem)

- **Version name:** `VServerDllSharedAppSystems001`
- **Declared in:** [public/eiface.h](../../public/eiface.h#L800)
- **Provided by:** `CServerDLLSharedAppSystems` in [game/server/gameinterface.cpp](../../game/server/gameinterface.cpp#L3686)

| # | Function | Notes |
|--:|---|---|
| 0 | `int Count()` |  |
| 1 | `char const *GetDllName( int idx )` |  |
| 2 | `char const *GetInterfaceName( int idx )` |  |

## IServerGameClients

Player / Client related functions

- **Version name:** `ServerGameClients004`
- **Declared in:** [public/eiface.h](../../public/eiface.h#L686)
- **Provided by:** `CServerGameClients` in [game/server/gameinterface.cpp](../../game/server/gameinterface.cpp#L2847)

| # | Function | Notes |
|--:|---|---|
| 0 | `void GetPlayerLimits( int& minplayers, int& maxplayers, int &defaultMaxPlayers ) const` |  |
| 1 | `bool ClientConnect( edict_t *pEntity, const char *pszName, const char *pszAddress, char *reject, int maxrejectlen )` | Client is connecting to server ( return false to reject the connection ) You can specify a rejection message by writing it into reject |
| 2 | `void ClientActive( edict_t *pEntity, bool bLoadGame, bool bIsFakeClient )` | **Changed for Black Mesa.** Client is going active If bLoadGame is true, don't spawn the player because its state is already setup. |
| 3 | `void ClientDisconnect( edict_t *pEntity )` | Client is disconnecting from server |
| 4 | `void ClientPutInServer( edict_t *pEntity, char const *playername )` | Client is connected and should be put in the game |
| 5 | `void ClientCommand( edict_t *pEntity, const CCommand &args )` | The client has typed a command at the console |
| 6 | `void SetCommandClient( int index )` | Sets the client index for the client who typed the command into his/her console |
| 7 | `void ClientSettingsChanged( edict_t *pEdict )` | A player changed one/several replicated cvars (name etc) |
| 8 | `void ClientSetupVisibility( edict_t *pViewEntity, edict_t *pClient, unsigned char *pvs, int pvssize )` | Determine PVS origin and set PVS for the player/viewentity |
| 9 | `float ProcessUsercmds( edict_t *player, bf_read *buf, int numcmds, int totalcmds, int dropped_packets, bool ignore, bool paused )` | A block of CUserCmds has arrived from the user, decode them and buffer for execution during player simulation |
| 10 | `void PostClientMessagesSent_DEPRECIATED( void )` | Let the game .dll do stuff after messages have been sent to all of the clients once the server frame is complete |
| 11 | `CPlayerState *GetPlayerState( edict_t *player )` | For players, looks up the CPlayerState structure corresponding to the player |
| 12 | `void ClientEarPosition( edict_t *pEntity, Vector *pEarOrigin )` | Get the ear position for a specified client |
| 13 | `int GetReplayDelay( edict_t *player, int& entity )` | returns number of delay ticks if player is in Replay mode (0 = no delay) |
| 14 | `void GetBugReportInfo( char *buf, int buflen )` | Anything this game .dll wants to add to the bug reporter text (e.g., the entity/model under the picker crosshair) can be added here |
| 15 | `void NetworkIDValidated( const char *pszUserName, const char *pszNetworkID )` | A user has had their network id setup and validated |
| 16 | `void ClientCommandKeyValues( edict_t *pEntity, KeyValues *pKeyValues )` | The client has submitted a keyvalues command |
| 17 | `void ClientSpawned( edict_t *pPlayer )` | Hook for player spawning |
| 18 | `void ClientFullyConnect( edict_t *pEntity )` | **Added for Black Mesa.** |

## IServerGameClients003

Player / Client related functions

- **Version name:** `ServerGameClients003`
- **Declared in:** [public/eiface.h](../../public/eiface.h#L686)
- **Provided by:** `CServerGameClients` in [game/server/gameinterface.cpp](../../game/server/gameinterface.cpp#L2846)
- **Another name for:** `IServerGameClients`

Same functions as [IServerGameClients](#iservergameclients).

## IServerGameDLL

These are the interfaces that the game .dll exposes to the engine

- **Version name:** `ServerGameDLL010`
- **Declared in:** [public/eiface.h](../../public/eiface.h#L470)
- **Provided by:** `CServerGameDLL` in [game/server/gameinterface.cpp](../../game/server/gameinterface.cpp#L739)
- **Version name in the SP SDK:** `ServerGameDLL009`, which Black Mesa does not have

| # | Function | Notes |
|--:|---|---|
| 0 | `bool DLLInit( CreateInterfaceFn engineFactory, CreateInterfaceFn physicsFactory, CreateInterfaceFn fileSystemFactory, CGlobalVars *pGlobals)` |  |
| 1 | `bool ReplayInit( CreateInterfaceFn fnReplayFactory )` | Setup replay interfaces on the server |
| 2 | `bool GameInit( void )` | This is called when a new game is started. (restart, map) |
| 3 | `bool LevelInit( char const *pMapName, char const *pMapEntities, char const *pOldLevel, char const *pLandmarkName, bool loadGame, bool background )` | Called any time a new level is started (after GameInit() also on level transitions within a game) |
| 4 | `void ServerActivate( edict_t *pEdictList, int edictCount, int clientMax )` | The server is about to activate |
| 5 | `void GameFrame( bool simulating )` | The server should run physics/think on all edicts |
| 6 | `void PreClientUpdate( bool simulating )` | Called once per simulation frame on the final tick |
| 7 | `void LevelShutdown( void )` | Called when a level is shutdown (including changing levels) |
| 8 | `void GameShutdown( void )` | This is called when a game ends (server disconnect, death, restart, load) NOT on level transitions within a game |
| 9 | `void DLLShutdown( void )` | Called once during DLL shutdown |
| 10 | `float GetTickInterval( void ) const` | Get the simulation interval (must be compiled with identical values into both client and game .dll for MOD!!!) Right now this is only requested at server startup time so it can't be changed on the fly, etc. |
| 11 | `ServerClass* GetAllServerClasses( void )` | Give the list of datatable classes to the engine. The engine matches class names from here with edict_t::classname to figure out how to encode a class's data for networking |
| 12 | `const char *GetGameDescription( void )` | Returns string describing current .dll. e.g., TeamFortress 2, Half-Life 2. Hey, it's more descriptive than just the name of the game directory |
| 13 | `void CreateNetworkStringTables( void )` | Let the game .dll allocate it's own network/shared string tables |
| 14 | `CSaveRestoreData *SaveInit( int size )` | Save/restore system hooks |
| 15 | `void SaveWriteFields( CSaveRestoreData *, const char *, void *, datamap_t *, typedescription_t *, int )` |  |
| 16 | `void SaveReadFields( CSaveRestoreData *, const char *, void *, datamap_t *, typedescription_t *, int )` |  |
| 17 | `void SaveGlobalState( CSaveRestoreData * )` |  |
| 18 | `void RestoreGlobalState( CSaveRestoreData * )` |  |
| 19 | `void PreSave( CSaveRestoreData * )` |  |
| 20 | `void Save( CSaveRestoreData * )` |  |
| 21 | `void GetSaveComment( char *comment, int maxlength, float flMinutes, float flSeconds, bool bNoTime = false )` |  |
| 22 | `void WriteSaveHeaders( CSaveRestoreData * )` |  |
| 23 | `void ReadRestoreHeaders( CSaveRestoreData * )` |  |
| 24 | `void Restore( CSaveRestoreData *, bool )` |  |
| 25 | `bool IsRestoring()` |  |
| 26 | `int CreateEntityTransitionList( CSaveRestoreData *, int )` | Returns the number of entities moved across the transition |
| 27 | `void BuildAdjacentMapList( void )` | Build the list of maps adjacent to the current map |
| 28 | `bool GetUserMessageInfo( int msg_type, char *name, int maxnamelength, int& size )` | Retrieve info needed for parsing the specified user message |
| 29 | `CStandardSendProxies* GetStandardSendProxies()` | Hand over the StandardSendProxies in the game DLL's module. |
| 30 | `void PostInit()` | Called once during startup, after the game .dll has been loaded and after the client .dll has also been loaded |
| 31 | `void Think( bool finalTick )` | Called once per frame even when no level is loaded... |
| 32 | `void PreSaveGameLoaded( char const *pSaveName, bool bCurrentlyInGame )` |  |
| 33 | `bool ShouldHideServer( void )` | Returns true if the game DLL wants the server not to be made public. Used by commentary system to hide multiplayer commentary servers from the master. |
| 34 | `void InvalidateMdlCache()` |  |
| 35 | `void OnQueryCvarValueFinished( QueryCvarCookie_t iCookie, edict_t *pPlayerEntity, EQueryCvarValueStatus eStatus, const char *pCvarName, const char *pCvarValue )` | * This function is new with version 6 of the interface. This is called when a query from IServerPluginHelpers::StartQueryCvarValue is finished. iCookie is the value returned by IServerPluginHelpers::StartQueryCvarValue. Added with version 2 of the interface. |
| 36 | `void GameServerSteamAPIActivated( void )` | Called after the steam API has been activated post-level startup |
| 37 | `void GameServerSteamAPIShutdown( void )` | Called after the steam API has been shutdown post-level startup |
| 38 | `void SetServerHibernation( bool bHibernating )` |  |
| 39 | `IServerGCLobby *GetServerGCLobby()` | interface to the new GC based lobby system |
| 40 | `const char *GetServerBrowserMapOverride()` | Return override string to show in the server browser "map" column, or NULL to just use the default value (the map name) |
| 41 | `const char *GetServerBrowserGameData()` | Get gamedata string to send to the master serer updater. |
| 42 | `void Status( void (*print) (const char *fmt, ...) )` | **Not in the SP SDK.** Called to add output to the status command |
| 43 | `void PrepareLevelResources( char *pszMapName, size_t nMapNameSize, char *pszMapFile, size_t nMapFileSize )` | **Not in the SP SDK.** Informs the game we would like to load this level, giving it a chance to prepare dynamic resources. - pszMapName is the name of the map we're looking for, and may be overridden to e.g. the canonical name of the map. - pszMapFile is the file we intend to use for this map ( e.g. maps/&lt;mapname>.bsp ), and may be overridden to the file representing this map name. ( e.g. /path/to/steamapps/workshop/cp_mymap.ugc12345.bsp ) This call is blocking, and may block for extended periods. See AsyncPrepareLevelResources below. |
| 44 | `ePrepareLevelResourcesResult AsyncPrepareLevelResources( char *pszMapName, size_t nMapNameSize, char *pszMapFile, size_t nMapFileSize, float *flProgress = NULL )` | **Not in the SP SDK.** |
| 45 | `eCanProvideLevelResult CanProvideLevel( char *pMapName, int nMapNameMax )` | **Not in the SP SDK.** |
| 46 | `bool IsManualMapChangeOkay( const char **pszReason )` | **Not in the SP SDK.** Called to see if the game server is okay with a manual changelevel or map command |

## IServerGameEnts

Interface to get at server entities

- **Version name:** `ServerGameEnts001`
- **Declared in:** [public/eiface.h](../../public/eiface.h#L654)
- **Provided by:** `CServerGameEnts` in [game/server/gameinterface.cpp](../../game/server/gameinterface.cpp#L2586)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IServerGameEnts()` |  |
| 2 | 1 | `void SetDebugEdictBase(edict_t *base)` | Only for debugging. Set the edict base so you can get an edict's index in the debugger while debugging the game .dll |
| 3 | 2 | `void MarkEntitiesAsTouching( edict_t *e1, edict_t *e2 )` | The engine wants to mark two entities as touching |
| 4 | 3 | `void FreeContainingEntity( edict_t * )` | Frees the entity attached to this edict |
| 5 | 4 | `edict_t* BaseEntityToEdict( CBaseEntity *pEnt )` | This allows the engine to get at edicts in a CGameTrace. |
| 6 | 5 | `CBaseEntity* EdictToBaseEntity( edict_t *pEdict )` |  |
| 7 | 6 | `void CheckTransmit( CCheckTransmitInfo *pInfo, const unsigned short *pEdictIndices, int nEdicts )` | This sets a bit in pInfo for each edict in the list that wants to be transmitted to the client specified in pInfo. This is also where an entity can force other entities to be transmitted if it refers to them with ehandles. |

## IServerGameTags

querying the game dll for Server cvar tags

- **Version name:** `ServerGameTags001`
- **Declared in:** [public/eiface.h](../../public/eiface.h#L815)
- **Provided by:** `CServerGameTags` in [game/server/gameinterface.h](../../game/server/gameinterface.h#L229)

| # | Function | Notes |
|--:|---|---|
| 0 | `void GetTaggedConVarList( KeyValues *pCvarTagList )` |  |

## IServerTools

Interface from engine to tools for manipulating entities

- **Version name:** `VSERVERTOOLS003`
- **Declared in:** [public/toolframework/itoolentity.h](../../public/toolframework/itoolentity.h#L173)
- **Provided by:** `CServerTools` in [game/server/entity_tools_server.cpp](../../game/server/entity_tools_server.cpp#L88)
- **Version name in the SP SDK:** `VSERVERTOOLS002`

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `IServerEntity *GetIServerEntity( IClientEntity *pClientEntity )` |  |
| 3 | 2 | `bool SnapPlayerToPosition( const Vector &org, const QAngle &ang, IClientEntity *pClientPlayer = NULL )` |  |
| 4 | 3 | `bool GetPlayerPosition( Vector &org, QAngle &ang, IClientEntity *pClientPlayer = NULL )` |  |
| 5 | 4 | `bool SetPlayerFOV( int fov, IClientEntity *pClientPlayer = NULL )` |  |
| 6 | 5 | `int GetPlayerFOV( IClientEntity *pClientPlayer = NULL )` |  |
| 7 | 6 | `bool IsInNoClipMode( IClientEntity *pClientPlayer = NULL )` |  |
| 8 | 7 | `CBaseEntity *FirstEntity( void )` | entity searching |
| 9 | 8 | `CBaseEntity *NextEntity( CBaseEntity *pEntity )` |  |
| 10 | 9 | `CBaseEntity *FindEntityByHammerID( int iHammerID )` |  |
| 11 | 10 | `bool GetKeyValue( CBaseEntity *pEntity, const char *szField, char *szValue, int iMaxLen )` | entity query |
| 12 | 13 | `bool SetKeyValue( CBaseEntity *pEntity, const char *szField, const char *szValue )` |  |
| 13 | 12 | `bool SetKeyValue( CBaseEntity *pEntity, const char *szField, float flValue )` |  |
| 14 | 11 | `bool SetKeyValue( CBaseEntity *pEntity, const char *szField, const Vector &vecValue )` |  |
| 15 | 14 | `CBaseEntity *CreateEntityByName( const char *szClassName )` | entity spawning |
| 16 | 15 | `void DispatchSpawn( CBaseEntity *pEntity )` |  |
| 17 | 16 | `void ReloadParticleDefintions( const char *pFileName, const void *pBufData, int nLen )` | This reloads a portion or all of a particle definition file. It's up to the server to decide if it cares about this file Use a UtlBuffer to crack the data |
| 18 | 17 | `void AddOriginToPVS( const Vector &org )` |  |
| 19 | 18 | `void MoveEngineViewTo( const Vector &vPos, const QAngle &vAngles )` |  |
| 20 | 19 | `bool DestroyEntityByHammerId( int iHammerID )` |  |
| 21 | 20 | `CBaseEntity *GetBaseEntityByEntIndex( int iEntIndex )` |  |
| 22 | 21 | `void RemoveEntity( CBaseEntity *pEntity )` |  |
| 23 | 22 | `void RemoveEntityImmediate( CBaseEntity *pEntity )` |  |
| 24 | 23 | `IEntityFactoryDictionary *GetEntityFactoryDictionary( void )` |  |
| 25 | 25 | `void SetMoveType( CBaseEntity *pEntity, int val )` |  |
| 26 | 24 | `void SetMoveType( CBaseEntity *pEntity, int val, int moveCollide )` |  |
| 27 | 26 | `void ResetSequence( CBaseAnimating *pEntity, int nSequence )` |  |
| 28 | 27 | `void ResetSequenceInfo( CBaseAnimating *pEntity )` |  |
| 29 | 28 | `void ClearMultiDamage( void )` |  |
| 30 | 29 | `void ApplyMultiDamage( void )` |  |
| 31 | 30 | `void AddMultiDamage( const CTakeDamageInfo &pTakeDamageInfo, CBaseEntity *pEntity )` |  |
| 32 | 31 | `void RadiusDamage( const CTakeDamageInfo &info, const Vector &vecSrc, float flRadius, int iClassIgnore, CBaseEntity *pEntityIgnore )` |  |
| 33 | 32 | `ITempEntsSystem *GetTempEntsSystem( void )` |  |
| 34 | 33 | `CBaseTempEntity *GetTempEntList( void )` | **Not in the SP SDK.** |
| 35 | 34 | `CGlobalEntityList *GetEntityList( void )` | **Not in the SP SDK.** |
| 36 | 35 | `bool IsEntityPtr( void *pTest )` | **Not in the SP SDK.** |
| 37 | 36 | `CBaseEntity *FindEntityByClassname( CBaseEntity *pStartEntity, const char *szName )` | **Not in the SP SDK.** |
| 38 | 37 | `CBaseEntity *FindEntityByName( CBaseEntity *pStartEntity, const char *szName, CBaseEntity *pSearchingEntity = NULL, CBaseEntity *pActivator = NULL, CBaseEntity *pCaller = NULL, IEntityFindFilter *pFilter = NULL )` | **Not in the SP SDK.** |
| 39 | 38 | `CBaseEntity *FindEntityInSphere( CBaseEntity *pStartEntity, const Vector &vecCenter, float flRadius )` | **Not in the SP SDK.** |
| 40 | 39 | `CBaseEntity *FindEntityByTarget( CBaseEntity *pStartEntity, const char *szName )` | **Not in the SP SDK.** |
| 41 | 40 | `CBaseEntity *FindEntityByModel( CBaseEntity *pStartEntity, const char *szModelName )` | **Not in the SP SDK.** |
| 42 | 41 | `CBaseEntity *FindEntityByNameNearest( const char *szName, const Vector &vecSrc, float flRadius, CBaseEntity *pSearchingEntity = NULL, CBaseEntity *pActivator = NULL, CBaseEntity *pCaller = NULL )` | **Not in the SP SDK.** |
| 43 | 42 | `CBaseEntity *FindEntityByNameWithin( CBaseEntity *pStartEntity, const char *szName, const Vector &vecSrc, float flRadius, CBaseEntity *pSearchingEntity = NULL, CBaseEntity *pActivator = NULL, CBaseEntity *pCaller = NULL )` | **Not in the SP SDK.** |
| 44 | 43 | `CBaseEntity *FindEntityByClassnameNearest( const char *szName, const Vector &vecSrc, float flRadius )` | **Not in the SP SDK.** |
| 45 | 45 | `CBaseEntity *FindEntityByClassnameWithin( CBaseEntity *pStartEntity, const char *szName, const Vector &vecSrc, float flRadius )` | **Not in the SP SDK.** |
| 46 | 44 | `CBaseEntity *FindEntityByClassnameWithin( CBaseEntity *pStartEntity, const char *szName, const Vector &vecMins, const Vector &vecMaxs )` | **Not in the SP SDK.** |
| 47 | 46 | `CBaseEntity *FindEntityGeneric( CBaseEntity *pStartEntity, const char *szName, CBaseEntity *pSearchingEntity = NULL, CBaseEntity *pActivator = NULL, CBaseEntity *pCaller = NULL )` | **Not in the SP SDK.** |
| 48 | 47 | `CBaseEntity *FindEntityGenericWithin( CBaseEntity *pStartEntity, const char *szName, const Vector &vecSrc, float flRadius, CBaseEntity *pSearchingEntity = NULL, CBaseEntity *pActivator = NULL, CBaseEntity *pCaller = NULL )` | **Not in the SP SDK.** |
| 49 | 48 | `CBaseEntity *FindEntityGenericNearest( const char *szName, const Vector &vecSrc, float flRadius, CBaseEntity *pSearchingEntity = NULL, CBaseEntity *pActivator = NULL, CBaseEntity *pCaller = NULL )` | **Not in the SP SDK.** |
| 50 | 49 | `CBaseEntity *FindEntityNearestFacing( const Vector &origin, const Vector &facing, float threshold )` | **Not in the SP SDK.** |
| 51 | 50 | `CBaseEntity *FindEntityClassNearestFacing( const Vector &origin, const Vector &facing, float threshold, char *classname )` | **Not in the SP SDK.** |
| 52 | 51 | `CBaseEntity *FindEntityProcedural( const char *szName, CBaseEntity *pSearchingEntity = NULL, CBaseEntity *pActivator = NULL, CBaseEntity *pCaller = NULL )` | **Not in the SP SDK.** |

## IServerTools001

Interface from engine to tools for manipulating entities

- **Version name:** `VSERVERTOOLS001`
- **Declared in:** [public/toolframework/itoolentity.h](../../public/toolframework/itoolentity.h#L173)
- **Provided by:** `CServerTools` in [game/server/entity_tools_server.cpp](../../game/server/entity_tools_server.cpp#L86)
- **Another name for:** `IServerTools`

Same functions as [IServerTools](#iservertools).

## IServerTools002

Interface from engine to tools for manipulating entities

- **Version name:** `VSERVERTOOLS002`
- **Declared in:** [public/toolframework/itoolentity.h](../../public/toolframework/itoolentity.h#L173)
- **Provided by:** `CServerTools` in [game/server/entity_tools_server.cpp](../../game/server/entity_tools_server.cpp#L87)
- **Another name for:** `IServerTools`

Same functions as [IServerTools](#iservertools).
