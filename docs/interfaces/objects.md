# Objects

Interfaces without a version name. You get one by calling a function on another interface. [Back to the index](README.md).

## IAchievement

- **Returned by:** `IAchievementMgr::GetAchievementByIndex()`
- **Declared in:** [public/iachievementmgr.h](../../public/iachievementmgr.h#L18)

| # | Function | Notes |
|--:|---|---|
| 0 | `int GetAchievementID()` |  |
| 1 | `const char *GetName()` |  |
| 2 | `int GetFlags()` |  |
| 3 | `int GetGoal()` |  |
| 4 | `int GetCount()` |  |
| 5 | `bool IsAchieved()` |  |
| 6 | `int GetPointValue()` |  |
| 7 | `bool ShouldSaveWithGame()` |  |
| 8 | `bool ShouldHideUntilAchieved()` |  |
| 9 | `bool ShouldShowOnHUD()` |  |
| 10 | `void SetShowOnHUD( bool bShow )` |  |

## IAchievementMgr

- **Returned by:** `IVEngineClient::GetAchievementMgr()`
- **Declared in:** [public/iachievementmgr.h](../../public/iachievementmgr.h#L35)

| # | Function | Notes |
|--:|---|---|
| 0 | `IAchievement* GetAchievementByIndex( int index )` |  |
| 1 | `CBaseAchievement* GetAchievementByID ( int id )` |  |
| 2 | `int GetAchievementCount()` |  |
| 3 | `void InitializeAchievements()` |  |
| 4 | `void AwardAchievement( int iAchievementID )` |  |
| 5 | `void OnMapEvent( const char *pchEventName )` |  |
| 6 | `void DownloadUserData()` |  |
| 7 | `void EnsureGlobalStateLoaded()` |  |
| 8 | `void SaveGlobalStateIfDirty( bool bAsync )` |  |
| 9 | `bool HasAchieved( const char *pchName )` |  |
| 10 | `bool WereCheatsEverOn()` |  |

## IAudioStream

- **Returned by:** `IVAudio::CreateMP3StreamDecoder()`
- **Declared in:** [public/vaudio/ivaudio.h](../../public/vaudio/ivaudio.h#L27)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IAudioStream()` |  |
| 2 | 1 | `int Decode( void *pBuffer, unsigned int bufferSize )` | Decode another bufferSize output bytes from the stream returns number of bytes decoded |
| 3 | 2 | `int GetOutputBits()` | output sampling bits (8/16) |
| 4 | 3 | `int GetOutputRate()` | output sampling rate in Hz |
| 5 | 4 | `int GetOutputChannels()` | output channels (1=mono,2=stereo) |
| 6 | 5 | `unsigned int GetPosition()` | seek |
| 7 | 6 | `void SetPosition( unsigned int position )` | NOTE: BUGBUG: Only supports seeking forward currently! |

## IBorder

Interface to panel borders Borders have a close relationship with panels They are the edges of the panel.

- **Returned by:** `IScheme::GetBorder()`
- **Declared in:** [public/vgui/IBorder.h](../../public/vgui/IBorder.h#L29)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBorder()` |  |
| 2 | 3 | `void Paint(VPANEL panel)` |  |
| 3 | 2 | `void Paint(int x0, int y0, int x1, int y1)` |  |
| 4 | 1 | `void Paint(int x0, int y0, int x1, int y1, int breakSide, int breakStart, int breakStop)` |  |
| 5 | 4 | `void SetInset(int left, int top, int right, int bottom)` |  |
| 6 | 5 | `void GetInset(int &left, int &top, int &right, int &bottom)` |  |
| 7 | 6 | `void ApplySchemeSettings(IScheme *pScheme, KeyValues *inResourceData)` |  |
| 8 | 7 | `const char *GetName()` |  |
| 9 | 8 | `void SetName(const char *name)` |  |
| 10 | 9 | `backgroundtype_e GetBackgroundType()` |  |
| 11 | 10 | `bool PaintFirst( void )` |  |

## IBotController

- **Returned by:** `IBotManager::GetBotController()`
- **Declared in:** [public/game/server/iplayerinfo.h](../../public/game/server/iplayerinfo.h#L164)

| # | Function | Notes |
|--:|---|---|
| 0 | `void SetAbsOrigin( Vector & vec )` |  |
| 1 | `void SetAbsAngles( QAngle & ang )` |  |
| 2 | `void SetLocalOrigin( const Vector& origin )` |  |
| 3 | `const Vector GetLocalOrigin( void )` |  |
| 4 | `void SetLocalAngles( const QAngle& angles )` |  |
| 5 | `const QAngle GetLocalAngles( void )` |  |
| 6 | `void RemoveAllItems( bool removeSuit )` | strip them of weapons, etc |
| 7 | `void SetActiveWeapon( const char *WeaponName )` | give them a weapon |
| 8 | `bool IsEFlagSet( int nEFlagMask )` | check various effect flags |
| 9 | `void RunPlayerMove( CBotCmd *ucmd )` |  |

## ICallQueue

- **Returned by:** `IMatRenderContext::GetCallQueue()`
- **Declared in:** [public/tier1/callqueue.h](../../public/tier1/callqueue.h#L189)

| # | Function | Notes |
|--:|---|---|
| 0 | `void QueueFunctorInternal( CFunctor *pFunctor )` |  |

## IClient

- **Returned by:** `IServer::GetClient()`
- **Declared in:** [public/iclient.h](../../public/iclient.h#L20)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~INetChannelHandler( void )` | From `INetChannelHandler`. |
| 2 | 1 | `void ConnectionStart(INetChannel *chan)` | From `INetChannelHandler`. called first time network channel is established |
| 3 | 2 | `void ConnectionClosing(const char *reason)` | From `INetChannelHandler`. network channel is being closed by remote site |
| 4 | 3 | `void ConnectionCrashed(const char *reason)` | From `INetChannelHandler`. network error occured |
| 5 | 4 | `void PacketStart(int incoming_sequence, int outgoing_acknowledged)` | From `INetChannelHandler`. called each time a new packet arrived |
| 6 | 5 | `void PacketEnd( void )` | From `INetChannelHandler`. all messages has been parsed |
| 7 | 6 | `void FileRequested(const char *fileName, unsigned int transferID )` | From `INetChannelHandler`. other side request a file for download |
| 8 | 7 | `void FileReceived(const char *fileName, unsigned int transferID )` | From `INetChannelHandler`. we received a file |
| 9 | 8 | `void FileDenied(const char *fileName, unsigned int transferID )` | From `INetChannelHandler`. a file request was denied by other side |
| 10 | 9 | `void FileSent(const char *fileName, unsigned int transferID )` | From `INetChannelHandler`. we sent a file |
| 11 | 10 | `void Connect(const char * szName, int nUserID, INetChannel *pNetChannel, bool bFakePlayer, int clientChallenge )` | connect client |
| 12 | 11 | `void Inactivate( void )` | set the client in a pending state waiting for a new game |
| 13 | 12 | `void Reconnect( void )` | froce reconnect |
| 14 | 13 | `void Disconnect( PRINTF_FORMAT_STRING const char *reason, ... )` | disconnects a client with a given reason |
| 15 | 14 | `int GetPlayerSlot() const` | returns client slot (usually entity number-1) |
| 16 | 15 | `int GetUserID() const` | unique ID on this server |
| 17 | 16 | `const USERID_t GetNetworkID() const` | network wide ID |
| 18 | 17 | `const char *GetClientName() const` | returns client name |
| 19 | 18 | `INetChannel *GetNetChannel()` | returns client netchannel |
| 20 | 19 | `IServer *GetServer()` | returns the object server the client belongs to |
| 21 | 20 | `const char *GetUserSetting(const char *cvar) const` | returns a clients FCVAR_USERINFO setting |
| 22 | 21 | `const char *GetNetworkIDString() const` | returns a human readable representation of the network id |
| 23 | 22 | `void SetRate( int nRate, bool bForce )` | set/get client data rate in bytes/second |
| 24 | 23 | `int GetRate( void ) const` |  |
| 25 | 24 | `void SetUpdateRate( int nUpdateRate, bool bForce )` | set/get updates/second rate |
| 26 | 25 | `int GetUpdateRate( void ) const` |  |
| 27 | 26 | `void Clear( void )` | clear complete object & free all memory |
| 28 | 27 | `int GetMaxAckTickCount() const` | returns the highest world tick number acknowledge by client |
| 29 | 28 | `bool ExecuteStringCommand( const char *s )` | execute a client command |
| 30 | 29 | `bool SendNetMsg(INetMessage &msg, bool bForceReliable = false)` | send client a network message |
| 31 | 30 | `void ClientPrintf (PRINTF_FORMAT_STRING const char *fmt, ...)` | send client a text message |
| 32 | 31 | `bool IsConnected( void ) const` | client has established network channels, nothing else |
| 33 | 32 | `bool IsSpawned( void ) const` | client is downloading signon data |
| 34 | 33 | `bool IsActive( void ) const` | client active is ingame, receiving snapshots |
| 35 | 34 | `bool IsFakeClient( void ) const` | returns true, if client is not a real player |
| 36 | 35 | `bool IsHLTV( void ) const` | returns true, if client is a HLTV proxy |
| 37 | 36 | `bool IsReplay( void ) const` | **Added for Black Mesa.** returns true, if client is a Replay proxy |
| 38 | 37 | `bool IsHearingClient(int index) const` | returns true, if client hears this player |
| 39 | 38 | `bool IsProximityHearingClient(int index) const` | returns true, if client hears this player by proximity |
| 40 | 39 | `void SetMaxRoutablePayloadSize( int nMaxRoutablePayloadSize )` |  |

## IClientNetworkable

- **Returned by:** `IClientEntityList::GetClientNetworkable()`
- **Declared in:** [public/iclientnetworkable.h](../../public/iclientnetworkable.h#L44)

| # | Function | Notes |
|--:|---|---|
| 0 | `IClientUnknown* GetIClientUnknown()` |  |
| 1 | `void Release()` | Called by the engine when the server deletes the entity. |
| 2 | `ClientClass* GetClientClass()` | Supplied automatically by the IMPLEMENT_CLIENTCLASS macros. |
| 3 | `void NotifyShouldTransmit( ShouldTransmitState_t state )` | This tells the entity what the server says for ShouldTransmit on this entity. Note: This used to be EntityEnteredPVS/EntityRemainedInPVS/EntityLeftPVS. |
| 4 | `void OnPreDataChanged( DataUpdateType_t updateType )` |  |
| 5 | `void OnDataChanged( DataUpdateType_t updateType )` |  |
| 6 | `void PreDataUpdate( DataUpdateType_t updateType )` | Called when data is being updated across the network. Only low-level entities should need to know about these. |
| 7 | `void PostDataUpdate( DataUpdateType_t updateType )` |  |
| 8 | `bool IsDormant( void )` | Objects become dormant on the client if they leave the PVS on the server. |
| 9 | `int entindex( void ) const` | Ent Index is the server handle used to reference this entity. If the index is &lt; 0, that indicates the entity is not known to the server |
| 10 | `void ReceiveMessage( int classID, bf_read &msg )` | Server to client entity message received |
| 11 | `void* GetDataTableBasePtr()` | Get the base pointer to the networked data that GetClientClass->m_pRecvTable starts at. (This is usually just the "this" pointer). |
| 12 | `void SetDestroyedOnRecreateEntities( void )` | Tells the entity that it's about to be destroyed due to the client receiving an uncompressed update that's caused it to destroy all entities & recreate them. |
| 13 | `void OnDataUnchangedInPVS()` | **Not in the SP SDK.** |

## IClientReplayContext

- **Returned by:** `IReplaySystem::CL_GetContext()`
- **Declared in:** [common/replay/iclientreplaycontext.h](../../common/replay/iclientreplaycontext.h#L34)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `bool Init( CreateInterfaceFn fnCreateFactory )` | From `IReplayContext`. |
| 3 | 2 | `void Shutdown()` | From `IReplayContext`. |
| 4 | 3 | `void Think()` | From `IReplayContext`. |
| 5 | 4 | `bool IsInitialized() const` | From `IReplayContext`. |
| 6 | 5 | `const char *GetRelativeBaseDir() const` | From `IReplayContext`. Returns path to wherever the index .dmx lives relative to the game path, e.g. "replay\client\" |
| 7 | 6 | `const char *GetBaseDir() const` | From `IReplayContext`. Returns full directory to wherever the index .dmx lives, e.g. c:\program files (x86)\steam\steamapps\&lt;username>\team fortress 2\tf\replays\&lt;client\|server>\ -- NOTE: includes trailing slash |
| 8 | 7 | `const char *GetReplaySubDir() const` | From `IReplayContext`. Returns "client" or "server" |
| 9 | 8 | `IReplayErrorSystem *GetErrorSystem()` | From `IReplayContext`. |
| 10 | 9 | `IRecordingSessionManager *GetRecordingSessionManager()` | From `IReplayContext`. |
| 11 | 10 | `IRecordingSessionBlockManager *GetRecordingSessionBlockManager()` | From `IReplayContext`. |
| 12 | 11 | `IRecordingSession *GetRecordingSession( ReplayHandle_t hSession )` | From `IReplayContext`. |
| 13 | 12 | `CReplay *GetReplay( ReplayHandle_t hReplay )` | Shorthand to GetReplayManager()->GetReplay() |
| 14 | 13 | `IReplayManager *GetReplayManager()` |  |
| 15 | 14 | `IReplayMovieRenderer *GetMovieRenderer()` |  |
| 16 | 15 | `IReplayMovieManager *GetMovieManager()` |  |
| 17 | 16 | `IReplayScreenshotManager *GetScreenshotManager()` |  |
| 18 | 17 | `IReplayPerformanceManager *GetPerformanceManager()` |  |
| 19 | 18 | `IReplayPerformanceController *GetPerformanceController()` |  |
| 20 | 19 | `IReplayRenderQueue *GetRenderQueue()` |  |
| 21 | 20 | `void SetMovieRenderer( IReplayMovieRenderer *pRenderer )` | Set to be the panel that renders replay movies, or NULL when nothing is rendering |
| 22 | 21 | `void OnSignonStateFull()` |  |
| 23 | 22 | `void OnClientSideDisconnect()` | Called when client disconnects |
| 24 | 23 | `void PlayReplay( ReplayHandle_t hReplay, int iPerformance, bool bPlaySound )` | Play the given replay, from spawn tick to death tick |
| 25 | 24 | `bool ReconstructReplayIfNecessary( CReplay *pReplay )` |  |
| 26 | 25 | `void OnPlayerSpawn()` | Called on the client when player is spawned |
| 27 | 26 | `void OnPlayerClassChanged()` | Called when the player's class changes - we use this instead of an event for immediacy |
| 28 | 27 | `void GetPlaybackTimes( float &flOutTime, float &flOutLength, const CReplay *pReplay, const CReplayPerformance *pPerformance )` | Calculate the current time and length of a replay or performance - takes in tick and out tick into account for performances - flCurTime should be gpGlobals->curtime. pPerformance can be NULL. |
| 29 | 28 | `uint64 GetServerSessionId( ReplayHandle_t hReplay )` |  |

## ICollideable

- **Returned by:** `IEngineTrace::GetCollideable()`
- **Declared in:** [public/engine/ICollideable.h](../../public/engine/ICollideable.h#L27)

| # | Function | Notes |
|--:|---|---|
| 0 | `IHandleEntity *GetEntityHandle()` |  |
| 1 | `const Vector& OBBMinsPreScaled() const` | These methods return the bounds of an OBB measured in "collision" space which can be retreived through the CollisionToWorldTransform or GetCollisionOrigin/GetCollisionAngles methods |
| 2 | `const Vector& OBBMaxsPreScaled() const` |  |
| 3 | `const Vector& OBBMins() const` |  |
| 4 | `const Vector& OBBMaxs() const` |  |
| 5 | `void WorldSpaceTriggerBounds( Vector *pVecWorldMins, Vector *pVecWorldMaxs ) const` | Returns the bounds of a world-space box used when the collideable is being traced against as a trigger. It's only valid to call these methods if the solid flags have the FSOLID_USE_TRIGGER_BOUNDS flag set. |
| 6 | `bool TestCollision( const Ray_t &ray, unsigned int fContentsMask, trace_t& tr )` | custom collision test |
| 7 | `bool TestHitboxes( const Ray_t &ray, unsigned int fContentsMask, trace_t& tr )` | Perform hitbox test, returns true *if hitboxes were tested at all*!! |
| 8 | `int GetCollisionModelIndex()` | Returns the BRUSH model index if this is a brush model. Otherwise, returns -1. |
| 9 | `const model_t* GetCollisionModel()` | Return the model, if it's a studio model. |
| 10 | `const Vector& GetCollisionOrigin() const` | Get angles and origin. |
| 11 | `const QAngle& GetCollisionAngles() const` |  |
| 12 | `const matrix3x4_t& CollisionToWorldTransform() const` |  |
| 13 | `SolidType_t GetSolid() const` | Return a SOLID_ define. |
| 14 | `int GetSolidFlags() const` |  |
| 15 | `IClientUnknown* GetIClientUnknown()` | Gets at the containing class... |
| 16 | `int GetCollisionGroup() const` | We can filter out collisions based on collision group |
| 17 | `void WorldSpaceSurroundingBounds( Vector *pVecMins, Vector *pVecMaxs )` | Returns a world-aligned box guaranteed to surround *everything* in the collision representation Note that this will surround hitboxes, trigger bounds, physics. It may or may not be a tight-fitting box and its volume may suddenly change |
| 18 | `bool ShouldTouchTrigger( int triggerSolidFlags ) const` |  |
| 19 | `const matrix3x4_t *GetRootParentToWorldTransform() const` | returns NULL unless this collideable has specified FSOLID_ROOT_PARENT_ALIGNED |
| 20 | `uint GetRequiredTriggerFlags() const` | **Added for Black Mesa.** Returns the trigger flags this collideable requires of a trigger to touch it |
| 21 | `IPhysicsObject *GetVPhysicsObject() const` | **Added for Black Mesa.** Returns the physics object associated with this collideable, if any |

## ICollisionQuery

this can be used to post-process a collision model

- **Returned by:** `IPhysicsCollision::CreateQueryModel()`
- **Declared in:** [public/vphysics_interface.h](../../public/vphysics_interface.h#L304)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~ICollisionQuery()` |  |
| 2 | 1 | `int ConvexCount( void )` | number of convex pieces in the whole solid |
| 3 | 2 | `int TriangleCount( int convexIndex )` | triangle count for this convex piece |
| 4 | 3 | `unsigned int GetGameData( int convexIndex )` | get the stored game data |
| 5 | 4 | `void GetTriangleVerts( int convexIndex, int triangleIndex, Vector *verts )` | Gets the triangle's verts to an array |
| 6 | 5 | `void SetTriangleVerts( int convexIndex, int triangleIndex, const Vector *verts )` | UNDONE: This doesn't work!!! |
| 7 | 6 | `int GetTriangleMaterialIndex( int convexIndex, int triangleIndex )` | returns the 7-bit material index |
| 8 | 7 | `void SetTriangleMaterialIndex( int convexIndex, int triangleIndex, int index7bits )` | sets a 7-bit material index for this triangle |

## ICVarIteratorInternal

internals for ICVarIterator

- **Returned by:** `ICvar::FactoryInternalIterator()`
- **Declared in:** [public/icvar.h](../../public/icvar.h#L147)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~ICVarIteratorInternal()` |  |
| 2 | 1 | `void SetFirst( void )` |  |
| 3 | 2 | `void Next( void )` |  |
| 4 | 3 | `bool IsValid( void )` |  |
| 5 | 4 | `ConCommandBase *Get( void )` |  |

## IDataCacheSection

IDataCacheSection Implements a sub-section of the global cache. Subsections are areas of the cache with thier own memory constraints and common management.

- **Returned by:** `IDataCache::AddSection()`
- **Declared in:** [public/datacache/idatacache.h](../../public/datacache/idatacache.h#L178)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IDataCacheSection()` |  |
| 2 | 1 | `IDataCache *GetSharedCache()` |  |
| 3 | 2 | `const char *GetName()` |  |
| 4 | 3 | `void SetLimits( const DataCacheLimits_t &limits )` | Controls cache size & options |
| 5 | 4 | `void SetOptions( unsigned options )` |  |
| 6 | 5 | `void GetStatus( DataCacheStatus_t *pStatus, DataCacheLimits_t *pLimits = NULL )` | Get the current state of the section |
| 7 | 6 | `void EnsureCapacity( unsigned nBytes, unsigned nItems = 1 )` | Add an item to the cache. Purges old items if over budget, returns false if item was already in cache. |
| 8 | 7 | `bool Add( DataCacheClientID_t clientId, const void *pItemData, unsigned size, DataCacheHandle_t *pHandle )` | Add an item to the cache. Purges old items if over budget, returns false if item was already in cache. |
| 9 | 8 | `DataCacheHandle_t Find( DataCacheClientID_t clientId )` | Finds an item in the cache, returns NULL if item is not in cache. Not a cheap operation if section not configured for fast find. |
| 10 | 9 | `DataCacheRemoveResult_t Remove( DataCacheHandle_t handle, const void **ppItemData, unsigned *pItemSize = NULL, bool bNotify = false )` | Get an item out of the cache and remove it. No callbacks are executed unless explicity specified. |
| 11 | 10 | `bool IsPresent( DataCacheHandle_t handle )` | Returns if the data is currently in memory, but does *not* change its location in the LRU |
| 12 | 11 | `void *Lock( DataCacheHandle_t handle )` | Lock an item in the cache, returns NULL if item is not in the cache. |
| 13 | 12 | `int Unlock( DataCacheHandle_t handle )` | Unlock a previous lock. |
| 14 | 13 | `void *Get( DataCacheHandle_t handle, bool bFrameLock = false )` | Get an item without locking it, returns NULL if item is not in the cache. Use with care! |
| 15 | 14 | `void *GetNoTouch( DataCacheHandle_t handle, bool bFrameLock = false )` |  |
| 16 | 15 | `int BeginFrameLocking()` | "Frame locking" (not game frame). A crude way to manage locks over relatively short periods. Does not affect normal locks/unlocks |
| 17 | 16 | `bool IsFrameLocking()` |  |
| 18 | 17 | `void *FrameLock( DataCacheHandle_t handle )` |  |
| 19 | 18 | `int EndFrameLocking()` |  |
| 20 | 19 | `int *GetFrameUnlockCounterPtr()` |  |
| 21 | 20 | `int GetLockCount( DataCacheHandle_t handle )` | Lock management, not for the feint of heart |
| 22 | 21 | `int BreakLock( DataCacheHandle_t handle )` |  |
| 23 | 22 | `bool Touch( DataCacheHandle_t handle )` | Explicitly mark an item as "recently used" |
| 24 | 23 | `bool Age( DataCacheHandle_t handle )` | Explicitly mark an item as "least recently used". |
| 25 | 24 | `unsigned Flush( bool bUnlockedOnly = true, bool bNotify = true )` | Empty the cache. Returns bytes released, will remove locked items if force specified |
| 26 | 25 | `unsigned Purge( unsigned nBytes )` | Dump the oldest items to free the specified amount of memory. Returns amount actually freed |
| 27 | 26 | `void OutputReport( DataCacheReportType_t reportType = DC_SUMMARY_REPORT )` | Output the state of the section |
| 28 | 27 | `void UpdateSize( DataCacheHandle_t handle, unsigned int nNewSize )` | Updates the size used by a specific item (locks the item, kicks other items out to make room as necessary, unlocks the item). |
| 29 | 28 | `void LockMutex()` | Access to the mutex. More explicit control during get-then-lock sequences to ensure object stays valid during "then" |
| 30 | 29 | `void UnlockMutex()` |  |
| 31 | 30 | `bool AddEx( DataCacheClientID_t clientId, const void *pItemData, unsigned size, unsigned flags, DataCacheHandle_t *pHandle )` | Add an item to the cache. Purges old items if over budget, returns false if item was already in cache. |

## IEngineMixerChannel

- **Returned by:** `IEngineMixerClient::GetChannel()`
- **Declared in:** [public/engine/IEngineMixer.h](../../public/engine/IEngineMixer.h#L15)
- **New in Black Mesa**

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IEngineMixerChannel()` |  |
| – | 1 | `int GetPosition()` | The client scales position / sample count by the duration in seconds. |
| 2 | – | `int GetSamplePosition()` |  |
| 3 | 2 | `int GetSampleCount()` |  |
| – | 3 | `float GetDuration()` |  |
| 4 | – | `float GetPlaybackRate()` |  |
| 5 | 4 | `int GetSampleRate()` |  |
| 6 | 5 | `bool IsValid()` |  |

## IGameEvent

- **Returned by:** `IGameEventManager2::CreateEvent()`
- **Declared in:** [public/igameevents.h](../../public/igameevents.h#L65)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IGameEvent()` |  |
| 2 | 1 | `const char *GetName() const` | get event name |
| 3 | 2 | `bool IsReliable() const` | if event handled reliable |
| 4 | 3 | `bool IsLocal() const` | if event is never networked |
| 5 | 4 | `bool IsEmpty(const char *keyName = NULL)` | check if data field exists |
| 6 | 5 | `bool GetBool( const char *keyName = NULL, bool defaultValue = false )` | Data access |
| 7 | 6 | `int GetInt( const char *keyName = NULL, int defaultValue = 0 )` |  |
| 8 | 7 | `float GetFloat( const char *keyName = NULL, float defaultValue = 0.0f )` |  |
| 9 | 8 | `const char *GetString( const char *keyName = NULL, const char *defaultValue = "" )` |  |
| 10 | 9 | `void SetBool( const char *keyName, bool value )` |  |
| 11 | 10 | `void SetInt( const char *keyName, int value )` |  |
| 12 | 11 | `void SetFloat( const char *keyName, float value )` |  |
| 13 | 12 | `void SetString( const char *keyName, const char *value )` |  |

## IHLTVServer

- **Returned by:** `IHLTVDirector::GetHLTVServer()`
- **Declared in:** [public/ihltv.h](../../public/ihltv.h#L28)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `IServer *GetBaseServer( void )` | get HLTV base server interface |
| 3 | 2 | `IHLTVDirector *GetDirector( void )` | get director interface |
| 4 | 3 | `int GetHLTVSlot( void )` | return entity index-1 of HLTV in game |
| 5 | 4 | `float GetOnlineTime( void )` | seconds since broadcast started |
| 6 | 5 | `void GetLocalStats( int &proxies, int &slots, int &specs )` |  |
| 7 | 6 | `void GetGlobalStats( int &proxies, int &slots, int &specs )` |  |
| 8 | 7 | `const netadr_s *GetRelayAddress( void )` | returns relay address |
| 9 | 8 | `bool IsMasterProxy( void )` | true, if this is the HLTV master proxy |
| 10 | 9 | `bool IsDemoPlayback( void )` | true if this is a HLTV demo |
| 11 | 10 | `void BroadcastEvent(IGameEvent *event)` | send a director command to all specs |

## IImage

Interface to drawing an image

- **Returned by:** `ISchemeManager::GetImage()`
- **Declared in:** [public/vgui/IImage.h](../../public/vgui/IImage.h#L35)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `void Paint()` |  |
| 1 | 1 | `void SetPos(int x, int y)` | Set the position of the image |
| 2 | 2 | `void GetContentSize(int &wide, int &tall)` | Gets the size of the content |
| 3 | 3 | `void GetSize(int &wide, int &tall)` | Get the size the image will actually draw in (usually defaults to the content size) |
| 4 | 4 | `void SetSize(int wide, int tall)` | Sets the size of the image |
| 5 | 5 | `void SetColor(Color col)` | Set the draw color |
| 6 | 6 | `~IImage()` |  |
| 8 | 7 | `bool Evict()` | not for general purpose use evicts the underlying image from memory if refcounts permit, otherwise ignored returns true if eviction occurred, otherwise false |
| 9 | 8 | `int GetNumFrames()` |  |
| 10 | 9 | `void SetFrame( int nFrame )` |  |
| 11 | 10 | `HTexture GetID()` |  |
| 12 | 11 | `void SetRotation( int iRotation )` |  |

## IIndexBuffer

- **Returned by:** `IShaderDevice::CreateIndexBuffer()`
- **Declared in:** [public/materialsystem/imesh.h](../../public/materialsystem/imesh.h#L276)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IIndexBuffer()` |  |
| 2 | 1 | `int IndexCount() const` | NOTE: The following two methods are only valid for static index buffers Returns the number of indices and the format of the index buffer |
| 3 | 2 | `MaterialIndexFormat_t IndexFormat() const` |  |
| 4 | 3 | `bool IsDynamic() const` | Is this index buffer dynamic? |
| 5 | 4 | `void BeginCastBuffer( MaterialIndexFormat_t format )` | NOTE: For dynamic index buffers only! Casts the memory of the dynamic index buffer to the appropriate type |
| 6 | 5 | `void EndCastBuffer()` |  |
| 7 | 6 | `int GetRoomRemaining() const` | Returns the number of indices that can still be written into the buffer |
| 8 | 7 | `bool Lock( int nMaxIndexCount, bool bAppend, IndexDesc_t &desc )` | Locks, unlocks the index buffer |
| 9 | 8 | `void Unlock( int nWrittenIndexCount, IndexDesc_t &desc )` |  |
| 10 | 9 | `void ModifyBegin( bool bReadOnly, int nFirstIndex, int nIndexCount, IndexDesc_t& desc )` | FIXME: Remove this!! Locks, unlocks the index buffer for modify |
| 11 | 10 | `void ModifyEnd( IndexDesc_t& desc )` |  |
| 12 | 11 | `void Spew( int nIndexCount, const IndexDesc_t &desc )` | Spews the mesh data |
| 13 | 12 | `void ValidateData( int nIndexCount, const IndexDesc_t &desc )` | Ensures the data in the index buffer is valid |

## IMaterial

material interface

- **Returned by:** `IMaterialProxy::GetMaterial()`
- **Declared in:** [public/materialsystem/imaterial.h](../../public/materialsystem/imaterial.h#L451)

| # | Function | Notes |
|--:|---|---|
| 0 | `const char * GetName() const` |  |
| 1 | `const char * GetTextureGroupName() const` |  |
| 2 | `PreviewImageRetVal_t GetPreviewImageProperties( int *width, int *height, ImageFormat *imageFormat, bool* isTranslucent ) const` | Get the preferred size/bitDepth of a preview image of a material. This is the sort of image that you would use for a thumbnail view of a material, or in WorldCraft until it uses materials to render. separate this for the tools maybe |
| 3 | `PreviewImageRetVal_t GetPreviewImage( unsigned char *data, int width, int height, ImageFormat imageFormat ) const` | Get a preview image at the specified width/height and bitDepth. Will do resampling if necessary.(not yet!!! :) ) Will do color format conversion. (works now.) |
| 4 | `int GetMappingWidth( )` |  |
| 5 | `int GetMappingHeight( )` |  |
| 6 | `int GetNumAnimationFrames( )` |  |
| 7 | `bool InMaterialPage( void )` | For material subrects (material pages). Offset(u,v) and scale(u,v) are normalized to texture. |
| 8 | `void GetMaterialOffset( float *pOffset )` |  |
| 9 | `void GetMaterialScale( float *pScale )` |  |
| 10 | `IMaterial *GetMaterialPage( void )` |  |
| 11 | `IMaterialVar * FindVar( const char *varName, bool *found, bool complain = true )` | find a vmt variable. This is how game code affects how a material is rendered. The game code must know about the params that are used by the shader for the material that it is trying to affect. |
| 12 | `void IncrementReferenceCount( void )` | The user never allocates or deallocates materials. Reference counting is used instead. Garbage collection is done upon a call to IMaterialSystem::UncacheUnusedMaterials. |
| 13 | `void DecrementReferenceCount( void )` |  |
| 14 | `int GetEnumerationID( void ) const` | Each material is assigned a number that groups it with like materials for sorting in the application. |
| 15 | `void GetLowResColorSample( float s, float t, float *color ) const` |  |
| 16 | `void RecomputeStateSnapshots()` | This computes the state snapshots for this material |
| 17 | `bool IsTranslucent()` | Are we translucent? |
| 18 | `void IncrementTranslucencyCount()` | **Added for Black Mesa.** |
| 19 | `void DecrementTranslucencyCount()` | **Added for Black Mesa.** |
| 20 | `bool IsAlphaTested()` | Are we alphatested? |
| 21 | `bool IsVertexLit()` | Are we vertex lit? |
| 22 | `VertexFormat_t GetVertexFormat() const` | Gets the vertex format |
| 23 | `bool HasProxy( void ) const` | returns true if this material uses a material proxy |
| 24 | `bool UsesEnvCubemap( void )` |  |
| 25 | `bool NeedsTangentSpace( void )` |  |
| 26 | `bool NeedsPowerOfTwoFrameBufferTexture( bool bCheckSpecificToThisFrame = true )` |  |
| 27 | `bool NeedsFullFrameBufferTexture( bool bCheckSpecificToThisFrame = true )` |  |
| 28 | `bool NeedsSoftwareSkinning( void )` | returns true if the shader doesn't do skinning itself and requires the data that is sent to it to be preskinned. |
| 29 | `void AlphaModulate( float alpha )` | Apply constant color or alpha modulation |
| 30 | `void ColorModulate( float r, float g, float b )` |  |
| 31 | `void SetMaterialVarFlag( MaterialVarFlags_t flag, bool on )` | Material Var flags... |
| 32 | `bool GetMaterialVarFlag( MaterialVarFlags_t flag ) const` |  |
| 33 | `void GetReflectivity( Vector& reflect )` | Gets material reflectivity |
| 34 | `bool GetPropertyFlag( MaterialPropertyTypes_t type )` | Gets material property flags |
| 35 | `bool IsTwoSided()` | Is the material visible from both sides? |
| 36 | `void SetShader( const char *pShaderName )` | Sets the shader associated with the material |
| 37 | `int GetNumPasses( void )` | Can't be const because the material might have to precache itself. |
| 38 | `int GetTextureMemoryBytes( void )` | Can't be const because the material might have to precache itself. |
| 39 | `void Refresh()` | Meant to be used with materials created using CreateMaterial It updates the materials to reflect the current values stored in the material vars |
| 40 | `bool NeedsLightmapBlendAlpha( void )` | GR - returns true is material uses lightmap alpha for blending |
| 41 | `bool NeedsSoftwareLighting( void )` | returns true if the shader doesn't do lighting itself and requires the data that is sent to it to be prelighted |
| 42 | `int ShaderParamCount() const` | Gets at the shader parameters |
| 43 | `IMaterialVar **GetShaderParams( void )` |  |
| 44 | `bool IsErrorMaterial() const` | Returns true if this is the error material you get back from IMaterialSystem::FindMaterial if the material can't be found. |
| 45 | `void SetUseFixedFunctionBakedLighting( bool bEnable )` |  |
| 46 | `float GetAlphaModulation()` | Gets the current alpha modulation |
| 47 | `void GetColorModulation( float *r, float *g, float *b )` |  |
| 48 | `MorphFormat_t GetMorphFormat() const` | Gets the morph format |
| 49 | `IMaterialVar * FindVarFast( char const *pVarName, unsigned int *pToken )` | fast find that stores the index of the found var in the string table in local cache |
| 50 | `void SetShaderAndParams( KeyValues *pKeyValues )` | Sets new VMT shader parameters for the material |
| 51 | `const char * GetShaderName() const` |  |
| 52 | `void DeleteIfUnreferenced()` |  |
| 53 | `bool IsSpriteCard()` |  |
| 54 | `void CallBindProxy( void *proxyData )` |  |
| 55 | `IMaterial *CheckProxyReplacement( void *proxyData )` |  |
| 56 | `void RefreshPreservingMaterialVars()` |  |
| 57 | `bool WasReloadedFromWhitelist()` |  |
| 58 | `bool IsPrecached() const` |  |

## IMaterialProxyFactory

- **Returned by:** `IMaterialSystem::GetMaterialProxyFactory()`
- **Declared in:** [public/materialsystem/imaterialproxyfactory.h](../../public/materialsystem/imaterialproxyfactory.h#L18)

| # | Function | Notes |
|--:|---|---|
| 0 | `IMaterialProxy *CreateProxy( const char *proxyName )` |  |
| 1 | `void DeleteProxy( IMaterialProxy *pProxy )` |  |

## IMaterialVar

- **Returned by:** `IMaterial::FindVar()`
- **Declared in:** [public/materialsystem/imaterialvar.h](../../public/materialsystem/imaterialvar.h#L49)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `bool GetLocalParallaxCubemapVolume( Vector &origin, Vector &mins, Vector &maxs ) const` | **Added for Black Mesa.** Parallax-corrected cubemap volume of this var's texture (cubemap vars only) |
| 1 | 1 | `ITexture *GetTextureValue( void )` |  |
| 2 | 2 | `char const * GetName( void ) const` |  |
| 3 | 3 | `MaterialVarSym_t GetNameAsSymbol() const` |  |
| 4 | 4 | `void SetFloatValue( float val )` |  |
| 5 | 5 | `void SetIntValue( int val )` |  |
| 6 | 6 | `void SetStringValue( char const *val )` |  |
| 7 | 7 | `char const * GetStringValue( void ) const` |  |
| 8 | 8 | `void SetFourCCValue( FourCC type, void *pData )` | Use FourCC values to pass app-defined data structures between the proxy and the shader. The shader should ignore the data if its FourCC type not correct. |
| 9 | 9 | `void GetFourCCValue( FourCC *type, void **ppData )` |  |
| 10 | 13 | `void SetVecValue( float const* val, int numcomps )` | Vec (dim 2-4) |
| 11 | 12 | `void SetVecValue( float x, float y )` |  |
| 12 | 11 | `void SetVecValue( float x, float y, float z )` |  |
| 13 | 10 | `void SetVecValue( float x, float y, float z, float w )` |  |
| 14 | 14 | `void GetLinearVecValue( float *val, int numcomps ) const` |  |
| 15 | 15 | `void SetTextureValue( ITexture * )` | revisit: is this a good interface for textures? |
| 16 | 16 | `IMaterial * GetMaterialValue( void )` |  |
| 17 | 17 | `void SetMaterialValue( IMaterial * )` |  |
| 18 | 18 | `bool IsDefined() const` |  |
| 19 | 19 | `void SetUndefined()` |  |
| 20 | 20 | `void SetMatrixValue( VMatrix const& matrix )` | Matrix |
| 21 | 21 | `const VMatrix &GetMatrixValue( )` |  |
| 22 | 22 | `bool MatrixIsIdentity() const` |  |
| 23 | 23 | `void CopyFrom( IMaterialVar *pMaterialVar )` | Copy.... |
| 24 | 24 | `void SetValueAutodetectType( char const *val )` |  |
| 25 | 25 | `IMaterial * GetOwningMaterial()` |  |
| 26 | 26 | `void SetVecComponentValue( float fVal, int nComponent )` | set just 1 component |
| 27 | 27 | `int GetIntValueInternal( void ) const` |  |
| 28 | 28 | `float GetFloatValueInternal( void ) const` |  |
| 29 | 30 | `float const* GetVecValueInternal( ) const` |  |
| 30 | 29 | `void GetVecValueInternal( float *val, int numcomps ) const` |  |
| 31 | 31 | `int VectorSizeInternal() const` |  |

## IMatRenderContext

- **Returned by:** `IMaterialSystem::GetRenderContext()`
- **Declared in:** [public/materialsystem/imaterialsystem.h](../../public/materialsystem/imaterialsystem.h#L1373)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `int AddRef()` | From `IRefCounted`. |
| 1 | 1 | `int Release()` | From `IRefCounted`. |
| 2 | 2 | `void BeginRender()` |  |
| 3 | 3 | `void EndRender()` |  |
| 4 | 4 | `void Flush( bool flushHardware = false )` |  |
| 5 | 5 | `void BindLocalCubemap( ITexture *pTexture, const Vector &vecOrigin = Vector( -32768.0f, -32768.0f, -32768.0f ) )` | **Changed for Black Mesa.** |
| 6 | 6 | `void SetRenderTarget( ITexture *pTexture )` | pass in an ITexture (that is build with "rendertarget" "1") or pass in NULL for the regular backbuffer. |
| 7 | 7 | `ITexture * GetRenderTarget( void )` |  |
| 8 | 8 | `void GetRenderTargetDimensions( int &width, int &height) const` |  |
| 9 | 9 | `void Bind( IMaterial *material, void *proxyData = 0 )` | Bind a material is current for rendering. |
| 10 | 10 | `void BindLightmapPage( int lightmapPageID )` | Bind a lightmap page current for rendering. You only have to do this for materials that require lightmaps. |
| 11 | 11 | `void DepthRange( float zNear, float zFar )` | inputs are between 0 and 1 |
| 12 | 12 | `void ClearBuffers( bool bClearColor, bool bClearDepth, bool bClearStencil = false )` |  |
| 13 | 13 | `void ReadPixels( int x, int y, int width, int height, unsigned char *data, ImageFormat dstFormat )` | read to a unsigned char rgb image. |
| 14 | 14 | `void SetAmbientLight( float r, float g, float b )` | Sets lighting |
| 15 | 15 | `void SetLight( int lightNum, const LightDesc_t& desc )` |  |
| 16 | 16 | `void SetAmbientLightCube( Vector4D cube[6] )` | The faces of the cube are specified in the same order as cubemap textures |
| 17 | 17 | `void CopyRenderTargetToTexture( ITexture *pTexture )` | Blit the backbuffer to the framebuffer texture |
| 18 | 18 | `void SetFrameBufferCopyTexture( ITexture *pTexture, int textureIndex = 0 )` | Set the current texture that is a copy of the framebuffer. |
| 19 | 19 | `ITexture *GetFrameBufferCopyTexture( int textureIndex )` |  |
| 20 | 20 | `void MatrixMode( MaterialMatrixMode_t matrixMode )` | matrix api |
| 21 | 21 | `void PushMatrix( void )` |  |
| 22 | 22 | `void PopMatrix( void )` |  |
| 23 | 24 | `void LoadMatrix( VMatrix const& matrix )` |  |
| 24 | 23 | `void LoadMatrix( matrix3x4_t const& matrix )` |  |
| 25 | 26 | `void MultMatrix( VMatrix const& matrix )` |  |
| 26 | 25 | `void MultMatrix( matrix3x4_t const& matrix )` |  |
| 27 | 28 | `void MultMatrixLocal( VMatrix const& matrix )` |  |
| 28 | 27 | `void MultMatrixLocal( matrix3x4_t const& matrix )` |  |
| 29 | 30 | `void GetMatrix( MaterialMatrixMode_t matrixMode, VMatrix *matrix )` |  |
| 30 | 29 | `void GetMatrix( MaterialMatrixMode_t matrixMode, matrix3x4_t *matrix )` |  |
| 31 | 31 | `void LoadIdentity( void )` |  |
| 32 | 32 | `void Ortho( double left, double top, double right, double bottom, double zNear, double zFar )` |  |
| 33 | 33 | `void PerspectiveX( double fovx, double aspect, double zNear, double zFar )` |  |
| 34 | 34 | `void PickMatrix( int x, int y, int width, int height )` |  |
| 35 | 35 | `void Rotate( float angle, float x, float y, float z )` |  |
| 36 | 36 | `void Translate( float x, float y, float z )` |  |
| 37 | 37 | `void Scale( float x, float y, float z )` |  |
| 38 | 38 | `void Viewport( int x, int y, int width, int height )` | Sets/gets the viewport |
| 39 | 39 | `void GetViewport( int& x, int& y, int& width, int& height ) const` |  |
| 40 | 40 | `void CullMode( MaterialCullMode_t cullMode )` | The cull mode |
| 41 | 41 | `void SetHeightClipMode( MaterialHeightClipMode_t nHeightClipMode )` | This could easily be extended to a general user clip plane |
| 42 | 42 | `void SetHeightClipZ( float z )` | garymcthack : fog z is always used for heightclipz for now. |
| 43 | 43 | `void FogMode( MaterialFogMode_t fogMode )` | Fog methods... |
| 44 | 44 | `void FogStart( float fStart )` |  |
| 45 | 45 | `void FogEnd( float fEnd )` |  |
| 46 | 46 | `void SetFogZ( float fogZ )` |  |
| 47 | 47 | `MaterialFogMode_t GetFogMode( void )` |  |
| 48 | 48 | `void FogColor3f( float r, float g, float b )` |  |
| 49 | 49 | `void FogColor3fv( float const* rgb )` |  |
| 50 | 50 | `void FogColor3ub( unsigned char r, unsigned char g, unsigned char b )` |  |
| 51 | 51 | `void FogColor3ubv( unsigned char const* rgb )` |  |
| 52 | 52 | `void GetFogColor( unsigned char *rgb )` |  |
| 53 | 53 | `void SetNumBoneWeights( int numBones )` | Sets the number of bones for skinning |
| 54 | 54 | `IMesh* CreateStaticMesh( VertexFormat_t fmt, const char *pTextureBudgetGroup, IMaterial * pMaterial = NULL )` | Creates/destroys Mesh |
| 55 | 55 | `void DestroyStaticMesh( IMesh* mesh )` |  |
| 56 | 56 | `IMesh* GetDynamicMesh( bool buffered = true, IMesh* pVertexOverride = 0, IMesh* pIndexOverride = 0, IMaterial *pAutoBind = 0 )` | Gets the dynamic mesh associated with the currently bound material note that you've got to render the mesh before calling this function a second time. Clients should *not* call DestroyStaticMesh on the mesh returned by this call. Use buffered = false if you want to not have the mesh be buffered, but use it instead in the following pattern: meshBuilder.Begin meshBuilder.End Draw partial Draw partial Draw partial meshBuilder.Begin meshBuilder.End etc Use Vertex or Index Override to supply a static vertex or index buffer to use in place of the dynamic buffers. If you pass in a material in pAutoBind, it will automatically bind the material. This can be helpful since you must bind the material you're going to use BEFORE calling GetDynamicMesh. |
| 57 | 57 | `IVertexBuffer *CreateStaticVertexBuffer( VertexFormat_t fmt, int nVertexCount, const char *pTextureBudgetGroup )` | ------------ New Vertex/Index Buffer interface ---------------------------- Do we need support for bForceTempMesh and bSoftwareVertexShader? I don't think we use bSoftwareVertexShader anymore. .need to look into bForceTempMesh. |
| 58 | 58 | `IIndexBuffer *CreateStaticIndexBuffer( MaterialIndexFormat_t fmt, int nIndexCount, const char *pTextureBudgetGroup )` |  |
| 59 | 59 | `void DestroyVertexBuffer( IVertexBuffer * )` |  |
| 60 | 60 | `void DestroyIndexBuffer( IIndexBuffer * )` |  |
| 61 | 61 | `IVertexBuffer *GetDynamicVertexBuffer( int streamID, VertexFormat_t vertexFormat, bool bBuffered = true )` | Do we need to specify the stream here in the case of locking multiple dynamic VBs on different streams? |
| 62 | 62 | `IIndexBuffer *GetDynamicIndexBuffer( MaterialIndexFormat_t fmt, bool bBuffered = true )` |  |
| 63 | 63 | `void BindVertexBuffer( int streamID, IVertexBuffer *pVertexBuffer, int nOffsetInBytes, int nFirstVertex, int nVertexCount, VertexFormat_t fmt, int nRepetitions = 1 )` |  |
| 64 | 64 | `void BindIndexBuffer( IIndexBuffer *pIndexBuffer, int nOffsetInBytes )` |  |
| 65 | 65 | `void Draw( MaterialPrimitiveType_t primitiveType, int firstIndex, int numIndices )` |  |
| 66 | 66 | `int SelectionMode( bool selectionMode )` | Selection mode methods |
| 67 | 67 | `void SelectionBuffer( unsigned int* pBuffer, int size )` |  |
| 68 | 68 | `void ClearSelectionNames( )` |  |
| 69 | 69 | `void LoadSelectionName( int name )` |  |
| 70 | 70 | `void PushSelectionName( int name )` |  |
| 71 | 71 | `void PopSelectionName()` |  |
| 72 | 72 | `void ClearColor3ub( unsigned char r, unsigned char g, unsigned char b )` | Sets the Clear Color for ClearBuffer.... |
| 73 | 73 | `void ClearColor4ub( unsigned char r, unsigned char g, unsigned char b, unsigned char a )` |  |
| 74 | 74 | `void OverrideDepthEnable( bool bEnable, bool bDepthEnable )` | Allows us to override the depth buffer setting of a material |
| 75 | 75 | `void DrawScreenSpaceQuad( IMaterial* pMaterial )` | FIXME: This is a hack required for NVidia/XBox, can they fix in drivers? |
| 76 | 76 | `void SyncToken( const char *pToken )` | For debugging and building recording files. This will stuff a token into the recording file, then someone doing a playback can watch for the token. |
| 77 | 77 | `float ComputePixelWidthOfSphere( const Vector& origin, float flRadius )` | FIXME: REMOVE THIS FUNCTION! The only reason why it's not gone is because we're a week from ship when I found the bug in it and everything's tuned to use it. It's returning values which are 2x too big (it's returning sphere diameter x2) Use ComputePixelDiameterOfSphere below in all new code instead. |
| 78 | 78 | `OcclusionQueryObjectHandle_t CreateOcclusionQueryObject( void )` | Allocate and delete query objects. |
| 79 | 79 | `void DestroyOcclusionQueryObject( OcclusionQueryObjectHandle_t )` |  |
| 80 | 80 | `void BeginOcclusionQueryDrawing( OcclusionQueryObjectHandle_t )` | Bracket drawing with begin and end so that we can get counts next frame. |
| 81 | 81 | `void EndOcclusionQueryDrawing( OcclusionQueryObjectHandle_t )` |  |
| 82 | 82 | `int OcclusionQuery_GetNumPixelsRendered( OcclusionQueryObjectHandle_t )` | Get the number of pixels rendered between begin and end on an earlier frame. Calling this in the same frame is a huge perf hit! |
| 83 | 83 | `void SetFlashlightMode( bool bEnable )` |  |
| 84 | 84 | `void SetFlashlightState( const FlashlightState_t &state, const VMatrix &worldToTexture )` |  |
| 85 | 85 | `bool IsCascadedShadowMapping() const` | **Added for Black Mesa.** Cascaded shadow maps |
| 86 | 86 | `void SetCascadedShadowMapping( bool bEnable )` | **Added for Black Mesa.** |
| 87 | 87 | `bool IsCSMDeferred() const` | **Added for Black Mesa.** |
| 88 | 88 | `void SetCSMDeferred( bool bEnable )` | **Added for Black Mesa.** |
| 89 | 89 | `void SetCascadedShadowMappingState( const CascadedShadowMappingState_t &state, ITexture *pDepthTextureAtlas )` | **Added for Black Mesa.** |
| 90 | 90 | `void SetCSMQualityMode( CSMQualityMode_t mode )` | **Added for Black Mesa.** |
| 91 | 91 | `CSMQualityMode_t GetCSMQualityMode() const` | **Added for Black Mesa.** |
| 92 | 92 | `void SetGBufferViewModelMode( int nMode )` | **Added for Black Mesa.** Deferred renderer (G-buffer) |
| 93 | 93 | `void SetGBufferEnableNoise( int nEnable )` | **Added for Black Mesa.** |
| 94 | 94 | `void SetGBufferMode( GPU_GBUFFER_MODES_TYPE_T mode )` | **Added for Black Mesa.** |
| 95 | 95 | `void SetGBufferQualityLevel( int nLevel )` | **Added for Black Mesa.** |
| 96 | 96 | `void SetGBLightBufferQualityLevel( int nLevel )` | **Added for Black Mesa.** |
| 97 | 97 | `void SetGBNormalCompressMode( int nMode )` | **Added for Black Mesa.** |
| 98 | 98 | `void SetGBufferState( const GPU_GBufferState_t &state )` | **Added for Black Mesa.** |
| 99 | 99 | `void SetGBufferTexDepth( ITexture *pTexture )` | **Added for Black Mesa.** |
| 100 | 100 | `void SetGBufferTexNormal( ITexture *pTexture )` | **Added for Black Mesa.** |
| 101 | 101 | `void SetGBufferTexData( ITexture *pTexture )` | **Added for Black Mesa.** |
| 102 | 102 | `void SetGBufferTexLightDiff( ITexture *pTexture )` | **Added for Black Mesa.** |
| 103 | 103 | `void SetGBufferTexLightDiffNeg( ITexture *pTexture )` | **Added for Black Mesa.** |
| 104 | 104 | `void SetGBufferTexLightSpec( ITexture *pTexture )` | **Added for Black Mesa.** |
| 105 | 105 | `void SetGBufferTexLightRim( ITexture *pTexture )` | **Added for Black Mesa.** |
| 106 | 106 | `void SetGBufferShadowMap( ITexture *pTexture )` | **Added for Black Mesa.** |
| 107 | 107 | `void SetGBufferShadowMapStatic( ITexture *pTexture )` | **Added for Black Mesa.** |
| 108 | 108 | `void SetGBufferNoise( ITexture *pTexture )` | **Added for Black Mesa.** |
| 109 | 109 | `void SetGpuCsmData( GPU_GBCsmData_t *pData )` | **Added for Black Mesa.** |
| 110 | 110 | `void SetGBufferTexCSM( ITexture *pTexture )` | **Added for Black Mesa.** |
| 111 | 111 | `void SetCSM_StaticMap( ITexture *pTexture )` | **Added for Black Mesa.** |
| 112 | 112 | `void SetCSM_StaticMapRT( ITexture *pTexture )` | **Added for Black Mesa.** |
| 113 | 113 | `void SetCSM_AtlasMap( ITexture *pTexture )` | **Added for Black Mesa.** |
| 114 | 114 | `void SetCSM_AtlasMapRT( ITexture *pTexture )` | **Added for Black Mesa.** |
| 115 | 115 | `void SetGodRayState( const GPU_GodRayState_t &state )` | **Added for Black Mesa.** God rays, Xen fog, Nihilanth shield, bloom |
| 116 | 116 | `void SetGodRayBackBuffer( ITexture *pTexture )` | **Added for Black Mesa.** |
| 117 | 117 | `void SetGodRayBlur( ITexture *pTexture )` | **Added for Black Mesa.** |
| 118 | 118 | `void SetGodRayMask( ITexture *pTexture )` | **Added for Black Mesa.** |
| 119 | 119 | `void SetXogState( const GPU_XogState_t &state )` | **Added for Black Mesa.** |
| 120 | 120 | `void SetXogGradientTex( ITexture *pTexture )` | **Added for Black Mesa.** |
| 121 | 121 | `void SetNihiShieldState( const GPU_NIHI_SHIELD_DATA_t &state )` | **Added for Black Mesa.** |
| 122 | 122 | `void SetNextGenBloomState( const GPU_NEXTGEN_BLOOM_t &state )` | **Added for Black Mesa.** |
| 123 | 123 | `MaterialHeightClipMode_t GetHeightClipMode( )` | Gets the current height clip mode |
| 124 | 124 | `float ComputePixelDiameterOfSphere( const Vector& vecAbsOrigin, float flRadius )` | This returns the diameter of the sphere in pixels based on the current model, view, + projection matrices and viewport. |
| 125 | 125 | `void EnableUserClipTransformOverride( bool bEnable )` | By default, the material system applies the VIEW and PROJECTION matrices to the user clip planes (which are specified in world space) to generate projection-space user clip planes Occasionally (for the particle system in hl2, for example), we want to override that behavior and explictly specify a ViewProj transform for user clip planes |
| 126 | 126 | `void UserClipTransform( const VMatrix &worldToView )` |  |
| 127 | 127 | `bool GetFlashlightMode() const` |  |
| 128 | 128 | `void ResetOcclusionQueryObject( OcclusionQueryObjectHandle_t )` | Used to make the handle think it's never had a successful query before |
| 129 | 129 | `void Unused3()` | FIXME: Remove |
| 130 | 130 | `IMorph *CreateMorph( MorphFormat_t format, const char *pDebugName )` | Creates/destroys morph data associated w/ a particular material |
| 131 | 131 | `void DestroyMorph( IMorph *pMorph )` |  |
| 132 | 132 | `void BindMorph( IMorph *pMorph )` | Binds the morph data for use in rendering |
| 133 | 133 | `void SetFlexWeights( int nFirstWeight, int nCount, const MorphWeight_t* pWeights )` | Sets flexweights for rendering |
| 134 | 134 | `void Unused4()` | FIXME: Remove |
| 135 | 135 | `void Unused5()` |  |
| 136 | 136 | `void Unused6()` |  |
| 137 | 137 | `void Unused7()` |  |
| 138 | 138 | `void Unused8()` |  |
| 139 | 139 | `void ReadPixelsAndStretch( Rect_t *pSrcRect, Rect_t *pDstRect, unsigned char *pBuffer, ImageFormat dstFormat, int nDstStride )` | Read w/ stretch to a host-memory buffer |
| 140 | 140 | `void GetWindowSize( int &width, int &height ) const` | Gets the window size |
| 141 | 141 | `void DrawScreenSpaceRectangle( IMaterial *pMaterial, int destx, int desty, int width, int height, float src_texture_x0, float src_texture_y0, float src_texture_x1, float src_texture_y1, int src_texture_width, int src_texture_height, void *pClientRenderable = NULL, int nXDice = 1, int nYDice = 1 )` | This function performs a texture map from one texture map to the render destination, doing all the necessary pixel/texel coordinate fix ups. fractional values can be used for the src_texture coordinates to get linear sampling - integer values should produce 1:1 mappings for non-scaled operations. |
| 142 | 142 | `void LoadBoneMatrix( int boneIndex, const matrix3x4_t& matrix )` |  |
| 143 | 146 | `void PushRenderTargetAndViewport( )` | This version will push the current rendertarget + current viewport onto the stack |
| 144 | 145 | `void PushRenderTargetAndViewport( ITexture *pTexture )` | This version will push a new rendertarget + a maximal viewport for that rendertarget onto the stack |
| 145 | 144 | `void PushRenderTargetAndViewport( ITexture *pTexture, int nViewX, int nViewY, int nViewW, int nViewH )` | This version will push a new rendertarget + a specified viewport onto the stack |
| 146 | 143 | `void PushRenderTargetAndViewport( ITexture *pTexture, ITexture *pDepthTexture, int nViewX, int nViewY, int nViewW, int nViewH )` | This version will push a new rendertarget + a specified viewport onto the stack |
| 147 | 147 | `void PopRenderTargetAndViewport( void )` | This will pop a rendertarget + viewport |
| 148 | 148 | `void BindLightmapTexture( ITexture *pLightmapTexture )` | Binds a particular texture as the current lightmap |
| 149 | 149 | `void CopyRenderTargetToTextureEx( ITexture *pTexture, int nRenderTargetID, Rect_t *pSrcRect, Rect_t *pDstRect = NULL )` | Blit a subrect of the current render target to another texture |
| 150 | 150 | `void CopyTextureToRenderTargetEx( int nRenderTargetID, ITexture *pTexture, Rect_t *pSrcRect, Rect_t *pDstRect = NULL )` |  |
| 151 | 151 | `void PerspectiveOffCenterX( double fovx, double aspect, double zNear, double zFar, double bottom, double top, double left, double right )` | Special off-center perspective matrix for DoF, MSAA jitter and poster rendering |
| 152 | 152 | `void SetFloatRenderingParameter(int parm_number, float value)` | Rendering parameters control special drawing modes withing the material system, shader system, shaders, and engine. renderparm.h has their definitions. |
| 153 | 153 | `void SetIntRenderingParameter(int parm_number, int value)` |  |
| 154 | 154 | `void SetVectorRenderingParameter(int parm_number, Vector const &value)` |  |
| 155 | 155 | `void SetStencilEnable(bool onoff)` | stencil buffer operations. |
| 156 | 156 | `void SetStencilFailOperation(StencilOperation_t op)` |  |
| 157 | 157 | `void SetStencilZFailOperation(StencilOperation_t op)` |  |
| 158 | 158 | `void SetStencilPassOperation(StencilOperation_t op)` |  |
| 159 | 159 | `void SetStencilCompareFunction(StencilComparisonFunction_t cmpfn)` |  |
| 160 | 160 | `void SetStencilReferenceValue(int ref)` |  |
| 161 | 161 | `void SetStencilTestMask(uint32 msk)` |  |
| 162 | 162 | `void SetStencilWriteMask(uint32 msk)` |  |
| 163 | 163 | `void ClearStencilBufferRectangle(int xmin, int ymin, int xmax, int ymax,int value)` |  |
| 164 | 164 | `void SetRenderTargetEx( int nRenderTargetID, ITexture *pTexture )` |  |
| 165 | 165 | `void PushCustomClipPlane( const float *pPlane )` | rendering clip planes, beware that only the most recently pushed plane will actually be used in a sizeable chunk of hardware configurations and that changes to the clip planes mid-frame while UsingFastClipping() is true will result unresolvable depth inconsistencies |
| 166 | 166 | `void PopCustomClipPlane( void )` |  |
| 167 | 167 | `void GetMaxToRender( IMesh *pMesh, bool bMaxUntilFlush, int *pMaxVerts, int *pMaxIndices )` | Returns the number of vertices + indices we can render using the dynamic mesh Passing true in the second parameter will return the max # of vertices + indices we can use before a flush is provoked and may return different values if called multiple times in succession. Passing false into the second parameter will return the maximum possible vertices + indices that can be rendered in a single batch |
| 168 | 168 | `int GetMaxVerticesToRender( IMaterial *pMaterial )` | Returns the max possible vertices + indices to render in a single draw call |
| 169 | 169 | `int GetMaxIndicesToRender( )` |  |
| 170 | 170 | `void DisableAllLocalLights()` |  |
| 171 | 171 | `int CompareMaterialCombos( IMaterial *pMaterial1, IMaterial *pMaterial2, int lightMapID1, int lightMapID2 )` |  |
| 172 | 172 | `IMesh *GetFlexMesh()` |  |
| 173 | 173 | `void SetFlashlightStateEx( const FlashlightState_t &state, const VMatrix &worldToTexture, ITexture *pFlashlightDepthTexture )` |  |
| 174 | 174 | `ITexture *GetLocalCubemap( )` | Returns the currently bound local cubemap |
| 175 | 175 | `void GetLocalParallaxCubemapVolume( Vector &vecOrigin, Vector &vecMins, Vector &vecMaxs ) const` | **Added for Black Mesa.** |
| 176 | 176 | `void ClearBuffersObeyStencil( bool bClearColor, bool bClearDepth )` | This is a version of clear buffers which will only clear the buffer at pixels which pass the stencil test |
| 177 | 177 | `bool EnableClipping( bool bEnable )` | enables/disables all entered clipping planes, returns the input from the last time it was called. |
| 178 | 178 | `void GetFogDistances( float *fStart, float *fEnd, float *fFogZ )` | get fog distances entered with FogStart(), FogEnd(), and SetFogZ() |
| 179 | 179 | `void BeginPIXEvent( unsigned long color, const char *szName )` | Hooks for firing PIX events from outside the Material System... |
| 180 | 180 | `void EndPIXEvent()` |  |
| 181 | 181 | `void SetPIXMarker( unsigned long color, const char *szName )` |  |
| 182 | 182 | `void BeginBatch( IMesh* pIndices )` | Batch API from changelist 166623: - replaced obtuse material system batch usage with an explicit and easier to thread API |
| 183 | 183 | `void BindBatch( IMesh* pVertices, IMaterial *pAutoBind = NULL )` |  |
| 184 | 184 | `void DrawBatch(int firstIndex, int numIndices )` |  |
| 185 | 185 | `void EndBatch()` |  |
| 186 | 186 | `ICallQueue *GetCallQueue()` | Raw access to the call queue, which can be NULL if not in a queued mode |
| 187 | 187 | `void GetWorldSpaceCameraPosition( Vector *pCameraPos )` | Returns the world-space camera position |
| 188 | 188 | `void GetWorldSpaceCameraVectors( Vector *pVecForward, Vector *pVecRight, Vector *pVecUp )` |  |
| 189 | 189 | `void ResetToneMappingScale( float monoscale)` | set scale to monoscale instantly with no chasing |
| 190 | 190 | `void SetGoalToneMappingScale( float monoscale)` | set scale to monoscale instantly with no chasing |
| 191 | 191 | `void TurnOnToneMapping()` | call TurnOnToneMapping before drawing the 3d scene to get the proper interpolated brightness value set. |
| 192 | 192 | `void SetToneMappingScaleLinear( const Vector &scale )` | Set a linear vector color scale for all 3D rendering. A value of [1.0f, 1.0f, 1.0f] should match non-tone-mapped rendering. |
| 193 | 193 | `Vector GetToneMappingScaleLinear( void )` |  |
| 194 | 194 | `void SetShadowDepthBiasFactors( float fSlopeScaleDepthBias, float fDepthBias )` |  |
| 195 | 195 | `void PerformFullScreenStencilOperation( void )` | Apply stencil operations to every pixel on the screen without disturbing depth or color buffers |
| 196 | 196 | `void SetLightingOrigin( Vector vLightingOrigin )` | Sets lighting origin for the current model (needed to convert directional lights to points) |
| 197 | 197 | `void SetScissorRect( const int nLeft, const int nTop, const int nRight, const int nBottom, const bool bEnableScissor )` | Set scissor rect for rendering |
| 198 | 198 | `void BeginMorphAccumulation()` | Methods used to build the morph accumulator that is read from when HW morph&lt;ing is enabled. |
| 199 | 199 | `void EndMorphAccumulation()` |  |
| 200 | 200 | `void AccumulateMorph( IMorph* pMorph, int nMorphCount, const MorphWeight_t* pWeights )` |  |
| 201 | 201 | `void PushDeformation( DeformationBase_t const *Deformation )` |  |
| 202 | 202 | `void PopDeformation( )` |  |
| 203 | 203 | `int GetNumActiveDeformations() const` |  |
| 204 | 204 | `bool GetMorphAccumulatorTexCoord( Vector2D *pTexCoord, IMorph *pMorph, int nVertex )` |  |
| 205 | 205 | `IMesh* GetDynamicMeshEx( VertexFormat_t vertexFormat, bool bBuffered = true, IMesh* pVertexOverride = 0, IMesh* pIndexOverride = 0, IMaterial *pAutoBind = 0 )` | Version of get dynamic mesh that specifies a specific vertex format |
| 206 | 206 | `void FogMaxDensity( float flMaxDensity )` |  |
| 207 | 207 | `IMaterial *GetCurrentMaterial()` |  |
| 208 | 208 | `int GetCurrentNumBones() const` |  |
| 209 | 209 | `void *GetCurrentProxy()` |  |
| 210 | 210 | `void EnableColorCorrection( bool bEnable )` | Color correction related methods.. Client cannot call IColorCorrectionSystem directly because it is not thread-safe FIXME: Make IColorCorrectionSystem threadsafe? |
| 211 | 211 | `ColorCorrectionHandle_t AddLookup( const char *pName )` |  |
| 212 | 212 | `bool RemoveLookup( ColorCorrectionHandle_t handle )` |  |
| 213 | 213 | `void LockLookup( ColorCorrectionHandle_t handle )` |  |
| 214 | 214 | `void LoadLookup( ColorCorrectionHandle_t handle, const char *pLookupName )` |  |
| 215 | 215 | `void UnlockLookup( ColorCorrectionHandle_t handle )` |  |
| 216 | 216 | `void SetLookupWeight( ColorCorrectionHandle_t handle, float flWeight )` |  |
| 217 | 217 | `void SetExclusive( ColorCorrectionHandle_t handle, bool bExclusive )` | **Added for Black Mesa.** |
| 218 | 218 | `void ResetLookupWeights( )` |  |
| 219 | 219 | `void SetResetable( ColorCorrectionHandle_t handle, bool bResetable )` |  |
| 220 | 220 | `void SetFullScreenDepthTextureValidityFlag( bool bIsValid )` | There are some cases where it's simply not reasonable to update the full screen depth texture (mostly on PC). Use this to mark it as invalid and use a dummy texture for depth reads. |
| 221 | 221 | `void SetNonInteractivePacifierTexture( ITexture *pTexture, float flNormalizedX, float flNormalizedY, float flNormalizedSize )` | A special path used to tick the front buffer while loading on the 360 |
| 222 | 222 | `void SetNonInteractiveTempFullscreenBuffer( ITexture *pTexture, MaterialNonInteractiveMode_t mode )` |  |
| 223 | 223 | `void EnableNonInteractiveMode( MaterialNonInteractiveMode_t mode )` |  |
| 224 | 224 | `void RefreshFrontBufferNonInteractive()` |  |
| 225 | 225 | `void * LockRenderData( int nSizeInBytes )` | Allocates temp render data. Renderdata goes out of scope at frame end in multicore Renderdata goes out of scope after refcount goes to zero in singlecore. Locking/unlocking increases + decreases refcount |
| 226 | 226 | `void UnlockRenderData( void *pData )` |  |
| 227 | 227 | `void AddRefRenderData()` | Temp render data gets immediately freed after it's all unlocked in single core. This prevents it from being freed |
| 228 | 228 | `void ReleaseRenderData()` |  |
| 229 | 229 | `bool IsRenderData( const void *pData ) const` | Returns whether a pointer is render data. NOTE: passing NULL returns true |
| 230 | 230 | `void PrintfVA( char *fmt, va_list vargs )` |  |
| 231 | 231 | `void Printf( PRINTF_FORMAT_STRING const char *fmt, ... )` |  |
| 232 | 232 | `float Knob( char *knobname, float *setvalue = NULL )` |  |
| 233 | 233 | `void OverrideAlphaWriteEnable( bool bEnable, bool bAlphaWriteEnable )` | Allows us to override the alpha write setting of a material |
| 234 | 234 | `void OverrideColorWriteEnable( bool bOverrideEnable, bool bColorWriteEnable )` |  |
| 235 | 235 | `void ClearBuffersObeyStencilEx( bool bClearColor, bool bClearAlpha, bool bClearDepth )` |  |
| 236 | 236 | `void AsyncCreateTextureFromRenderTarget( ITexture* pSrcRt, const char* pDstName, ImageFormat dstFmt, bool bGenMips, int nAdditionalCreationFlags, IAsyncTextureOperationReceiver* pRecipient, void* pExtraArgs )` | **Not in the SP SDK.** Create a texture from the specified src render target, then call pRecipient->OnAsyncCreateComplete from the main thread. The texture will be created using the destination format, and will optionally have mipmaps generated. In case of error, the provided callback function will be called with the error texture. |

## IMesh

Interface to the mesh - needs to contain an IVertexBuffer and an IIndexBuffer to emulate old mesh behavior

- **Returned by:** `IShaderAPI::GetDynamicMesh()`
- **Declared in:** [public/materialsystem/imesh.h](../../public/materialsystem/imesh.h#L320)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IVertexBuffer()` | From `IVertexBuffer`. |
| 2 | 1 | `int VertexCount() const` | From `IVertexBuffer`. NOTE: The following two methods are only valid for static vertex buffers Returns the number of vertices and the format of the vertex buffer |
| 3 | 2 | `VertexFormat_t GetVertexFormat() const` | From `IVertexBuffer`. |
| 4 | 3 | `bool IsDynamic() const` | From `IVertexBuffer`. Is this vertex buffer dynamic? |
| 5 | 4 | `void BeginCastBuffer( VertexFormat_t format )` | From `IVertexBuffer`. NOTE: For dynamic vertex buffers only! Casts the memory of the dynamic vertex buffer to the appropriate type |
| 6 | 5 | `void EndCastBuffer()` | From `IVertexBuffer`. |
| 7 | 6 | `int GetRoomRemaining() const` | From `IVertexBuffer`. Returns the number of vertices that can still be written into the buffer |
| 8 | 7 | `bool Lock( int nVertexCount, bool bAppend, VertexDesc_t &desc )` | From `IVertexBuffer`. |
| 9 | 8 | `void Unlock( int nVertexCount, VertexDesc_t &desc )` | From `IVertexBuffer`. |
| 10 | 9 | `void Spew( int nVertexCount, const VertexDesc_t &desc )` | From `IVertexBuffer`. Spews the mesh data |
| 11 | 10 | `void ValidateData( int nVertexCount, const VertexDesc_t & desc )` | From `IVertexBuffer`. Call this in debug mode to make sure our data is good. |
| 12 | 11 | `void SetPrimitiveType( MaterialPrimitiveType_t type )` |  |
| 13 | 13 | `void Draw( int nFirstIndex = -1, int nIndexCount = 0 )` | Draws the mesh |
| 14 | 14 | `void SetColorMesh( IMesh *pColorMesh, int nVertexOffset )` |  |
| 15 | 12 | `void Draw( CPrimList *pLists, int nLists )` | Draw a list of (lists of) primitives. Batching your lists together that use the same lightmap, material, vertex and index buffers with multipass shaders can drastically reduce state-switching overhead. NOTE: this only works with STATIC meshes. |
| 16 | 15 | `void CopyToMeshBuilder( int iStartVert, int nVerts, int iStartIndex, int nIndices, int indexOffset, CMeshBuilder &builder )` | Copy verts and/or indices to a mesh builder. This only works for temp meshes! |
| 17 | 16 | `void Spew( int nVertexCount, int nIndexCount, const MeshDesc_t &desc )` | Spews the mesh data |
| 18 | 17 | `void ValidateData( int nVertexCount, int nIndexCount, const MeshDesc_t &desc )` | Call this in debug mode to make sure our data is good. |
| 19 | 18 | `void LockMesh( int nVertexCount, int nIndexCount, MeshDesc_t &desc )` | New version Locks/unlocks the mesh, providing space for nVertexCount and nIndexCount. nIndexCount of -1 means don't lock the index buffer... |
| 20 | 19 | `void ModifyBegin( int nFirstVertex, int nVertexCount, int nFirstIndex, int nIndexCount, MeshDesc_t& desc )` |  |
| 21 | 20 | `void ModifyEnd( MeshDesc_t& desc )` |  |
| 22 | 21 | `void UnlockMesh( int nVertexCount, int nIndexCount, MeshDesc_t &desc )` |  |
| 23 | 22 | `void ModifyBeginEx( bool bReadOnly, int nFirstVertex, int nVertexCount, int nFirstIndex, int nIndexCount, MeshDesc_t &desc )` |  |
| 24 | 23 | `void SetFlexMesh( IMesh *pMesh, int nVertexOffset )` |  |
| 25 | 24 | `void DisableFlexMesh()` |  |
| 26 | 25 | `void MarkAsDrawn()` |  |
| 27 | 26 | `unsigned ComputeMemoryUsed()` |  |

## IMorph

Interface to the morph

- **Returned by:** `IMatRenderContext::CreateMorph()`
- **Declared in:** [public/materialsystem/imorph.h](../../public/materialsystem/imorph.h#L64)

| # | Function | Notes |
|--:|---|---|
| 0 | `void Lock( float flFloatToFixedScale = 1.0f )` |  |
| 1 | `void AddMorph( const MorphVertexInfo_t &info )` | Adds a morph |
| 2 | `void Unlock( )` | Unlocks the morph |

## INetChannel

- **Returned by:** `IEngineClientReplay::GetNetChannel()`
- **Declared in:** [public/inetchannel.h](../../public/inetchannel.h#L24)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `const char *GetName( void ) const` | From `INetChannelInfo`. get channel name |
| 1 | 1 | `const char *GetAddress( void ) const` | From `INetChannelInfo`. get channel IP address as string |
| 2 | 2 | `float GetTime( void ) const` | From `INetChannelInfo`. current net time |
| 3 | 3 | `float GetTimeConnected( void ) const` | From `INetChannelInfo`. get connection time in seconds |
| 4 | 4 | `int GetBufferSize( void ) const` | From `INetChannelInfo`. netchannel packet history size |
| 5 | 5 | `int GetDataRate( void ) const` | From `INetChannelInfo`. send data rate in byte/sec |
| 6 | 6 | `bool IsLoopback( void ) const` | From `INetChannelInfo`. true if loopback channel |
| 7 | 7 | `bool IsTimingOut( void ) const` | From `INetChannelInfo`. true if timing out |
| 8 | 8 | `bool IsPlayback( void ) const` | From `INetChannelInfo`. true if demo playback |
| 9 | 9 | `float GetLatency( int flow ) const` | From `INetChannelInfo`. current latency (RTT), more accurate but jittering |
| 10 | 10 | `float GetAvgLatency( int flow ) const` | From `INetChannelInfo`. average packet latency in seconds |
| 11 | 11 | `float GetAvgLoss( int flow ) const` | From `INetChannelInfo`. avg packet loss[0..1] |
| 12 | 12 | `float GetAvgChoke( int flow ) const` | From `INetChannelInfo`. avg packet choke[0..1] |
| 13 | 13 | `float GetAvgData( int flow ) const` | From `INetChannelInfo`. data flow in bytes/sec |
| 14 | 14 | `float GetAvgPackets( int flow ) const` | From `INetChannelInfo`. avg packets/sec |
| 15 | 15 | `int GetTotalData( int flow ) const` | From `INetChannelInfo`. total flow in/out in bytes |
| 16 | 16 | `int GetSequenceNr( int flow ) const` | From `INetChannelInfo`. last send seq number |
| 17 | 17 | `bool IsValidPacket( int flow, int frame_number ) const` | From `INetChannelInfo`. true if packet was not lost/dropped/chocked/flushed |
| 18 | 18 | `float GetPacketTime( int flow, int frame_number ) const` | From `INetChannelInfo`. time when packet was send |
| 19 | 19 | `int GetPacketBytes( int flow, int frame_number, int group ) const` | From `INetChannelInfo`. group size of this packet |
| 20 | 20 | `bool GetStreamProgress( int flow, int *received, int *total ) const` | From `INetChannelInfo`. TCP progress if transmitting |
| 21 | 21 | `float GetTimeSinceLastReceived( void ) const` | From `INetChannelInfo`. get time since last recieved packet in seconds |
| 22 | 22 | `float GetCommandInterpolationAmount( int flow, int frame_number ) const` | From `INetChannelInfo`. |
| 23 | 23 | `void GetPacketResponseLatency( int flow, int frame_number, int *pnLatencyMsecs, int *pnChoke ) const` | From `INetChannelInfo`. |
| 24 | 24 | `void GetRemoteFramerate( float *pflFrameTime, float *pflFrameTimeStdDeviation ) const` | From `INetChannelInfo`. |
| 25 | 25 | `float GetTimeoutSeconds() const` | From `INetChannelInfo`. |
| 26 | 26 | `~INetChannel( void )` |  |
| 28 | 27 | `void SetDataRate(float rate)` |  |
| 29 | 28 | `bool RegisterMessage(INetMessage *msg)` |  |
| 30 | 29 | `bool StartStreaming( unsigned int challengeNr )` |  |
| 31 | 30 | `void ResetStreaming( void )` |  |
| 32 | 31 | `void SetTimeout(float seconds)` |  |
| 33 | 32 | `void SetDemoRecorder(IDemoRecorder *recorder)` |  |
| 34 | 33 | `void SetChallengeNr(unsigned int chnr)` |  |
| 35 | 34 | `void Reset( void )` |  |
| 36 | 35 | `void Clear( void )` |  |
| 37 | 36 | `void Shutdown(const char *reason)` |  |
| 38 | 37 | `void ProcessPlayback( void )` |  |
| 39 | 38 | `bool ProcessStream( void )` |  |
| 40 | 39 | `void ProcessPacket( struct netpacket_s* packet, bool bHasHeader )` |  |
| 41 | 40 | `bool SendNetMsg(INetMessage &msg, bool bForceReliable = false, bool bVoice = false )` |  |
| 42 | 41 | `bool SendData(bf_write &msg, bool bReliable = true)` |  |
| 43 | 42 | `bool SendFile(const char *filename, unsigned int transferID)` |  |
| 44 | 43 | `void DenyFile(const char *filename, unsigned int transferID)` |  |
| 45 | 44 | `void RequestFile_OLD(const char *filename, unsigned int transferID)` | get rid of this function when we version the |
| 46 | 45 | `void SetChoked( void )` |  |
| 47 | 46 | `int SendDatagram(bf_write *data)` |  |
| 48 | 47 | `bool Transmit(bool onlyReliable = false)` |  |
| 49 | 48 | `const netadr_t &GetRemoteAddress( void ) const` |  |
| 50 | 49 | `INetChannelHandler *GetMsgHandler( void ) const` |  |
| 51 | 50 | `int GetDropNumber( void ) const` |  |
| 52 | 51 | `int GetSocket( void ) const` |  |
| 53 | 52 | `unsigned int GetChallengeNr( void ) const` |  |
| 54 | 53 | `void GetSequenceData( int &nOutSequenceNr, int &nInSequenceNr, int &nOutSequenceNrAck )` |  |
| 55 | 54 | `void SetSequenceData( int nOutSequenceNr, int nInSequenceNr, int nOutSequenceNrAck )` |  |
| 56 | 55 | `void UpdateMessageStats( int msggroup, int bits)` |  |
| 57 | 56 | `bool CanPacket( void ) const` |  |
| 58 | 57 | `bool IsOverflowed( void ) const` |  |
| 59 | 58 | `bool IsTimedOut( void ) const` |  |
| 60 | 59 | `bool HasPendingReliableData( void )` |  |
| 61 | 60 | `void SetFileTransmissionMode(bool bBackgroundMode)` |  |
| 62 | 61 | `void SetCompressionMode( bool bUseCompression )` |  |
| 63 | 62 | `unsigned int RequestFile(const char *filename)` |  |
| 64 | 63 | `void SetMaxBufferSize(bool bReliable, int nBytes, bool bVoice = false )` |  |
| 65 | 64 | `bool IsNull() const` |  |
| 66 | 65 | `int GetNumBitsWritten( bool bReliable )` |  |
| 67 | 66 | `void SetInterpolationAmount( float flInterpolationAmount )` |  |
| 68 | 67 | `void SetRemoteFramerate( float flFrameTime, float flFrameTimeStdDeviation )` |  |
| 69 | 68 | `void SetMaxRoutablePayloadSize( int nSplitSize )` | Max # of payload bytes before we must split/fragment the packet |
| 70 | 69 | `int GetMaxRoutablePayloadSize()` |  |
| 71 | 70 | `int GetProtocolVersion()` |  |

## INetChannelHandler

- **Returned by:** `INetChannel::GetMsgHandler()`
- **Declared in:** [public/inetmsghandler.h](../../public/inetmsghandler.h#L22)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~INetChannelHandler( void )` |  |
| 2 | 1 | `void ConnectionStart(INetChannel *chan)` | called first time network channel is established |
| 3 | 2 | `void ConnectionClosing(const char *reason)` | network channel is being closed by remote site |
| 4 | 3 | `void ConnectionCrashed(const char *reason)` | network error occured |
| 5 | 4 | `void PacketStart(int incoming_sequence, int outgoing_acknowledged)` | called each time a new packet arrived |
| 6 | 5 | `void PacketEnd( void )` | all messages has been parsed |
| 7 | 6 | `void FileRequested(const char *fileName, unsigned int transferID )` | other side request a file for download |
| 8 | 7 | `void FileReceived(const char *fileName, unsigned int transferID )` | we received a file |
| 9 | 8 | `void FileDenied(const char *fileName, unsigned int transferID )` | a file request was denied by other side |
| 10 | 9 | `void FileSent(const char *fileName, unsigned int transferID )` | we sent a file |

## INetChannelInfo

- **Returned by:** `IVEngineClient::GetNetChannelInfo()`
- **Declared in:** [public/inetchannelinfo.h](../../public/inetchannelinfo.h#L24)

| # | Function | Notes |
|--:|---|---|
| 0 | `const char *GetName( void ) const` | get channel name |
| 1 | `const char *GetAddress( void ) const` | get channel IP address as string |
| 2 | `float GetTime( void ) const` | current net time |
| 3 | `float GetTimeConnected( void ) const` | get connection time in seconds |
| 4 | `int GetBufferSize( void ) const` | netchannel packet history size |
| 5 | `int GetDataRate( void ) const` | send data rate in byte/sec |
| 6 | `bool IsLoopback( void ) const` | true if loopback channel |
| 7 | `bool IsTimingOut( void ) const` | true if timing out |
| 8 | `bool IsPlayback( void ) const` | true if demo playback |
| 9 | `float GetLatency( int flow ) const` | current latency (RTT), more accurate but jittering |
| 10 | `float GetAvgLatency( int flow ) const` | average packet latency in seconds |
| 11 | `float GetAvgLoss( int flow ) const` | avg packet loss[0..1] |
| 12 | `float GetAvgChoke( int flow ) const` | avg packet choke[0..1] |
| 13 | `float GetAvgData( int flow ) const` | data flow in bytes/sec |
| 14 | `float GetAvgPackets( int flow ) const` | avg packets/sec |
| 15 | `int GetTotalData( int flow ) const` | total flow in/out in bytes |
| 16 | `int GetSequenceNr( int flow ) const` | last send seq number |
| 17 | `bool IsValidPacket( int flow, int frame_number ) const` | true if packet was not lost/dropped/chocked/flushed |
| 18 | `float GetPacketTime( int flow, int frame_number ) const` | time when packet was send |
| 19 | `int GetPacketBytes( int flow, int frame_number, int group ) const` | group size of this packet |
| 20 | `bool GetStreamProgress( int flow, int *received, int *total ) const` | TCP progress if transmitting |
| 21 | `float GetTimeSinceLastReceived( void ) const` | get time since last recieved packet in seconds |
| 22 | `float GetCommandInterpolationAmount( int flow, int frame_number ) const` |  |
| 23 | `void GetPacketResponseLatency( int flow, int frame_number, int *pnLatencyMsecs, int *pnChoke ) const` |  |
| 24 | `void GetRemoteFramerate( float *pflFrameTime, float *pflFrameTimeStdDeviation ) const` |  |
| 25 | `float GetTimeoutSeconds() const` |  |

## INetworkStringTable

Game .dll shared string table interfaces

- **Returned by:** `INetworkStringTableContainer::CreateStringTable()`
- **Declared in:** [public/networkstringtabledefs.h](../../public/networkstringtabledefs.h#L32)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~INetworkStringTable( void )` |  |
| 2 | 1 | `const char *GetTableName( void ) const` | Table Info |
| 3 | 2 | `TABLEID GetTableId( void ) const` |  |
| 4 | 3 | `int GetNumStrings( void ) const` |  |
| 5 | 4 | `int GetMaxStrings( void ) const` |  |
| 6 | 5 | `int GetEntryBits( void ) const` |  |
| 7 | 6 | `void SetTick( int tick )` | Networking |
| 8 | 7 | `bool ChangedSinceTick( int tick ) const` |  |
| 9 | 8 | `int AddString( bool bIsServer, const char *value, int length = -1, const void *userdata = 0 )` | Accessors (length -1 means don't change user data if string already exits) |
| 10 | 9 | `const char *GetString( int stringNumber )` |  |
| 11 | 10 | `void SetStringUserData( int stringNumber, int length, const void *userdata )` |  |
| 12 | 11 | `const void *GetStringUserData( int stringNumber, int *length )` |  |
| 13 | 12 | `int FindStringIndex( char const *string )` | returns INVALID_STRING_INDEX if not found |
| 14 | 13 | `void SetStringChangedCallback( void *object, pfnStringChanged changeFunc )` | Callbacks |

## IPhysicsCollisionSet

A set of collision rules NOTE: Defaults to all indices disabled

- **Returned by:** `IPhysics::FindOrCreateCollisionSet()`
- **Declared in:** [public/vphysics/collision_set.h](../../public/vphysics/collision_set.h#L11)

| # | Function | Notes |
|--:|---|---|
| 0 | `void EnableCollisions( int index0, int index1 )` |  |
| 1 | `void DisableCollisions( int index0, int index1 )` |  |
| 2 | `bool ShouldCollide( int index0, int index1 )` |  |

## IPhysicsConstraint

- **Returned by:** `IPhysicsEnvironment::CreateRagdollConstraint()`
- **Declared in:** [public/vphysics/constraints.h](../../public/vphysics/constraints.h#L300)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IPhysicsConstraint( void )` |  |
| 2 | 1 | `void Activate( void )` | NOTE: Constraints are active when created. You can temporarily enable/disable them with these functions |
| 3 | 2 | `void Deactivate( void )` |  |
| 4 | 3 | `void SetGameData( void *gameData )` | set a pointer to the game object |
| 5 | 4 | `void *GetGameData( void ) const` | get a pointer to the game object |
| 6 | 5 | `IPhysicsObject *GetReferenceObject( void ) const` | Get the parent/referenced object |
| 7 | 6 | `IPhysicsObject *GetAttachedObject( void ) const` | Get the attached object |
| 8 | 7 | `void SetLinearMotor( float speed, float maxLinearImpulse )` |  |
| 9 | 8 | `void SetAngularMotor( float rotSpeed, float maxAngularImpulse )` |  |
| 10 | 9 | `void UpdateRagdollTransforms( const matrix3x4_t &constraintToReference, const matrix3x4_t &constraintToAttached )` |  |
| 11 | 10 | `bool GetConstraintTransform( matrix3x4_t *pConstraintToReference, matrix3x4_t *pConstraintToAttached ) const` |  |
| 12 | 11 | `bool GetConstraintParams( constraint_breakableparams_t *pParams ) const` |  |
| 13 | 12 | `void OutputDebugInfo()` |  |

## IPhysicsConstraintGroup

- **Returned by:** `IPhysicsEnvironment::CreateConstraintGroup()`
- **Declared in:** [public/vphysics/constraints.h](../../public/vphysics/constraints.h#L332)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IPhysicsConstraintGroup( void )` |  |
| 2 | 1 | `void Activate()` |  |
| 3 | 2 | `bool IsInErrorState()` |  |
| 4 | 3 | `void ClearErrorState()` |  |
| 5 | 4 | `void GetErrorParams( constraint_groupparams_t *pParams )` |  |
| 6 | 5 | `void SetErrorParams( const constraint_groupparams_t &params )` |  |
| 7 | 6 | `void SolvePenetration( IPhysicsObject *pObj0, IPhysicsObject *pObj1 )` |  |

## IPhysicsEnvironment

- **Returned by:** `IPhysics::CreateEnvironment()`
- **Declared in:** [public/vphysics_interface.h](../../public/vphysics_interface.h#L534)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IPhysicsEnvironment( void )` |  |
| 2 | 1 | `void SetDebugOverlay( CreateInterfaceFn debugOverlayFactory )` |  |
| 3 | 2 | `IVPhysicsDebugOverlay *GetDebugOverlay( void )` |  |
| 4 | 3 | `void SetGravity( const Vector &gravityVector )` | gravity is a 3-vector in in/s^2 |
| 5 | 4 | `void GetGravity( Vector *pGravityVector ) const` |  |
| 6 | 5 | `void SetAirDensity( float density )` | air density is in kg / m^3 (water is 1000) This controls drag, air that is more dense has more drag. |
| 7 | 6 | `float GetAirDensity( void ) const` |  |
| 8 | 7 | `IPhysicsObject *CreatePolyObject( const CPhysCollide *pCollisionModel, int materialIndex, const Vector &position, const QAngle &angles, objectparams_t *pParams )` | object creation create a polygonal object. pCollisionModel was created by the physics builder DLL in a pre-process. |
| 9 | 8 | `IPhysicsObject *CreatePolyObjectStatic( const CPhysCollide *pCollisionModel, int materialIndex, const Vector &position, const QAngle &angles, objectparams_t *pParams )` | same as above, but this one cannot move or rotate (infinite mass/inertia) |
| 10 | 9 | `IPhysicsObject *CreateSphereObject( float radius, int materialIndex, const Vector &position, const QAngle &angles, objectparams_t *pParams, bool isStatic )` | Create a perfectly spherical object |
| 11 | 10 | `void DestroyObject( IPhysicsObject * )` | destroy an object created with CreatePolyObject() or CreatePolyObjectStatic() |
| 12 | 11 | `IPhysicsFluidController *CreateFluidController( IPhysicsObject *pFluidObject, fluidparams_t *pParams )` | Create a polygonal fluid body out of the specified collision model This object will affect any other objects that collide with the collision model |
| 13 | 12 | `void DestroyFluidController( IPhysicsFluidController * )` | Destroy an object created with CreateFluidController() |
| 14 | 13 | `IPhysicsSpring *CreateSpring( IPhysicsObject *pObjectStart, IPhysicsObject *pObjectEnd, springparams_t *pParams )` | Create a simulated spring that connects 2 objects |
| 15 | 14 | `void DestroySpring( IPhysicsSpring * )` |  |
| 16 | 15 | `IPhysicsConstraint *CreateRagdollConstraint( IPhysicsObject *pReferenceObject, IPhysicsObject *pAttachedObject, IPhysicsConstraintGroup *pGroup, const constraint_ragdollparams_t &ragdoll )` | Create a constraint in the space of pReferenceObject which is attached by the constraint to pAttachedObject |
| 17 | 16 | `IPhysicsConstraint *CreateHingeConstraint( IPhysicsObject *pReferenceObject, IPhysicsObject *pAttachedObject, IPhysicsConstraintGroup *pGroup, const constraint_hingeparams_t &hinge )` |  |
| 18 | 17 | `IPhysicsConstraint *CreateFixedConstraint( IPhysicsObject *pReferenceObject, IPhysicsObject *pAttachedObject, IPhysicsConstraintGroup *pGroup, const constraint_fixedparams_t &fixed )` |  |
| 19 | 18 | `IPhysicsConstraint *CreateSlidingConstraint( IPhysicsObject *pReferenceObject, IPhysicsObject *pAttachedObject, IPhysicsConstraintGroup *pGroup, const constraint_slidingparams_t &sliding )` |  |
| 20 | 19 | `IPhysicsConstraint *CreateBallsocketConstraint( IPhysicsObject *pReferenceObject, IPhysicsObject *pAttachedObject, IPhysicsConstraintGroup *pGroup, const constraint_ballsocketparams_t &ballsocket )` |  |
| 21 | 20 | `IPhysicsConstraint *CreatePulleyConstraint( IPhysicsObject *pReferenceObject, IPhysicsObject *pAttachedObject, IPhysicsConstraintGroup *pGroup, const constraint_pulleyparams_t &pulley )` |  |
| 22 | 21 | `IPhysicsConstraint *CreateLengthConstraint( IPhysicsObject *pReferenceObject, IPhysicsObject *pAttachedObject, IPhysicsConstraintGroup *pGroup, const constraint_lengthparams_t &length )` |  |
| 23 | 22 | `void DestroyConstraint( IPhysicsConstraint * )` |  |
| 24 | 23 | `IPhysicsConstraintGroup *CreateConstraintGroup( const constraint_groupparams_t &groupParams )` |  |
| 25 | 24 | `void DestroyConstraintGroup( IPhysicsConstraintGroup *pGroup )` |  |
| 26 | 25 | `IPhysicsShadowController *CreateShadowController( IPhysicsObject *pObject, bool allowTranslation, bool allowRotation )` |  |
| 27 | 26 | `void DestroyShadowController( IPhysicsShadowController * )` |  |
| 28 | 27 | `IPhysicsPlayerController *CreatePlayerController( IPhysicsObject *pObject )` |  |
| 29 | 28 | `void DestroyPlayerController( IPhysicsPlayerController * )` |  |
| 30 | 29 | `IPhysicsMotionController *CreateMotionController( IMotionEvent *pHandler )` |  |
| 31 | 30 | `void DestroyMotionController( IPhysicsMotionController *pController )` |  |
| 32 | 31 | `IPhysicsVehicleController *CreateVehicleController( IPhysicsObject *pVehicleBodyObject, const vehicleparams_t &params, unsigned int nVehicleType, IPhysicsGameTrace *pGameTrace )` |  |
| 33 | 32 | `void DestroyVehicleController( IPhysicsVehicleController * )` |  |
| 34 | 33 | `void SetCollisionSolver( IPhysicsCollisionSolver *pSolver )` | install a function to filter collisions/penentration |
| 35 | 34 | `void Simulate( float deltaTime )` | run the simulator for deltaTime seconds |
| 36 | 35 | `bool IsInSimulation() const` | true if currently running the simulator (i.e. in a callback during physenv->Simulate()) |
| 37 | 36 | `float GetSimulationTimestep() const` | Manage the timestep (period) of the simulator. The main functions are all integrated with this period as dt. |
| 38 | 37 | `void SetSimulationTimestep( float timestep )` |  |
| 39 | 38 | `float GetSimulationTime() const` | returns the current simulation clock's value. This is an absolute time. |
| 40 | 39 | `void ResetSimulationClock()` |  |
| 41 | 40 | `float GetNextFrameTime( void ) const` | returns the current simulation clock's value at the next frame. This is an absolute time. |
| 42 | 41 | `void SetCollisionEventHandler( IPhysicsCollisionEvent *pCollisionEvents )` | Collision callbacks (game code collision response) |
| 43 | 42 | `void SetObjectEventHandler( IPhysicsObjectEvent *pObjectEvents )` |  |
| 44 | 43 | `void SetConstraintEventHandler( IPhysicsConstraintEvent *pConstraintEvents )` |  |
| 45 | 44 | `void SetQuickDelete( bool bQuick )` |  |
| 46 | 45 | `int GetActiveObjectCount() const` |  |
| 47 | 46 | `void GetActiveObjects( IPhysicsObject **pOutputObjectList ) const` |  |
| 48 | 47 | `const IPhysicsObject **GetObjectList( int *pOutputObjectCount ) const` |  |
| 49 | 48 | `bool TransferObject( IPhysicsObject *pObject, IPhysicsEnvironment *pDestinationEnvironment )` |  |
| 50 | 49 | `void CleanupDeleteList( void )` |  |
| 51 | 50 | `void EnableDeleteQueue( bool enable )` |  |
| 52 | 51 | `bool Save( const physsaveparams_t &params )` | Save/Restore methods |
| 53 | 52 | `void PreRestore( const physprerestoreparams_t &params )` |  |
| 54 | 53 | `bool Restore( const physrestoreparams_t &params )` |  |
| 55 | 54 | `void PostRestore()` |  |
| 56 | 55 | `bool IsCollisionModelUsed( CPhysCollide *pCollide ) const` | Debugging: |
| 57 | 56 | `void TraceRay( const Ray_t &ray, unsigned int fMask, IPhysicsTraceFilter *pTraceFilter, trace_t *pTrace )` | Physics world version of the enginetrace API: |
| 58 | 57 | `void SweepCollideable( const CPhysCollide *pCollide, const Vector &vecAbsStart, const Vector &vecAbsEnd, const QAngle &vecAngles, unsigned int fMask, IPhysicsTraceFilter *pTraceFilter, trace_t *pTrace )` |  |
| 59 | 58 | `void GetPerformanceSettings( physics_performanceparams_t *pOutput ) const` | performance tuning |
| 60 | 59 | `void SetPerformanceSettings( const physics_performanceparams_t *pSettings )` |  |
| 61 | 60 | `void ReadStats( physics_stats_t *pOutput )` | perf/cost statistics |
| 62 | 61 | `void ClearStats()` |  |
| 63 | 62 | `unsigned int GetObjectSerializeSize( IPhysicsObject *pObject ) const` |  |
| 64 | 63 | `void SerializeObjectToBuffer( IPhysicsObject *pObject, unsigned char *pBuffer, unsigned int bufferSize )` |  |
| 65 | 64 | `IPhysicsObject *UnserializeObjectFromBuffer( void *pGameData, unsigned char *pBuffer, unsigned int bufferSize, bool enableCollisions )` |  |
| 66 | 65 | `void EnableConstraintNotify( bool bEnable )` |  |
| 67 | 66 | `void DebugCheckContacts(void)` |  |

## IPhysicsFluidController

- **Returned by:** `IPhysicsEnvironment::CreateFluidController()`
- **Declared in:** [public/vphysics_interface.h](../../public/vphysics_interface.h#L998)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IPhysicsFluidController( void )` |  |
| 2 | 1 | `void SetGameData( void *pGameData )` |  |
| 3 | 2 | `void *GetGameData( void ) const` |  |
| 4 | 3 | `void GetSurfacePlane( Vector *pNormal, float *pDist ) const` |  |
| 5 | 4 | `float GetDensity() const` |  |
| 6 | 5 | `void WakeAllSleepingObjects()` |  |
| 7 | 6 | `int GetContents() const` |  |

## IPhysicsFrictionSnapshot

NOTE: This is an iterator for the contact points on an object NOTE: This should only be used temporarily. Holding one of these NOTE: across collision callbacks or calls into simulation will cause errors! NOTE: VPHYSICS may choose to make the data contained within this object invalid NOTE: any time simulation is run.

- **Returned by:** `IPhysicsObject::CreateFrictionSnapshot()`
- **Declared in:** [public/vphysics/friction.h](../../public/vphysics/friction.h#L18)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IPhysicsFrictionSnapshot()` |  |
| 2 | 1 | `bool IsValid()` |  |
| 3 | 2 | `IPhysicsObject *GetObject( int index )` | Object 0 is this object, Object 1 is the other object |
| 4 | 3 | `int GetMaterial( int index )` |  |
| 5 | 4 | `void GetContactPoint( Vector &out )` |  |
| 6 | 5 | `void GetSurfaceNormal( Vector &out )` | points away from source object |
| 7 | 6 | `float GetNormalForce()` |  |
| 8 | 7 | `float GetEnergyAbsorbed()` |  |
| 9 | 8 | `void RecomputeFriction()` | recompute friction (useful if dynamically altering materials/mass) |
| 10 | 9 | `void ClearFrictionForce()` | clear all friction force at this contact point |
| 11 | 10 | `void MarkContactForDelete()` |  |
| 12 | 11 | `void DeleteAllMarkedContacts( bool wakeObjects )` |  |
| 13 | 12 | `void NextFrictionData()` | Move to the next friction data for this object |
| 14 | 13 | `float GetFrictionCoefficient()` |  |

## IPhysicsMotionController

- **Returned by:** `IPhysicsEnvironment::CreateMotionController()`
- **Declared in:** [public/vphysics_interface.h](../../public/vphysics_interface.h#L470)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IPhysicsMotionController( void )` |  |
| 2 | 1 | `void SetEventHandler( IMotionEvent *handler )` |  |
| 3 | 2 | `void AttachObject( IPhysicsObject *pObject, bool checkIfAlreadyAttached )` |  |
| 4 | 3 | `void DetachObject( IPhysicsObject *pObject )` |  |
| 5 | 4 | `int CountObjects( void )` | returns the number of objects currently attached to the controller |
| 6 | 5 | `void GetObjects( IPhysicsObject **pObjectList )` | NOTE: pObjectList is an array with at least CountObjects() allocated |
| 7 | 6 | `void ClearObjects( void )` | detaches all attached objects |
| 8 | 7 | `void WakeObjects( void )` | wakes up all attached objects |
| 9 | 8 | `void SetPriority( priority_t priority )` |  |

## IPhysicsObject

- **Returned by:** `ICollideable::GetVPhysicsObject()`
- **Declared in:** [public/vphysics_interface.h](../../public/vphysics_interface.h#L683)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IPhysicsObject( void )` |  |
| 2 | 1 | `bool IsStatic() const` | returns true if this object is static/unmoveable NOTE: returns false for objects that are not created static, but set EnableMotion(false); Call IsMoveable() to find if the object is static OR has motion disabled |
| 3 | 2 | `bool IsAsleep() const` |  |
| 4 | 3 | `bool IsTrigger() const` |  |
| 5 | 4 | `bool IsFluid() const` | fluids are special triggers with fluid controllers attached, they return true to IsTrigger() as well! |
| 6 | 5 | `bool IsHinged() const` |  |
| 7 | 6 | `bool IsCollisionEnabled() const` |  |
| 8 | 7 | `bool IsGravityEnabled() const` |  |
| 9 | 8 | `bool IsDragEnabled() const` |  |
| 10 | 9 | `bool IsMotionEnabled() const` |  |
| 11 | 10 | `bool IsMoveable() const` | legacy: IsMotionEnabled() && !IsStatic() |
| 12 | 11 | `bool IsAttachedToConstraint(bool bExternalOnly) const` |  |
| 13 | 12 | `void EnableCollisions( bool enable )` | Enable / disable collisions for this object |
| 14 | 13 | `void EnableGravity( bool enable )` | Enable / disable gravity for this object |
| 15 | 14 | `void EnableDrag( bool enable )` | Enable / disable air friction / drag for this object |
| 16 | 15 | `void EnableMotion( bool enable )` | Enable / disable motion (pin / unpin the object) |
| 17 | 16 | `void SetGameData( void *pGameData )` | Game can store data in each object (link back to game object) |
| 18 | 17 | `void *GetGameData( void ) const` |  |
| 19 | 18 | `void SetGameFlags( unsigned short userFlags )` | This flags word can be defined by the game as well |
| 20 | 19 | `unsigned short GetGameFlags( void ) const` |  |
| 21 | 20 | `void SetGameIndex( unsigned short gameIndex )` |  |
| 22 | 21 | `unsigned short GetGameIndex( void ) const` |  |
| 23 | 22 | `void SetCallbackFlags( unsigned short callbackflags )` | setup various callbacks for this object |
| 24 | 23 | `unsigned short GetCallbackFlags( void ) const` | get the current callback state for this object |
| 25 | 24 | `void Wake( void )` | "wakes up" an object NOTE: ALL OBJECTS ARE "Asleep" WHEN CREATED |
| 26 | 25 | `void Sleep( void )` |  |
| 27 | 26 | `void RecheckCollisionFilter()` | call this when the collision filter conditions change due to this object's state (e.g. changing solid type or collision group) |
| 28 | 27 | `void RecheckContactPoints()` | NOTE: Contact points aren't updated when collision rules change, call this to force an update UNDONE: Force this in RecheckCollisionFilter() ? |
| 29 | 28 | `void SetMass( float mass )` | mass accessors |
| 30 | 29 | `float GetMass( void ) const` |  |
| 31 | 30 | `float GetInvMass( void ) const` | get 1/mass (it's cached) |
| 32 | 31 | `Vector GetInertia( void ) const` |  |
| 33 | 32 | `Vector GetInvInertia( void ) const` |  |
| 34 | 33 | `void SetInertia( const Vector &inertia )` |  |
| 35 | 34 | `void SetDamping( const float *speed, const float *rot )` |  |
| 36 | 35 | `void GetDamping( float *speed, float *rot ) const` |  |
| 37 | 36 | `void SetDragCoefficient( float *pDrag, float *pAngularDrag )` | coefficients are optional, pass either |
| 38 | 37 | `void SetBuoyancyRatio( float ratio )` | Override bouyancy |
| 39 | 38 | `int GetMaterialIndex() const` | material index |
| 40 | 39 | `void SetMaterialIndex( int materialIndex )` |  |
| 41 | 40 | `unsigned int GetContents() const` | contents bits |
| 42 | 41 | `void SetContents( unsigned int contents )` |  |
| 43 | 42 | `float GetSphereRadius() const` | Get the radius if this is a sphere object (zero if this is a polygonal mesh) |
| 44 | 43 | `float GetEnergy() const` |  |
| 45 | 44 | `Vector GetMassCenterLocalSpace() const` |  |
| 46 | 45 | `void SetPosition( const Vector &worldPosition, const QAngle &angles, bool isTeleport )` | NOTE: This will teleport the object |
| 47 | 46 | `void SetPositionMatrix( const matrix3x4_t&matrix, bool isTeleport )` |  |
| 48 | 47 | `void GetPosition( Vector *worldPosition, QAngle *angles ) const` |  |
| 49 | 48 | `void GetPositionMatrix( matrix3x4_t *positionMatrix ) const` |  |
| 50 | 49 | `void SetVelocity( const Vector *velocity, const AngularImpulse *angularVelocity )` | force the velocity to a new value NOTE: velocity is in worldspace, angularVelocity is relative to the object's local axes (just like pev->velocity, pev->avelocity) |
| 51 | 50 | `void SetVelocityInstantaneous( const Vector *velocity, const AngularImpulse *angularVelocity )` | like the above, but force the change into the simulator immediately |
| 52 | 51 | `void GetVelocity( Vector *velocity, AngularImpulse *angularVelocity ) const` | NOTE: velocity is in worldspace, angularVelocity is relative to the object's local axes (just like pev->velocity, pev->avelocity) |
| 53 | 52 | `void AddVelocity( const Vector *velocity, const AngularImpulse *angularVelocity )` | NOTE: These are velocities, not forces. i.e. They will have the same effect regardless of the object's mass or inertia |
| 54 | 53 | `void GetVelocityAtPoint( const Vector &worldPosition, Vector *pVelocity ) const` | gets a velocity in the object's local frame of reference at a specific point |
| 55 | 54 | `void GetImplicitVelocity( Vector *velocity, AngularImpulse *angularVelocity ) const` | gets the velocity actually moved by the object in the last simulation update |
| 56 | 55 | `void LocalToWorld( Vector *worldPosition, const Vector &localPosition ) const` | NOTE: These are here for convenience, but you can do them yourself by using the matrix returned from GetPositionMatrix() convenient coordinate system transformations (params - dest, src) |
| 57 | 56 | `void WorldToLocal( Vector *localPosition, const Vector &worldPosition ) const` |  |
| 58 | 57 | `void LocalToWorldVector( Vector *worldVector, const Vector &localVector ) const` | transforms a vector (no translation) from object-local to world space |
| 59 | 58 | `void WorldToLocalVector( Vector *localVector, const Vector &worldVector ) const` | transforms a vector (no translation) from world to object-local space |
| 60 | 59 | `void ApplyForceCenter( const Vector &forceVector )` | push on an object force vector is direction & magnitude of impulse kg in / s |
| 61 | 60 | `void ApplyForceOffset( const Vector &forceVector, const Vector &worldPosition )` |  |
| 62 | 61 | `void ApplyTorqueCenter( const AngularImpulse &torque )` | apply torque impulse. This will change the angular velocity on the object. HL Axes, kg degrees / s |
| 63 | 62 | `void CalculateForceOffset( const Vector &forceVector, const Vector &worldPosition, Vector *centerForce, AngularImpulse *centerTorque ) const` | Calculates the force/torque on the center of mass for an offset force impulse (pass output to ApplyForceCenter / ApplyTorqueCenter) |
| 64 | 63 | `void CalculateVelocityOffset( const Vector &forceVector, const Vector &worldPosition, Vector *centerVelocity, AngularImpulse *centerAngularVelocity ) const` | Calculates the linear/angular velocities on the center of mass for an offset force impulse (pass output to AddVelocity) |
| 65 | 64 | `float CalculateLinearDrag( const Vector &unitDirection ) const` | calculate drag scale |
| 66 | 65 | `float CalculateAngularDrag( const Vector &objectSpaceRotationAxis ) const` |  |
| 67 | 66 | `bool GetContactPoint( Vector *contactPoint, IPhysicsObject **contactObject ) const` | returns true if the object is in contact with another object if true, puts a point on the contact surface in contactPoint, and a pointer to the object in contactObject NOTE: You can pass NULL for either to avoid computations BUGBUG: Use CreateFrictionSnapshot instead of this - this is a simple hack |
| 68 | 67 | `void SetShadow( float maxSpeed, float maxAngularSpeed, bool allowPhysicsMovement, bool allowPhysicsRotation )` | refactor this a bit - move some of this to IPhysicsShadowController |
| 69 | 68 | `void UpdateShadow( const Vector &targetPosition, const QAngle &targetAngles, bool tempDisableGravity, float timeOffset )` |  |
| 70 | 69 | `int GetShadowPosition( Vector *position, QAngle *angles ) const` | returns number of ticks since last Update() call |
| 71 | 70 | `IPhysicsShadowController *GetShadowController( void ) const` |  |
| 72 | 71 | `void RemoveShadowController()` |  |
| 73 | 72 | `float ComputeShadowControl( const hlshadowcontrol_params_t &params, float secondsToArrival, float dt )` | applies the math of the shadow controller to this object. for use in your own controllers returns the new value of secondsToArrival with dt time elapsed |
| 74 | 73 | `const CPhysCollide *GetCollide( void ) const` |  |
| 75 | 74 | `const char *GetName() const` |  |
| 76 | 75 | `void BecomeTrigger()` |  |
| 77 | 76 | `void RemoveTrigger()` |  |
| 78 | 77 | `void BecomeHinged( int localAxis )` | sets the object to be hinged. Fixed it place, but able to rotate around one axis. |
| 79 | 78 | `void RemoveHinged()` | resets the object to original state |
| 80 | 79 | `IPhysicsFrictionSnapshot *CreateFrictionSnapshot()` | used to iterate the contact points of an object |
| 81 | 80 | `void DestroyFrictionSnapshot( IPhysicsFrictionSnapshot *pSnapshot )` |  |
| 82 | 81 | `void OutputDebugInfo() const` | dumps info about the object to Msg() |

## IPhysicsObjectPairHash

- **Returned by:** `IPhysics::CreateObjectPairHash()`
- **Declared in:** [public/vphysics/object_hash.h](../../public/vphysics/object_hash.h#L13)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IPhysicsObjectPairHash()` |  |
| 2 | 1 | `void AddObjectPair( void *pObject0, void *pObject1 )` |  |
| 3 | 2 | `void RemoveObjectPair( void *pObject0, void *pObject1 )` |  |
| 4 | 3 | `bool IsObjectPairInHash( void *pObject0, void *pObject1 )` |  |
| 5 | 4 | `void RemoveAllPairsForObject( void *pObject0 )` |  |
| 6 | 5 | `bool IsObjectInHash( void *pObject0 )` |  |
| 7 | 6 | `int GetPairCountForObject( void *pObject0 )` | Used to iterate over all pairs an object is part of |
| 8 | 7 | `int GetPairListForObject( void *pObject0, int nMaxCount, void **ppObjectList )` |  |

## IPhysicsPlayerController

- **Returned by:** `IPhysicsEnvironment::CreatePlayerController()`
- **Declared in:** [public/vphysics/player_controller.h](../../public/vphysics/player_controller.h#L19)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IPhysicsPlayerController( void )` |  |
| 2 | 1 | `void Update( const Vector &position, const Vector &velocity, float secondsToArrival, bool onground, IPhysicsObject *ground )` |  |
| 3 | 2 | `void SetEventHandler( IPhysicsPlayerControllerEvent *handler )` |  |
| 4 | 3 | `bool IsInContact( void )` |  |
| 5 | 4 | `void MaxSpeed( const Vector &maxVelocity )` |  |
| 6 | 5 | `void SetObject( IPhysicsObject *pObject )` | allows game code to change collision models |
| 7 | 6 | `int GetShadowPosition( Vector *position, QAngle *angles )` | UNDONE: Refactor this and shadow controllers into a single class/interface through IPhysicsObject |
| 8 | 7 | `void StepUp( float height )` |  |
| 9 | 8 | `void Jump()` |  |
| 10 | 9 | `void GetShadowVelocity( Vector *velocity )` |  |
| 11 | 10 | `IPhysicsObject *GetObject()` |  |
| 12 | 11 | `void GetLastImpulse( Vector *pOut )` |  |
| 13 | 12 | `void SetPushMassLimit( float maxPushMass )` |  |
| 14 | 13 | `void SetPushSpeedLimit( float maxPushSpeed )` |  |
| 15 | 14 | `float GetPushMassLimit()` |  |
| 16 | 15 | `float GetPushSpeedLimit()` |  |
| 17 | 16 | `bool WasFrozen()` |  |

## IPhysicsShadowController

UNDONE: At some point allow this to be parameterized using hlshadowcontrol_params_t. All of the infrastructure is in place to do that.

- **Returned by:** `IPhysicsEnvironment::CreateShadowController()`
- **Declared in:** [public/vphysics_interface.h](../../public/vphysics_interface.h#L422)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IPhysicsShadowController( void )` |  |
| 2 | 1 | `void Update( const Vector &position, const QAngle &angles, float timeOffset )` |  |
| 3 | 2 | `void MaxSpeed( float maxSpeed, float maxAngularSpeed )` |  |
| 4 | 3 | `void StepUp( float height )` |  |
| 5 | 4 | `void SetTeleportDistance( float teleportDistance )` | If the teleport distance is non-zero, the object will be teleported to the target location when the error exceeds this quantity. |
| 6 | 5 | `bool AllowsTranslation()` |  |
| 7 | 6 | `bool AllowsRotation()` |  |
| 8 | 7 | `void SetPhysicallyControlled( bool isPhysicallyControlled )` | There are two classes of shadow objects: 1) Game physics controlled, shadow follows game physics (this is the default) 2) Physically controlled - shadow position is a target, but the game hasn't guaranteed that the space can be occupied by this object |
| 9 | 8 | `bool IsPhysicallyControlled()` |  |
| 10 | 9 | `void GetLastImpulse( Vector *pOut )` |  |
| 11 | 10 | `void UseShadowMaterial( bool bUseShadowMaterial )` |  |
| 12 | 11 | `void ObjectMaterialChanged( int materialIndex )` |  |
| 13 | 12 | `float GetTargetPosition( Vector *pPositionOut, QAngle *pAnglesOut )` | Basically get the last inputs to IPhysicsShadowController::Update(), returns last input to timeOffset in Update() |
| 14 | 13 | `float GetTeleportDistance( void )` |  |
| 15 | 14 | `void GetMaxSpeed( float *pMaxSpeedOut, float *pMaxAngularSpeedOut )` |  |

## IPhysicsSpring

- **Returned by:** `IPhysicsEnvironment::CreateSpring()`
- **Declared in:** [public/vphysics_interface.h](../../public/vphysics_interface.h#L860)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IPhysicsSpring( void )` |  |
| 2 | 1 | `void GetEndpoints( Vector *worldPositionStart, Vector *worldPositionEnd )` |  |
| 3 | 2 | `void SetSpringConstant( float flSpringContant)` |  |
| 4 | 3 | `void SetSpringDamping( float flSpringDamping)` |  |
| 5 | 4 | `void SetSpringLength( float flSpringLenght)` |  |
| 6 | 5 | `IPhysicsObject *GetStartObject( void )` | Get the starting object |
| 7 | 6 | `IPhysicsObject *GetEndObject( void )` | Get the end object |

## IPhysicsVehicleController

- **Returned by:** `IPhysicsEnvironment::CreateVehicleController()`
- **Declared in:** [public/vphysics/vehicles.h](../../public/vphysics/vehicles.h#L76)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IPhysicsVehicleController()` |  |
| 2 | 1 | `void Update( float dt, vehicle_controlparams_t &controls )` | call this from the game code with the control parameters |
| 3 | 2 | `const vehicle_operatingparams_t &GetOperatingParams()` |  |
| 4 | 3 | `const vehicleparams_t &GetVehicleParams()` |  |
| 5 | 4 | `vehicleparams_t &GetVehicleParamsForChange()` |  |
| 6 | 5 | `float UpdateBooster(float dt)` |  |
| 7 | 6 | `int GetWheelCount(void)` |  |
| 8 | 7 | `IPhysicsObject *GetWheel(int index)` |  |
| 9 | 8 | `bool GetWheelContactPoint( int index, Vector *pContactPoint, int *pSurfaceProps )` |  |
| 10 | 9 | `void SetSpringLength(int wheelIndex, float length)` |  |
| 11 | 10 | `void SetWheelFriction(int wheelIndex, float friction)` |  |
| 12 | 11 | `void OnVehicleEnter( void )` |  |
| 13 | 12 | `void OnVehicleExit( void )` |  |
| 14 | 13 | `void SetEngineDisabled( bool bDisable )` |  |
| 15 | 14 | `bool IsEngineDisabled( void )` |  |
| 16 | 15 | `void GetCarSystemDebugData( vehicle_debugcarsystem_t &debugCarSystem )` | Debug |
| 17 | 16 | `void VehicleDataReload()` |  |

## IPlayerInfo

- **Returned by:** `IPlayerInfoManager::GetPlayerInfo()`
- **Declared in:** [public/game/server/iplayerinfo.h](../../public/game/server/iplayerinfo.h#L101)

| # | Function | Notes |
|--:|---|---|
| 0 | `const char *GetName()` |  |
| 1 | `int GetUserID()` | returns the userid (slot number) |
| 2 | `const char *GetNetworkIDString()` | returns the string of their network (i.e Steam) ID |
| 3 | `int GetTeamIndex()` | returns the team the player is on |
| 4 | `void ChangeTeam( int iTeamNum )` | changes the player to a new team (if the game dll logic allows it) |
| 5 | `int GetFragCount()` | returns the number of kills this player has (exact meaning is mod dependent) |
| 6 | `int GetDeathCount()` | returns the number of deaths this player has (exact meaning is mod dependent) |
| 7 | `bool IsConnected()` | returns if this player slot is actually valid |
| 8 | `int GetArmorValue()` | returns the armor/health of the player (exact meaning is mod dependent) |
| 9 | `bool IsHLTV()` | various player flags |
| 10 | `bool IsPlayer()` |  |
| 11 | `bool IsFakeClient()` |  |
| 12 | `bool IsDead()` |  |
| 13 | `bool IsInAVehicle()` |  |
| 14 | `bool IsObserver()` |  |
| 15 | `const Vector GetAbsOrigin()` | player position and size |
| 16 | `const QAngle GetAbsAngles()` |  |
| 17 | `const Vector GetPlayerMins()` |  |
| 18 | `const Vector GetPlayerMaxs()` |  |
| 19 | `const char *GetWeaponName()` | the name of the weapon currently being carried |
| 20 | `const char *GetModelName()` | the name of the player model in use |
| 21 | `const int GetHealth()` | current player health |
| 22 | `const int GetMaxHealth()` | max health value |
| 23 | `CBotCmd GetLastUserCommand()` | the last user input from this player |
| 24 | `bool IsReplay()` |  |

## IPlayerInfo_V1

Old version support

- **Returned by:** `IPlayerInfoManager_V1::GetPlayerInfo()`
- **Declared in:** [game/server/playerinfomanager.cpp](../../game/server/playerinfomanager.cpp#L22)

| # | Function | Notes |
|--:|---|---|
| 0 | `const char *GetName()` |  |
| 1 | `int GetUserID()` | returns the userid (slot number) |
| 2 | `const char *GetNetworkIDString()` | returns the string of their network (i.e Steam) ID |
| 3 | `int GetTeamIndex()` | returns the team the player is on |
| 4 | `void ChangeTeam( int iTeamNum )` | changes the player to a new team (if the game dll logic allows it) |
| 5 | `int GetFragCount()` | returns the number of kills this player has (exact meaning is mod dependent) |
| 6 | `int GetDeathCount()` | returns the number of deaths this player has (exact meaning is mod dependent) |
| 7 | `bool IsConnected()` | returns if this player slot is actually valid |
| 8 | `int GetArmorValue()` | returns the armor/health of the player (exact meaning is mod dependent) |

## IRecordingSession

- **Returned by:** `IClientReplayContext::GetRecordingSession()`
- **Declared in:** [common/replay/irecordingsession.h](../../common/replay/irecordingsession.h#L19)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `void AddBlock( CBaseRecordingSessionBlock *pBlock )` |  |

## IRecordingSessionBlockManager

- **Returned by:** `IClientReplayContext::GetRecordingSessionBlockManager()`
- **Declared in:** [common/replay/irecordingsessionblockmanager.h](../../common/replay/irecordingsessionblockmanager.h#L18)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `CBaseRecordingSessionBlock *GetBlock( ReplayHandle_t hBlock )` |  |
| 3 | 2 | `void DeleteBlock( CBaseRecordingSessionBlock *pBlock )` |  |
| 4 | 3 | `void UnloadBlock( CBaseRecordingSessionBlock *pBlock )` |  |
| 5 | 4 | `const char *GetBlockPath() const` |  |
| 6 | 5 | `void LoadBlockFromFileName( const char *pFilename, IRecordingSession *pSession )` |  |

## IRecordingSessionManager

- **Returned by:** `IClientReplayContext::GetRecordingSessionManager()`
- **Declared in:** [common/replay/irecordingsessionmanager.h](../../common/replay/irecordingsessionmanager.h#L22)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 2 | `CBaseRecordingSession *FindSession( ReplayHandle_t hSession )` |  |
| 3 | 1 | `const CBaseRecordingSession *FindSession( ReplayHandle_t hSession ) const` |  |
| 4 | 3 | `void FlagSessionForFlush( CBaseRecordingSession *pSession, bool bForceImmediate )` |  |
| 5 | 4 | `int GetServerStartTickForSession( ReplayHandle_t hSession )` |  |

## IReplayErrorSystem

Replay error system

- **Returned by:** `IClientReplayContext::GetErrorSystem()`
- **Declared in:** [common/replay/ireplayerrorsystem.h](../../common/replay/ireplayerrorsystem.h#L24)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `void AddErrorFromTokenName( const char *pToken )` |  |
| 3 | 2 | `void AddFormattedErrorFromTokenName( const char *pFormatToken, KeyValues *pFormatArgs )` |  |

## IReplayManager

- **Returned by:** `IClientReplayContext::GetReplayManager()`
- **Declared in:** [common/replay/ireplaymanager.h](../../common/replay/ireplaymanager.h#L24)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `CReplay *GetReplay( ReplayHandle_t hReplay )` |  |
| 3 | 2 | `CReplay *GetPlayingReplay()` |  |
| 4 | 3 | `CReplay *GetReplayForCurrentLife()` |  |
| 5 | 4 | `void FlagReplayForFlush( CReplay *pReplay, bool bForceImmediate )` |  |
| 6 | 5 | `void DeleteReplay( ReplayHandle_t hReplay, bool bNotifyUI )` |  |
| 7 | 6 | `int GetReplayCount() const` |  |
| 8 | 7 | `int GetUnrenderedReplayCount()` | Get the number of unrendered replays |
| 9 | 8 | `void GetReplays( CUtlLinkedList< CReplay *, int > &lstReplays )` |  |
| 10 | 9 | `void GetReplaysAsQueryableItems( CUtlLinkedList< IQueryableReplayItem *, int > &lstReplays )` |  |
| 11 | 10 | `float GetDownloadProgress( const CReplay *pReplay )` |  |
| 12 | 11 | `const char *GetReplaysDir() const` |  |

## IReplayMovie

- **Returned by:** `IReplayMovieManager::GetMovie()`
- **Declared in:** [common/replay/ireplaymovie.h](../../common/replay/ireplaymovie.h#L18)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `const CReplayTime &GetItemDate() const` | From `IQueryableReplayItem`. |
| 3 | 2 | `bool IsItemRendered() const` | From `IQueryableReplayItem`. |
| 4 | 3 | `CReplay *GetItemReplay()` | From `IQueryableReplayItem`. |
| 5 | 4 | `ReplayHandle_t GetItemReplayHandle() const` | From `IQueryableReplayItem`. |
| 6 | 5 | `QueryableReplayItemHandle_t GetItemHandle() const` | From `IQueryableReplayItem`. Get the handle of this item |
| 7 | 6 | `const wchar_t *GetItemTitle() const` | From `IQueryableReplayItem`. |
| 8 | 7 | `void SetItemTitle( const wchar_t *pTitle )` | From `IQueryableReplayItem`. |
| 9 | 8 | `float GetItemLength() const` | From `IQueryableReplayItem`. |
| 10 | 9 | `void *GetUserData()` | From `IQueryableReplayItem`. |
| 11 | 10 | `void SetUserData( void *pUserData )` | From `IQueryableReplayItem`. |
| 12 | 11 | `bool IsItemAMovie() const` | From `IQueryableReplayItem`. |
| 13 | 12 | `ReplayHandle_t GetMovieHandle() const` |  |
| 14 | 13 | `ReplayHandle_t GetReplayHandle() const` |  |
| 15 | 14 | `const ReplayRenderSettings_t &GetRenderSettings()` |  |
| 16 | 15 | `void GetFrameDimensions( int &nWidth, int &nHeight )` |  |
| 17 | 16 | `void SetIsRendered( bool bIsRendered )` |  |
| 18 | 17 | `void SetMovieFilename( const char *pFilename )` |  |
| 19 | 18 | `const char *GetMovieFilename() const` |  |
| 20 | 19 | `void SetMovieTitle( const wchar_t *pTitle )` |  |
| 21 | 20 | `void SetRenderTime( float flRenderTime )` |  |
| 22 | 21 | `float GetRenderTime() const` |  |
| 23 | 22 | `void CaptureRecordTime()` |  |
| 24 | 23 | `void SetLength( float flLength )` |  |
| 25 | 24 | `bool IsUploaded() const` |  |
| 26 | 25 | `void SetUploaded( bool bUploaded )` |  |
| 27 | 26 | `void SetUploadURL( const char *pURL )` |  |
| 28 | 27 | `const char *GetUploadURL() const` |  |

## IReplayMovieManager

- **Returned by:** `IClientReplayContext::GetMovieManager()`
- **Declared in:** [common/replay/ireplaymoviemanager.h](../../common/replay/ireplaymoviemanager.h#L27)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `int GetMovieCount()` |  |
| 3 | 2 | `void GetMovieList( CUtlLinkedList< IReplayMovie * > &list )` | Fills the list with all movies |
| 4 | 3 | `IReplayMovie *GetMovie( ReplayHandle_t hMovie )` |  |
| 5 | 4 | `IReplayMovie *CreateAndAddMovie( ReplayHandle_t hReplay )` | Creates and adds a movie based on the given replay |
| 6 | 5 | `void DeleteMovie( ReplayHandle_t hMovie )` | Delete a movie |
| 7 | 6 | `int GetNumMoviesDependentOnReplay( const CReplay *pReplay )` | Get the number of movies that depend on the given replay |
| 8 | 7 | `void GetCachedMovieTitleAndClear( wchar_t *pOut, int nOutBufLength )` | TODO: This is a hack - fix this |
| 9 | 8 | `void SetPendingMovie( IReplayMovie *pMovie )` |  |
| 10 | 9 | `IReplayMovie *GetPendingMovie()` |  |
| 11 | 10 | `void FlagMovieForFlush( IReplayMovie *pMovie, bool bImmediate )` |  |
| 12 | 11 | `void GetMoviesAsQueryableItems( CUtlLinkedList< IQueryableReplayItem *, int > &lstMovies )` |  |
| 13 | 12 | `const char *GetRenderDir() const` |  |
| 14 | 13 | `const char *GetRawExportDir() const` |  |
| 15 | 14 | `bool IsRendering() const` | TODO: Is this the best place for code that actually manages rendering? |
| 16 | 15 | `bool RenderingCancelled() const` |  |
| 17 | 16 | `void RenderMovie( RenderMovieParams_t const& params )` | Renders the given replay - or if params.hReplay is -1, render all unrendered replays |
| 18 | 17 | `void RenderNextMovie()` |  |
| 19 | 18 | `void CompleteRender( bool bSuccess, bool bShowBrowser )` |  |
| 20 | 19 | `void CancelRender()` |  |
| 21 | 20 | `void ClearRenderCancelledFlag()` |  |

## IReplayPerformanceController

- **Returned by:** `IClientReplayContext::GetPerformanceController()`
- **Declared in:** [common/replay/ireplayperformancecontroller.h](../../common/replay/ireplayperformancecontroller.h#L56)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `void SetEditor( IReplayPerformanceEditor *pEditor )` |  |
| 3 | 2 | `bool IsPlaybackDataLeft()` |  |
| 4 | 3 | `void StartRecording( CReplay *pReplay, bool bSnip )` |  |
| 5 | 4 | `void NotifyRewinding()` |  |
| 6 | 5 | `void Stop()` |  |
| 7 | 6 | `bool SaveAsync()` |  |
| 8 | 7 | `bool SaveAsAsync( const wchar *pTitle )` |  |
| 9 | 8 | `bool IsSaving() const` |  |
| 10 | 9 | `void SaveThink()` |  |
| 11 | 10 | `bool GetLastSaveStatus() const` |  |
| 12 | 11 | `bool IsRecording() const` |  |
| 13 | 12 | `bool IsPlaying() const` |  |
| 14 | 13 | `bool IsDirty() const` |  |
| 15 | 14 | `void NotifyDirty()` |  |
| 16 | 15 | `CReplayPerformance *GetPerformance()` |  |
| 17 | 16 | `CReplayPerformance *GetSavedPerformance()` |  |
| 18 | 17 | `bool HasSavedPerformance()` |  |
| 19 | 18 | `void NotifyPauseState( bool bPaused )` |  |
| 20 | 19 | `void ClearRewinding()` |  |
| 21 | 20 | `void OnSignonStateFull()` |  |
| 22 | 21 | `float GetPlaybackTimeScale() const` |  |
| 23 | 22 | `void AddEvent_Camera_Change_FirstPerson( float flTime, int nEntityIndex )` | Recorder-specific: |
| 24 | 23 | `void AddEvent_Camera_Change_ThirdPerson( float flTime, int nEntityIndex )` |  |
| 25 | 24 | `void AddEvent_Camera_Change_Free( float flTime )` |  |
| 26 | 25 | `void AddEvent_Camera_ChangePlayer( float flTime, int nEntIndex )` |  |
| 27 | 26 | `void AddEvent_Camera_SetView( const SetViewParams_t &params )` |  |
| 28 | 27 | `void AddEvent_TimeScale( float flTime, float flScale )` |  |

## IReplayPerformanceManager

- **Returned by:** `IClientReplayContext::GetPerformanceManager()`
- **Declared in:** [common/replay/ireplayperformancemanager.h](../../common/replay/ireplayperformancemanager.h#L22)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `CReplayPerformance *CreatePerformance( CReplay *pReplay )` |  |
| 3 | 2 | `void DeletePerformance( CReplayPerformance *pPerformance )` |  |
| 4 | 3 | `const char *GetRelativePath() const` |  |
| 5 | 4 | `const char *GetFullPath() const` |  |
| 6 | 5 | `const char *GeneratePerformanceFilename( CReplay *pReplay )` |  |

## IReplayRenderQueue

- **Returned by:** `IClientReplayContext::GetRenderQueue()`
- **Declared in:** [common/replay/ireplayrenderqueue.h](../../common/replay/ireplayrenderqueue.h#L18)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `void Add( ReplayHandle_t hReplay, int iPerformance )` |  |
| 3 | 2 | `void Remove( ReplayHandle_t hReplay, int iPerformance )` |  |
| 4 | 3 | `void Clear()` |  |
| 5 | 4 | `int GetCount() const` |  |
| 6 | 5 | `bool GetEntryData( int iIndex, ReplayHandle_t *pHandleOut, int *pPerformanceOut ) const` |  |
| 7 | 6 | `bool IsInQueue( ReplayHandle_t hReplay, int iPerformance ) const` |  |

## IReplayScreenshotManager

- **Returned by:** `IClientReplayContext::GetScreenshotManager()`
- **Declared in:** [common/replay/ireplayscreenshotmanager.h](../../common/replay/ireplayscreenshotmanager.h#L22)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `void CaptureScreenshot( CaptureScreenshotParams_t& params )` |  |
| 3 | 2 | `void GetUnpaddedScreenshotSize( int &nOutWidth, int &nOutHeight )` |  |
| 4 | 3 | `void DeleteScreenshotsForReplay( CReplay *pReplay )` |  |

## IReplayServer

- **Returned by:** `IEngineReplay::GetReplayServer()`
- **Declared in:** [common/replay/ireplayserver.h](../../common/replay/ireplayserver.h#L33)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `IServer *GetBaseServer()` | get Replay base server interface |
| 3 | 2 | `IReplayDirector *GetDirector()` | get director interface |
| 4 | 3 | `int GetReplaySlot()` | return entity index-1 of Replay in game |
| 5 | 4 | `float GetOnlineTime()` | seconds since broadcast started |
| 6 | 5 | `void BroadcastEvent(IGameEvent *event)` | send a director command to all specs |
| 7 | 6 | `bool IsRecording()` |  |
| 8 | 7 | `void StartRecording()` |  |
| 9 | 8 | `void StopRecording()` |  |

## IReplaySessionRecorder

- **Returned by:** `IServerReplayContext::GetSessionRecorder()`
- **Declared in:** [common/replay/ireplaysessionrecorder.h](../../common/replay/ireplaysessionrecorder.h#L17)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `void StartRecording()` |  |
| 3 | 2 | `void StopRecording( bool bAborting )` |  |
| 4 | 3 | `void SetCurrentRecordingStartTick( int nStartTick )` |  |

## IScheme

Holds all panel rendering data This functionality is all wrapped in the Panel::GetScheme*() functions

- **Returned by:** `ISchemeManager::GetIScheme()`
- **Declared in:** [public/vgui/IScheme.h](../../public/vgui/IScheme.h#L34)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `const char *GetResourceString(const char *stringName)` |  |
| 3 | 2 | `IBorder *GetBorder(const char *borderName)` | returns a pointer to an existing border |
| 4 | 3 | `HFont GetFont(const char *fontName, bool proportional = false)` | returns a pointer to an existing font |
| 5 | 4 | `char const *GetFontName( const HFont& font )` | inverse font lookup |
| 6 | 5 | `Color GetColor(const char *colorName, Color defaultColor)` | colors |
| 7 | 6 | `int GetBorderCount() const` | Get the number of borders |
| 8 | 7 | `IBorder *GetBorderAtIndex( int iIndex )` | Get the border at the given index |
| 9 | 8 | `int GetFontCount() const` | Get the number of fonts |
| 10 | 9 | `HFont GetFontAtIndex( int iIndex )` | Get the font at the given index |
| 11 | 10 | `const KeyValues *GetColorData() const` | Get color data |

## IServer

- **Returned by:** `IEngineReplay::GetReplayServerAsIServer()`
- **Declared in:** [public/iserver.h](../../public/iserver.h#L23)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IConnectionlessPacketHandler( void )` | From `IConnectionlessPacketHandler`. |
| 2 | 1 | `bool ProcessConnectionlessPacket( netpacket_t *packet )` | From `IConnectionlessPacketHandler`. process a connectionless packet |
| 3 | 2 | `int GetNumClients( void ) const` | returns current number of clients |
| 4 | 3 | `int GetNumProxies( void ) const` | returns number of attached HLTV proxies |
| 5 | 4 | `int GetNumFakeClients() const` | returns number of fake clients/bots |
| 6 | 5 | `int GetMaxClients( void ) const` | returns current client limit |
| 7 | 6 | `IClient *GetClient( int index )` | returns interface to client |
| 8 | 7 | `int GetClientCount() const` | returns number of clients slots (used & unused) |
| 9 | 8 | `int GetUDPPort( void ) const` | returns current used UDP port |
| 10 | 9 | `float GetTime( void ) const` | returns game world time |
| 11 | 10 | `int GetTick( void ) const` | returns game world tick |
| 12 | 11 | `float GetTickInterval( void ) const` | tick interval in seconds |
| 13 | 12 | `const char *GetName( void ) const` | public server name |
| 14 | 13 | `const char *GetMapName( void ) const` | current map name (BSP) |
| 15 | 14 | `int GetSpawnCount( void ) const` |  |
| 16 | 15 | `int GetNumClasses( void ) const` |  |
| 17 | 16 | `int GetClassBits( void ) const` |  |
| 18 | 17 | `void GetNetStats( float &avgIn, float &avgOut )` | total net in/out in bytes/sec |
| 19 | 18 | `int GetNumPlayers()` |  |
| 20 | 19 | `bool GetPlayerInfo( int nClientIndex, player_info_t *pinfo )` |  |
| 21 | 20 | `bool IsActive( void ) const` |  |
| 22 | 21 | `bool IsLoading( void ) const` |  |
| 23 | 22 | `bool IsDedicated( void ) const` |  |
| 24 | 23 | `bool IsPaused( void ) const` |  |
| 25 | 24 | `bool IsMultiplayer( void ) const` |  |
| 26 | 25 | `bool IsPausable() const` |  |
| 27 | 26 | `bool IsHLTV() const` |  |
| 28 | 27 | `bool IsReplay() const` |  |
| 29 | 28 | `const char * GetPassword() const` | returns the password or NULL if none set |
| 30 | 29 | `void SetPaused(bool paused)` |  |
| 31 | 30 | `void SetPassword(const char *password)` | set password (NULL to disable) |
| 32 | 32 | `void BroadcastMessage( INetMessage &msg, bool onlyActive = false, bool reliable = false)` |  |
| 33 | 31 | `void BroadcastMessage( INetMessage &msg, IRecipientFilter &filter )` |  |
| 34 | 33 | `void DisconnectClient( IClient *client, const char *reason )` |  |

## IServerReplayContext

- **Returned by:** `IReplaySystem::SV_GetContext()`
- **Declared in:** [common/replay/iserverreplaycontext.h](../../common/replay/iserverreplaycontext.h#L26)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `bool Init( CreateInterfaceFn fnCreateFactory )` | From `IReplayContext`. |
| 3 | 2 | `void Shutdown()` | From `IReplayContext`. |
| 4 | 3 | `void Think()` | From `IReplayContext`. |
| 5 | 4 | `bool IsInitialized() const` | From `IReplayContext`. |
| 6 | 5 | `const char *GetRelativeBaseDir() const` | From `IReplayContext`. Returns path to wherever the index .dmx lives relative to the game path, e.g. "replay\client\" |
| 7 | 6 | `const char *GetBaseDir() const` | From `IReplayContext`. Returns full directory to wherever the index .dmx lives, e.g. c:\program files (x86)\steam\steamapps\&lt;username>\team fortress 2\tf\replays\&lt;client\|server>\ -- NOTE: includes trailing slash |
| 8 | 7 | `const char *GetReplaySubDir() const` | From `IReplayContext`. Returns "client" or "server" |
| 9 | 8 | `IReplayErrorSystem *GetErrorSystem()` | From `IReplayContext`. |
| 10 | 9 | `IRecordingSessionManager *GetRecordingSessionManager()` | From `IReplayContext`. |
| 11 | 10 | `IRecordingSessionBlockManager *GetRecordingSessionBlockManager()` | From `IReplayContext`. |
| 12 | 11 | `IRecordingSession *GetRecordingSession( ReplayHandle_t hSession )` | From `IReplayContext`. |
| 13 | 12 | `void FlagForConVarSanityCheck()` | Checks replay_enable / replay_local_fileserver_path / replay_downloadurlport / replay_downloadurlpath |
| 14 | 13 | `IGameEvent *CreateReplaySessionInfoEvent()` | Create "replay_sessioninfo" event w/ appropriate fields filled in |
| 15 | 14 | `IReplaySessionRecorder *GetSessionRecorder()` |  |
| 16 | 15 | `const char *GetLocalFileServerPath() const` | Returns the local path where session blocks and such should be published for download |
| 17 | 16 | `void CreateSessionOnClient( int nClientSlot )` |  |

## IShader

The public methods exposed by each shader

- **Returned by:** `IShaderDLLInternal::GetShader()`
- **Declared in:** [public/materialsystem/IShader.h](../../public/materialsystem/IShader.h#L68)

| # | Function | Notes |
|--:|---|---|
| 0 | `char const* GetName( ) const` |  |
| 1 | `char const* GetFallbackShader( IMaterialVar** params ) const` | returns the shader fallbacks |
| 2 | `int GetNumParams( ) const` | Shader parameters |
| 3 | `void InitShaderParams( IMaterialVar** ppParams, const char *pMaterialName )` | These functions must be implemented by the shader |
| 4 | `void InitShaderInstance( IMaterialVar** ppParams, IShaderInit *pShaderInit, const char *pMaterialName, const char *pTextureGroupName )` |  |
| 5 | `void DrawElements( IMaterialVar **params, int nModulationFlags, IShaderShadow* pShaderShadow, IShaderDynamicAPI* pShaderAPI, VertexCompressionType_t vertexCompression, CBasePerMaterialContextData **pContextDataPtr )` |  |
| 6 | `char const* GetParamName( int paramIndex ) const` |  |
| 7 | `char const* GetParamHelp( int paramIndex ) const` |  |
| 8 | `ShaderParamType_t GetParamType( int paramIndex ) const` |  |
| 9 | `char const* GetParamDefault( int paramIndex ) const` |  |
| 10 | `int ComputeModulationFlags( IMaterialVar** params, IShaderDynamicAPI* pShaderAPI )` | FIXME: Figure out a better way to do this? |
| 11 | `bool NeedsPowerOfTwoFrameBufferTexture( IMaterialVar **params, bool bCheckSpecificToThisFrame = true ) const` |  |
| 12 | `bool NeedsFullFrameBufferTexture( IMaterialVar **params, bool bCheckSpecificToThisFrame ) const` |  |
| 13 | `bool IsTranslucent( IMaterialVar **params ) const` |  |
| 14 | `int GetParamFlags( int paramIndex ) const` |  |
| 15 | `int GetFlags() const` |  |

## IShaderBuffer

A shader buffer returns a block of memory which must be released when done with it

- **Returned by:** `IShaderDevice::CompileShader()`
- **Declared in:** [public/shaderapi/IShaderDevice.h](../../public/shaderapi/IShaderDevice.h#L128)

| # | Function | Notes |
|--:|---|---|
| 0 | `size_t GetSize() const` |  |
| 1 | `const void* GetBits() const` |  |
| 2 | `void Release()` |  |

## ISpatialQuery

- **Returned by:** `IVEngineClient::GetBSPTreeQuery()`
- **Declared in:** [public/bsptreedata.h](../../public/bsptreedata.h#L64)

| # | Function | Notes |
|--:|---|---|
| 0 | `int LeafCount() const` |  |
| 1 | `bool EnumerateLeavesAtPoint( Vector const& pt, ISpatialLeafEnumerator* pEnum, intp context )` | Enumerates the leaves along a ray, box, etc. |
| 2 | `bool EnumerateLeavesInBox( Vector const& mins, Vector const& maxs, ISpatialLeafEnumerator* pEnum, intp context )` |  |
| 3 | `bool EnumerateLeavesInSphere( Vector const& center, float radius, ISpatialLeafEnumerator* pEnum, intp context )` |  |
| 4 | `bool EnumerateLeavesAlongRay( Ray_t const& ray, ISpatialLeafEnumerator* pEnum, intp context )` |  |

## ITempEntsSystem

Shared interface to temp entities

- **Returned by:** `IServerTools::GetTempEntsSystem()`
- **Declared in:** [game/shared/itempents.h](../../game/shared/itempents.h#L26)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IPredictionSystem()` | From `IPredictionSystem`. |
| 2 | 1 | `bool SuppressTE( IRecipientFilter& filter )` | **Added for Black Mesa.** |
| 3 | 2 | `void ArmorRicochet( IRecipientFilter& filer, float delay, const Vector* pos, const Vector* dir )` |  |
| 4 | 3 | `void BeamEntPoint( IRecipientFilter& filer, float delay, int nStartEntity, const Vector *start, int nEndEntity, const Vector* end, int modelindex, int haloindex, int startframe, int framerate, float life, float width, float endWidth, int fadeLength, float amplitude, int r, int g, int b, int a, int speed )` |  |
| 5 | 4 | `void BeamEnts( IRecipientFilter& filer, float delay, int start, int end, int modelindex, int haloindex, int startframe, int framerate, float life, float width, float endWidth, int fadeLength, float amplitude, int r, int g, int b, int a, int speed )` |  |
| 6 | 5 | `void BeamFollow( IRecipientFilter& filter, float delay, int iEntIndex, int modelIndex, int haloIndex, float life, float width, float endWidth, float fadeLength, float r, float g, float b, float a )` |  |
| 7 | 6 | `void BeamPoints( IRecipientFilter& filer, float delay, const Vector* start, const Vector* end, int modelindex, int haloindex, int startframe, int framerate, float life, float width, float endWidth, int fadeLength, float amplitude, int r, int g, int b, int a, int speed )` |  |
| 8 | 7 | `void BeamLaser( IRecipientFilter& filer, float delay, int start, int end, int modelindex, int haloindex, int startframe, int framerate, float life, float width, float endWidth, int fadeLength, float amplitude, int r, int g, int b, int a, int speed )` |  |
| 9 | 8 | `void BeamRing( IRecipientFilter& filer, float delay, int start, int end, int modelindex, int haloindex, int startframe, int framerate, float life, float width, int spread, float amplitude, int r, int g, int b, int a, int speed, int flags = 0 )` |  |
| 10 | 9 | `void BeamRingPoint( IRecipientFilter& filer, float delay, const Vector& center, float start_radius, float end_radius, int modelindex, int haloindex, int startframe, int framerate, float life, float width, int spread, float amplitude, int r, int g, int b, int a, int speed, int flags = 0 )` |  |
| 11 | 10 | `void BeamSpline( IRecipientFilter& filer, float delay, int points, Vector* rgPoints )` |  |
| 12 | 11 | `void BloodStream( IRecipientFilter& filer, float delay, const Vector* org, const Vector* dir, int r, int g, int b, int a, int amount )` |  |
| 13 | 12 | `void BloodSprite( IRecipientFilter& filer, float delay, const Vector* org, const Vector *dir, int r, int g, int b, int a, int size )` |  |
| 14 | 13 | `void BreakModel( IRecipientFilter& filer, float delay, const Vector& pos, const QAngle &angle, const Vector& size, const Vector& vel, int modelindex, int randomization, int count, float time, int flags )` |  |
| 15 | 14 | `void BSPDecal( IRecipientFilter& filer, float delay, const Vector* pos, int entity, int index )` |  |
| 16 | 15 | `void ProjectDecal( IRecipientFilter& filter, float delay, const Vector* pos, const QAngle *angles, float distance, int index )` |  |
| 17 | 16 | `void Bubbles( IRecipientFilter& filer, float delay, const Vector* mins, const Vector* maxs, float height, int modelindex, int count, float speed )` |  |
| 18 | 17 | `void BubbleTrail( IRecipientFilter& filer, float delay, const Vector* mins, const Vector* maxs, float height, int modelindex, int count, float speed )` |  |
| 19 | 18 | `void Decal( IRecipientFilter& filer, float delay, const Vector* pos, const Vector* start, int entity, int hitbox, int index )` |  |
| 20 | 19 | `void DynamicLight( IRecipientFilter& filer, float delay, const Vector* org, int r, int g, int b, int exponent, float radius, float time, float decay )` |  |
| 21 | 20 | `void Explosion( IRecipientFilter& filer, float delay, const Vector* pos, int modelindex, float scale, int framerate, int flags, int radius, int magnitude, const Vector* normal = NULL, unsigned char materialType = 'C' )` |  |
| 22 | 21 | `void ShatterSurface( IRecipientFilter& filer, float delay, const Vector* pos, const QAngle* angle, const Vector* vForce, const Vector* vForcePos, float width, float height, float shardsize, ShatterSurface_t surfacetype, int front_r, int front_g, int front_b, int back_r, int back_g, int back_b)` |  |
| 23 | 22 | `void GlowSprite( IRecipientFilter& filer, float delay, const Vector* pos, int modelindex, float life, float size, int brightness )` |  |
| 24 | 23 | `void FootprintDecal( IRecipientFilter& filer, float delay, const Vector *origin, const Vector* right, int entity, int index, unsigned char materialType )` |  |
| 25 | 24 | `void Fizz( IRecipientFilter& filer, float delay, const CBaseEntity *ed, int modelindex, int density, int current )` |  |
| 26 | 25 | `void KillPlayerAttachments( IRecipientFilter& filer, float delay, int player )` |  |
| 27 | 26 | `void LargeFunnel( IRecipientFilter& filer, float delay, const Vector* pos, int modelindex, int reversed )` |  |
| 28 | 27 | `void MetalSparks( IRecipientFilter& filer, float delay, const Vector* pos, const Vector* dir )` |  |
| 29 | 28 | `void EnergySplash( IRecipientFilter& filer, float delay, const Vector* pos, const Vector* dir, bool bExplosive )` |  |
| 30 | 29 | `void PlayerDecal( IRecipientFilter& filer, float delay, const Vector* pos, int player, int entity )` |  |
| 31 | 30 | `void ShowLine( IRecipientFilter& filer, float delay, const Vector* start, const Vector* end )` |  |
| 32 | 31 | `void Smoke( IRecipientFilter& filer, float delay, const Vector* pos, int modelindex, float scale, int framerate )` |  |
| 33 | 32 | `void Sparks( IRecipientFilter& filer, float delay, const Vector* pos, int nMagnitude, int nTrailLength, const Vector *pDir )` |  |
| 34 | 33 | `void Sprite( IRecipientFilter& filer, float delay, const Vector* pos, int modelindex, float size, int brightness )` |  |
| 35 | 34 | `void SpriteSpray( IRecipientFilter& filer, float delay, const Vector* pos, const Vector* dir, int modelindex, int speed, float noise, int count )` |  |
| 36 | 35 | `void WorldDecal( IRecipientFilter& filer, float delay, const Vector* pos, int index )` |  |
| 37 | 36 | `void MuzzleFlash( IRecipientFilter& filer, float delay, const Vector &start, const QAngle &angles, float scale, int type )` |  |
| 38 | 37 | `void Dust( IRecipientFilter& filer, float delay, const Vector &pos, const Vector &dir, float size, float speed )` |  |
| 39 | 38 | `void GaussExplosion( IRecipientFilter& filer, float delay, const Vector &pos, const Vector &dir, int type )` |  |
| 40 | 39 | `void DispatchEffect( IRecipientFilter& filter, float delay, const Vector &pos, const char *pName, const CEffectData &data )` |  |
| 41 | 40 | `void PhysicsProp( IRecipientFilter& filter, float delay, int modelindex, int skin, const Vector& pos, const QAngle &angles, const Vector& vel, int flags, int effects )` |  |
| 42 | 41 | `void TriggerTempEntity( KeyValues *pKeyValues )` | For playback from external tools |
| 43 | 42 | `void ClientProjectile( IRecipientFilter& filter, float delay, const Vector* vecOrigin, const Vector* vecVelocity, int modelindex, int lifetime, CBaseEntity *pOwner )` |  |

## ITexture

- **Returned by:** `IMaterialSystem::FindTexture()`
- **Declared in:** [public/materialsystem/itexture.h](../../public/materialsystem/itexture.h#L48)

| # | Function | Notes |
|--:|---|---|
| 0 | `const char *GetName( void ) const` |  |
| 1 | `int GetMappingWidth() const` |  |
| 2 | `int GetMappingHeight() const` |  |
| 3 | `int GetActualWidth() const` |  |
| 4 | `int GetActualHeight() const` |  |
| 5 | `int GetNumAnimationFrames() const` |  |
| 6 | `bool IsTranslucent() const` |  |
| 7 | `bool IsMipmapped() const` |  |
| 8 | `void GetLowResColorSample( float s, float t, float *color ) const` |  |
| 9 | `void *GetResourceData( uint32 eDataType, size_t *pNumBytes ) const` | Gets texture resource data of the specified type. Params: eDataType type of resource to retrieve. pnumBytes on return is the number of bytes available in the read-only data buffer or is undefined Returns: pointer to the resource data, or NULL |
| 10 | `void IncrementReferenceCount( void )` | Methods associated with reference count |
| 11 | `void DecrementReferenceCount( void )` |  |
| 12 | `void *GetShareableHandle()` | **Added for Black Mesa.** Shareable (cross-process) textures |
| 13 | `uint32 CompareExchangeShareableTextureLock( uint32 nExpected, uint32 nDesired )` | **Added for Black Mesa.** |
| 14 | `uint32 LoadShareableTextureLock()` | **Added for Black Mesa.** |
| 15 | `void SetTextureRegenerator( ITextureRegenerator *pTextureRegen )` | Used to modify the texture bits (procedural textures only) |
| 16 | `void Download( Rect_t *pRect = 0, int nAdditionalCreationFlags = 0 )` | If rect is not specified, reconstruct all bits, otherwise just reconstruct a subrect. |
| 17 | `int GetApproximateVidMemBytes( void ) const` | Uses for stats. . .get the approximate size of the texture in it's current format. |
| 18 | `bool IsError() const` | Returns true if the texture data couldn't be loaded. |
| 19 | `bool IsVolumeTexture() const` | For volume textures |
| 20 | `int GetMappingDepth() const` |  |
| 21 | `int GetActualDepth() const` |  |
| 22 | `ImageFormat GetImageFormat() const` |  |
| 23 | `NormalDecodeMode_t GetNormalDecodeMode() const` |  |
| 24 | `bool IsRenderTarget() const` | Various information about the texture |
| 25 | `bool IsCubeMap() const` |  |
| 26 | `bool IsNormalMap() const` |  |
| 27 | `bool IsProcedural() const` |  |
| 28 | `void DeleteIfUnreferenced()` |  |
| 29 | `void SwapContents( ITexture *pOther )` | swap everything except the name with another texture |
| 30 | `unsigned int GetFlags( void ) const` | Retrieve the vtf flags mask |
| 31 | `void ForceLODOverride( int iNumLodsOverrideUpOrDown )` | Force LOD override (automatically downloads the texture) |
| 32 | `bool SaveToFile( const char *fileName )` | Save texture to a file. |
| 33 | `void CopyToStagingTexture( ITexture* pDstTex )` | **Not in the SP SDK.** Copy this texture, which must be a render target or a renderable texture, to the destination texture, which must have been created with the STAGING bit. |
| 34 | `void SetErrorTexture( bool bIsErrorTexture )` | **Not in the SP SDK.** Set that this texture should return true for the call "IsError" |

## ITextureCompositor

- **Returned by:** `IMaterialSystem::NewTextureCompositor()`
- **Declared in:** [public/materialsystem/itexturecompositor.h](../../public/materialsystem/itexturecompositor.h#L37)
- **Not in the SP SDK**; compared with Valve's 2018 engine instead

| # | Function | Notes |
|--:|---|---|
| 0 | `int AddRef()` |  |
| 1 | `int Release()` |  |
| 2 | `int GetRefCount() const` |  |
| 3 | `void Update()` |  |
| 4 | `ITexture* GetResultTexture() const` |  |
| 5 | `ECompositeResolveStatus GetResolveStatus() const` |  |
| 6 | `void ScheduleResolve()` |  |
| 7 | `~ITextureCompositor()` |  |

## ITraceListData

- **Returned by:** `IEngineTrace::AllocTraceListData()`
- **Declared in:** [public/gametrace.h](../../public/gametrace.h#L96)
- **New in Black Mesa**

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~ITraceListData()` |  |
| 2 | 1 | `void Reset()` |  |
| 3 | 2 | `bool IsEmpty()` |  |
| 4 | 3 | `bool CanTraceRay( const Ray_t &ray )` | CanTraceRay will return true if the current volume encloses the ray NOTE: The leaflist trace will NOT check this. Traces are intersected against the culled volume exclusively. |

## IVertexBuffer

- **Returned by:** `IShaderDevice::CreateVertexBuffer()`
- **Declared in:** [public/materialsystem/imesh.h](../../public/materialsystem/imesh.h#L242)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IVertexBuffer()` |  |
| 2 | 1 | `int VertexCount() const` | NOTE: The following two methods are only valid for static vertex buffers Returns the number of vertices and the format of the vertex buffer |
| 3 | 2 | `VertexFormat_t GetVertexFormat() const` |  |
| 4 | 3 | `bool IsDynamic() const` | Is this vertex buffer dynamic? |
| 5 | 4 | `void BeginCastBuffer( VertexFormat_t format )` | NOTE: For dynamic vertex buffers only! Casts the memory of the dynamic vertex buffer to the appropriate type |
| 6 | 5 | `void EndCastBuffer()` |  |
| 7 | 6 | `int GetRoomRemaining() const` | Returns the number of vertices that can still be written into the buffer |
| 8 | 7 | `bool Lock( int nVertexCount, bool bAppend, VertexDesc_t &desc )` |  |
| 9 | 8 | `void Unlock( int nVertexCount, VertexDesc_t &desc )` |  |
| 10 | 9 | `void Spew( int nVertexCount, const VertexDesc_t &desc )` | Spews the mesh data |
| 11 | 10 | `void ValidateData( int nVertexCount, const VertexDesc_t & desc )` | Call this in debug mode to make sure our data is good. |

## IVguiMatInfo

wrapper for IMaterial

- **Returned by:** `ISurface::DrawGetTextureMatInfoFactory()`
- **Declared in:** [public/vgui/IVguiMatInfo.h](../../public/vgui/IVguiMatInfo.h#L14)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IVguiMatInfo()` |  |
| 2 | 1 | `IVguiMatInfoVar* FindVarFactory ( const char *varName, bool *found )` | make sure to delete the returned object after use! |
| 3 | 2 | `int GetNumAnimationFrames ( )` |  |

## IVguiMatInfoVar

wrapper for IMaterialVar

- **Returned by:** `IVguiMatInfo::FindVarFactory()`
- **Declared in:** [public/vgui/IVguiMatInfoVar.h](../../public/vgui/IVguiMatInfoVar.h#L13)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IVguiMatInfoVar()` |  |
| 2 | 1 | `int GetIntValue ( void ) const` |  |
| 3 | 2 | `void SetIntValue ( int val )` |  |

## IVideoMaterial

Video Material interface - manages the playing back of a video to a a material / texture combo

- **Returned by:** `IVideoServices::CreateVideoMaterial()`
- **Declared in:** [public/video/ivideoservices.h](../../public/video/ivideoservices.h#L386)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `const char *GetVideoFileName()` | Gets the file name of the video this material is playing |
| 3 | 2 | `VideoResult_t GetLastResult()` | Gets detailed info on the last operation |
| 4 | 3 | `VideoFrameRate_t &GetVideoFrameRate()` | Returns the frame rate of the associated video in FPS |
| 5 | 4 | `bool HasAudio()` | Query if the video has an audio track |
| 6 | 5 | `bool SetVolume( float fVolume )` | Adjust the playback volume |
| 7 | 6 | `float GetVolume()` | Query the current volume |
| 8 | 7 | `void SetMuted( bool bMuteState )` | Mute/UnMutes the audio playback |
| 9 | 8 | `bool IsMuted()` | Query muted status |
| 10 | 9 | `VideoResult_t SoundDeviceCommand( VideoSoundDeviceOperation_t operation, void *pDevice = nullptr, void *pData = nullptr )` | Assign Sound Device for this Video Material |
| 11 | 10 | `bool IsVideoReadyToPlay()` | Queries if the video material was initialized successfully and is ready for playback, but not playing or finished |
| 12 | 11 | `bool IsVideoPlaying()` | Is the video currently playing (and needs update calls, etc), or paused while playing? |
| 13 | 12 | `bool IsNewFrameReady()` | Do we have a new frame to get & display? |
| 14 | 13 | `bool IsFinishedPlaying()` | Have we reached the end of the movie |
| 15 | 14 | `bool StartVideo()` | Starts the video playing |
| 16 | 15 | `bool StopVideo()` | Terminates the video playing |
| 17 | 16 | `void SetLooping( bool bLoopVideo )` | Sets the video to loop (or not) |
| 18 | 17 | `bool IsLooping()` | Queries if the video is looping |
| 19 | 18 | `void SetPaused( bool bPauseState )` | Pauses or Unpauses video playback |
| 20 | 19 | `bool IsPaused()` | Queries if the video is paused |
| 21 | 20 | `float GetVideoDuration()` | Returns the duration of the associated video in seconds |
| 22 | 21 | `int GetFrameCount()` | Returns the total number of (unique) frames in the video |
| 23 | 22 | `bool SetFrame( int FrameNum )` | Sets the current frame # in the video to play next |
| 24 | 23 | `int GetCurrentFrame()` | Gets the current frame # for the video playback, 0 based |
| 25 | 24 | `bool SetTime( float flTime )` | Sets the video playback to specified time (in seconds) |
| 26 | 25 | `float GetCurrentVideoTime()` | Gets the current time in the video playback |
| 27 | 26 | `bool Update()` | Updates the video frame to reflect the time passed, true = new frame available |
| 28 | 27 | `IMaterial *GetMaterial()` | Gets the IMaterial associated with an video material |
| 29 | 28 | `void GetVideoTexCoordRange( float *pMaxU, float *pMaxV )` | Returns the max texture coordinate of the video portion of the material surface ( 0.0, 0.0 to U, V ) |
| 30 | 29 | `void GetVideoImageSize( int *pWidth, int *pHeight )` | Returns the frame size of the Video Image Frame in pixels ( the stored in a subrect of the material itself) |

## IVideoRecorder

Video Recorder interface - manages the creation of a new video file

- **Returned by:** `IEngineTool::GetActiveVideoRecorder()`
- **Declared in:** [public/video/ivideoservices.h](../../public/video/ivideoservices.h#L446)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `bool EstimateMovieFileSize( size_t *pEstSize, int movieWidth, int movieHeight, VideoFrameRate_t movieFps, float movieDuration, VideoEncodeCodec_t theCodec, int videoQuality, AudioEncodeSourceFormat_t srcAudioFormat = AudioEncodeSourceFormat::AUDIO_NONE, int audioSampleRate = 0 )` |  |
| 3 | 2 | `bool CreateNewMovieFile( const char *pFilename, bool hasAudioTrack = false )` |  |
| 4 | 3 | `bool SetMovieVideoParameters( VideoEncodeCodec_t theCodec, int videoQuality, int movieFrameWidth, int movieFrameHeight, VideoFrameRate_t movieFPS, VideoEncodeGamma_t gamma = VideoEncodeGamma::NO_GAMMA_ADJUST )` |  |
| 5 | 4 | `bool SetMovieSourceImageParameters( VideoEncodeSourceFormat_t srcImageFormat, int imgWidth, int imgHeight )` |  |
| 6 | 5 | `bool SetMovieSourceAudioParameters( AudioEncodeSourceFormat_t srcAudioFormat = AudioEncodeSourceFormat::AUDIO_NONE, int audioSampleRate = 0, AudioEncodeOptions_t audioOptions = AudioEncodeOptions::NO_AUDIO_OPTIONS, int audioSampleGroupSize = 0)` |  |
| 7 | 6 | `bool IsReadyToRecord()` |  |
| 8 | 7 | `VideoResult_t GetLastResult()` |  |
| 9 | 8 | `bool AppendVideoFrame( void *pFrameBuffer, int nStrideAdjustBytes = 0 )` |  |
| 10 | 9 | `bool AppendAudioSamples( void *pSampleBuffer, size_t sampleSize )` |  |
| 11 | 10 | `int GetFrameCount()` |  |
| 12 | 11 | `int GetSampleCount()` |  |
| 13 | 12 | `VideoFrameRate_t GetFPS()` |  |
| 14 | 13 | `int GetSampleRate()` |  |
| 15 | 14 | `bool AbortMovie()` |  |
| 16 | 15 | `bool FinishMovie( bool SaveMovieToDisk = true )` |  |

## IVPhysicsKeyParser

- **Returned by:** `IPhysicsCollision::VPhysicsKeyParserCreate()`
- **Declared in:** [public/vcollide_parse.h](../../public/vcollide_parse.h#L52)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IVPhysicsKeyParser()` |  |
| 2 | 1 | `const char *GetCurrentBlockName( void )` |  |
| 3 | 2 | `bool Finished( void )` |  |
| 4 | 3 | `void ParseSolid( solid_t *pSolid, IVPhysicsKeyHandler *unknownKeyHandler )` |  |
| 5 | 4 | `void ParseFluid( fluid_t *pFluid, IVPhysicsKeyHandler *unknownKeyHandler )` |  |
| 6 | 5 | `void ParseRagdollConstraint( constraint_ragdollparams_t *pConstraint, IVPhysicsKeyHandler *unknownKeyHandler )` |  |
| 7 | 6 | `void ParseSurfaceTable( int *table, IVPhysicsKeyHandler *unknownKeyHandler )` |  |
| 8 | 7 | `void ParseCustom( void *pCustom, IVPhysicsKeyHandler *unknownKeyHandler )` |  |
| 9 | 8 | `void ParseVehicle( vehicleparams_t *pVehicle, IVPhysicsKeyHandler *unknownKeyHandler )` |  |
| 10 | 9 | `void SkipBlock( void )` |  |

## IWorkshop

Interface handed to the game through IVEngineServer::GetWorkshop

- **Returned by:** `IVEngineClient::GetWorkshop()`
- **Declared in:** [engine/CBlackMesaWorkshopBase.h](../../engine/CBlackMesaWorkshopBase.h#L37)
- **New in Black Mesa**

| # | Function | Notes |
|--:|---|---|
| 0 | `void GetSubscribedAddons( CUtlVector< SteamUGCDetails_t > &addons )` |  |

## IWorldRenderList

- **Returned by:** `IVRenderView::CreateWorldList()`
- **Declared in:** [public/ivrenderview.h](../../public/ivrenderview.h#L105)

| # | Function | Notes |
|--:|---|---|
| 0 | `int AddRef()` | From `IRefCounted`. |
| 1 | `int Release()` | From `IRefCounted`. |
