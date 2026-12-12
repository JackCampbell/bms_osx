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
// Interface versions, so that interfaces.cpp needs none of the systems' headers
//-----------------------------------------------------------------------------
#ifndef CVAR_INTERFACE_VERSION
#define CVAR_INTERFACE_VERSION	"VEngineCvar004"
#endif
#ifndef PROCESS_UTILS_INTERFACE_VERSION
#define PROCESS_UTILS_INTERFACE_VERSION	"VProcessUtils001"
#endif
#ifndef FILESYSTEM_INTERFACE_VERSION
#define FILESYSTEM_INTERFACE_VERSION	"VFileSystem022"
#endif
#ifndef MATERIAL_SYSTEM_INTERFACE_VERSION
#define MATERIAL_SYSTEM_INTERFACE_VERSION	"VMaterialSystem081"
#endif
#ifndef INPUTSYSTEM_INTERFACE_VERSION
#define INPUTSYSTEM_INTERFACE_VERSION	"InputSystemVersion001"
#endif
#ifndef NETWORKSYSTEM_INTERFACE_VERSION
#define NETWORKSYSTEM_INTERFACE_VERSION	"NetworkSystemVersion001"
#endif
#ifndef MATERIALSYSTEM_HARDWARECONFIG_INTERFACE_VERSION
#define MATERIALSYSTEM_HARDWARECONFIG_INTERFACE_VERSION	"MaterialSystemHardwareConfig012"
#endif
#ifndef SOUNDSYSTEM_INTERFACE_VERSION
#define SOUNDSYSTEM_INTERFACE_VERSION	"SoundSystem001"
#endif
#ifndef DEBUG_TEXTURE_INFO_VERSION
#define DEBUG_TEXTURE_INFO_VERSION	"DebugTextureInfo001"
#endif
#ifndef VB_ALLOC_TRACKER_INTERFACE_VERSION
#define VB_ALLOC_TRACKER_INTERFACE_VERSION	"VBAllocTracker001"
#endif
#ifndef COLORCORRECTION_INTERFACE_VERSION
#define COLORCORRECTION_INTERFACE_VERSION	"COLORCORRECTION_VERSION_1"
#endif
#ifndef P4_INTERFACE_VERSION
#define P4_INTERFACE_VERSION	"VP4001"
#endif
#ifndef MDLLIB_INTERFACE_VERSION
#define MDLLIB_INTERFACE_VERSION	"VMDLLIB001"
#endif
#ifndef QUEUEDLOADER_INTERFACE_VERSION
#define QUEUEDLOADER_INTERFACE_VERSION	"QueuedLoaderVersion004"
#endif
#ifndef STUDIO_RENDER_INTERFACE_VERSION
#define STUDIO_RENDER_INTERFACE_VERSION	"VStudioRender025"
#endif
#ifndef VGUI_IVGUI_INTERFACE_VERSION
#define VGUI_IVGUI_INTERFACE_VERSION	"VGUI_ivgui008"
#endif
#ifndef VGUI_INPUT_INTERFACE_VERSION
#define VGUI_INPUT_INTERFACE_VERSION	"VGUI_Input005"
#endif
#ifndef VGUI_PANEL_INTERFACE_VERSION
#define VGUI_PANEL_INTERFACE_VERSION	"VGUI_Panel009"
#endif
#ifndef VGUI_SURFACE_INTERFACE_VERSION
#define VGUI_SURFACE_INTERFACE_VERSION	"VGUI_Surface030"
#endif
#ifndef VGUI_SCHEME_INTERFACE_VERSION
#define VGUI_SCHEME_INTERFACE_VERSION	"VGUI_Scheme010"
#endif
#ifndef VGUI_SYSTEM_INTERFACE_VERSION
#define VGUI_SYSTEM_INTERFACE_VERSION	"VGUI_System010"
#endif
#ifndef MAT_SYSTEM_SURFACE_INTERFACE_VERSION
#define MAT_SYSTEM_SURFACE_INTERFACE_VERSION	"MatSystemSurface008"
#endif
#ifndef DATACACHE_INTERFACE_VERSION
#define DATACACHE_INTERFACE_VERSION	"VDataCache003"
#endif
#ifndef MDLCACHE_INTERFACE_VERSION
#define MDLCACHE_INTERFACE_VERSION	"MDLCache004"
#endif
#ifndef DMEMAKEFILE_UTILS_INTERFACE_VERSION
#define DMEMAKEFILE_UTILS_INTERFACE_VERSION	"VDmeMakeFileUtils001"
#endif
#ifndef VPHYSICS_COLLISION_INTERFACE_VERSION
#define VPHYSICS_COLLISION_INTERFACE_VERSION	"VPhysicsCollision007"
#endif
#ifndef SOUNDEMITTERSYSTEM_INTERFACE_VERSION
#define SOUNDEMITTERSYSTEM_INTERFACE_VERSION	"VSoundEmitter002"
#endif
#ifndef IVTEX_VERSION_STRING
#define IVTEX_VERSION_STRING	"VTEX_003"
#endif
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
#ifndef _MSC_VER
DECLARE_TIER2_INTERFACE( INetworkSystem, g_pNetworkSystem );
#endif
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
#ifdef _MSC_VER
DECLARE_TIER3_INTERFACE( IVTex, g_pVTex );
#endif
DECLARE_TIER3_INTERFACE( vgui::ISurface, g_pVGuiSurface );
DECLARE_TIER3_INTERFACE( vgui::IInput, g_pVGuiInput );
DECLARE_TIER3_INTERFACE( vgui::IVGui, g_pVGui );
DECLARE_TIER3_INTERFACE( vgui::IPanel, g_pVGuiPanel );
DECLARE_TIER3_INTERFACE( vgui::ISchemeManager, g_pVGuiSchemeManager );
DECLARE_TIER3_INTERFACE( vgui::ISystem, g_pVGuiSystem );
DECLARE_TIER3_INTERFACE( IDataCache, g_pDataCache );	// FIXME: Should IDataCache be in tier2?
DECLARE_TIER3_INTERFACE( IMDLCache, g_pMDLCache );
DECLARE_TIER3_INTERFACE( IMDLCache, mdlcache );
#ifndef BMS_WIN32
DECLARE_TIER3_INTERFACE( IVideoServices, g_pVideo );
#endif
DECLARE_TIER3_INTERFACE( IDmeMakefileUtils, g_pDmeMakefileUtils );
DECLARE_TIER3_INTERFACE( IPhysicsCollision, g_pPhysicsCollision );
DECLARE_TIER3_INTERFACE( ISoundEmitterSystemBase, g_pSoundEmitterSystem );
#ifdef _MSC_VER
DECLARE_TIER2_INTERFACE( INetworkSystem, g_pNetworkSystem );
#else
DECLARE_TIER3_INTERFACE( IVTex, g_pVTex );
#endif
#ifdef BMS_WIN32
DECLARE_TIER3_INTERFACE( IVideoServices, g_pVideo );
#endif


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
