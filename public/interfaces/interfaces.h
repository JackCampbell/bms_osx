//===== Copyright (c) 2005-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: A higher level link library for general use in the game and tools.
//
//===========================================================================//


#ifndef INTERFACES_H
#define INTERFACES_H

#if defined( COMPILER_MSVC )
#pragma once
#endif

//-----------------------------------------------------------------------------
// Interface creation function
//-----------------------------------------------------------------------------
typedef void* (*CreateInterfaceFn)(const char *pName, int *pReturnCode);


//-----------------------------------------------------------------------------
// Macros to declare interfaces appropriate for various tiers
//-----------------------------------------------------------------------------
#define DECLARE_TIER1_INTERFACE( _Interface, _Global )	extern _Interface * _Global;
#define DECLARE_TIER2_INTERFACE( _Interface, _Global )	extern _Interface * _Global;
#define DECLARE_TIER3_INTERFACE( _Interface, _Global )	extern _Interface * _Global;


//-----------------------------------------------------------------------------
// Forward declarations
//-----------------------------------------------------------------------------
class ICvar;
class IProcessUtils;
class ILocalize;
class IColorCorrectionSystem;
class IDebugTextureInfo;
class IFileSystem;
class IRenderHardwareConfig;
class IInputSystem;
class IMaterialSystem;
class IMaterialSystemHardwareConfig;
class IMdlLib;
class INetworkSystem;
class IP4;
class IQueuedLoader;
class IResourceAccessControl;
class IPrecacheSystem;
class IRenderDevice;
class IVBAllocTracker;
class ISoundSystem;
class IStudioRender;
class IMatSystemSurface;
class IDataCache;
class IMDLCache;
class IVideoServices;
class IDmeMakefileUtils;
class IPhysicsCollision;
class ISoundEmitterSystemBase;
class IVTex;

namespace vgui
{
	class ISurface;
	class IVGui;
	class IInput;
	class IPanel;
	class ILocalize;
	class ISchemeManager;
	class ISystem;
}


//-----------------------------------------------------------------------------
// Interface versions not declared by the systems' own headers
//-----------------------------------------------------------------------------
#ifndef LOCALIZE_INTERFACE_VERSION
#define LOCALIZE_INTERFACE_VERSION 			"Localize_001"
#endif
#ifndef RESOURCE_ACCESS_CONTROL_INTERFACE_VERSION
#define RESOURCE_ACCESS_CONTROL_INTERFACE_VERSION	"VResourceAccessControl001"
#endif
#ifndef PRECACHE_SYSTEM_INTERFACE_VERSION
#define PRECACHE_SYSTEM_INTERFACE_VERSION		"VPrecacheSystem001"
#endif
#ifndef RENDER_DEVICE_INTERFACE_VERSION
#define RENDER_DEVICE_INTERFACE_VERSION			"RenderDevice001"
#endif
#ifndef RENDER_HARDWARECONFIG_INTERFACE_VERSION
#define RENDER_HARDWARECONFIG_INTERFACE_VERSION		"RenderHardwareConfig001"
#endif


//-----------------------------------------------------------------------------
// Fills out global DLL exported interface pointers
//-----------------------------------------------------------------------------
DECLARE_TIER1_INTERFACE( ICvar, cvar );
DECLARE_TIER1_INTERFACE( ICvar, g_pCVar )
DECLARE_TIER1_INTERFACE( IProcessUtils, g_pProcessUtils );

DECLARE_TIER2_INTERFACE( ILocalize, g_pLocalize );
DECLARE_TIER3_INTERFACE( vgui::ILocalize, g_pVGuiLocalize );
DECLARE_TIER2_INTERFACE( IFileSystem, g_pFullFileSystem );
DECLARE_TIER2_INTERFACE( IMaterialSystem, materials );
DECLARE_TIER2_INTERFACE( IMaterialSystem, g_pMaterialSystem );
DECLARE_TIER2_INTERFACE( IInputSystem, g_pInputSystem );
DECLARE_TIER2_INTERFACE( INetworkSystem, g_pNetworkSystem );
DECLARE_TIER2_INTERFACE( IMaterialSystemHardwareConfig, g_pMaterialSystemHardwareConfig );
DECLARE_TIER2_INTERFACE( IDebugTextureInfo, g_pMaterialSystemDebugTextureInfo );
DECLARE_TIER2_INTERFACE( IVBAllocTracker, g_VBAllocTracker );
DECLARE_TIER2_INTERFACE( IColorCorrectionSystem, colorcorrection );
DECLARE_TIER2_INTERFACE( IP4, p4 );
DECLARE_TIER2_INTERFACE( IMdlLib, mdllib );
DECLARE_TIER2_INTERFACE( IQueuedLoader, g_pQueuedLoader );
DECLARE_TIER2_INTERFACE( IResourceAccessControl, g_pResourceAccessControl );
DECLARE_TIER2_INTERFACE( IPrecacheSystem, g_pPrecacheSystem );

//-----------------------------------------------------------------------------
// Not exactly a global, but we're going to keep track of these here anyways
//-----------------------------------------------------------------------------
DECLARE_TIER2_INTERFACE( IRenderDevice, g_pRenderDevice );
DECLARE_TIER2_INTERFACE( IRenderHardwareConfig, g_pRenderHardwareConfig );
DECLARE_TIER2_INTERFACE( ISoundSystem, g_pSoundSystem );

DECLARE_TIER3_INTERFACE( IStudioRender, g_pStudioRender );
DECLARE_TIER3_INTERFACE( IStudioRender, studiorender );
DECLARE_TIER3_INTERFACE( IMatSystemSurface, g_pMatSystemSurface );
DECLARE_TIER3_INTERFACE( vgui::ISurface, g_pVGuiSurface );
DECLARE_TIER3_INTERFACE( vgui::IInput, g_pVGuiInput );
DECLARE_TIER3_INTERFACE( vgui::IVGui, g_pVGui );
DECLARE_TIER3_INTERFACE( vgui::IPanel, g_pVGuiPanel );
DECLARE_TIER3_INTERFACE( vgui::ISchemeManager, g_pVGuiSchemeManager );
DECLARE_TIER3_INTERFACE( vgui::ISystem, g_pVGuiSystem );
DECLARE_TIER3_INTERFACE( IDataCache, g_pDataCache );	// FIXME: Should IDataCache be in tier2?
DECLARE_TIER3_INTERFACE( IMDLCache, g_pMDLCache );
DECLARE_TIER3_INTERFACE( IMDLCache, mdlcache );
DECLARE_TIER3_INTERFACE( IVideoServices, g_pVideo );
DECLARE_TIER3_INTERFACE( IDmeMakefileUtils, g_pDmeMakefileUtils );
DECLARE_TIER3_INTERFACE( IPhysicsCollision, g_pPhysicsCollision );
DECLARE_TIER3_INTERFACE( ISoundEmitterSystemBase, g_pSoundEmitterSystem );
DECLARE_TIER3_INTERFACE( IVTex, g_pVTex );


//-----------------------------------------------------------------------------
// Fills out global DLL exported interface pointers
//-----------------------------------------------------------------------------
void ConnectInterfaces( CreateInterfaceFn *pFactoryList, int nFactoryCount );
void DisconnectInterfaces();


//-----------------------------------------------------------------------------
// Reconnects an interface
//-----------------------------------------------------------------------------
void ReconnectInterface( CreateInterfaceFn factory, const char *pInterfaceName );


#endif // INTERFACES_H
