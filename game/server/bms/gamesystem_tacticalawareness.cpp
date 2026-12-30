//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Game system that tracks, for every AI node, how far each nearby
//			character is and whether it is looking towards the node.
//			The marines use it in MovementCost to choose routes. The data covers players and NPCs within 4096 units
//			of the first player and is renewed at most every 0.625 seconds, so it can be a little old.
//
//=============================================================================//

#include "cbase.h"
#include "gamesystem_tacticalawareness.h"
#include "ai_network.h"
#include "ai_node.h"
#include "vstdlib/jobthread.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Retail layout (server_srv.so 26713286: constructor, ResetAwarenessData, CancelPendingUpdates)
class CTacticalAwarenessLayoutCheck
{
#if defined( LINUX ) && !defined( PLATFORM_64BITS )
	static_assert( offsetof( CGameSystemTacticalAwareness, m_nEntities ) == 0xc, "" );
	static_assert( offsetof( CGameSystemTacticalAwareness, m_hEntities ) == 0x10, "" );
	static_assert( offsetof( CGameSystemTacticalAwareness, m_Entities ) == 0x810, "" );
	static_assert( offsetof( CGameSystemTacticalAwareness, m_Entries ) == 0x4010, "" );
	static_assert( offsetof( CGameSystemTacticalAwareness, m_flNextUpdateTime ) == 0x804010, "" );
	static_assert( offsetof( CGameSystemTacticalAwareness, m_nJobsStarted ) == 0x804014, "" );
	static_assert( offsetof( CGameSystemTacticalAwareness, m_pJobs ) == 0x804018, "" );
	static_assert( sizeof( TacticalAwarenessEntity_t ) == 0x1c, "" );
#endif
};

static ConVar ai_tactical_awareness_enable( "ai_tactical_awareness_enable", "1", FCVAR_CHEAT );	// 0 stops the updates

static CGameSystemTacticalAwareness g_gameSystemAttackProcessor( "GameSystemTacticalAwareness" );

#define TACTICAL_AWARENESS_UPDATE_INTERVAL	0.625f
#define TACTICAL_AWARENESS_RADIUS			4096.0f

//-----------------------------------------------------------------------------
CGameSystemTacticalAwareness::~CGameSystemTacticalAwareness()
{
}

