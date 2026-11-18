//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Game system that tracks, for every AI node, how far each nearby
//			character is and whether it is looking towards the node.
//
//=============================================================================//

#include "cbase.h"
#include "gamesystem_tacticalawareness.h"
#include "ai_network.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Retail layout (server_srv.so 26713286: constructor, ResetAwarenessData, CancelPendingUpdates)
class CTacticalAwarenessLayoutCheck
{
	static_assert( offsetof( CGameSystemTacticalAwareness, m_nEntities ) == 0xc, "" );
	static_assert( offsetof( CGameSystemTacticalAwareness, m_hEntities ) == 0x10, "" );
	static_assert( offsetof( CGameSystemTacticalAwareness, m_Entities ) == 0x810, "" );
	static_assert( offsetof( CGameSystemTacticalAwareness, m_Entries ) == 0x4010, "" );
	static_assert( offsetof( CGameSystemTacticalAwareness, m_flNextUpdateTime ) == 0x804010, "" );
	static_assert( offsetof( CGameSystemTacticalAwareness, m_nJobsStarted ) == 0x804014, "" );
	static_assert( offsetof( CGameSystemTacticalAwareness, m_pJobs ) == 0x804018, "" );
	static_assert( sizeof( TacticalAwarenessEntity_t ) == 0x1c, "" );
};

//-----------------------------------------------------------------------------
int CGameSystemTacticalAwareness::FindTacticalAwarenessEntryIndex( const CBaseEntity *pEntity ) const
{
	if ( !pEntity )
		return -1;

	for ( int i = 0; i < TACTICAL_AWARENESS_MAX_ENTITIES; i++ )
	{
		if ( m_hEntities[i].Get() == pEntity )
			return i;
	}

	return -1;
}

//-----------------------------------------------------------------------------
const TacticalAwarenessEntry_t *CGameSystemTacticalAwareness::GetTacticalAwarenessEntryByIndex( int iNode, int iEntry ) const
{
	if ( iNode < 0 || iNode >= g_pBigAINet->NumNodes() )
		return NULL;

	if ( iEntry < 0 || iEntry >= TACTICAL_AWARENESS_MAX_ENTITIES )
		return NULL;

	return &m_Entries[iNode][iEntry];
}
