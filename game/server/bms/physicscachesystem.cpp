//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Keeps a list of the movable physics props in the level so that
//			radius queries don't have to walk the whole entity list. Only the helicopter's rotor wash
//			uses it (ai_rotorwash.cpp).
//
//=============================================================================//

#include "cbase.h"
#include "physicscachesystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

CPhysicsCacheSystem g_PhysicsCacheSystem;

void CPhysicsCacheSystem::LevelInitPreEntity()
{
	gEntList.AddListenerEntity( this );
	m_Entities.Purge();
}

void CPhysicsCacheSystem::LevelShutdownPostEntity()
{
	gEntList.RemoveListenerEntity( this );
	m_Entities.Purge();
}

void CPhysicsCacheSystem::OnEntityDeleted( CBaseEntity *pEntity )
{
	if ( m_Entities.Count() == 0 )
		return;

	m_Entities.FindAndRemove( pEntity );
}

bool CPhysicsCacheSystem::MatchesCriteria( CBaseEntity *pEntity )
{
	if ( !pEntity )
		return false;

	IPhysicsObject *pPhysics = pEntity->VPhysicsGetObject();
	// Checked only when the prop spawns: one that starts frozen never gets on the list, even once it moves.
	if ( !pPhysics || !pPhysics->IsMoveable() )
		return false;

	if ( pEntity->GetMoveType() == MOVETYPE_VPHYSICS && !pEntity->IsPlayer() && !pEntity->IsNPC() )
		return true;

	return false;
}

CBaseEntity *CPhysicsCacheSystem::FindTargetsInRadiusSqr( CBaseEntity *pStartEntity, const Vector &vecOrigin, float flRadiusSqr )
{
	if ( m_Entities.Count() != 0 )
	{
		int i;
		if ( pStartEntity )
		{
			i = m_Entities.Next( m_Entities.Find( pStartEntity ) );
			if ( i == m_Entities.InvalidIndex() )
				return NULL;
		}
		else
		{
			i = m_Entities.Head();
		}

		for ( ; i != m_Entities.InvalidIndex(); i = m_Entities.Next( i ) )
		{
			if ( !m_Entities[i] )
				continue;

			if ( m_Entities[i]->GetAbsOrigin().DistToSqr( vecOrigin ) < flRadiusSqr )
				return m_Entities[i];
		}
	}

	return NULL;
}

CBaseEntity *CPhysicsCacheSystem::FindTargetsInRadius( CBaseEntity *pStartEntity, const Vector &vecOrigin, float flRadius )
{
	return FindTargetsInRadiusSqr( pStartEntity, vecOrigin, flRadius * flRadius );
}

void CPhysicsCacheSystem::OnEntitySpawned( CBaseEntity *pEntity )
{
	if ( !MatchesCriteria( pEntity ) )
		return;

	m_Entities.AddToTail( pEntity );
}
