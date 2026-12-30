# Interfaces

Black Mesa is split into DLLs (engine, client, server, materialsystem and so on). They call each other through
interfaces: lists of functions that one DLL offers the others under a version name. A mod or server plugin uses the
same interfaces to call the game.

```cpp
IVEngineClient *engine = (IVEngineClient *)engineFactory( "VEngineClient015", NULL );
if ( engine && engine->IsInGame() )
	...
```

A call goes by the function's position in the list, not its name. If a header is missing a function, or has two in the
wrong order, every call after that point runs the wrong one.

These pages list each interface, who provides it, and its functions in order.

- **Positions** are for the original 32-bit Linux and Windows games, counted from 0. When the two platforms differ,
  the table has a column for each. GCC gives a virtual destructor two positions and MSVC gives it one, and MSVC groups
  overloads together in reverse.
- **The last column below** compares each interface with Source SDK 2013 Singleplayer. Blank means it is the same.
  "6 added or changed" means 6 functions are missing from the SDK or declared differently there. "Removed" counts
  functions only the SDK has. "Reordered" means functions in both are in another order. "New" means only Black Mesa has
  the interface. "Not in the SDK" is an engine interface that Valve left out of the SDK, compared with Valve's 2018
  engine instead.
- **Not in the SP SDK** and **different in the SP SDK** mark what Valve itself changed after that SDK. The multiplayer SDK
  has some of it.
- **Notes** are the comments in the header. To improve one, edit the header.

The pages are generated. After changing an interface, run `python3 devtools/interface_docs/generate.py`.

Two pages cover the rest: [objects](objects.md) that you get by calling an interface, such as `IMatRenderContext` and
`IWorkshop`, and the [material proxies](material-proxies.md) that materials can use.

## By DLL

### [BlackMesaUI](BlackMesaUI.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IProxyExternalUI](BlackMesaUI.md#iproxyexternalui) | any | 33 | New |

### [bsppack](bsppack.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IBSPPack](bsppack.md#ibsppack) | `IBSPPACK004` | 11 | 1 added or changed |

### [bugreporter_filequeue](bugreporter_filequeue.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IBugReporter](bugreporter_filequeue.md#ibugreporter) | `BugReporter004` | 62 | Not in the SDK |

### [bugreporter_public](bugreporter_public.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IBugReporter](bugreporter_public.md#ibugreporter) | `BugReporter004` | 62 | Not in the SDK |

