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

	void SetXogGlobal( C_NewXogGlobal *pXog );
	void SetXogSkyOnly( C_NewXogGlobal *pXog );
	void RemoveXogGlobal( C_NewXogGlobal *pXog );
	void RemoveXogSkyOnly( C_NewXogGlobal *pXog );
	void AddXogVolume( C_NewXogVolume *pXog );
	void RemoveXogVolume( C_NewXogVolume *pXog );

	byte		m_Unknown00c[0x280];
	C_NewXogGlobal	*m_pXogGlobal;		// 0x28c
	C_NewXogGlobal	*m_pXogSkyOnly;		// 0x290
	CUtlVectorFixedGrowable< C_NewXogVolume *, 32 > m_XogVolumes;	// 0x294, count at 0x324
};

extern CNewPostProcess g_NewPostProcess;

#endif // NEWPOSTPROCESS_H
