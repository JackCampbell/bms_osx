//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client gib manager (limits from the cl_*_gib_* ConVars)
//
//=============================================================================//

#include "cbase.h"
#include "bms_gib_manager_client.h"
#include "gamerules.h"
#include "viewrender.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar cl_gib_force_scale( "cl_gib_force_scale", "0", FCVAR_ARCHIVE, "", true, 0.0f, true, 1.0f );
ConVar cl_generic_gib_max_limit( "cl_generic_gib_max_limit", "100", FCVAR_ARCHIVE );
ConVar cl_generic_gib_ideal_count( "cl_generic_gib_ideal_count", "50", FCVAR_ARCHIVE );
ConVar cl_generic_gib_remove_per_frame_count( "cl_generic_gib_remove_per_frame_count", "1", 0 );
ConVar cl_npc_gib_max_limit( "cl_npc_gib_max_limit", "100", FCVAR_ARCHIVE );
ConVar cl_npc_gib_ideal_count( "cl_npc_gib_ideal_count", "50", FCVAR_ARCHIVE );
ConVar cl_npc_gib_remove_per_frame_count( "cl_npc_gib_remove_per_frame_count", "1", 0 );
ConVar cl_player_gib_max_limit( "cl_player_gib_max_limit", "100", FCVAR_ARCHIVE );
ConVar cl_player_gib_ideal_count( "cl_player_gib_ideal_count", "50", FCVAR_ARCHIVE );
ConVar cl_player_gib_remove_per_frame_count( "cl_player_gib_remove_per_frame_count", "1", 0 );
ConVar bm_gib_on_health_below( "bm_gib_on_health_below", "-10", FCVAR_REPLICATED );

static ConVar *s_pGibRemovePerFrameCount[ BM_GIB_TYPE_COUNT ] = { &cl_generic_gib_remove_per_frame_count, &cl_npc_gib_remove_per_frame_count, &cl_player_gib_remove_per_frame_count };
static ConVar *s_pGibIdealCount[ BM_GIB_TYPE_COUNT ] = { &cl_generic_gib_ideal_count, &cl_npc_gib_ideal_count, &cl_player_gib_ideal_count };
static ConVar *s_pGibMaxLimit[ BM_GIB_TYPE_COUNT ] = { &cl_generic_gib_max_limit, &cl_npc_gib_max_limit, &cl_player_gib_max_limit };

static CBlackMesaGibManager s_BlackMesaGibManager( "Black Mesa Gib Manager: Client" );

bool CBlackMesaGibManager::ShouldSuppressGib( C_BaseAnimating *pGib, int iGibType )
{
#ifdef _MSC_VER
	bool bValidEnt = ( pGib != NULL );
	bool bValidType = ( iGibType >= 0 && iGibType < BM_GIB_TYPE_COUNT );
	if ( bValidEnt && bValidType )
	{
		bool bSuppress = ( (unsigned int)m_nMaxGibCount[iGibType] <= (unsigned int)m_GibLists[iGibType].Count() );
		return bSuppress;
	}

	return false;
#else
	if ( (unsigned int)iGibType >= BM_GIB_TYPE_COUNT || !pGib )
		return false;

	return (unsigned int)m_GibLists[iGibType].Count() >= (unsigned int)m_nMaxGibCount[iGibType];
#endif
}

void CBlackMesaGibManager::LevelShutdownPostEntity( void )
{
	for ( int i = 0; i < BM_GIB_TYPE_COUNT; i++ )
	{
		m_GibLists[i].Purge();
	}
}

bool CBlackMesaGibManager::ShouldRemoveGib( CHandle< C_BaseAnimating > hGib, int iGibType )
{
	if ( !hGib )
		return true;

	bool bShouldRemove = false;
	Vector vecMins, vecMaxs;
	hGib->GetRenderBoundsWorldspace( vecMins, vecMaxs );

	if ( FrustumCache()->IsValid() )
	{
		Frustum_t frustum = FrustumCache()->m_Frustums[0];
		if ( R_CullBox( vecMins, vecMaxs, frustum ) )
			bShouldRemove = true;
	}

	return bShouldRemove;
}

void CBlackMesaGibManager::RemoveGib( C_BaseAnimating *pGib, int iGibType )
{
	if ( pGib )
	{
		ClientEntityList().AddToDeleteList( pGib );
	}
}

bool CBlackMesaGibManager::ShouldGib( const SBlackMesaGibCriteria &criteria )
{
	C_BaseAnimating *pAnimating = static_cast< C_BaseAnimating * >( criteria.m_pEntity );
#ifdef _MSC_VER
	if ( !pAnimating || !pAnimating->IsRagdoll() || !g_pGameRules->Damage_ShouldGibCorpse( criteria.m_bitsDamageType ) )
		return false;

	if ( criteria.m_flHealth > bm_gib_on_health_below.GetFloat() )
		return false;

	return true;
#else
	if ( pAnimating && pAnimating->IsRagdoll() && g_pGameRules->Damage_ShouldGibCorpse( criteria.m_bitsDamageType ) )
		return bm_gib_on_health_below.GetFloat() >= criteria.m_flHealth;

	return false;
#endif
}

CBlackMesaGibManager *BlackMesaGibManager( void )
{
	return &s_BlackMesaGibManager;
}

CBlackMesaGibManager::CBlackMesaGibManager( const char *pszName ) : CBlackMesaSharedGibManager( pszName )
{
}

void CBlackMesaGibManager::UpdateGibLimits( void )
{
	for ( int i = 0; i < BM_GIB_TYPE_COUNT; i++ )
	{
		SetMaxGibCount( i, s_pGibMaxLimit[i]->GetInt() );
		SetIdealGibCount( i, s_pGibIdealCount[i]->GetInt() );
		SetPerFrameGibRemovalCount( i, s_pGibRemovePerFrameCount[i]->GetInt() );
	}
}

#ifdef _MSC_VER
void CBlackMesaGibManager::Update( float frametime )
#else
void CBlackMesaGibManager::FrameUpdatePostEntityThink( void )
#endif
{
	UpdateGibLimits();
	PruneGibList();
}

void CBlackMesaGibManager::AddGib( C_BaseAnimating *pGib, int iGibType )
{
	CBlackMesaSharedGibManager::AddGib( pGib, iGibType );
}