### [client](client.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IBaseClientDLL](client.md#ibaseclientdll) | `VClient018` | 82 | 6 added or changed |
| [ICenterPrint](client.md#icenterprint) | `VCENTERPRINT002` | 6 |  |
| [IClientDLLSharedAppSystems](client.md#iclientdllsharedappsystems) | `VClientDllSharedAppSystems001` | 3 |  |
| [IClientEntityList](client.md#icliententitylist) | `VClientEntityList003` | 10 | 1 added or changed |
| [IClientLeafSystem](client.md#iclientleafsystem) | `ClientLeafSystem002` | 28 | 1 added or changed |
| [IClientRenderTargets](client.md#iclientrendertargets) | `ClientRenderTargets001` | 2 |  |
| [IClientTools](client.md#iclienttools) | `VCLIENTTOOLS001` | 46 |  |
| [IClientVirtualReality](client.md#iclientvirtualreality) | `ClientVirtualReality001` | 10 |  |
| [IEffects](client.md#ieffects) | `IEffects001` | 12 |  |
| [IGameClientExports](client.md#igameclientexports) | `GameClientExports001` | 11 |  |
| [IGameConsole](client.md#igameconsole) | `GameConsole004` | 7 | Not in the SDK |
| [IGameMovement](client.md#igamemovement) | `GameMovement001` | 13 | 5 added or changed |
| [IGameUI](client.md#igameui) | `GameUI011` | 39 | 1 added or changed |
| [IOcclusionTracker](client.md#iocclusiontracker) | `OcclusionTracker001` | 14 | New |
| [IParticleSystemQuery](client.md#iparticlesystemquery) | `VParticleSystemQuery001` | 19 |  |
| [IPrediction](client.md#iprediction) | `VClientPrediction002` | 14 | 1 added or changed |
| [IWorkshopImporter](client.md#iworkshopimporter) | `WorkshopImporter001` | 1 | New |

### [datacache](datacache.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IDataCache](datacache.md#idatacache) | `VDataCache003` | 18 |  |
| [IMDLCache](datacache.md#imdlcache) | `MDLCache004` | 48 |  |
| [IPrecacheSystem](datacache.md#iprecachesystem) | `VPrecacheSystem001` | 13 | New |
| [IResourceAccessControl](datacache.md#iresourceaccesscontrol) | `VResourceAccessControl001` | 13 | New |
| [IStudioDataCache](datacache.md#istudiodatacache) | `VStudioDataCache005` | 10 |  |

### [dedicated](dedicated.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IDedicatedExports](dedicated.md#idedicatedexports) | `VENGINE_DEDICATEDEXPORTS_API_VERSION003` | 10 |  |
| [IQueuedLoader](dedicated.md#iqueuedloader) | `QueuedLoaderVersion004` | 28 | 2 added or changed |

### [engine](engine.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IClientEngineTools](engine.md#iclientenginetools) | `VCLIENTENGINETOOLS001` | 15 |  |
| [IClientSessionManager](engine.md#iclientsessionmanager) | `ClientSessionManager001` | 3 | New |
| [ICvarQuery](engine.md#icvarquery) | `VCvarQuery001` | 9 |  |
| [IDedicatedServerAPI](engine.md#idedicatedserverapi) | `VENGINE_HLDS_API_VERSION002` | 14 |  |
| [IDownloadSystem](engine.md#idownloadsystem) | `DownloadSystem001` | 2 | Not in the SDK |
| [IEngineAPI](engine.md#iengineapi) | `VENGINE_LAUNCHER_API_VERSION004` | 15 | Not in the SDK |
| [IEngineClientReplay](engine.md#iengineclientreplay) | `EngineClientReplay001` | 25 |  |
| [IEngineMixerClient](engine.md#ienginemixerclient) | `IEngineMixerClient001` | 4 | New |
| [IEngineReplay](engine.md#ienginereplay) | `EngineReplay001` | 26 |  |
| [IEngineSound](engine.md#ienginesound) | `IEngineSoundClient003` | 21 |  |
| [IEngineSound](engine.md#ienginesound-1) | `IEngineSoundServer003` | 21 |  |
| [IEngineTool](engine.md#ienginetool) | `VENGINETOOL003` | 84 |  |
| [IEngineToolFramework](engine.md#ienginetoolframework) | `VENGINETOOLFRAMEWORK003` | 9 |  |
| [IEngineTrace](engine.md#ienginetrace) | `EngineTraceClient004` | 26 | 14 added or changed |
| [IEngineTrace](engine.md#ienginetrace-1) | `EngineTraceServer004` | 26 | 14 added or changed |
| [IEngineVGui](engine.md#ienginevgui) | `VEngineVGui001` | 3 |  |
| [IGameEventManager](engine.md#igameeventmanager) | `GAMEEVENTSMANAGER001` | 12 |  |
| [IGameEventManager2](engine.md#igameeventmanager2) | `GAMEEVENTSMANAGER002` | 13 |  |
| [IGameServerData](engine.md#igameserverdata) | `GameServerData001` | 5 | Not in the SDK |
| [IGameTypes](engine.md#igametypes) | `VENGINE_GAMETYPES_VERSION001` | 4 | New |
| [IGameUIFuncs](engine.md#igameuifuncs) | `VENGINE_GAMEUIFUNCS_VERSION005` | 7 |  |
| [IMatchmaking](engine.md#imatchmaking) | `VENGINE_MATCHMAKING_VERSION001` | 22 |  |
| [INetworkStringTableContainer](engine.md#inetworkstringtablecontainer) | `VEngineClientStringTable001` | 8 |  |
| [INetworkStringTableContainer](engine.md#inetworkstringtablecontainer-1) | `VEngineServerStringTable001` | 8 |  |
| [IReplayDemoPlayer](engine.md#ireplaydemoplayer) | `ReplayDemoPlayer001` | 11 |  |
| [IServerEngineTools](engine.md#iserverenginetools) | `VSERVERENGINETOOLS001` | 11 |  |
| [IServerPluginHelpers](engine.md#iserverpluginhelpers) | `ISERVERPLUGINHELPERS001` | 3 |  |
| [IShadowMgr](engine.md#ishadowmgr) | `VEngineShadowMgr002` | 23 |  |
| [ISpatialPartition](engine.md#ispatialpartition) | `SpatialPartition001` | 33 | 1 removed, reordered |
| [IStaticPropMgrClient](engine.md#istaticpropmgrclient) | `StaticPropMgrClient004` | 15 |  |
| [IStaticPropMgrServer](engine.md#istaticpropmgrserver) | `StaticPropMgrServer002` | 8 |  |
| [IToolFrameworkInternal](engine.md#itoolframeworkinternal) | `VTOOLFRAMEWORKVERSION002` | 51 |  |
| [IUniformRandomStream](engine.md#iuniformrandomstream) | `VEngineRandom001` | 4 |  |
| [IUploadGameStats](engine.md#iuploadgamestats) | `ServerUploadGameStats001` | 7 |  |
| [IVDebugOverlay](engine.md#ivdebugoverlay) | `VDebugOverlay003` | 20 | 1 added or changed |
| [IVEfx](engine.md#ivefx) | `VEngineEffects001` | 7 | 2 removed |
| [IVEngineClient](engine.md#ivengineclient) | `VEngineClient015` | 163 Linux, 162 Windows | 27 added or changed |
| [IVEngineServer](engine.md#ivengineserver) | `VEngineServer023` | 126 | 7 added or changed |
| [IVEngineServer021](engine.md#ivengineserver021) | `VEngineServer021` | 126 | 7 added or changed |
| [IVEngineServer022](engine.md#ivengineserver022) | `VEngineServer022` | 126 | 7 added or changed |
| [IVModelInfo](engine.md#ivmodelinfo) | `VModelInfoServer004` | 60 | 2 added or changed |
| [IVModelInfo003](engine.md#ivmodelinfo003) | `VModelInfoServer003` | 60 | 2 added or changed |
| [IVModelInfoClient](engine.md#ivmodelinfoclient) | `VModelInfoClient006` | 61 | 2 added or changed |
| [IVModelRender](engine.md#ivmodelrender) | `VEngineModel016` | 26 | 1 added or changed |
| [IVoiceServer](engine.md#ivoiceserver) | `VoiceServer002` | 4 |  |
| [IVPhysicsDebugOverlay](engine.md#ivphysicsdebugoverlay) | `VPhysicsDebugOverlay001` | 9 |  |
| [IVProfExport](engine.md#ivprofexport) | `VProfExport001` | 8 | Not in the SDK |
| [IVRenderView](engine.md#ivrenderview) | `VEngineRenderView014` | 55 | 10 added or changed |
| [IXboxSystem](engine.md#ixboxsystem) | `XboxSystemInterface001` | 30 |  |

### [filesystem_stdio](filesystem_stdio.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IBaseFileSystem](filesystem_stdio.md#ibasefilesystem) | `VBaseFileSystem011` | 17 |  |
| [IFileSystem](filesystem_stdio.md#ifilesystem) | `VFileSystem022` | 122 | 7 added or changed |
| [IQueuedLoader](filesystem_stdio.md#iqueuedloader) | `QueuedLoaderVersion004` | 28 | 2 added or changed |

### [GameUI](GameUI.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IGameConsole](GameUI.md#igameconsole) | `GameConsole004` | 7 | Not in the SDK |
| [IGameUI](GameUI.md#igameui) | `GameUI011` | 39 | 1 added or changed |
| [IRunGameEngine](GameUI.md#irungameengine) | `RunGameEngine005` | 15 | Not in the SDK |
| [IVGuiModuleLoader](GameUI.md#ivguimoduleloader) | `VGuiModuleLoader003` | 7 | Not in the SDK |

### [GameUI2](GameUI2.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IGameConsole](GameUI2.md#igameconsole) | `GameConsole004` | 7 | Not in the SDK |
| [IGameUI](GameUI2.md#igameui) | `GameUI011` | 39 | 1 added or changed |
| [IRunGameEngine](GameUI2.md#irungameengine) | `RunGameEngine005` | 15 | Not in the SDK |
| [IVGuiModuleLoader](GameUI2.md#ivguimoduleloader) | `VGuiModuleLoader003` | 7 | Not in the SDK |

### [inputsystem](inputsystem.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IInputSystem](inputsystem.md#iinputsystem) | `InputSystemVersion001` | 62 | 28 added or changed, 7 removed |

### [materialsystem](materialsystem.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IColorCorrectionSystem](materialsystem.md#icolorcorrectionsystem) | `COLORCORRECTION_VERSION_1` | 30 | 1 added or changed |
| [ICvar](materialsystem.md#icvar) | `VEngineCvar004` | 39 | 1 added or changed |
| [IMaterialSystem](materialsystem.md#imaterialsystem) | `VMaterialSystem081` | 156 Linux, 155 Windows | 27 added or changed |
| [IMaterialSystemHardwareConfig](materialsystem.md#imaterialsystemhardwareconfig) | `MaterialSystemHardwareConfig012` | 101 | 29 added or changed, 1 removed |
| [IMaterialSystemStub](materialsystem.md#imaterialsystemstub) | `VMaterialSystemStub001` | 157 Linux, 156 Windows | 27 added or changed |
| [IShaderDLLInternal](materialsystem.md#ishaderdllinternal) | `ShaderDLL004` | 6 | Not in the SDK: 2 added or changed |
| [IShaderSystem](materialsystem.md#ishadersystem) | `ShaderSystem002` | 8 | Not in the SDK: 1 added or changed |
| [MaterialSystem_Config_t](materialsystem.md#materialsystem_config_t) | `VMaterialSystemConfig002` | – |  |

### [replay](replay.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IReplaySystem](replay.md#ireplaysystem) | `ReplaySystem001` | 23 |  |

### [scenefilecache](scenefilecache.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [ISceneFileCache](scenefilecache.md#iscenefilecache) | `SceneFileCache002` | 15 | 1 added or changed |

### [server](server.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IBotManager](server.md#ibotmanager) | `BotManager001` | 2 |  |
| [IEffects](server.md#ieffects) | `IEffects001` | 12 |  |
| [IGameMovement](server.md#igamemovement) | `GameMovement001` | 13 | 5 added or changed |
| [IHLTVDirector](server.md#ihltvdirector) | `HLTVDirector001` | 9 |  |
| [IPlayerInfoManager](server.md#iplayerinfomanager) | `PlayerInfoManager002` | 2 |  |
| [IPlayerInfoManager_V1](server.md#iplayerinfomanager_v1) | `PlayerInfoManager001` | 1 |  |
| [IPluginHelpersCheck](server.md#ipluginhelperscheck) | `PluginHelpersCheck001` | 1 |  |
| [IServerChoreoTools](server.md#iserverchoreotools) | `VSERVERCHOREOTOOLS001` | 5 |  |
| [IServerDLLSharedAppSystems](server.md#iserverdllsharedappsystems) | `VServerDllSharedAppSystems001` | 3 |  |
| [IServerGameClients](server.md#iservergameclients) | `ServerGameClients004` | 19 | 2 added or changed |
| [IServerGameClients003](server.md#iservergameclients003) | `ServerGameClients003` | 19 | 2 added or changed |
| [IServerGameDLL](server.md#iservergamedll) | `ServerGameDLL010` | 47 | 5 added or changed |
| [IServerGameEnts](server.md#iservergameents) | `ServerGameEnts001` | 7 |  |
| [IServerGameTags](server.md#iservergametags) | `ServerGameTags001` | 1 |  |
| [IServerTools](server.md#iservertools) | `VSERVERTOOLS003` | 52 | 19 added or changed |
| [IServerTools001](server.md#iservertools001) | `VSERVERTOOLS001` | 52 | 19 added or changed |
| [IServerTools002](server.md#iservertools002) | `VSERVERTOOLS002` | 52 | 19 added or changed |

### [ServerBrowser](ServerBrowser.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IServerBrowser](ServerBrowser.md#iserverbrowser) | `ServerBrowser005` | 10 | Not in the SDK |
| [IVGuiModule](ServerBrowser.md#ivguimodule) | `VGuiModuleServerBrowser001` | 10 | Not in the SDK |

### [serverplugin_empty](serverplugin_empty.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IServerPluginCallbacks](serverplugin_empty.md#iserverplugincallbacks) | `ISERVERPLUGINCALLBACKS003` | 20 |  |

### [shaderapidx9](shaderapidx9.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IDebugTextureInfo](shaderapidx9.md#idebugtextureinfo) | `DebugTextureInfo001` | 6 |  |
| [IMaterialSystemHardwareConfig](shaderapidx9.md#imaterialsystemhardwareconfig) | `MaterialSystemHardwareConfig012` | 101 | 29 added or changed, 1 removed |
| [IShaderAPI](shaderapidx9.md#ishaderapi) | `ShaderApi030` | 341 | 94 added or changed, 3 removed |
| [IShaderDevice](shaderapidx9.md#ishaderdevice) | `ShaderDevice001` | 35 Linux, 34 Windows |  |
| [IShaderDeviceMgr](shaderapidx9.md#ishaderdevicemgr) | `ShaderDeviceMgr001` | 18 |  |
| [IShaderShadow](shaderapidx9.md#ishadershadow) | `ShaderShadow010` | 29 | 1 added or changed, 24 removed, reordered |
| [IVBAllocTracker](shaderapidx9.md#ivballoctracker) | `VBAllocTracker001` | 3 |  |

### [shaderapiempty](shaderapiempty.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IDebugTextureInfo](shaderapiempty.md#idebugtextureinfo) | `DebugTextureInfo001` | 6 |  |
| [IMaterialSystemHardwareConfig](shaderapiempty.md#imaterialsystemhardwareconfig) | `MaterialSystemHardwareConfig012` | 101 | 29 added or changed, 1 removed |
| [IShaderAPI](shaderapiempty.md#ishaderapi) | `ShaderApi030` | 341 | 94 added or changed, 3 removed |
| [IShaderDevice](shaderapiempty.md#ishaderdevice) | `ShaderDevice001` | 35 Linux, 34 Windows |  |
| [IShaderDeviceMgr](shaderapiempty.md#ishaderdevicemgr) | `ShaderDeviceMgr001` | 18 |  |
| [IShaderShadow](shaderapiempty.md#ishadershadow) | `ShaderShadow010` | 29 | 1 added or changed, 24 removed, reordered |

### [soundemittersystem](soundemittersystem.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [ISoundEmitterSystemBase](soundemittersystem.md#isoundemittersystembase) | `VSoundEmitter002` | 48 | 1 added or changed |

### [sourcevr](sourcevr.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [ISourceVirtualReality](sourcevr.md#isourcevirtualreality) | `SourceVirtualReality001` | 29 |  |

### [stdshader_dbg](stdshader_dbg.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IShaderDLLInternal](stdshader_dbg.md#ishaderdllinternal) | `ShaderDLL004` | 6 | Not in the SDK: 2 added or changed |

### [stdshader_dx9](stdshader_dx9.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IShaderDLLInternal](stdshader_dx9.md#ishaderdllinternal) | `ShaderDLL004` | 6 | Not in the SDK: 2 added or changed |

### [studiorender](studiorender.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IStudioRender](studiorender.md#istudiorender) | `VStudioRender025` | 51 | 1 added or changed |

### [vaudio_vorbis](vaudio_vorbis.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IVAudio](vaudio_vorbis.md#ivaudio) | `VAudio002` | 3 |  |

### [vgui2](vgui2.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IInput](vgui2.md#iinput) | `VGUI_Input005` | 63 |  |
| [IInputInternal](vgui2.md#iinputinternal) | `VGUI_InputInternal001` | 85 |  |
| [ILocalize](vgui2.md#ilocalize) | `Localize_001` | 18 |  |
| [IPanel](vgui2.md#ipanel) | `VGUI_Panel009` | 62 | 1 added or changed |
| [ISchemeManager](vgui2.md#ischememanager) | `VGUI_Scheme010` | 16 | 4 added or changed |
| [ISystem](vgui2.md#isystem) | `VGUI_System010` | 35 |  |
| [IVGui](vgui2.md#ivgui) | `VGUI_ivgui008` | 33 |  |

### [vguimatsurface](vguimatsurface.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [ISurface](vguimatsurface.md#isurface) | `VGUI_Surface030` | 157 | 9 added or changed, 2 removed |

### [video_services](video_services.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IVideoServices](video_services.md#ivideoservices) | `IVideoServices002` | 30 |  |

### [vphysics](vphysics.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [IPhysics](vphysics.md#iphysics) | `VPhysics031` | 16 |  |
| [IPhysicsCollision](vphysics.md#iphysicscollision) | `VPhysicsCollision007` | 52 |  |
| [IPhysicsSurfaceProps](vphysics.md#iphysicssurfaceprops) | `VPhysicsSurfaceProps001` | 10 |  |

### [vstdlib](vstdlib.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [ICvar](vstdlib.md#icvar) | `VEngineCvar004` | 39 | 1 added or changed |

### [vtex_dll](vtex_dll.md)

| Interface | Version name | Functions | Compared with the SP SDK |
|---|---|--:|---|
| [ILaunchableDLL](vtex_dll.md#ilaunchabledll) | `launchable_dll_1` | 1 |  |
| [IVTex](vtex_dll.md#ivtex) | `VTEX_003` | 10 |  |
