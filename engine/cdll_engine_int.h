//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef CDLL_ENGINE_INT_H
#define CDLL_ENGINE_INT_H
#ifdef _WIN32
#pragma once
#endif


#include "cdll_int.h"

class IVModelRender;
class IClientLeafSystemEngine;
class ClientClass;
class IClientReplay;

bool ClientDLL_Load( void );
void ClientDLL_Unload ( void );
void ClientDLL_Init( void );
void ClientDLL_Shutdown( void );
void ClientDLL_HudVidInit( void );
void ClientDLL_ProcessInput( void );
void ClientDLL_Update( void );
void ClientDLL_VoiceStatus( int entindex, bool bTalking );
void ClientDLL_FrameStageNotify( ClientFrameStage_t frameStage );
ClientClass *ClientDLL_GetAllClasses( void );
CreateInterfaceFn ClientDLL_GetFactory( void );

//-----------------------------------------------------------------------------
// slow routine to draw a physics model
//-----------------------------------------------------------------------------
void DebugDrawPhysCollide( const CPhysCollide *pCollide, IMaterial *pMaterial, matrix3x4_t& transform, const color32 &color, bool drawAxes );

#ifndef SWDS
extern IBaseClientDLL *g_ClientDLL;
#endif

extern IVModelRender* modelrender;
extern IClientLeafSystemEngine* clientleafsystem;
extern bool g_bClientLeafSystemV1;
extern ClientClass *g_pClientClasses;
extern bool scr_drawloading;
extern IClientReplay *g_pClientReplay;

//-----------------------------------------------------------------------------
// Black Mesa client.dll interfaces. Only the slots the engine calls are known;
// the method names are ours.
//-----------------------------------------------------------------------------
#define OCCLUSIONTRACKER_INTERFACE_VERSION	"OcclusionTracker001"

class IOcclusionTracker
{
public:
	virtual void Unknown0() = 0;
	virtual void Unknown1() = 0;
	virtual void Unknown2() = 0;
	virtual void Unknown3() = 0;
	virtual void Unknown4() = 0;
	virtual void Unknown5() = 0;
	virtual void Unknown6() = 0;
	virtual void Unknown7() = 0;
	virtual void Unknown8() = 0;
	virtual void Unknown9() = 0;
	virtual void OnSignonSpawn() = 0;
	virtual void OnLevelShutdown() = 0;
};

#define WORKSHOPIMPORTER_INTERFACE_VERSION	"WorkshopImporter001"

class IWorkshopImporter
{
public:
	virtual void OnAddonsMounted() = 0;
};

extern IOcclusionTracker *g_pOcclusionTracker;
extern IWorkshopImporter *g_pWorkshopImporter;

#endif // CDLL_ENGINE_INT_H
