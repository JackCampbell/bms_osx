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

class CDirectorSpawnObject : public IDirectorSpawnObject
{
public:
	CDirectorSpawnObject( CBaseEntity *pEntity ) : m_hEntity( pEntity ) {}
	virtual ~CDirectorSpawnObject() { UTIL_Remove( m_hEntity.Get() ); }

	virtual const EHANDLE &GetEHandle( void ) const	{ return m_hEntity; }
	virtual CBaseEntity	*GetEntity( void ) const	{ return m_hEntity.Get(); }
	virtual bool		IsValid( void ) const		{ return m_hEntity.Get() != NULL; }
	virtual bool		IsAlive( void ) const
	{
		CBaseEntity *pEntity = m_hEntity.Get();
		return pEntity && pEntity->IsAlive();
	}

private:
	EHANDLE			m_hEntity;
};

#endif // DIRECTOR_SPAWN_OBJECT_H
