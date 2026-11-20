//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: An entity spawned by the co-op director; removed with the object.
//
//=============================================================================//

#ifndef DIRECTOR_SPAWN_OBJECT_H
#define DIRECTOR_SPAWN_OBJECT_H
#ifdef _WIN32
#pragma once
#endif

#include "coop/idirector.h"

class CDirectorSpawnObject final : public IDirectorSpawnObject
{
public:
	CDirectorSpawnObject( CBaseEntity *pEntity );
	virtual ~CDirectorSpawnObject();

	virtual const EHANDLE &GetEHandle( void ) const;
	virtual CBaseEntity	*GetEntity( void ) const;
	virtual bool		IsValid( void ) const;
	virtual bool		IsAlive( void ) const;

private:
	EHANDLE			m_hEntity;
};

#endif // DIRECTOR_SPAWN_OBJECT_H
