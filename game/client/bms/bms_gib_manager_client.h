//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client gib manager (limits from the cl_*_gib_* ConVars)
//
//=============================================================================//

#ifndef BMS_GIB_MANAGER_CLIENT_H
#define BMS_GIB_MANAGER_CLIENT_H
#ifdef _WIN32
#pragma once
#endif

#include "bms_gib_manager_shared.h"

class CBlackMesaGibManager : public CBlackMesaSharedGibManager
{
public:
	CBlackMesaGibManager( const char *pszName );
#ifdef _MSC_VER
	virtual ~CBlackMesaGibManager() {}
#endif

	virtual void LevelShutdownPostEntity( void );
#ifdef _MSC_VER
	virtual void Update( float frametime );
#else
	virtual void FrameUpdatePostEntityThink( void );
#endif

	virtual void AddGib( C_BaseAnimating *pGib, int iGibType );
	virtual bool ShouldGib( const SBlackMesaGibCriteria &criteria );
	virtual bool ShouldSuppressGib( C_BaseAnimating *pGib, int iGibType );
	virtual void RemoveGib( C_BaseAnimating *pGib, int iGibType );
	virtual bool ShouldRemoveGib( CHandle< C_BaseAnimating > hGib, int iGibType );

	void UpdateGibLimits( void );
};

CBlackMesaGibManager *BlackMesaGibManager( void );

#endif // BMS_GIB_MANAGER_CLIENT_H
