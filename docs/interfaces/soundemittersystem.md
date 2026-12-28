# soundemittersystem

Interfaces provided by `soundemittersystem.dll` on Windows and `soundemittersystem.so` on Linux. [Back to the index](README.md).

## ISoundEmitterSystemBase

Base class for sound emitter system handling (can be used by tools)

- **Version name:** `VSoundEmitter002`
- **Declared in:** [public/SoundEmitterSystem/isoundemittersystembase.h](../../public/SoundEmitterSystem/isoundemittersystembase.h#L219)
- **Provided by:** `CSoundEmitterSystemBase` in [soundemittersystem/soundemittersystembase.cpp](../../soundemittersystem/soundemittersystembase.cpp#L1688)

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
| 8 | 8 | `bool ModInit()` |  |
| 9 | 9 | `void ModShutdown()` |  |
| 10 | 10 | `int GetSoundIndex( const char *pName ) const` |  |
| 11 | 11 | `bool IsValidIndex( int index )` |  |
| 12 | 12 | `int GetSoundCount( void )` |  |
| 13 | 13 | `const char *GetSoundName( int index )` |  |
| 14 | 14 | `bool GetParametersForSound( const char *soundname, CSoundParameters& params, gender_t gender, bool isbeingemitted = false )` |  |
| 15 | 15 | `const char *GetWaveName( CUtlSymbol& sym )` |  |
| 16 | 16 | `CUtlSymbol AddWaveName( const char *name )` |  |
| 17 | 17 | `soundlevel_t LookupSoundLevel( const char *soundname )` |  |
| 18 | 19 | `const char *GetWavFileForSound( const char *soundname, char const *actormodel )` |  |
| 19 | 18 | `const char *GetWavFileForSound( const char *soundname, gender_t gender )` |  |
| 20 | 20 | `int CheckForMissingWavFiles( bool verbose )` |  |
| 21 | 21 | `const char *GetSourceFileForSound( int index ) const` |  |
| 22 | 22 | `int First() const` | Iteration methods |
| 23 | 23 | `int Next( int i ) const` |  |
| 24 | 24 | `int InvalidIndex() const` |  |
| 25 | 25 | `CSoundParametersInternal *InternalGetParametersForSound( int index )` |  |
| 26 | 26 | `bool AddSound( const char *soundname, const char *scriptfile, const CSoundParametersInternal& params )` | The host application is responsible for dealing with dirty sound scripts, etc. |
| 27 | 27 | `void RemoveSound( const char *soundname )` |  |
| 28 | 28 | `void MoveSound( const char *soundname, const char *newscript )` |  |
| 29 | 29 | `void RenameSound( const char *soundname, const char *newname )` |  |
| 30 | 30 | `void UpdateSoundParameters( const char *soundname, const CSoundParametersInternal& params )` |  |
| 31 | 31 | `int GetNumSoundScripts() const` |  |
| 32 | 32 | `char const *GetSoundScriptName( int index ) const` |  |
| 33 | 33 | `bool IsSoundScriptDirty( int index ) const` |  |
| 34 | 34 | `int FindSoundScript( const char *name ) const` |  |
| 35 | 35 | `void SaveChangesToSoundScript( int scriptindex )` |  |
| 36 | 36 | `void ExpandSoundNameMacros( CSoundParametersInternal& params, char const *wavename )` |  |
| 37 | 37 | `gender_t GetActorGender( char const *actormodel )` |  |
| 38 | 39 | `void GenderExpandString( char const *actormodel, char const *in, char *out, int maxlen )` |  |
| 39 | 38 | `void GenderExpandString( gender_t gender, char const *in, char *out, int maxlen )` |  |
| 40 | 40 | `bool IsUsingGenderToken( char const *soundname )` |  |
| 41 | 41 | `unsigned int GetManifestFileTimeChecksum()` | For blowing away caches based on filetimstamps of the manifest, or of any of the .txt files that are read into the sound emitter system |
| 42 | 42 | `void AddSoundOverrides( char const *scriptfile, bool bPreload = false )` | Called from both client and server (single player) or just one (server only in dedicated server and client only if connected to a remote server) Called by LevelInitPreEntity to override sound scripts for the mod with level specific overrides based on custom mapnames, etc. |
| 43 | 43 | `void ClearSoundOverrides()` | Called by either client or server in LevelShutdown to clear out custom overrides |
| 44 | 44 | `bool GetParametersForSoundEx( const char *soundname, HSOUNDSCRIPTHANDLE& handle, CSoundParameters& params, gender_t gender, bool isbeingemitted = false )` |  |
| 45 | 45 | `soundlevel_t LookupSoundLevelByHandle( char const *soundname, HSOUNDSCRIPTHANDLE& handle )` |  |
| 46 | 46 | `void ReloadSoundEntriesInList( IFileList *pFilesToReload )` |  |
| 47 | 47 | `void Flush()` | Called by either client or server to force ModShutdown and ModInit |
