//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Server gib manager (limits from the sv_*_gib_* ConVars)
//
//=============================================================================//

#ifndef BMS_GIB_MANAGER_SERVER_H
#define BMS_GIB_MANAGER_SERVER_H
#ifdef _WIN32
#pragma once
#endif

#include "bms_gib_manager_shared.h"

class CBlackMesaGibManager : public CBlackMesaSharedGibManager
{
public:
	CBlackMesaGibManager( const char *pszName );
#ifdef BMS_WIN32_SERVER
	virtual ~CBlackMesaGibManager() {}
#endif

	virtual void LevelShutdownPostEntity( void );
	virtual void FrameUpdatePostEntityThink( void );

	virtual bool ShouldGib( const SBlackMesaGibCriteria &criteria );
	virtual bool ShouldSuppressGib( CBaseAnimating *pGib, int iGibType );
	virtual void RemoveGib( CBaseAnimating *pGib, int iGibType );
	virtual bool ShouldRemoveGib( CHandle< CBaseAnimating > hGib, int iGibType );

	void UpdateGibLimits( void );
};

CBlackMesaGibManager *BlackMesaGibManager( void );

#endif // BMS_GIB_MANAGER_SERVER_H
