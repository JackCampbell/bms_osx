//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Map entity filter used when the deathmatch rules restore the world
//
//=============================================================================//

#ifndef BMS_DM_ENTITYFILTER_H
#define BMS_DM_ENTITYFILTER_H
#ifdef _WIN32
#pragma once
#endif

#include "mapentities.h"

class CBM_MP_GameRules;

class CBMSDMMapEntityFilter : public IMapEntityFilter
{
public:
	CBMSDMMapEntityFilter( CBM_MP_GameRules *pGameRules );

	virtual bool ShouldCreateEntity( const char *pClassname );
	virtual CBaseEntity *CreateNextEntity( const char *pClassname );

	unsigned short m_iIterator;
	CBM_MP_GameRules *m_pGameRules;
};

#endif // BMS_DM_ENTITYFILTER_H