//-----------------------------------------------------------------------------
// Purpose: Job body: distances and view dots from every tracked entity to the
//			nodes in [iFirstNode, iLastNode)
//-----------------------------------------------------------------------------
void CGameSystemTacticalAwareness::UpdateTacticalAwareness( int iFirstNode, int iLastNode )
{
	CAI_Node **ppNodes = g_pBigAINet->AccessNodes();

	for ( int iNode = iFirstNode; iNode < iLastNode; iNode++ )
	{
		Vector vecNode = ppNodes[iNode]->GetOrigin() + Vector( 0, 0, 16 );

		for ( int i = 0; i < m_nEntities; i++ )
		{
			Vector vecEyePos = m_Entities[i].m_vecEyePosition;
			Vector vecEyeFwd = m_Entities[i].m_vecEyeForward;
			int fFlags = m_Entities[i].m_fFlags;
			TacticalAwarenessEntry_t &entry = m_Entries[iNode][i];

			Vector vecToNode = vecNode - vecEyePos;
			entry.m_flDistance = vecToNode.NormalizeInPlace();
			entry.m_flDot = DotProduct( vecToNode, vecEyeFwd );

			// Only players get a line of sight test. The dot of an NPC ignores walls.
			if ( fFlags & ( FL_CLIENT | FL_FAKECLIENT ) )
			{
				trace_t tr;
				UTIL_TraceLine( vecEyePos, vecNode, MASK_OPAQUE, NULL, COLLISION_GROUP_NONE, &tr );
				if ( tr.fraction != 1.0f )
				{
					entry.m_flDot = NAN;
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Runs one pending job per frame; when all are done, snapshots the
//			characters around the player and queues the next pass
//-----------------------------------------------------------------------------
void CGameSystemTacticalAwareness::FrameUpdatePostEntityThink()
{
	if ( !ai_tactical_awareness_enable.GetBool() )
		return;

	if ( !g_pBigAINet )
		return;

	int nNodes = g_pBigAINet->NumNodes();
	if ( !nNodes )
		return;

	for ( int i = 0; i < TACTICAL_AWARENESS_MAX_ENTITIES; i++ )
	{
		CBaseEntity *pEntity = m_hEntities[i];
		if ( !pEntity )
			continue;

		if ( !pEntity->IsAlive() || pEntity->IsMarkedForDeletion() )
		{
			m_hEntities[i] = NULL;
		}
	}

	for ( int i = 0; i < TACTICAL_AWARENESS_MAX_JOBS; i++ )
	{
		CJob *pJob = m_pJobs[i];
		if ( !pJob )
			continue;

		if ( !pJob->IsFinished() )
		{
			if ( i == m_nJobsStarted )
			{
				m_pJobs[i]->Execute();
				m_nJobsStarted++;
			}
			return;
		}

		pJob->Release();
		m_pJobs[i] = NULL;
	}

	if ( m_flNextUpdateTime > gpGlobals->curtime )
		return;

	Vector vecCenter = vec3_origin;
	CBasePlayer *pPlayer = UTIL_PlayerByIndex( 1 );
	if ( pPlayer )
	{
		vecCenter = pPlayer->GetAbsOrigin();
	}

	if ( !vecCenter.IsValid() )
		return;

	ResetAwarenessData();

	CBaseEntity *pList[TACTICAL_AWARENESS_MAX_ENTITIES];
	{
		CFlaggedEntitiesEnum sphereEnum( pList, TACTICAL_AWARENESS_MAX_ENTITIES, FL_CLIENT | FL_FAKECLIENT | FL_NPC );
		m_nEntities = UTIL_EntitiesInSphere( vecCenter, TACTICAL_AWARENESS_RADIUS, &sphereEnum, PARTITION_ENGINE_SOLID_EDICTS );
	}

	for ( int i = 0; i < m_nEntities; i++ )
	{
		CBaseEntity *pEntity = pList[i];

		Vector vecForward;
		AngleVectors( pEntity->EyeAngles(), &vecForward, NULL, NULL );

		m_Entities[i].m_vecEyePosition = pEntity->EyePosition();
		m_Entities[i].m_vecEyeForward = vecForward;
		m_Entities[i].m_fFlags = pEntity->GetFlags();

		m_hEntities[i] = pList[i];
	}

	// The nodes are split into 8 parts, one part is worked out per frame.
	int nJobs = ( nNodes < TACTICAL_AWARENESS_MAX_JOBS ) ? 1 : TACTICAL_AWARENESS_MAX_JOBS;
	int nNodesPerJob = nNodes / nJobs;
	for ( int i = 0; i < nJobs; i++ )
	{
		int iFirstNode = i * nNodesPerJob;
		int iLastNode = ( i != nJobs - 1 ) ? ( iFirstNode + nNodesPerJob ) : nNodes;
		m_pJobs[i] = new CFunctorJob( CreateFunctor( this, &CGameSystemTacticalAwareness::UpdateTacticalAwareness, iFirstNode, iLastNode ), "TacticalyAware" );
	}
}

//-----------------------------------------------------------------------------
CGameSystemTacticalAwareness::CGameSystemTacticalAwareness( const char *pszName ) : CAutoGameSystemPerFrame( pszName )
{
	m_flNextUpdateTime = 0;
	m_nJobsStarted = 0;
}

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
	const int nNodes = g_pBigAINet->NumNodes();
	if ( iNode < 0 || iNode >= nNodes )
		return NULL;

	if ( iEntry < 0 || iEntry >= TACTICAL_AWARENESS_MAX_ENTITIES )
		return NULL;

	return &m_Entries[iNode][iEntry];
}

//-----------------------------------------------------------------------------
void CGameSystemTacticalAwareness::ResetAwarenessData()
{
	for ( int i = 0; i < TACTICAL_AWARENESS_MAX_ENTITIES; i++ )
	{
		m_hEntities[i] = NULL;
		m_Entities[i].m_vecEyePosition = vec3_invalid;
		m_Entities[i].m_vecEyeForward = vec3_invalid;
		m_Entities[i].m_fFlags = 0;
	}

	m_flNextUpdateTime = gpGlobals->curtime + TACTICAL_AWARENESS_UPDATE_INTERVAL;
	m_nJobsStarted = 0;
}

//-----------------------------------------------------------------------------
void CGameSystemTacticalAwareness::CancelPendingUpdates()
{
	for ( int i = 0; i < TACTICAL_AWARENESS_MAX_JOBS; i++ )
	{
		if ( m_pJobs[i] )
		{
			if ( !m_pJobs[i]->IsFinished() )
				m_pJobs[i]->Abort();
			m_pJobs[i]->Release();
			m_pJobs[i] = NULL;
		}
	}
}

//-----------------------------------------------------------------------------
void CGameSystemTacticalAwareness::PostInit()
{
	ResetAwarenessData();
	CancelPendingUpdates();
}

//-----------------------------------------------------------------------------
void CGameSystemTacticalAwareness::Shutdown()
{
	ResetAwarenessData();
	CancelPendingUpdates();
}

//-----------------------------------------------------------------------------
void CGameSystemTacticalAwareness::LevelInitPostEntity()
{
	ResetAwarenessData();
	CancelPendingUpdates();
}

//-----------------------------------------------------------------------------
void CGameSystemTacticalAwareness::LevelShutdownPostEntity()
{
	ResetAwarenessData();
	CancelPendingUpdates();
}

//-----------------------------------------------------------------------------
CGameSystemTacticalAwareness *GameSystemTacticalAwareness()
{
	return &g_gameSystemAttackProcessor;
}
