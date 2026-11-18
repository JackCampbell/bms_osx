# Request (bms-headers -> bms-build / bms-tier): the `interfaces` static library

`public/appframework/IAppSystem.h` (bms-headers) now has the CS:GO-era
`IAppSystem` (`GetDependencies`, `GetTier`, `Reconnect`), and
`CBaseAppSystem::Reconnect` calls `ReconnectInterface()`, declared in the new
`public/interfaces/interfaces.h`. Retail links Valve's `interfaces` library
into every module that uses the app-system templates. Objects compile without
it, but links need it.

Retail evidence (datacache_srv.so, local symbols, in `.text` right after
tier1's `qsort_s` and before tier2's `GetModSubdirectory`):

    0005dec0 RegisterInterface(CreateInterfaceFn, char const*, void**)    (static)
    0005df30 ReconnectInterface(CreateInterfaceFn, char const*, void**)   (static)
    0005dfb0 ConnectInterfaces(CreateInterfaceFn*, int)
    0005e170 DisconnectInterfaces()
    0005e1d0 ReconnectInterface(CreateInterfaceFn, char const*)

The code is the CS:GO-era `interfaces/interfaces.cpp`
(`external/vpc/interfaces/interfaces.cpp` in the HL2 project's worktrees is the
same generation): `s_pConnectedInterfaces[]` of `{ void **ppInterface; int
nConnectionCount }`, `s_nRegistrationCount`, `s_nConnectionCount`, and an
`InterfaceGlobals_t` table walked by `ConnectInterfaces`. `ConnectInterfaces`
calls `Error()` when the registration count is negative.

Black Mesa's table has 38 entries (0x130 bytes). Read from datacache_srv.so,
in order:

| interface string | global |
|---|---|
| VEngineCvar004 | cvar |
| VEngineCvar004 | g_pCVar |
| VProcessUtils001 | g_pProcessUtils |
| VFileSystem022 | g_pFullFileSystem |
| VMaterialSystem081 | g_pMaterialSystem |
| VMaterialSystem081 | materials |
| InputSystemVersion001 | g_pInputSystem |
| NetworkSystemVersion001 | g_pNetworkSystem |
| MaterialSystemHardwareConfig012 | g_pMaterialSystemHardwareConfig |
| SoundSystem001 | g_pSoundSystem |
| DebugTextureInfo001 | g_pMaterialSystemDebugTextureInfo |
| VBAllocTracker001 | g_VBAllocTracker |
| COLORCORRECTION_VERSION_1 | colorcorrection |
| VP4001 | p4 |
| VMDLLIB001 | mdllib |
| QueuedLoaderVersion004 | g_pQueuedLoader |
| VResourceAccessControl001 | g_pResourceAccessControl |
| VPrecacheSystem001 | g_pPrecacheSystem |
| VStudioRender025 | g_pStudioRender |
| VStudioRender025 | studiorender |
| VGUI_ivgui008 | g_pVGui |
| VGUI_Input005 | g_pVGuiInput |
| VGUI_Panel009 | g_pVGuiPanel |
| VGUI_Surface030 | g_pVGuiSurface |
| VGUI_Scheme010 | g_pVGuiSchemeManager |
| VGUI_System010 | g_pVGuiSystem |
| Localize_001 | g_pLocalize |
| Localize_001 | g_pVGuiLocalize |
| MatSystemSurface008 | g_pMatSystemSurface |
| VDataCache003 | g_pDataCache |
| MDLCache004 | g_pMDLCache |
| MDLCache004 | mdlcache |
| VDmeMakeFileUtils001 | g_pDmeMakefileUtils |
| VPhysicsCollision007 | g_pPhysicsCollision |
| VSoundEmitter002 | g_pSoundEmitterSystem |
| RenderDevice001 | g_pRenderDevice |
| RenderHardwareConfig001 | g_pRenderHardwareConfig |
| VTEX_003 | g_pVTex |

Script: `/Volumes/Storage/sco/bms-survey/headers-scratch/iftable.py`
(`iftable.py <module.so> -0x2b4 38`; the offset is GOT-relative, from
`ReconnectInterface(CreateInterfaceFn, char const*)`).

Which globals tier1/tier2/tier3 still define themselves, and whether
`ConnectTier1Libraries` now calls `ConnectInterfaces`, is for the tier lane to
read off retail `tier1.cpp`/`tier2.cpp`/`tier3.cpp`.
