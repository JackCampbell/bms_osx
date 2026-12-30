# materialsystem

Interfaces provided by `materialsystem.dll` on Windows and `materialsystem.so` on Linux. [Back to the index](README.md).

## IColorCorrectionSystem

- **Version name:** `COLORCORRECTION_VERSION_1`
- **Declared in:** [public/materialsystem/IColorCorrection.h](../../public/materialsystem/IColorCorrection.h#L22)
- **Provided by:** `CColorCorrectionSystem` in [materialsystem/CColorCorrection.cpp](../../materialsystem/CColorCorrection.cpp#L178)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `void Init()` |  |
| 1 | 1 | `void Shutdown()` |  |
| 2 | 2 | `ColorCorrectionHandle_t AddLookup( const char *pName )` |  |
| 3 | 3 | `bool RemoveLookup( ColorCorrectionHandle_t handle )` |  |
| 4 | 4 | `void SetLookupWeight( ColorCorrectionHandle_t handle, float flWeight )` |  |
| 5 | 5 | `void SetExclusive( ColorCorrectionHandle_t handle, bool bExclusive )` | **Added for Black Mesa.** |
| 6 | 7 | `float GetLookupWeight( ColorCorrectionHandle_t handle )` |  |
| 7 | 6 | `float GetLookupWeight( int i )` |  |
| 8 | 9 | `void LockLookup()` |  |
| 9 | 8 | `void LockLookup( ColorCorrectionHandle_t handle )` |  |
| 10 | 11 | `void UnlockLookup()` |  |
| 11 | 10 | `void UnlockLookup( ColorCorrectionHandle_t handle )` |  |
| 12 | 13 | `void SetLookup( RGBX5551_t inColor, color24 outColor )` |  |
| 13 | 12 | `void SetLookup( ColorCorrectionHandle_t handle, RGBX5551_t inColor, color24 outColor )` |  |
| 14 | 15 | `color24 GetLookup( RGBX5551_t inColor )` |  |
| 15 | 14 | `color24 GetLookup( ColorCorrectionHandle_t handle, RGBX5551_t inColor )` |  |
| 16 | 17 | `void LoadLookup( const char *pLookupName )` |  |
| 17 | 16 | `void LoadLookup( ColorCorrectionHandle_t handle, const char *pLookupName )` |  |
| 18 | 19 | `void CopyLookup( const color24 *pSrcColorCorrection )` |  |
| 19 | 18 | `void CopyLookup( ColorCorrectionHandle_t handle, const color24 *pSrcColorCorrection )` |  |
| 20 | 21 | `void ResetLookup( ColorCorrectionHandle_t handle )` |  |
| 21 | 20 | `void ResetLookup( )` |  |
| 22 | 22 | `void ReleaseTextures( )` |  |
| 23 | 23 | `void RestoreTextures( )` |  |
| 24 | 24 | `void ResetLookupWeights( )` |  |
| 25 | 25 | `int GetNumLookups( )` |  |
| 26 | 26 | `color24 ConvertToColor24( RGBX5551_t inColor )` |  |
| 27 | 27 | `void SetResetable( ColorCorrectionHandle_t handle, bool bResetable )` |  |
| 28 | 28 | `void EnableColorCorrection( bool bEnable )` |  |
| 29 | 29 | `void GetCurrentColorCorrection( ShaderColorCorrectionInfo_t* pInfo )` | FIXME: Move this to a private interface only the material system can see? |

## ICvar

DLL interface to ConVars/ConCommands

- **Version name:** `VEngineCvar004`
- **Declared in:** [public/icvar.h](../../public/icvar.h#L56)
- **Provided by:** `GetICVar()` in [materialsystem/cmaterialsystem.cpp](../../materialsystem/cmaterialsystem.cpp#L153)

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
| 8 | 8 | `CVarDLLIdentifier_t AllocateDLLIdentifier()` |  |
| 9 | 9 | `void RegisterConCommand( ConCommandBase *pCommandBase )` | Register, unregister commands |
| 10 | 10 | `void UnregisterConCommand( ConCommandBase *pCommandBase )` |  |
| 11 | 11 | `void UnregisterConCommands( CVarDLLIdentifier_t id )` |  |
| 12 | 12 | `const char* GetCommandLineValue( const char *pVariableName )` | If there is a +&lt;varname> &lt;value> on the command line, this returns the value. Otherwise, it returns NULL. |
| 13 | 14 | `ConCommandBase *FindCommandBase( const char *name )` | Try to find the cvar pointer by name |
| 14 | 13 | `const ConCommandBase *FindCommandBase( const char *name ) const` |  |
| 15 | 16 | `ConVar *FindVar ( const char *var_name )` |  |
| 16 | 15 | `const ConVar *FindVar ( const char *var_name ) const` |  |
| 17 | 18 | `ConCommand *FindCommand( const char *name )` |  |
| 18 | 17 | `const ConCommand *FindCommand( const char *name ) const` |  |
| 19 | 20 | `ConCommandBase *GetCommands( void )` | Get first ConCommandBase to allow iteration |
| 20 | 19 | `const ConCommandBase *GetCommands( void ) const` |  |
| 21 | 21 | `void InstallGlobalChangeCallback( FnChangeCallback_t callback )` | Install a global change callback (to be called when any convar changes) |
| 22 | 22 | `void RemoveGlobalChangeCallback( FnChangeCallback_t callback )` |  |
| 23 | 23 | `void CallGlobalChangeCallbacks( ConVar *var, const char *pOldString, float flOldValue )` |  |
| 24 | 24 | `void InstallConsoleDisplayFunc( IConsoleDisplayFunc* pDisplayFunc )` | Install a console printer |
| 25 | 25 | `void RemoveConsoleDisplayFunc( IConsoleDisplayFunc* pDisplayFunc )` |  |
| 26 | 26 | `void ConsoleColorPrintf( const Color& clr, PRINTF_FORMAT_STRING const char *pFormat, ... ) const FMTFUNCTION( 3, 4 )` |  |
| 27 | 27 | `void ConsolePrintf( PRINTF_FORMAT_STRING const char *pFormat, ... ) const FMTFUNCTION( 2, 3 )` |  |
| 28 | 28 | `void ConsoleDPrintf( PRINTF_FORMAT_STRING const char *pFormat, ... ) const FMTFUNCTION( 2, 3 )` |  |
| 29 | 29 | `void RevertFlaggedConVars( int nFlag )` | Reverts cvars which contain a specific flag |
| 30 | 30 | `void InstallCVarQuery( ICvarQuery *pQuery )` | Method allowing the engine ICvarQuery interface to take over A little hacky, owing to the fact the engine is loaded well after ICVar, so we can't use the standard connect pattern |
| 31 | 31 | `bool IsMaterialThreadSetAllowed( ) const` |  |
| 32 | 35 | `void QueueMaterialThreadSetValue( ConVar *pConVar, const char *pValue )` |  |
| 33 | 34 | `void QueueMaterialThreadSetValue( ConVar *pConVar, int nValue )` |  |
| 34 | 33 | `void QueueMaterialThreadSetValue( ConVar *pConVar, float flValue )` |  |
| 35 | 32 | `void QueueMaterialThreadSetValue( ConVar *pConVar, const Vector &vecValue )` | **Changed for Black Mesa.** |
| 36 | 36 | `bool HasQueuedMaterialThreadConVarSets() const` |  |
| 37 | 37 | `int ProcessQueuedMaterialThreadConVarSets()` |  |
| 38 | 38 | `ICVarIteratorInternal *FactoryInternalIterator( void )` |  |

## IMaterialSystem

- **Version name:** `VMaterialSystem081`
- **Declared in:** [public/materialsystem/imaterialsystem.h](../../public/materialsystem/imaterialsystem.h#L595)
- **Provided by:** `CMaterialSystem` in [materialsystem/cmaterialsystem.cpp](../../materialsystem/cmaterialsystem.cpp#L108)
- **Version name in the SP SDK:** `VMaterialSystem080`, which Black Mesa does not have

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
| 8 | 8 | `CreateInterfaceFn Init( char const* pShaderAPIDLL, IMaterialProxyFactory *pMaterialProxyFactory, CreateInterfaceFn fileSystemFactory, CreateInterfaceFn cvarFactory=NULL )` | Call this to initialize the material system returns a method to create interfaces in the shader dll |
| 9 | 9 | `void SetShaderAPI( char const *pShaderAPIDLL )` | Call this to set an explicit shader version to use Must be called before Init(). |
| 10 | 10 | `void SetAdapter( int nAdapter, int nFlags )` | Must be called before Init(), if you're going to call it at all... |
| 11 | 11 | `void ModInit()` | Call this when the mod has been set up, which may occur after init At this point, the game + gamebin paths have been set up |
| 12 | 12 | `void ModShutdown()` |  |
| 13 | 13 | `void SetThreadMode( MaterialThreadMode_t mode, int nServiceThread = -1 )` |  |
| 14 | 14 | `MaterialThreadMode_t GetThreadMode( )` |  |
| 15 | 15 | `bool IsRenderThreadSafe( )` |  |
| 16 | 16 | `void ExecuteQueued()` |  |
| 17 | 17 | `IMaterialSystemHardwareConfig *GetHardwareConfig( const char *pVersion, int *returnCode )` |  |
| 18 | 18 | `bool UpdateConfig( bool bForceUpdate )` | Call this before rendering each frame with the current config for the material system. Will do whatever is necessary to get the material system into the correct state upon configuration change. .doesn't much else otherwise. |
| 19 | 19 | `bool OverrideConfig( const MaterialSystem_Config_t &config, bool bForceUpdate )` | Force this to be the config; update all material system convars to match the state return true if lightmaps need to be redownloaded |
| 20 | 20 | `const MaterialSystem_Config_t &GetCurrentConfigForVideoCard() const` | Get the current config for this video card (as last set by UpdateConfig) |
| 21 | 21 | `bool GetRecommendedConfigurationInfo( int nDXLevel, KeyValues * pKeyValues )` | UNDONE: To find out all convars affected by configuration, we'll need to change the dxsupport.pl program to output all column headers into a single keyvalue block and then we would read that in, and send it back to the client |
| 22 | 22 | `int GetDisplayAdapterCount() const` | Gets the number of adapters... |
| 23 | 23 | `int GetCurrentAdapter() const` | Returns the current adapter in use |
| 24 | 24 | `void GetDisplayAdapterInfo( int adapter, MaterialAdapterInfo_t& info ) const` | Returns info about each adapter |
| 25 | 25 | `int GetModeCount( int adapter ) const` | Returns the number of modes |
| 26 | 26 | `void GetModeInfo( int adapter, int mode, MaterialVideoMode_t& info ) const` | Returns mode information.. |
| 27 | 27 | `void AddModeChangeCallBack( ModeChangeCallbackFunc_t func )` |  |
| 28 | 28 | `void GetDisplayMode( MaterialVideoMode_t& mode ) const` | Returns the mode info for the current display device |
| 29 | 29 | `bool SetMode( void* hwnd, const MaterialSystem_Config_t &config )` | Sets the mode... |
| 30 | 30 | `bool SupportsMSAAMode( int nMSAAMode )` |  |
| 31 | 31 | `const MaterialSystemHardwareIdentifier_t &GetVideoCardIdentifier( void ) const` | FIXME: REMOVE! Get video card identitier |
| 32 | 32 | `void SpewDriverInfo() const` | Use this to spew information about the 3D layer |
| 33 | 33 | `void GetDXLevelDefaults(uint &max_dxlevel,uint &recommended_dxlevel)` |  |
| 34 | 34 | `void GetBackBufferDimensions( int &width, int &height) const` | Get the image format of the back buffer. . useful when creating render targets, etc. |
| 35 | 35 | `ImageFormat GetBackBufferFormat() const` |  |
| 36 | 36 | `bool SupportsHDRMode( HDRType_t nHDRModede )` |  |
| 37 | 37 | `bool AddView( void* hwnd )` | Creates/ destroys a child window |
| 38 | 38 | `void RemoveView( void* hwnd )` |  |
| 39 | 39 | `void SetView( void* hwnd )` | Sets the view |
| 40 | 40 | `void BeginFrame( float frameTime )` |  |
| 41 | 41 | `void EndFrame( )` |  |
| 42 | 42 | `void Flush( bool flushHardware = false )` |  |
| 43 | 43 | `void SwapBuffers( )` | FIXME: This stuff needs to be cleaned up and abstracted. Stuff that gets exported to the launcher through the engine |
| 44 | 44 | `void EvictManagedResources()` | Flushes managed textures from the texture cacher |
| 45 | 45 | `void ReleaseResources(void)` |  |
| 46 | 46 | `void ReacquireResources(void )` |  |
| 47 | 47 | `void AddReleaseFunc( MaterialBufferReleaseFunc_t func )` | Installs a function to be called when we need to release vertex buffers + textures |
| 48 | 48 | `void RemoveReleaseFunc( MaterialBufferReleaseFunc_t func )` |  |
| 49 | 49 | `void AddRestoreFunc( MaterialBufferRestoreFunc_t func )` | Installs a function to be called when we need to restore vertex buffers |
| 50 | 50 | `void RemoveRestoreFunc( MaterialBufferRestoreFunc_t func )` |  |
| 51 | 51 | `void ResetTempHWMemory( bool bExitingLevel = false )` | Release temporary HW memory... |
| 52 | 52 | `void HandleDeviceLost()` | For dealing with device lost in cases where SwapBuffers isn't called all the time (Hammer) |
| 53 | 53 | `int ShaderCount() const` | Used to iterate over all shaders for editing purposes GetShaders returns the number of shaders it actually found |
| 54 | 54 | `int GetShaders( int nFirstShader, int nMaxCount, IShader **ppShaderList ) const` |  |
| 55 | 55 | `int ShaderFlagCount() const` | FIXME: Is there a better way of doing this? Returns shader flag names for editors to be able to edit them |
| 56 | 56 | `const char * ShaderFlagName( int nIndex ) const` |  |
| 57 | 57 | `void GetShaderFallback( const char *pShaderName, char *pFallbackShader, int nFallbackLength )` | Gets the actual shader fallback for a particular shader |
| 58 | 58 | `IMaterialProxyFactory *GetMaterialProxyFactory()` |  |
| 59 | 59 | `void SetMaterialProxyFactory( IMaterialProxyFactory* pFactory )` | Sets the material proxy factory. Calling this causes all materials to be uncached. |
| 60 | 60 | `void EnableEditorMaterials()` | Used to enable editor materials. Must be called before Init. |
| 61 | 61 | `void SetInStubMode( bool bInStubMode )` | Force it to ignore Draw calls. |
| 62 | 62 | `void DebugPrintUsedMaterials( const char *pSearchSubString, bool bVerbose )` |  |
| 63 | 63 | `void DebugPrintUsedTextures( void )` |  |
| 64 | 64 | `void ToggleSuppressMaterial( char const* pMaterialName )` |  |
| 65 | 65 | `void ToggleDebugMaterial( char const* pMaterialName )` |  |
| 66 | 66 | `bool UsingFastClipping( void )` | Misc features returns whether fast clipping is being used or not - needed to be exposed for better per-object clip behavior |
| 67 | 67 | `int StencilBufferBits( void )` | number of bits per pixel in the stencil buffer |
| 68 | 68 | `void SuspendTextureStreaming( )` | **Not in the SP SDK.** Stop attempting to stream in textures in response to usage. Useful for phases such as loading or other explicit operations that shouldn't take usage of textures as a signal to stream them in at full rez. |
| 69 | 69 | `void ResumeTextureStreaming( )` | **Not in the SP SDK.** |
| 70 | 70 | `void UncacheAllMaterials( )` | uncache all materials. . good for forcing reload of materials. |
| 71 | 71 | `void UncacheUnusedMaterials( bool bRecomputeStateSnapshots = false )` | Remove any materials from memory that aren't in use as determined by the IMaterial's reference count. |
| 72 | 72 | `void CacheUsedMaterials( )` | Load any materials into memory that are to be used as determined by the IMaterial's reference count. |
| 73 | 73 | `void ReloadTextures( )` | Force all textures to be reloaded from disk. |
| 74 | 74 | `void ReloadMaterials( const char *pSubString = NULL )` | Reloads materials |
| 75 | 75 | `IMaterial * CreateMaterial( const char *pMaterialName, KeyValues *pVMTKeyValues )` | Create a procedural material. The keyvalues looks like a VMT file |
| 76 | 76 | `IMaterial * FindMaterial( char const* pMaterialName, const char *pTextureGroupName, bool complain = true, const char *pComplainPrefix = NULL )` | Find a material by name. The name of a material is a full path to the vmt file starting from "hl2/materials" (or equivalent) without a file extension. eg. "dev/dev_bumptest" refers to somethign similar to: "d:/hl2/hl2/materials/dev/dev_bumptest.vmt" Most of the texture groups for pTextureGroupName are listed in texture_group_names.h. Note: if the material can't be found, this returns a checkerboard material. You can find out if you have that material by calling IMaterial::IsErrorMaterial(). (Or use the global IsErrorMaterial function, which checks if it's null too). |
| 77 | 77 | `bool IsMaterialLoaded( char const* pMaterialName )` | Query whether a material is loaded (eg, whether FindMaterial will be nonblocking) |
| 78 | 78 | `MaterialHandle_t FirstMaterial() const` | This is the interface for knowing what materials are available is to use the following functions to get a list of materials. The material names will have the full path to the material, and that is the only way that the directory structure of the materials will be seen through this interface. NOTE: This is mostly for worldcraft to get a list of materials to put in the "texture" browser.in Worldcraft |
| 79 | 79 | `MaterialHandle_t NextMaterial( MaterialHandle_t h ) const` | returns InvalidMaterial if there isn't another material. WARNING: you must call GetNextMaterial until it returns NULL, otherwise there will be a memory leak. |
| 80 | 80 | `MaterialHandle_t InvalidMaterial() const` | This is the invalid material |
| 81 | 81 | `IMaterial* GetMaterial( MaterialHandle_t h ) const` | Returns a particular material |
| 82 | 82 | `int GetNumMaterials( ) const` | Get the total number of materials in the system. These aren't just the used materials, but the complete collection. |
| 83 | 83 | `void SetAsyncTextureLoadCache( void* hFileCache )` |  |
| 84 | 84 | `ITexture * FindTexture( char const* pTextureName, const char *pTextureGroupName, bool complain = true, int nAdditionalCreationFlags = 0 )` |  |
| 85 | 85 | `bool IsTextureLoaded( char const* pTextureName ) const` | Checks to see if a particular texture is loaded |
| 86 | 86 | `ITexture * CreateProceduralTexture( const char *pTextureName, const char *pTextureGroupName, int w, int h, ImageFormat fmt, int nFlags )` | Creates a procedural texture |
| 87 | 87 | `void BeginRenderTargetAllocation()` | Render targets |
| 88 | 88 | `void EndRenderTargetAllocation()` | Simulate an Alt-Tab in here, which causes a release/restore of all resources |
| 89 | 89 | `ITexture * CreateRenderTargetTexture( int w, int h, RenderTargetSizeMode_t sizeMode, ImageFormat format, MaterialRenderTargetDepth_t depth = MATERIAL_RT_DEPTH_SHARED )` | Creates a render target If depth == true, a depth buffer is also allocated. If not, then the screen's depth buffer is used. Creates a texture for use as a render target |
| 90 | 90 | `ITexture * CreateNamedRenderTargetTextureEx( const char *pRTName, int w, int h, RenderTargetSizeMode_t sizeMode, ImageFormat format, MaterialRenderTargetDepth_t depth = MATERIAL_RT_DEPTH_SHARED, unsigned int textureFlags = TEXTUREFLAGS_CLAMPS \| TEXTUREFLAGS_CLAMPT, unsigned int renderTargetFlags = 0 )` |  |
| 91 | 91 | `ITexture * CreateNamedRenderTargetTexture( const char *pRTName, int w, int h, RenderTargetSizeMode_t sizeMode, ImageFormat format, MaterialRenderTargetDepth_t depth = MATERIAL_RT_DEPTH_SHARED, bool bClampTexCoords = true, bool bAutoMipMap = false )` |  |
| 92 | 92 | `ITexture * CreateNamedRenderTargetTextureEx2( const char *pRTName, int w, int h, RenderTargetSizeMode_t sizeMode, ImageFormat format, MaterialRenderTargetDepth_t depth = MATERIAL_RT_DEPTH_SHARED, unsigned int textureFlags = TEXTUREFLAGS_CLAMPS \| TEXTUREFLAGS_CLAMPT, unsigned int renderTargetFlags = 0 )` | Must be called between the above Begin-End calls! |
| 93 | 93 | `void BeginLightmapAllocation( )` | To allocate lightmaps, sort the whole world by material twice. The first time through, call AllocateLightmap for every surface. that has a lightmap. The second time through, call AllocateWhiteLightmap for every surface that expects to use shaders that expect lightmaps. |
| 94 | 94 | `void EndLightmapAllocation( )` |  |
| 95 | 95 | `int AllocateLightmap( int width, int height, int offsetIntoLightmapPage[2], IMaterial *pMaterial )` | returns the sorting id for this surface |
| 96 | 96 | `int AllocateWhiteLightmap( IMaterial *pMaterial )` | returns the sorting id for this surface |
| 97 | 97 | `void UpdateLightmap( int lightmapPageID, int lightmapSize[2], int offsetIntoLightmapPage[2], float *pFloatImage, float *pFloatImageBump1, float *pFloatImageBump2, float *pFloatImageBump3 )` | lightmaps are in linear color space lightmapPageID is returned by GetLightmapPageIDForSortID lightmapSize and offsetIntoLightmapPage are returned by AllocateLightmap. You should never call UpdateLightmap for a lightmap allocated through AllocateWhiteLightmap. |
| 98 | 98 | `int GetNumSortIDs( )` | fixme: could just be an array of ints for lightmapPageIDs since the material for a surface is already known. |
| 99 | 99 | `void GetSortInfo( MaterialSystem_SortInfo_t *sortInfoArray )` |  |
| 100 | 100 | `void GetLightmapPageSize( int lightmap, int *width, int *height ) const` | Read the page size of an existing lightmap by sort id (returned from AllocateLightmap()) |
| 101 | 101 | `void ResetMaterialLightmapPageInfo()` |  |
| 102 | 102 | `void ClearBuffers( bool bClearColor, bool bClearDepth, bool bClearStencil = false )` |  |
| 103 | 103 | `IMatRenderContext * GetRenderContext()` | Access the render contexts |
| 104 | 104 | `bool SupportsShadowDepthTextures( void )` |  |
| 105 | 105 | `void BeginUpdateLightmaps( void )` |  |
| 106 | 106 | `void EndUpdateLightmaps( void )` |  |
| 107 | 107 | `MaterialLock_t Lock()` | Methods to force the material system into non-threaded, non-queued mode |
| 108 | 108 | `void Unlock( MaterialLock_t )` |  |
| 109 | 109 | `ImageFormat GetShadowDepthTextureFormat()` | Vendor-dependent shadow depth texture format |
| 110 | 110 | `ImageFormat GetCSMDepthTextureFormat_Low()` | **Added for Black Mesa.** |
| 111 | 111 | `ImageFormat GetCSMDepthTextureFormat_High()` | **Added for Black Mesa.** |
| 112 | 112 | `ImageFormat GetDefShadow_DepthTextureFormat_Low()` | **Added for Black Mesa.** |
| 113 | 113 | `ImageFormat GetDefShadow_DepthTextureFormat_High()` | **Added for Black Mesa.** |
| 114 | 114 | `ImageFormat GetGbuffer_DepthRT_32()` | **Added for Black Mesa.** |
| 115 | 115 | `ImageFormat GetGbuffer_DepthRT_16()` | **Added for Black Mesa.** |
| 116 | 116 | `ImageFormat GetGbuffer_Normal_32()` | **Added for Black Mesa.** |
| 117 | 117 | `ImageFormat GetGbuffer_Normal_64()` | **Added for Black Mesa.** |
| 118 | 118 | `ImageFormat GetGbuffer_Warp_RGB()` | **Added for Black Mesa.** |
| 119 | 119 | `ImageFormat GetGbuffer_Warp_ARGB()` | **Added for Black Mesa.** |
| 120 | 120 | `ImageFormat GetGbuffer_Diff_RGB8()` | **Added for Black Mesa.** |
| 121 | 121 | `ImageFormat GetGbuffer_Diff_RGB10()` | **Added for Black Mesa.** |
| 122 | 122 | `ImageFormat GetGbuffer_Diff_RGB16()` | **Added for Black Mesa.** |
| 123 | 123 | `bool SupportsFetch4( void )` |  |
| 124 | 124 | `IMatRenderContext *CreateRenderContext( MaterialContextType_t type )` | Create a custom render context. Cannot be used to create MATERIAL_HARDWARE_CONTEXT |
| 125 | 125 | `IMatRenderContext *SetRenderContext( IMatRenderContext * )` | Set a specified render context to be the global context for the thread. Returns the prior context. |
| 126 | 126 | `bool SupportsCSAAMode( int nNumSamples, int nQualityLevel )` |  |
| 127 | 127 | `void RemoveModeChangeCallBack( ModeChangeCallbackFunc_t func )` |  |
| 128 | 128 | `IMaterial * FindProceduralMaterial( const char *pMaterialName, const char *pTextureGroupName, KeyValues *pVMTKeyValues )` | Finds or create a procedural material. |
| 129 | 129 | `ImageFormat GetNullTextureFormat()` |  |
| 130 | 130 | `void AddTextureAlias( const char *pAlias, const char *pRealName )` |  |
| 131 | 131 | `void RemoveTextureAlias( const char *pAlias )` |  |
| 132 | 132 | `int AllocateDynamicLightmap( int lightmapSize[2], int *pOutOffsetIntoPage, int frameID )` | returns a lightmap page ID for this allocation, -1 if none available frameID is a number that should be changed every frame to prevent locking any textures that are being used to draw in the previous frame |
| 133 | 133 | `void SetExcludedTextures( const char *pScriptName )` |  |
| 134 | 134 | `void UpdateExcludedTextures( void )` |  |
| 135 | 135 | `bool IsInFrame( ) const` |  |
| 136 | 136 | `void CompactMemory()` |  |
| 137 | 137 | `void ReloadFilesInList( IFileList *pFilesToReload )` | For sv_pure mode. The filesystem figures out which files the client needs to reload to be "pure" ala the server's preferences. |
| 138 | 138 | `void FinishRenderTargetAllocation( void )` | **Added for Black Mesa.** Called by the shader API when it's just about to finish allocating render targets |
| 139 | 139 | `void ReEnableRenderTargetAllocation_IRealizeIfICallThisAllTexturesWillBeUnloadedAndLoadTimeWillSufferHorribly( void )` | **Added for Black Mesa.** This will release all textures and render targets, then reallocate them |
| 140 | 140 | `bool AllowThreading( bool bAllow, int nServiceThread )` |  |
| 141 | 141 | `IMaterial * FindMaterialEx( char const* pMaterialName, const char *pTextureGroupName, int nContext, bool complain = true, const char *pComplainPrefix = NULL )` | Extended version of FindMaterial(). Contains context in so it can make decisions (i.e. if it's a model, ignore certain cheat parameters) |
| 142 | – | `void DoStartupShaderPreloading( void )` |  |
| 143 | 142 | `void SetRenderTargetFrameBufferSizeOverrides( int nWidth, int nHeight )` | Sets the override sizes for all render target size tests. These replace the frame buffer size. Set them when you are rendering primarily to something larger than the frame buffer (as in VR mode). |
| 144 | 143 | `void GetRenderTargetFrameBufferDimensions( int & nWidth, int & nHeight )` | Returns the (possibly overridden) framebuffer size for render target sizing. |
| 145 | 144 | `char *GetDisplayDeviceName() const` | returns the display device name that matches the adapter index we were started with |
| 146 | 145 | `ITexture* CreateTextureFromBits(int w, int h, int mips, ImageFormat fmt, int srcBufferSize, byte* srcBits)` | **Not in the SP SDK.** creates a texture suitable for use with materials from a raw stream of bits. The bits will be retained by the material system and can be freed upon return. |
| 147 | 146 | `ITextureCompositor* NewTextureCompositor( int w, int h, const char* pCompositeName, int nTeamNum, uint64 randomSeed, KeyValues* stageDesc, uint32 texCompositeCreateFlags = 0 )` | **Not in the SP SDK.** creates a texture compositor that will attempt to composite a new textuer from the steps of the specified KeyValues. |
| 148 | 147 | `void AsyncFindTexture( const char* pFilename, const char *pTextureGroupName, IAsyncTextureOperationReceiver* pRecipient, void* pExtraArgs, bool bComplain = true, int nAdditionalCreationFlags = 0 )` | **Not in the SP SDK.** Loads the texture with the specified name, calls pRecipient->OnAsyncFindComplete with the result from the main thread. once the texture load is complete. If the texture cannot be found, the returned texture will return true for IsError(). |
| 149 | 148 | `ITexture* CreateNamedTextureFromBitsEx( const char* pName, const char *pTextureGroupName, int w, int h, int mips, ImageFormat fmt, int srcBufferSize, byte* srcBits, int nFlags )` | **Not in the SP SDK.** creates a texture suitable for use with materials from a raw stream of bits. The bits will be retained by the material system and can be freed upon return. |
| 150 | 149 | `bool AddTextureCompositorTemplate( const char* pName, KeyValues* pTmplDesc, int nTexCompositeTemplateFlags = 0 )` | **Not in the SP SDK.** Creates a texture compositor template for use in later code. |
| 151 | 150 | `bool VerifyTextureCompositorTemplates( )` | **Not in the SP SDK.** Performs final verification of all compositor templates (after they've all been initially loaded). |
| 152 | 151 | `void LoadParallaxCubemapVolumes( const char *pMapName )` | **Added for Black Mesa.** Parallax-corrected cubemap volumes, keyed by cubemap origin |
| 153 | 152 | `void SaveParallaxCubemapVolumes( const char *pMapName )` | **Added for Black Mesa.** |
| 154 | 153 | `void UpdateParallaxCubemapVolume( const Vector &vecOrigin, const Vector &vecMins, const Vector &vecMaxs )` | **Added for Black Mesa.** |
| 155 | 154 | `void LookupParallaxCubemapVolume( const Vector &vecOrigin, Vector &vecMins, Vector &vecMaxs )` | **Added for Black Mesa.** |

## IMaterialSystemHardwareConfig

Material system configuration

- **Version name:** `MaterialSystemHardwareConfig012`
- **Declared in:** [public/materialsystem/imaterialsystemhardwareconfig.h](../../public/materialsystem/imaterialsystemhardwareconfig.h#L112)
- **Provided by:** `GetHardwareConfig()` in [materialsystem/cmaterialsystem.cpp](../../materialsystem/cmaterialsystem.cpp#L143)
- **Only in the SP SDK:** `GetTextureStageCount`

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `bool HasDestAlphaBuffer() const` |  |
| 1 | 1 | `bool HasStencilBuffer() const` |  |
| 2 | 2 | `int GetFrameBufferColorDepth() const` |  |
| 3 | 3 | `int GetSamplerCount() const` |  |
| 4 | 4 | `bool HasSetDeviceGammaRamp() const` |  |
| 5 | 5 | `bool SupportsCompressedTextures() const` |  |
| 6 | 6 | `VertexCompressionType_t SupportsCompressedVertices() const` |  |
| 7 | 7 | `bool SupportsNormalMapCompression() const` |  |
| 8 | 8 | `bool SupportsVertexAndPixelShaders() const` |  |
| 9 | 9 | `bool SupportsPixelShaders_1_4() const` |  |
| 10 | 10 | `bool SupportsStaticControlFlow() const` |  |
| 11 | 11 | `bool SupportsPixelShaders_2_0() const` |  |
| 12 | 12 | `bool SupportsVertexShaders_2_0() const` |  |
| 13 | 13 | `int MaximumAnisotropicLevel() const` | 0 means no anisotropic filtering |
| 14 | 14 | `int MaxTextureWidth() const` |  |
| 15 | 15 | `int MaxTextureHeight() const` |  |
| 16 | 16 | `int TextureMemorySize() const` |  |
| 17 | 17 | `bool SupportsOverbright() const` |  |
| 18 | 18 | `bool SupportsCubeMaps() const` |  |
| 19 | 19 | `bool SupportsMipmappedCubemaps() const` |  |
| 20 | 20 | `bool SupportsNonPow2Textures() const` |  |
| 21 | 21 | `int NumVertexShaderConstants() const` |  |
| 22 | 22 | `int NumPixelShaderConstants() const` |  |
| 23 | 23 | `int MaxNumLights() const` |  |
| 24 | 24 | `bool SupportsHardwareLighting() const` |  |
| 25 | 25 | `int MaxBlendMatrices() const` |  |
| 26 | 26 | `int MaxBlendMatrixIndices() const` |  |
| 27 | 27 | `int MaxTextureAspectRatio() const` |  |
| 28 | 28 | `int MaxVertexShaderBlendMatrices() const` |  |
| 29 | 29 | `int MaxUserClipPlanes() const` |  |
| 30 | 30 | `bool UseFastClipping() const` |  |
| 31 | 31 | `int GetDXSupportLevel() const` | This here should be the major item looked at when checking for compat from anywhere other than the material system shaders |
| 32 | 32 | `const char *GetShaderDLLName() const` |  |
| 33 | 33 | `bool ReadPixelsFromFrontBuffer() const` |  |
| 34 | 34 | `bool PreferDynamicTextures() const` | Are dx dynamic textures preferred? |
| 35 | 35 | `bool SupportsHDR() const` |  |
| 36 | 36 | `bool HasProjectedBumpEnv() const` |  |
| 37 | 37 | `bool SupportsSpheremapping() const` |  |
| 38 | 38 | `bool NeedsAAClamp() const` |  |
| 39 | 39 | `bool NeedsATICentroidHack() const` |  |
| 40 | 40 | `bool SupportsColorOnSecondStream() const` |  |
| 41 | 41 | `bool SupportsStaticPlusDynamicLighting() const` |  |
| 42 | 42 | `bool PreferReducedFillrate() const` | Does our card have a hard time with fillrate relative to other cards w/ the same dx level? |
| 43 | 43 | `int GetMaxDXSupportLevel() const` | This is the max dx support level supported by the card |
| 44 | 44 | `bool SpecifiesFogColorInLinearSpace() const` | Does the card specify fog color in linear space when sRGBWrites are enabled? |
| 45 | 45 | `bool SupportsSRGB() const` | Does the card support sRGB reads/writes? |
| 46 | 46 | `bool FakeSRGBWrite() const` |  |
| 47 | 47 | `bool CanDoSRGBReadFromRTs() const` |  |
| 48 | 48 | `bool SupportsGLMixedSizeTargets() const` |  |
| 49 | 49 | `bool IsAAEnabled() const` | Is antialiasing being used? |
| 50 | 50 | `int GetVertexTextureCount() const` | NOTE: Anything after this was added after shipping HL2. |
| 51 | 51 | `int GetMaxVertexTextureDimension() const` |  |
| 52 | 52 | `int MaxTextureDepth() const` |  |
| 53 | 53 | `HDRType_t GetHDRType() const` |  |
| 54 | 54 | `HDRType_t GetHardwareHDRType() const` |  |
| 55 | 55 | `bool SupportsPixelShaders_2_b() const` |  |
| 56 | 56 | `bool SupportsStreamOffset() const` |  |
| 57 | 57 | `int StencilBufferBits() const` |  |
| 58 | 58 | `int MaxViewports() const` |  |
| 59 | 59 | `void OverrideStreamOffsetSupport( bool bOverrideEnabled, bool bEnableSupport )` |  |
| 60 | 61 | `int GetShadowFilterMode( bool bForceLowQualityShadows, bool bPS30 ) const` | **Changed for Black Mesa.** |
| 61 | 60 | `int GetShadowFilterMode() const` |  |
| 62 | 62 | `int NeedsShaderSRGBConversion() const` |  |
| 63 | 63 | `bool UsesSRGBCorrectBlending() const` |  |
| 64 | 64 | `bool SupportsShaderModel_3_0() const` |  |
| 65 | 65 | `bool HasFastVertexTextures() const` |  |
| 66 | 66 | `int MaxHWMorphBatchCount() const` |  |
| 67 | 67 | `bool ActuallySupportsPixelShaders_2_b() const` | Does the board actually support this? |
| 68 | 68 | `bool SupportsHDRMode( HDRType_t nHDRMode ) const` |  |
| 69 | 69 | `bool GetHDREnabled( void ) const` |  |
| 70 | 70 | `void SetHDREnabled( bool bEnable )` |  |
| 71 | 71 | `bool SupportsBorderColor( void ) const` |  |
| 72 | 72 | `bool SupportsFetch4( void ) const` |  |
| 73 | 73 | `bool CanStretchRectFromTextures( void ) const` | **Not in the SP SDK.** |
| 74 | 74 | `float GetShadowDepthBias() const` | **Added for Black Mesa.** |
| 75 | 75 | `float GetShadowSlopeScaleDepthBias() const` | **Added for Black Mesa.** |
| 76 | 76 | `bool SupportsShadowDepthTextures( void ) const` | **Added for Black Mesa.** |
| 77 | 77 | `ImageFormat GetShadowDepthTextureFormat( void ) const` | **Added for Black Mesa.** |
| 78 | 78 | `ImageFormat GetHighPrecisionShadowDepthTextureFormat( void ) const` | **Added for Black Mesa.** |
| 79 | 79 | `ImageFormat GetNullTextureFormat( void ) const` | **Added for Black Mesa.** |
| 80 | 80 | `ImageFormat GetCSMDepthTextureFormat_Low( void ) const` | **Added for Black Mesa.** |
| 81 | 81 | `ImageFormat GetCSMDepthTextureFormat_High( void ) const` | **Added for Black Mesa.** |
| 82 | 82 | `ImageFormat GetDefShadow_DepthTextureFormat_Low( void ) const` | **Added for Black Mesa.** |
| 83 | 83 | `ImageFormat GetDefShadow_DepthTextureFormat_High( void ) const` | **Added for Black Mesa.** |
| 84 | 84 | `ImageFormat GetGbuffer_DepthRT_32( void ) const` | **Added for Black Mesa.** |
| 85 | 85 | `ImageFormat GetGbuffer_DepthRT_16( void ) const` | **Added for Black Mesa.** |
| 86 | 86 | `ImageFormat GetGbuffer_Normal_32( void ) const` | **Added for Black Mesa.** |
| 87 | 87 | `ImageFormat GetGbuffer_Normal_64( void ) const` | **Added for Black Mesa.** |
| 88 | 88 | `ImageFormat GetGbuffer_Warp_RGB( void ) const` | **Added for Black Mesa.** |
| 89 | 89 | `ImageFormat GetGbuffer_Warp_ARGB( void ) const` | **Added for Black Mesa.** |
| 90 | 90 | `ImageFormat GetGbuffer_Diff_RGB8( void ) const` | **Added for Black Mesa.** |
| 91 | 91 | `ImageFormat GetGbuffer_Diff_RGB10( void ) const` | **Added for Black Mesa.** |
| 92 | 92 | `ImageFormat GetGbuffer_Diff_RGB16( void ) const` | **Added for Black Mesa.** |
| 93 | 93 | `float GetLightMapScaleFactor( void ) const` | **Added for Black Mesa.** |
| 94 | 94 | `bool SupportsCascadedShadowMapping() const` | **Added for Black Mesa.** |
| 95 | 95 | `CSMQualityMode_t GetCSMQuality() const` | **Added for Black Mesa.** |
| 96 | 96 | `bool SupportsBilinearPCFSampling() const` | **Added for Black Mesa.** |
| 97 | 97 | `CSMShaderMode_t GetCSMShaderMode( CSMQualityMode_t nQualityLevel ) const` | **Added for Black Mesa.** |
| 98 | 98 | `bool GetCSMAccurateBlending( void ) const` | **Added for Black Mesa.** |
| 99 | 99 | `void SetCSMAccurateBlending( bool bEnable )` | **Added for Black Mesa.** |
| 100 | 100 | `bool PlatformRequiresNonNullPixelShaders() const` | **Added for Black Mesa.** |

## IMaterialSystemStub

- **Version name:** `VMaterialSystemStub001`
- **Declared in:** [public/materialsystem/imaterialsystemstub.h](../../public/materialsystem/imaterialsystemstub.h#L22)
- **Provided by:** `CDummyMaterialSystem` in [materialsystem/mat_stub.cpp](../../materialsystem/mat_stub.cpp#L2489)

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
| 8 | 8 | `CreateInterfaceFn Init( char const* pShaderAPIDLL, IMaterialProxyFactory *pMaterialProxyFactory, CreateInterfaceFn fileSystemFactory, CreateInterfaceFn cvarFactory=NULL )` | From `IMaterialSystem`. Call this to initialize the material system returns a method to create interfaces in the shader dll |
| 9 | 9 | `void SetShaderAPI( char const *pShaderAPIDLL )` | From `IMaterialSystem`. Call this to set an explicit shader version to use Must be called before Init(). |
| 10 | 10 | `void SetAdapter( int nAdapter, int nFlags )` | From `IMaterialSystem`. Must be called before Init(), if you're going to call it at all... |
| 11 | 11 | `void ModInit()` | From `IMaterialSystem`. Call this when the mod has been set up, which may occur after init At this point, the game + gamebin paths have been set up |
| 12 | 12 | `void ModShutdown()` | From `IMaterialSystem`. |
| 13 | 13 | `void SetThreadMode( MaterialThreadMode_t mode, int nServiceThread = -1 )` | From `IMaterialSystem`. |
| 14 | 14 | `MaterialThreadMode_t GetThreadMode( )` | From `IMaterialSystem`. |
| 15 | 15 | `bool IsRenderThreadSafe( )` | From `IMaterialSystem`. |
| 16 | 16 | `void ExecuteQueued()` | From `IMaterialSystem`. |
| 17 | 17 | `IMaterialSystemHardwareConfig *GetHardwareConfig( const char *pVersion, int *returnCode )` | From `IMaterialSystem`. |
| 18 | 18 | `bool UpdateConfig( bool bForceUpdate )` | From `IMaterialSystem`. Call this before rendering each frame with the current config for the material system. Will do whatever is necessary to get the material system into the correct state upon configuration change. .doesn't much else otherwise. |
| 19 | 19 | `bool OverrideConfig( const MaterialSystem_Config_t &config, bool bForceUpdate )` | From `IMaterialSystem`. Force this to be the config; update all material system convars to match the state return true if lightmaps need to be redownloaded |
| 20 | 20 | `const MaterialSystem_Config_t &GetCurrentConfigForVideoCard() const` | From `IMaterialSystem`. Get the current config for this video card (as last set by UpdateConfig) |
| 21 | 21 | `bool GetRecommendedConfigurationInfo( int nDXLevel, KeyValues * pKeyValues )` | From `IMaterialSystem`. UNDONE: To find out all convars affected by configuration, we'll need to change the dxsupport.pl program to output all column headers into a single keyvalue block and then we would read that in, and send it back to the client |
| 22 | 22 | `int GetDisplayAdapterCount() const` | From `IMaterialSystem`. Gets the number of adapters... |
| 23 | 23 | `int GetCurrentAdapter() const` | From `IMaterialSystem`. Returns the current adapter in use |
| 24 | 24 | `void GetDisplayAdapterInfo( int adapter, MaterialAdapterInfo_t& info ) const` | From `IMaterialSystem`. Returns info about each adapter |
| 25 | 25 | `int GetModeCount( int adapter ) const` | From `IMaterialSystem`. Returns the number of modes |
| 26 | 26 | `void GetModeInfo( int adapter, int mode, MaterialVideoMode_t& info ) const` | From `IMaterialSystem`. Returns mode information.. |
| 27 | 27 | `void AddModeChangeCallBack( ModeChangeCallbackFunc_t func )` | From `IMaterialSystem`. |
| 28 | 28 | `void GetDisplayMode( MaterialVideoMode_t& mode ) const` | From `IMaterialSystem`. Returns the mode info for the current display device |
| 29 | 29 | `bool SetMode( void* hwnd, const MaterialSystem_Config_t &config )` | From `IMaterialSystem`. Sets the mode... |
| 30 | 30 | `bool SupportsMSAAMode( int nMSAAMode )` | From `IMaterialSystem`. |
| 31 | 31 | `const MaterialSystemHardwareIdentifier_t &GetVideoCardIdentifier( void ) const` | From `IMaterialSystem`. FIXME: REMOVE! Get video card identitier |
| 32 | 32 | `void SpewDriverInfo() const` | From `IMaterialSystem`. Use this to spew information about the 3D layer |
| 33 | 33 | `void GetDXLevelDefaults(uint &max_dxlevel,uint &recommended_dxlevel)` | From `IMaterialSystem`. |
| 34 | 34 | `void GetBackBufferDimensions( int &width, int &height) const` | From `IMaterialSystem`. Get the image format of the back buffer. . useful when creating render targets, etc. |
| 35 | 35 | `ImageFormat GetBackBufferFormat() const` | From `IMaterialSystem`. |
| 36 | 36 | `bool SupportsHDRMode( HDRType_t nHDRModede )` | From `IMaterialSystem`. |
| 37 | 37 | `bool AddView( void* hwnd )` | From `IMaterialSystem`. Creates/ destroys a child window |
| 38 | 38 | `void RemoveView( void* hwnd )` | From `IMaterialSystem`. |
| 39 | 39 | `void SetView( void* hwnd )` | From `IMaterialSystem`. Sets the view |
| 40 | 40 | `void BeginFrame( float frameTime )` | From `IMaterialSystem`. |
| 41 | 41 | `void EndFrame( )` | From `IMaterialSystem`. |
| 42 | 42 | `void Flush( bool flushHardware = false )` | From `IMaterialSystem`. |
| 43 | 43 | `void SwapBuffers( )` | From `IMaterialSystem`. FIXME: This stuff needs to be cleaned up and abstracted. Stuff that gets exported to the launcher through the engine |
| 44 | 44 | `void EvictManagedResources()` | From `IMaterialSystem`. Flushes managed textures from the texture cacher |
| 45 | 45 | `void ReleaseResources(void)` | From `IMaterialSystem`. |
| 46 | 46 | `void ReacquireResources(void )` | From `IMaterialSystem`. |
| 47 | 47 | `void AddReleaseFunc( MaterialBufferReleaseFunc_t func )` | From `IMaterialSystem`. Installs a function to be called when we need to release vertex buffers + textures |
| 48 | 48 | `void RemoveReleaseFunc( MaterialBufferReleaseFunc_t func )` | From `IMaterialSystem`. |
| 49 | 49 | `void AddRestoreFunc( MaterialBufferRestoreFunc_t func )` | From `IMaterialSystem`. Installs a function to be called when we need to restore vertex buffers |
| 50 | 50 | `void RemoveRestoreFunc( MaterialBufferRestoreFunc_t func )` | From `IMaterialSystem`. |
| 51 | 51 | `void ResetTempHWMemory( bool bExitingLevel = false )` | From `IMaterialSystem`. Release temporary HW memory... |
| 52 | 52 | `void HandleDeviceLost()` | From `IMaterialSystem`. For dealing with device lost in cases where SwapBuffers isn't called all the time (Hammer) |
| 53 | 53 | `int ShaderCount() const` | From `IMaterialSystem`. Used to iterate over all shaders for editing purposes GetShaders returns the number of shaders it actually found |
| 54 | 54 | `int GetShaders( int nFirstShader, int nMaxCount, IShader **ppShaderList ) const` | From `IMaterialSystem`. |
| 55 | 55 | `int ShaderFlagCount() const` | From `IMaterialSystem`. FIXME: Is there a better way of doing this? Returns shader flag names for editors to be able to edit them |
| 56 | 56 | `const char * ShaderFlagName( int nIndex ) const` | From `IMaterialSystem`. |
| 57 | 57 | `void GetShaderFallback( const char *pShaderName, char *pFallbackShader, int nFallbackLength )` | From `IMaterialSystem`. Gets the actual shader fallback for a particular shader |
| 58 | 58 | `IMaterialProxyFactory *GetMaterialProxyFactory()` | From `IMaterialSystem`. |
| 59 | 59 | `void SetMaterialProxyFactory( IMaterialProxyFactory* pFactory )` | From `IMaterialSystem`. Sets the material proxy factory. Calling this causes all materials to be uncached. |
| 60 | 60 | `void EnableEditorMaterials()` | From `IMaterialSystem`. Used to enable editor materials. Must be called before Init. |
| 61 | 61 | `void SetInStubMode( bool bInStubMode )` | From `IMaterialSystem`. Force it to ignore Draw calls. |
| 62 | 62 | `void DebugPrintUsedMaterials( const char *pSearchSubString, bool bVerbose )` | From `IMaterialSystem`. |
| 63 | 63 | `void DebugPrintUsedTextures( void )` | From `IMaterialSystem`. |
| 64 | 64 | `void ToggleSuppressMaterial( char const* pMaterialName )` | From `IMaterialSystem`. |
| 65 | 65 | `void ToggleDebugMaterial( char const* pMaterialName )` | From `IMaterialSystem`. |
| 66 | 66 | `bool UsingFastClipping( void )` | From `IMaterialSystem`. Misc features returns whether fast clipping is being used or not - needed to be exposed for better per-object clip behavior |
| 67 | 67 | `int StencilBufferBits( void )` | From `IMaterialSystem`. number of bits per pixel in the stencil buffer |
| 68 | 68 | `void SuspendTextureStreaming( )` | **Not in the SP SDK.** From `IMaterialSystem`. Stop attempting to stream in textures in response to usage. Useful for phases such as loading or other explicit operations that shouldn't take usage of textures as a signal to stream them in at full rez. |
| 69 | 69 | `void ResumeTextureStreaming( )` | **Not in the SP SDK.** From `IMaterialSystem`. |
| 70 | 70 | `void UncacheAllMaterials( )` | From `IMaterialSystem`. uncache all materials. . good for forcing reload of materials. |
| 71 | 71 | `void UncacheUnusedMaterials( bool bRecomputeStateSnapshots = false )` | From `IMaterialSystem`. Remove any materials from memory that aren't in use as determined by the IMaterial's reference count. |
| 72 | 72 | `void CacheUsedMaterials( )` | From `IMaterialSystem`. Load any materials into memory that are to be used as determined by the IMaterial's reference count. |
| 73 | 73 | `void ReloadTextures( )` | From `IMaterialSystem`. Force all textures to be reloaded from disk. |
| 74 | 74 | `void ReloadMaterials( const char *pSubString = NULL )` | From `IMaterialSystem`. Reloads materials |
| 75 | 75 | `IMaterial * CreateMaterial( const char *pMaterialName, KeyValues *pVMTKeyValues )` | From `IMaterialSystem`. Create a procedural material. The keyvalues looks like a VMT file |
| 76 | 76 | `IMaterial * FindMaterial( char const* pMaterialName, const char *pTextureGroupName, bool complain = true, const char *pComplainPrefix = NULL )` | From `IMaterialSystem`. Find a material by name. The name of a material is a full path to the vmt file starting from "hl2/materials" (or equivalent) without a file extension. eg. "dev/dev_bumptest" refers to somethign similar to: "d:/hl2/hl2/materials/dev/dev_bumptest.vmt" Most of the texture groups for pTextureGroupName are listed in texture_group_names.h. Note: if the material can't be found, this returns a checkerboard material. You can find out if you have that material by calling IMaterial::IsErrorMaterial(). (Or use the global IsErrorMaterial function, which checks if it's null too). |
| 77 | 77 | `bool IsMaterialLoaded( char const* pMaterialName )` | From `IMaterialSystem`. Query whether a material is loaded (eg, whether FindMaterial will be nonblocking) |
| 78 | 78 | `MaterialHandle_t FirstMaterial() const` | From `IMaterialSystem`. This is the interface for knowing what materials are available is to use the following functions to get a list of materials. The material names will have the full path to the material, and that is the only way that the directory structure of the materials will be seen through this interface. NOTE: This is mostly for worldcraft to get a list of materials to put in the "texture" browser.in Worldcraft |
| 79 | 79 | `MaterialHandle_t NextMaterial( MaterialHandle_t h ) const` | From `IMaterialSystem`. returns InvalidMaterial if there isn't another material. WARNING: you must call GetNextMaterial until it returns NULL, otherwise there will be a memory leak. |
| 80 | 80 | `MaterialHandle_t InvalidMaterial() const` | From `IMaterialSystem`. This is the invalid material |
| 81 | 81 | `IMaterial* GetMaterial( MaterialHandle_t h ) const` | From `IMaterialSystem`. Returns a particular material |
| 82 | 82 | `int GetNumMaterials( ) const` | From `IMaterialSystem`. Get the total number of materials in the system. These aren't just the used materials, but the complete collection. |
| 83 | 83 | `void SetAsyncTextureLoadCache( void* hFileCache )` | From `IMaterialSystem`. |
| 84 | 84 | `ITexture * FindTexture( char const* pTextureName, const char *pTextureGroupName, bool complain = true, int nAdditionalCreationFlags = 0 )` | From `IMaterialSystem`. |
| 85 | 85 | `bool IsTextureLoaded( char const* pTextureName ) const` | From `IMaterialSystem`. Checks to see if a particular texture is loaded |
| 86 | 86 | `ITexture * CreateProceduralTexture( const char *pTextureName, const char *pTextureGroupName, int w, int h, ImageFormat fmt, int nFlags )` | From `IMaterialSystem`. Creates a procedural texture |
| 87 | 87 | `void BeginRenderTargetAllocation()` | From `IMaterialSystem`. Render targets |
| 88 | 88 | `void EndRenderTargetAllocation()` | From `IMaterialSystem`. Simulate an Alt-Tab in here, which causes a release/restore of all resources |
| 89 | 89 | `ITexture * CreateRenderTargetTexture( int w, int h, RenderTargetSizeMode_t sizeMode, ImageFormat format, MaterialRenderTargetDepth_t depth = MATERIAL_RT_DEPTH_SHARED )` | From `IMaterialSystem`. Creates a render target If depth == true, a depth buffer is also allocated. If not, then the screen's depth buffer is used. Creates a texture for use as a render target |
| 90 | 90 | `ITexture * CreateNamedRenderTargetTextureEx( const char *pRTName, int w, int h, RenderTargetSizeMode_t sizeMode, ImageFormat format, MaterialRenderTargetDepth_t depth = MATERIAL_RT_DEPTH_SHARED, unsigned int textureFlags = TEXTUREFLAGS_CLAMPS \| TEXTUREFLAGS_CLAMPT, unsigned int renderTargetFlags = 0 )` | From `IMaterialSystem`. |
| 91 | 91 | `ITexture * CreateNamedRenderTargetTexture( const char *pRTName, int w, int h, RenderTargetSizeMode_t sizeMode, ImageFormat format, MaterialRenderTargetDepth_t depth = MATERIAL_RT_DEPTH_SHARED, bool bClampTexCoords = true, bool bAutoMipMap = false )` | From `IMaterialSystem`. |
| 92 | 92 | `ITexture * CreateNamedRenderTargetTextureEx2( const char *pRTName, int w, int h, RenderTargetSizeMode_t sizeMode, ImageFormat format, MaterialRenderTargetDepth_t depth = MATERIAL_RT_DEPTH_SHARED, unsigned int textureFlags = TEXTUREFLAGS_CLAMPS \| TEXTUREFLAGS_CLAMPT, unsigned int renderTargetFlags = 0 )` | From `IMaterialSystem`. Must be called between the above Begin-End calls! |
| 93 | 93 | `void BeginLightmapAllocation( )` | From `IMaterialSystem`. To allocate lightmaps, sort the whole world by material twice. The first time through, call AllocateLightmap for every surface. that has a lightmap. The second time through, call AllocateWhiteLightmap for every surface that expects to use shaders that expect lightmaps. |
| 94 | 94 | `void EndLightmapAllocation( )` | From `IMaterialSystem`. |
| 95 | 95 | `int AllocateLightmap( int width, int height, int offsetIntoLightmapPage[2], IMaterial *pMaterial )` | From `IMaterialSystem`. returns the sorting id for this surface |
| 96 | 96 | `int AllocateWhiteLightmap( IMaterial *pMaterial )` | From `IMaterialSystem`. returns the sorting id for this surface |
| 97 | 97 | `void UpdateLightmap( int lightmapPageID, int lightmapSize[2], int offsetIntoLightmapPage[2], float *pFloatImage, float *pFloatImageBump1, float *pFloatImageBump2, float *pFloatImageBump3 )` | From `IMaterialSystem`. lightmaps are in linear color space lightmapPageID is returned by GetLightmapPageIDForSortID lightmapSize and offsetIntoLightmapPage are returned by AllocateLightmap. You should never call UpdateLightmap for a lightmap allocated through AllocateWhiteLightmap. |
| 98 | 98 | `int GetNumSortIDs( )` | From `IMaterialSystem`. fixme: could just be an array of ints for lightmapPageIDs since the material for a surface is already known. |
| 99 | 99 | `void GetSortInfo( MaterialSystem_SortInfo_t *sortInfoArray )` | From `IMaterialSystem`. |
| 100 | 100 | `void GetLightmapPageSize( int lightmap, int *width, int *height ) const` | From `IMaterialSystem`. Read the page size of an existing lightmap by sort id (returned from AllocateLightmap()) |
| 101 | 101 | `void ResetMaterialLightmapPageInfo()` | From `IMaterialSystem`. |
| 102 | 102 | `void ClearBuffers( bool bClearColor, bool bClearDepth, bool bClearStencil = false )` | From `IMaterialSystem`. |
| 103 | 103 | `IMatRenderContext * GetRenderContext()` | From `IMaterialSystem`. Access the render contexts |
| 104 | 104 | `bool SupportsShadowDepthTextures( void )` | From `IMaterialSystem`. |
| 105 | 105 | `void BeginUpdateLightmaps( void )` | From `IMaterialSystem`. |
| 106 | 106 | `void EndUpdateLightmaps( void )` | From `IMaterialSystem`. |
| 107 | 107 | `MaterialLock_t Lock()` | From `IMaterialSystem`. Methods to force the material system into non-threaded, non-queued mode |
| 108 | 108 | `void Unlock( MaterialLock_t )` | From `IMaterialSystem`. |
| 109 | 109 | `ImageFormat GetShadowDepthTextureFormat()` | From `IMaterialSystem`. Vendor-dependent shadow depth texture format |
| 110 | 110 | `ImageFormat GetCSMDepthTextureFormat_Low()` | **Added for Black Mesa.** From `IMaterialSystem`. |
| 111 | 111 | `ImageFormat GetCSMDepthTextureFormat_High()` | **Added for Black Mesa.** From `IMaterialSystem`. |
| 112 | 112 | `ImageFormat GetDefShadow_DepthTextureFormat_Low()` | **Added for Black Mesa.** From `IMaterialSystem`. |
| 113 | 113 | `ImageFormat GetDefShadow_DepthTextureFormat_High()` | **Added for Black Mesa.** From `IMaterialSystem`. |
| 114 | 114 | `ImageFormat GetGbuffer_DepthRT_32()` | **Added for Black Mesa.** From `IMaterialSystem`. |
| 115 | 115 | `ImageFormat GetGbuffer_DepthRT_16()` | **Added for Black Mesa.** From `IMaterialSystem`. |
| 116 | 116 | `ImageFormat GetGbuffer_Normal_32()` | **Added for Black Mesa.** From `IMaterialSystem`. |
| 117 | 117 | `ImageFormat GetGbuffer_Normal_64()` | **Added for Black Mesa.** From `IMaterialSystem`. |
| 118 | 118 | `ImageFormat GetGbuffer_Warp_RGB()` | **Added for Black Mesa.** From `IMaterialSystem`. |
| 119 | 119 | `ImageFormat GetGbuffer_Warp_ARGB()` | **Added for Black Mesa.** From `IMaterialSystem`. |
| 120 | 120 | `ImageFormat GetGbuffer_Diff_RGB8()` | **Added for Black Mesa.** From `IMaterialSystem`. |
| 121 | 121 | `ImageFormat GetGbuffer_Diff_RGB10()` | **Added for Black Mesa.** From `IMaterialSystem`. |
| 122 | 122 | `ImageFormat GetGbuffer_Diff_RGB16()` | **Added for Black Mesa.** From `IMaterialSystem`. |
| 123 | 123 | `bool SupportsFetch4( void )` | From `IMaterialSystem`. |
| 124 | 124 | `IMatRenderContext *CreateRenderContext( MaterialContextType_t type )` | From `IMaterialSystem`. Create a custom render context. Cannot be used to create MATERIAL_HARDWARE_CONTEXT |
| 125 | 125 | `IMatRenderContext *SetRenderContext( IMatRenderContext * )` | From `IMaterialSystem`. Set a specified render context to be the global context for the thread. Returns the prior context. |
| 126 | 126 | `bool SupportsCSAAMode( int nNumSamples, int nQualityLevel )` | From `IMaterialSystem`. |
| 127 | 127 | `void RemoveModeChangeCallBack( ModeChangeCallbackFunc_t func )` | From `IMaterialSystem`. |
| 128 | 128 | `IMaterial * FindProceduralMaterial( const char *pMaterialName, const char *pTextureGroupName, KeyValues *pVMTKeyValues )` | From `IMaterialSystem`. Finds or create a procedural material. |
| 129 | 129 | `ImageFormat GetNullTextureFormat()` | From `IMaterialSystem`. |
| 130 | 130 | `void AddTextureAlias( const char *pAlias, const char *pRealName )` | From `IMaterialSystem`. |
| 131 | 131 | `void RemoveTextureAlias( const char *pAlias )` | From `IMaterialSystem`. |
| 132 | 132 | `int AllocateDynamicLightmap( int lightmapSize[2], int *pOutOffsetIntoPage, int frameID )` | From `IMaterialSystem`. returns a lightmap page ID for this allocation, -1 if none available frameID is a number that should be changed every frame to prevent locking any textures that are being used to draw in the previous frame |
| 133 | 133 | `void SetExcludedTextures( const char *pScriptName )` | From `IMaterialSystem`. |
| 134 | 134 | `void UpdateExcludedTextures( void )` | From `IMaterialSystem`. |
| 135 | 135 | `bool IsInFrame( ) const` | From `IMaterialSystem`. |
| 136 | 136 | `void CompactMemory()` | From `IMaterialSystem`. |
| 137 | 137 | `void ReloadFilesInList( IFileList *pFilesToReload )` | From `IMaterialSystem`. For sv_pure mode. The filesystem figures out which files the client needs to reload to be "pure" ala the server's preferences. |
| 138 | 138 | `void FinishRenderTargetAllocation( void )` | **Added for Black Mesa.** From `IMaterialSystem`. Called by the shader API when it's just about to finish allocating render targets |
| 139 | 139 | `void ReEnableRenderTargetAllocation_IRealizeIfICallThisAllTexturesWillBeUnloadedAndLoadTimeWillSufferHorribly( void )` | **Added for Black Mesa.** From `IMaterialSystem`. This will release all textures and render targets, then reallocate them |
| 140 | 140 | `bool AllowThreading( bool bAllow, int nServiceThread )` | From `IMaterialSystem`. |
| 141 | 141 | `IMaterial * FindMaterialEx( char const* pMaterialName, const char *pTextureGroupName, int nContext, bool complain = true, const char *pComplainPrefix = NULL )` | From `IMaterialSystem`. Extended version of FindMaterial(). Contains context in so it can make decisions (i.e. if it's a model, ignore certain cheat parameters) |
| 142 | – | `void DoStartupShaderPreloading( void )` | From `IMaterialSystem`. |
| 143 | 142 | `void SetRenderTargetFrameBufferSizeOverrides( int nWidth, int nHeight )` | From `IMaterialSystem`. Sets the override sizes for all render target size tests. These replace the frame buffer size. Set them when you are rendering primarily to something larger than the frame buffer (as in VR mode). |
| 144 | 143 | `void GetRenderTargetFrameBufferDimensions( int & nWidth, int & nHeight )` | From `IMaterialSystem`. Returns the (possibly overridden) framebuffer size for render target sizing. |
| 145 | 144 | `char *GetDisplayDeviceName() const` | From `IMaterialSystem`. returns the display device name that matches the adapter index we were started with |
| 146 | 145 | `ITexture* CreateTextureFromBits(int w, int h, int mips, ImageFormat fmt, int srcBufferSize, byte* srcBits)` | **Not in the SP SDK.** From `IMaterialSystem`. creates a texture suitable for use with materials from a raw stream of bits. The bits will be retained by the material system and can be freed upon return. |
| 147 | 146 | `ITextureCompositor* NewTextureCompositor( int w, int h, const char* pCompositeName, int nTeamNum, uint64 randomSeed, KeyValues* stageDesc, uint32 texCompositeCreateFlags = 0 )` | **Not in the SP SDK.** From `IMaterialSystem`. creates a texture compositor that will attempt to composite a new textuer from the steps of the specified KeyValues. |
| 148 | 147 | `void AsyncFindTexture( const char* pFilename, const char *pTextureGroupName, IAsyncTextureOperationReceiver* pRecipient, void* pExtraArgs, bool bComplain = true, int nAdditionalCreationFlags = 0 )` | **Not in the SP SDK.** From `IMaterialSystem`. Loads the texture with the specified name, calls pRecipient->OnAsyncFindComplete with the result from the main thread. once the texture load is complete. If the texture cannot be found, the returned texture will return true for IsError(). |
| 149 | 148 | `ITexture* CreateNamedTextureFromBitsEx( const char* pName, const char *pTextureGroupName, int w, int h, int mips, ImageFormat fmt, int srcBufferSize, byte* srcBits, int nFlags )` | **Not in the SP SDK.** From `IMaterialSystem`. creates a texture suitable for use with materials from a raw stream of bits. The bits will be retained by the material system and can be freed upon return. |
| 150 | 149 | `bool AddTextureCompositorTemplate( const char* pName, KeyValues* pTmplDesc, int nTexCompositeTemplateFlags = 0 )` | **Not in the SP SDK.** From `IMaterialSystem`. Creates a texture compositor template for use in later code. |
| 151 | 150 | `bool VerifyTextureCompositorTemplates( )` | **Not in the SP SDK.** From `IMaterialSystem`. Performs final verification of all compositor templates (after they've all been initially loaded). |
| 152 | 151 | `void LoadParallaxCubemapVolumes( const char *pMapName )` | **Added for Black Mesa.** From `IMaterialSystem`. Parallax-corrected cubemap volumes, keyed by cubemap origin |
| 153 | 152 | `void SaveParallaxCubemapVolumes( const char *pMapName )` | **Added for Black Mesa.** From `IMaterialSystem`. |
| 154 | 153 | `void UpdateParallaxCubemapVolume( const Vector &vecOrigin, const Vector &vecMins, const Vector &vecMaxs )` | **Added for Black Mesa.** From `IMaterialSystem`. |
| 155 | 154 | `void LookupParallaxCubemapVolume( const Vector &vecOrigin, Vector &vecMins, Vector &vecMaxs )` | **Added for Black Mesa.** From `IMaterialSystem`. |
| 156 | 155 | `void SetRealMaterialSystem( IMaterialSystem *pSys )` |  |

## IShaderDLLInternal

The Shader interface versions

- **Version name:** `ShaderDLL004`
- **Declared in:** [materialsystem/IShaderSystem.h](../../materialsystem/IShaderSystem.h#L87)
- **Provided by:** `GetShaderDLLInternal()` in [materialsystem/shaderlib/ShaderDLL.cpp](../../materialsystem/shaderlib/ShaderDLL.cpp#L96)
- **Not in the SP SDK**; compared with Valve's 2018 engine instead

| # | Function | Notes |
|--:|---|---|
| 0 | `bool Connect( CreateInterfaceFn factory, bool bIsMaterialSystem )` |  |
| 1 | `void Disconnect( bool bIsMaterialSystem )` |  |
| 2 | `int ShaderCount() const` | Returns the number of shaders defined in this DLL |
| 3 | `IShader *GetShader( int nShader )` | Returns information about each shader defined in this DLL |
| 4 | `int ShaderComboSemanticsCount() const` | **Added for Black Mesa.** Combo layouts registered by the shaders of this DLL |
| 5 | `const ShaderComboSemantics_t *GetComboSemantics( int n )` | **Added for Black Mesa.** |

## IShaderSystem

The shader system (a singleton)

- **Version name:** `ShaderSystem002`
- **Declared in:** [materialsystem/IShaderSystem.h](../../materialsystem/IShaderSystem.h#L53)
- **Provided by:** `CShaderSystem` in [materialsystem/shadersystem.cpp](../../materialsystem/shadersystem.cpp#L212)
- **Not in the SP SDK**; compared with Valve's 2018 engine instead

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `ShaderAPITextureHandle_t GetShaderAPITextureBindHandle( ITexture *pTexture, int nFrameVar, int nTextureChannel = 0 )` |  |
| 1 | 2 | `void BindTexture( Sampler_t sampler1, ITexture *pTexture, int nFrameVar = 0 )` | Binds a texture |
| 2 | 1 | `void BindTexture( Sampler_t sampler1, Sampler_t sampler2, ITexture *pTexture, int nFrameVar = 0 )` |  |
| 3 | 3 | `void TakeSnapshot( )` | Takes a snapshot |
| 4 | 4 | `void DrawSnapshot( bool bMakeActualDrawCall = true )` | Draws a snapshot |
| 5 | 5 | `bool IsUsingGraphics() const` | Are we using graphics? |
| 6 | 6 | `bool CanUseEditorMaterials() const` | Are we using graphics? |
| 7 | 7 | `void AddShaderComboInformation( const ShaderComboSemantics_t *pSemantics )` | **Added for Black Mesa.** |

## MaterialSystem_Config_t

- **Version name:** `VMaterialSystemConfig002`
- **Declared in:** [public/materialsystem/materialsystem_config.h](../../public/materialsystem/materialsystem_config.h#L47)
- **Provided by:** `MaterialSystem_Config_t` in [materialsystem/cmaterialsystem.cpp](../../materialsystem/cmaterialsystem.cpp#L113)
- Not a list of functions; the name returns the object itself.
