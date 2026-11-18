//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Map entity filter used when the deathmatch rules restore the world
//
//=============================================================================//

#include "cbase.h"
#include "gameinterface.h"
#include "bm_mp_gamerules.h"
#include "bms_dm_entityfilter.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

bool CBMSDMMapEntityFilter::ShouldCreateEntity( const char *pClassname )
{
	if ( m_pGameRules->ShouldCreateEntity( pClassname ) )
		return true;

	// Increment our iterator since it's not going to call CreateNextEntity for this ent.
	if ( m_iIterator != g_MapEntityRefs.InvalidIndex() )
		m_iIterator = g_MapEntityRefs.Next( m_iIterator );

	return false;
}

CBaseEntity *CBMSDMMapEntityFilter::CreateNextEntity( const char *pClassname )
{
	if ( m_iIterator == g_MapEntityRefs.InvalidIndex() )
		return NULL;

	CMapEntityRef &ref = g_MapEntityRefs[m_iIterator];
	m_iIterator = g_MapEntityRefs.Next( m_iIterator );

	if ( ref.m_iEdict == -1 || engine->PEntityOfEntIndex( ref.m_iEdict ) )
		return CreateEntityByName( pClassname );

	return CreateEntityByName( pClassname, ref.m_iEdict );
}

CBMSDMMapEntityFilter::CBMSDMMapEntityFilter( CBM_MP_GameRules *pGameRules )
{
	m_pGameRules = pGameRules;
}
