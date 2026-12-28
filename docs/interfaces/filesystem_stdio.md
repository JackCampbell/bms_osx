# filesystem_stdio

Interfaces provided by `filesystem_stdio.dll` on Windows and `filesystem_stdio.so` on Linux. [Back to the index](README.md).

## IBaseFileSystem

- **Version name:** `VBaseFileSystem011`
- **Declared in:** [public/filesystem.h](../../public/filesystem.h#L503)
- **Provided by:** `CFileSystem_Stdio` in [filesystem/filesystem_stdio.cpp](../../filesystem/filesystem_stdio.cpp#L241)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `int Read( void* pOutput, int size, FileHandle_t file )` |  |
| 1 | 1 | `int Write( void const* pInput, int size, FileHandle_t file )` |  |
| 2 | 2 | `FileHandle_t Open( const char *pFileName, const char *pOptions, const char *pathID = 0 )` | if pathID is NULL, all paths will be searched for the file |
| 3 | 3 | `void Close( FileHandle_t file )` |  |
| 4 | 4 | `void Seek( FileHandle_t file, int pos, FileSystemSeek_t seekType )` |  |
| 5 | 5 | `unsigned int Tell( FileHandle_t file )` |  |
| 6 | 7 | `unsigned int Size( FileHandle_t file )` |  |
| 7 | 6 | `unsigned int Size( const char *pFileName, const char *pPathID = 0 )` |  |
| 8 | 8 | `void Flush( FileHandle_t file )` |  |
| 9 | 9 | `bool Precache( const char *pFileName, const char *pPathID = 0 )` |  |
| 10 | 10 | `bool FileExists( const char *pFileName, const char *pPathID = 0 )` |  |
| 11 | 11 | `bool IsFileWritable( char const *pFileName, const char *pPathID = 0 )` |  |
| 12 | 12 | `bool SetFileWritable( char const *pFileName, bool writable, const char *pPathID = 0 )` |  |
| 13 | 13 | `long GetFileTime( const char *pFileName, const char *pPathID = 0 )` |  |
| 14 | 14 | `bool ReadFile( const char *pFileName, const char *pPath, CUtlBuffer &buf, int nMaxBytes = 0, int nStartingByte = 0, FSAllocFunc_t pfnAlloc = NULL )` | Reads/writes files to utlbuffers. Use this for optimal read performance when doing open/read/close |
| 15 | 15 | `bool WriteFile( const char *pFileName, const char *pPath, CUtlBuffer &buf )` |  |
| 16 | 16 | `bool UnzipFile( const char *pFileName, const char *pPath, const char *pDestination )` |  |

## IFileSystem

- **Version name:** `VFileSystem022`
- **Declared in:** [public/filesystem.h](../../public/filesystem.h#L543)
- **Provided by:** `CFileSystem_Stdio` in [filesystem/filesystem_stdio.cpp](../../filesystem/filesystem_stdio.cpp#L240)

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
| 8 | 8 | `bool IsSteam() const` |  |
| 9 | 9 | `FilesystemMountRetval_t MountSteamContent( int nExtraAppId = -1 )` | Supplying an extra app id will mount this app in addition to the one specified in the environment variable "steamappid" If nExtraAppId is &lt; -1, then it will mount that app ID only. (Was needed by the dedicated server b/c the "SteamAppId" env var only gets passed to steam.dll at load time, so the dedicated couldn't pass it in that way). |
| 10 | 10 | `void AddSearchPath( const char *pPath, const char *pathID, SearchPathAdd_t addType = PATH_ADD_TO_TAIL )` | Add paths in priority order (mod dir, game dir, ....) If one or more .pak files are in the specified directory, then they are added after the file system path If the path is the relative path to a .bsp file, then any previous .bsp file override is cleared and the current .bsp is searched for an embedded PAK file and this file becomes the highest priority search path ( i.e., it's looked at first even before the mod's file system path ). |
| 11 | 11 | `bool RemoveSearchPath( const char *pPath, const char *pathID = 0 )` |  |
| 12 | 12 | `void RemoveAllSearchPaths( void )` | Remove all search paths (including write path?) |
| 13 | 13 | `void RemoveSearchPaths( const char *szPathID )` | Remove search paths associated with a given pathID |
| 14 | 14 | `void MarkPathIDByRequestOnly( const char *pPathID, bool bRequestOnly )` | This is for optimization. If you mark a path ID as "by request only", then files inside it will only be accessed if the path ID is specifically requested. Otherwise, it will be ignored. If there are currently no search paths with the specified path ID, then it will still remember it in case you add search paths with this path ID. |
| 15 | 15 | `const char *RelativePathToFullPath( const char *pFileName, const char *pPathID, OUT_Z_CAP(maxLenInChars) char *pDest, int maxLenInChars, PathTypeFilter_t pathFilter = FILTER_NONE, PathTypeQuery_t *pPathType = NULL )` | converts a partial path into a full path Prefer using the RelativePathToFullPath_safe template wrapper to calling this directly |
| 16 | 16 | `int GetSearchPath( const char *pathID, bool bGetPackFiles, OUT_Z_CAP(maxLenInChars) char *pDest, int maxLenInChars )` | Returns the search path, each path is separated by ;s. Returns the length of the string returned Prefer using the GetSearchPath_safe template wrapper to calling this directly |
| 17 | 17 | `bool AddPackFile( const char *fullpath, const char *pathID )` | interface for custom pack files > 4Gb |
| 18 | 18 | `void RemoveFile( char const* pRelativePath, const char *pathID = 0 )` | Deletes a file (on the WritePath) |
| 19 | 19 | `bool RenameFile( char const *pOldPath, char const *pNewPath, const char *pathID = 0 )` | Renames a file (on the WritePath) |
| 20 | 20 | `void CreateDirHierarchy( const char *path, const char *pathID = 0 )` | create a local directory structure |
| 21 | 21 | `bool IsDirectory( const char *pFileName, const char *pathID = 0 )` | File I/O and info |
| 22 | 22 | `void FileTimeToString( char* pStrip, int maxCharsIncludingTerminator, long fileTime )` |  |
| 23 | 23 | `void SetBufferSize( FileHandle_t file, unsigned nBytes )` |  |
| 24 | 24 | `bool IsOk( FileHandle_t file )` |  |
| 25 | 25 | `bool EndOfFile( FileHandle_t file )` |  |
| 26 | 26 | `char *ReadLine( char *pOutput, int maxChars, FileHandle_t file )` |  |
| 27 | 27 | `int FPrintf( FileHandle_t file, PRINTF_FORMAT_STRING const char *pFormat, ... )` |  |
| 28 | 28 | `CSysModule *LoadModule( const char *pFileName, const char *pPathID = 0, bool bValidatedDllOnly = true )` | load/unload modules |
| 29 | 29 | `void UnloadModule( CSysModule *pModule )` |  |
| 30 | 30 | `const char *FindFirst( const char *pWildCard, FileFindHandle_t *pHandle )` | FindFirst/FindNext. Also see FindFirstEx. |
| 31 | 31 | `const char *FindNext( FileFindHandle_t handle )` |  |
| 32 | 32 | `bool FindIsDirectory( FileFindHandle_t handle )` |  |
| 33 | 33 | `void FindClose( FileFindHandle_t handle )` |  |
| 34 | 34 | `const char *FindFirstEx( const char *pWildCard, const char *pPathID, FileFindHandle_t *pHandle )` | Same as FindFirst, but you can filter by path ID, which can make it faster. |
| 35 | 35 | `const char *GetLocalPath( const char *pFileName, OUT_Z_CAP(maxLenInChars) char *pDest, int maxLenInChars )` | FIXME: This method is obsolete! Use RelativePathToFullPath instead! converts a partial path into a full path Prefer using the GetLocalPath_safe template wrapper to calling this directly |
| 36 | 36 | `bool FullPathToRelativePath( const char *pFullpath, OUT_Z_CAP(maxLenInChars) char *pDest, int maxLenInChars )` | Returns true on success ( based on current list of search paths, otherwise false if it can't be resolved ) Prefer using the FullPathToRelativePath_safe template wrapper to calling this directly |
| 37 | 37 | `bool GetCurrentDirectory( char* pDirectory, int maxlen )` | Gets the current working directory |
| 38 | 38 | `FileNameHandle_t FindOrAddFileName( char const *pFileName )` |  |
| 39 | 39 | `bool String( const FileNameHandle_t& handle, char *buf, int buflen )` |  |
| 40 | 40 | `FSAsyncStatus_t AsyncReadMultiple( const FileAsyncRequest_t *pRequests, int nRequests, FSAsyncControl_t *phControls = NULL )` |  |
| 41 | 41 | `FSAsyncStatus_t AsyncAppend(const char *pFileName, const void *pSrc, int nSrcBytes, bool bFreeMemory, FSAsyncControl_t *pControl = NULL )` |  |
| 42 | 42 | `FSAsyncStatus_t AsyncAppendFile(const char *pAppendToFileName, const char *pAppendFromFileName, FSAsyncControl_t *pControl = NULL )` |  |
| 43 | 43 | `void AsyncFinishAll( int iToPriority = 0 )` |  |
| 44 | 44 | `void AsyncFinishAllWrites()` |  |
| 45 | 45 | `FSAsyncStatus_t AsyncFlush()` |  |
| 46 | 46 | `bool AsyncSuspend()` |  |
| 47 | 47 | `bool AsyncResume()` |  |
| 48 | 48 | `void AsyncAddFetcher( IAsyncFileFetch *pFetcher )` | Add async fetcher interface. This gives apps a hook to intercept async requests and pull the data from a source of their choosing. The immediate use case is to load assets from the CDN via HTTP. |
| 49 | 49 | `void AsyncRemoveFetcher( IAsyncFileFetch *pFetcher )` |  |
| 50 | 50 | `FSAsyncStatus_t AsyncBeginRead( const char *pszFile, FSAsyncFile_t *phFile )` | Functions to hold a file open if planning on doing mutiple reads. Use is optional, and is taken only as a hint |
| 51 | 51 | `FSAsyncStatus_t AsyncEndRead( FSAsyncFile_t hFile )` |  |
| 52 | 52 | `FSAsyncStatus_t AsyncFinish( FSAsyncControl_t hControl, bool wait = true )` | Request management |
| 53 | 53 | `FSAsyncStatus_t AsyncGetResult( FSAsyncControl_t hControl, void **ppData, int *pSize )` |  |
| 54 | 54 | `FSAsyncStatus_t AsyncAbort( FSAsyncControl_t hControl )` |  |
| 55 | 55 | `FSAsyncStatus_t AsyncStatus( FSAsyncControl_t hControl )` |  |
| 56 | 56 | `FSAsyncStatus_t AsyncSetPriority(FSAsyncControl_t hControl, int newPriority)` | set a new priority for a file already in the queue |
| 57 | 57 | `void AsyncAddRef( FSAsyncControl_t hControl )` |  |
| 58 | 58 | `void AsyncRelease( FSAsyncControl_t hControl )` |  |
| 59 | 59 | `WaitForResourcesHandle_t WaitForResources( const char *resourcelist )` | starts waiting for resources to be available returns FILESYSTEM_INVALID_HANDLE if there is nothing to wait on |
| 60 | 60 | `bool GetWaitForResourcesProgress( WaitForResourcesHandle_t handle, float *progress , bool *complete )` | get progress on waiting for resources; progress is a float [0, 1], complete is true on the waiting being done returns false if no progress is available any calls after complete is true or on an invalid handle will return false, 0.0f, true |
| 61 | 61 | `void CancelWaitForResources( WaitForResourcesHandle_t handle )` | cancels a progress call |
| 62 | 62 | `int HintResourceNeed( const char *hintlist, int forgetEverything )` | hints that a set of files will be loaded in near future HintResourceNeed() is not to be confused with resource precaching. |
| 63 | 63 | `bool IsFileImmediatelyAvailable(const char *pFileName)` | returns true if a file is on disk |
| 64 | 64 | `void GetLocalCopy( const char *pFileName )` | copies file out of pak/bsp/steam cache onto disk (to be accessible by third-party code) |
| 65 | 65 | `void PrintOpenedFiles( void )` | Dump to printf/OutputDebugString the list of files that have not been closed |
| 66 | 66 | `void PrintSearchPaths( void )` |  |
| 67 | 67 | `void SetWarningFunc( void (*pfnWarning)( PRINTF_FORMAT_STRING const char *fmt, ... ) )` | output |
| 68 | 68 | `void SetWarningLevel( FileWarningLevel_t level )` |  |
| 69 | 69 | `void AddLoggingFunc( void (*pfnLogFunc)( const char *fileName, const char *accessType ) )` |  |
| 70 | 70 | `void RemoveLoggingFunc( FileSystemLoggingFunc_t logFunc )` |  |
| 71 | 71 | `const FileSystemStatistics *GetFilesystemStatistics()` | Returns the file system statistics retreived by the implementation. Returns NULL if not supported. |
| 72 | 72 | `FileHandle_t OpenEx( const char *pFileName, const char *pOptions, unsigned flags = 0, const char *pathID = 0, char **ppszResolvedFilename = NULL )` |  |
| 73 | 73 | `int ReadEx( void* pOutput, int sizeDest, int size, FileHandle_t file )` | Extended version of read provides more context to allow for more optimal reading |
| 74 | 74 | `int ReadFileEx( const char *pFileName, const char *pPath, void **ppBuf, bool bNullTerminate = false, bool bOptimalAlloc = false, int nMaxBytes = 0, int nStartingByte = 0, FSAllocFunc_t pfnAlloc = NULL )` |  |
| 75 | 75 | `FileNameHandle_t FindFileName( char const *pFileName )` |  |
| 76 | 76 | `void SetupPreloadData()` |  |
| 77 | 77 | `void DiscardPreloadData()` |  |
| 78 | 78 | `void LoadCompiledKeyValues( KeyValuesPreloadType_t type, char const *archiveFile )` |  |
| 79 | 80 | `KeyValues *LoadKeyValues( KeyValuesPreloadType_t type, char const *filename, char const *pPathID = 0 )` | If the "PreloadedData" hasn't been purged, then this'll try and instance the KeyValues using the fast path of compiled keyvalues loaded during startup. Otherwise, it'll just fall through to the regular KeyValues loading routines |
| 80 | 79 | `bool LoadKeyValues( KeyValues& head, KeyValuesPreloadType_t type, char const *filename, char const *pPathID = 0 )` |  |
| 81 | 81 | `bool ExtractRootKeyName( KeyValuesPreloadType_t type, char *outbuf, size_t bufsize, char const *filename, char const *pPathID = 0 )` |  |
| 82 | 82 | `FSAsyncStatus_t AsyncWrite(const char *pFileName, const void *pSrc, int nSrcBytes, bool bFreeMemory, bool bAppend = false, FSAsyncControl_t *pControl = NULL )` |  |
| 83 | 83 | `FSAsyncStatus_t AsyncWriteFile(const char *pFileName, const CUtlBuffer *pSrc, int nSrcBytes, bool bFreeMemory, bool bAppend = false, FSAsyncControl_t *pControl = NULL )` |  |
| 84 | 84 | `FSAsyncStatus_t AsyncReadMultipleCreditAlloc( const FileAsyncRequest_t *pRequests, int nRequests, const char *pszFile, int line, FSAsyncControl_t *phControls = NULL )` |  |
| 85 | 85 | `bool GetFileTypeForFullPath( char const *pFullPath, OUT_Z_BYTECAP(bufSizeInBytes) wchar_t *buf, size_t bufSizeInBytes )` |  |
| 86 | 86 | `bool ReadToBuffer( FileHandle_t hFile, CUtlBuffer &buf, int nMaxBytes = 0, FSAllocFunc_t pfnAlloc = NULL )` |  |
| 87 | 87 | `bool GetOptimalIOConstraints( FileHandle_t hFile, unsigned *pOffsetAlign, unsigned *pSizeAlign, unsigned *pBufferAlign )` | Optimal IO operations |
| 88 | 88 | `void *AllocOptimalReadBuffer( FileHandle_t hFile, unsigned nSize = 0, unsigned nOffset = 0 )` |  |
| 89 | 89 | `void FreeOptimalReadBuffer( void * )` |  |
| 90 | 90 | `void BeginMapAccess()` |  |
| 91 | 91 | `void EndMapAccess()` |  |
| 92 | 92 | `bool FullPathToRelativePathEx( const char *pFullpath, const char *pPathId, OUT_Z_CAP(maxLenInChars) char *pDest, int maxLenInChars )` | Returns true on success, otherwise false if it can't be resolved Prefer using the FullPathToRelativePathEx_safe template wrapper to calling this directly |
| 93 | 93 | `int GetPathIndex( const FileNameHandle_t &handle )` |  |
| 94 | 94 | `long GetPathTime( const char *pPath, const char *pPathID )` |  |
| 95 | 95 | `DVDMode_t GetDVDMode()` |  |
| 96 | 96 | `void EnableWhitelistFileTracking( bool bEnable, bool bCacheAllVPKHashes, bool bRecalculateAndCheckHashes )` | This should be called ONCE at startup. Multiplayer games (gameinfo.txt does not contain singleplayer_only) want to enable this so sv_pure works. |
| 97 | 97 | `void RegisterFileWhitelist( IPureServerWhitelist *pWhiteList, IFileList **pFilesToReload )` | This is called when the client connects to a server using a pure_server_whitelist.txt file. |
| 98 | 98 | `void MarkAllCRCsUnverified()` | Called when the client logs onto a server. Any files that came off disk should be marked as unverified because this server may have a different set of files it wants to guarantee. |
| 99 | 99 | `void CacheFileCRCs( const char *pPathname, ECacheCRCType eType, IFileList *pFilter )` | As the server loads whitelists when it transitions maps, it calls this to calculate CRCs for any files marked with check_crc. Then it calls CheckCachedFileCRC later when it gets client requests to verify CRCs. |
| 100 | 100 | `EFileCRCStatus CheckCachedFileHash( const char *pPathID, const char *pRelativeFilename, int nFileFraction, FileHash_t *pFileHash )` |  |
| 101 | 101 | `int GetUnverifiedFileHashes( CUnverifiedFileHash *pFiles, int nMaxFiles )` | Fills in the list of files that have been loaded off disk and have not been verified. Returns the number of files filled in (between 0 and nMaxFiles). This also removes any files it's returning from the unverified CRC list, so they won't be returned from here again. The client sends batches of these to the server to verify. |
| 102 | 102 | `int GetWhitelistSpewFlags()` | Control debug message output. Pass a combination of WHITELIST_SPEW_ flags. |
| 103 | 103 | `void SetWhitelistSpewFlags( int flags )` |  |
| 104 | 104 | `void InstallDirtyDiskReportFunc( FSDirtyDiskReportFunc_t func )` | Installs a callback used to display a dirty disk dialog |
| 105 | 105 | `void AddVPKFile( const char *pPath, const char *pPathID, SearchPathAdd_t addType = PATH_ADD_TO_TAIL )` | **Added for Black Mesa.** VPK files |
| 106 | 106 | `void RemoveVPKFile( const char *pPath )` | **Added for Black Mesa.** |
| 107 | 107 | `void MoveOrAddVPKFile( const char *pPath, const char *pPathID, SearchPathAdd_t addType = PATH_ADD_TO_TAIL )` | **Added for Black Mesa.** |
| 108 | 108 | `void GetVPKFileNames( CUtlVector<CUtlString> &destVector )` | **Added for Black Mesa.** |
| 109 | 109 | `void FindFileAbsoluteList( CUtlVector< CUtlString > &outAbsolutePathNames, const char *pWildCard, const char *pPathID )` | **Added for Black Mesa.** Returns the absolute paths of all files matching a wildcard |
| 110 | 110 | `void RegisterVPKWithFileTracker( CPackedStore *pPackedStore )` | **Added for Black Mesa.** |
| 111 | 111 | `FileCacheHandle_t CreateFileCache()` | Low-level file caching. Cached files are loaded into memory and used to satisfy read requests (sync and async) until the cache is destroyed. NOTE: this could defeat file whitelisting, if a file were loaded in a non-whitelisted environment and then reused. Clients should not cache files across moves between pure/non-pure environments. |
| 112 | 112 | `void AddFilesToFileCache( FileCacheHandle_t cacheId, const char **ppFileNames, int nFileNames, const char *pPathID )` |  |
| 113 | 113 | `bool IsFileCacheFileLoaded( FileCacheHandle_t cacheId, const char* pFileName )` |  |
| 114 | 114 | `bool IsFileCacheLoaded( FileCacheHandle_t cacheId )` |  |
| 115 | 115 | `void DestroyFileCache( FileCacheHandle_t cacheId )` |  |
| 116 | 116 | `bool RegisterMemoryFile( CMemoryFileBacking *pFile, CMemoryFileBacking **ppExistingFileWithRef )` | Register a CMemoryFileBacking; must balance with UnregisterMemoryFile. Returns false and outputs an ref-bumped pointer to the existing entry if the same file has already been registered by someone else; this must be Unregistered to maintain the balance. |
| 117 | 117 | `void UnregisterMemoryFile( CMemoryFileBacking *pFile )` | Unregister a CMemoryFileBacking; must balance with RegisterMemoryFile. |
| 118 | 118 | `void CacheAllVPKFileHashes( bool bCacheAllVPKHashes, bool bRecalculateAndCheckHashes )` |  |
| 119 | 119 | `bool CheckVPKFileHash( int PackFileID, int nPackFileNumber, int nFileFraction, MD5Value_t &md5Value )` |  |
| 120 | 120 | `void NotifyFileUnloaded( const char *pszFilename, const char *pPathId )` | Called when we unload a file, to remove that file's info for pure server purposes. |
| 121 | 121 | `bool GetCaseCorrectFullPath_Ptr( const char *pFullPath, OUT_Z_CAP( maxLenInChars ) char *pDest, int maxLenInChars )` | Returns true on successfully retrieve case-sensitive full path, otherwise false Prefer using the GetCaseCorrectFullPath template wrapper to calling this directly |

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
