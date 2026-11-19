//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: An entity spawned by the co-op director
//
//=============================================================================//

#include "cbase.h"
#include "coop/director_spawn_object.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

const EHANDLE &CDirectorSpawnObject::GetEHandle( void ) const
{
	return m_hEntity;
}

CBaseEntity *CDirectorSpawnObject::GetEntity( void ) const
{
	return m_hEntity.Get();
}

bool CDirectorSpawnObject::IsValid( void ) const
{
	return m_hEntity.Get() != NULL;
}

bool CDirectorSpawnObject::IsAlive( void ) const
{
	CBaseEntity *pEntity = m_hEntity.Get();
	return pEntity && pEntity->IsAlive();
}

CDirectorSpawnObject::~CDirectorSpawnObject()
{
	UTIL_Remove( m_hEntity.Get() );
}

CDirectorSpawnObject::CDirectorSpawnObject( CBaseEntity *pEntity )
 :	m_hEntity( pEntity )
{
}
