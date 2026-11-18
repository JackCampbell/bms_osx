//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Keeps a list of the movable physics props in the level so that
//			radius queries don't have to walk the whole entity list
//
//=============================================================================//

#ifndef PHYSICSCACHESYSTEM_H
#define PHYSICSCACHESYSTEM_H
#ifdef _WIN32
#pragma once
#endif

#include "igamesystem.h"
#include "entitylist.h"
#include "utllinkedlist.h"

class CPhysicsCacheSystem : public IEntityListener, CAutoGameSystem
{
public:
	virtual void OnEntitySpawned( CBaseEntity *pEntity );
	virtual void OnEntityDeleted( CBaseEntity *pEntity );

	virtual void LevelInitPreEntity();
	virtual void LevelShutdownPostEntity();

	bool MatchesCriteria( CBaseEntity *pEntity );

	CBaseEntity *FindTargetsInRadiusSqr( CBaseEntity *pStartEntity, const Vector &vecOrigin, float flRadiusSqr );
	CBaseEntity *FindTargetsInRadius( CBaseEntity *pStartEntity, const Vector &vecOrigin, float flRadius );

private:
	CUtlLinkedList< EHANDLE, unsigned short > m_Entities;
};

extern CPhysicsCacheSystem g_PhysicsCacheSystem;

#endif // PHYSICSCACHESYSTEM_H
