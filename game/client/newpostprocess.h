//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa's screen-space post processing (god rays, xog fog).
//
//=============================================================================//

#ifndef NEWPOSTPROCESS_H
#define NEWPOSTPROCESS_H
#ifdef _WIN32
#pragma once
#endif

#include "igamesystem.h"
#include "tier1/utlvector.h"

class C_Lensflare;
class C_NewXogGlobal;
class C_NewXogVolume;
struct newGodRaysDir_t;
struct newGodRaysPoint_t;
struct newGodRaysSpot_t;

class CNewPostProcess : CAutoGameSystem
{
public:
	CNewPostProcess();
	virtual ~CNewPostProcess();

	virtual bool Init();
	virtual void PostInit();
	virtual void Shutdown();
	virtual void LevelInitPreEntity();
	virtual void LevelInitPostEntity();
	virtual void LevelShutdownPreEntity();
	virtual void LevelShutdownPostEntity();

	void AddGodRaysDir( newGodRaysDir_t *pRays );
	void RemoveGodRaysDir( newGodRaysDir_t *pRays );
	void AddGodRaysPoint( newGodRaysPoint_t *pRays );
	void RemoveGodRaysPoint( newGodRaysPoint_t *pRays );
	void AddGodRaysSpot( newGodRaysSpot_t *pRays );
	void RemoveGodRaysSpot( newGodRaysSpot_t *pRays );
	void AddLensflare( C_Lensflare *pFlare );
	void RemoveLensflare( C_Lensflare *pFlare );

	void SetXogGlobal( C_NewXogGlobal *pXog );
	void SetXogSkyOnly( C_NewXogGlobal *pXog );
	void RemoveXogGlobal( C_NewXogGlobal *pXog );
	void RemoveXogSkyOnly( C_NewXogGlobal *pXog );
	void AddXogVolume( C_NewXogVolume *pXog );

	void ResetState();
	void RemoveXogVolume( C_NewXogVolume *pXog );

	CUtlVectorFixedGrowable< newGodRaysDir_t *, 4 > m_GodRaysDir;		// 0xc
	CUtlVectorFixedGrowable< newGodRaysPoint_t *, 64 > m_GodRaysPoint;	// 0x34
	CUtlVectorFixedGrowable< newGodRaysSpot_t *, 64 > m_GodRaysSpot;	// 0x14c
	CUtlVectorFixedGrowable< C_Lensflare *, 4 > m_Lensflares;			// 0x264
	C_NewXogGlobal	*m_pXogGlobal;		// 0x28c
	C_NewXogGlobal	*m_pXogSkyOnly;		// 0x290
	CUtlVectorFixedGrowable< C_NewXogVolume *, 32 > m_XogVolumes;	// 0x294, count at 0x324
	bool		m_bUnknown32c;
	bool		m_bUnknown32d;
	bool		m_bUnknown32e;
	bool		m_bActive;			// 0x32f np_active
	bool		m_bUnknown330;
	bool		m_bUnknown331;
	float		m_flUnknown334;
	float		m_flUnknown338;
};

extern CNewPostProcess g_NewPostProcess;

#endif // NEWPOSTPROCESS_H
