//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Server gib manager (limits from the sv_*_gib_* ConVars)
//
//=============================================================================//

#include "cbase.h"
#include "bms_gib_manager_server.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sv_generic_gib_max_limit( "sv_generic_gib_max_limit", "100", FCVAR_ARCHIVE );
ConVar sv_generic_gib_ideal_count( "sv_generic_gib_ideal_count", "50", FCVAR_ARCHIVE );
ConVar sv_generic_gib_remove_per_frame_count( "sv_generic_gib_remove_per_frame_count", "1", 0 );
ConVar sv_npc_gib_max_limit( "sv_npc_gib_max_limit", "100", FCVAR_ARCHIVE );
ConVar sv_npc_gib_ideal_count( "sv_npc_gib_ideal_count", "50", FCVAR_ARCHIVE );
ConVar sv_npc_gib_remove_per_frame_count( "sv_npc_gib_remove_per_frame_count", "1", 0 );
ConVar sv_player_gib_max_limit( "sv_player_gib_max_limit", "100", FCVAR_ARCHIVE );
ConVar sv_player_gib_ideal_count( "sv_player_gib_ideal_count", "50", FCVAR_ARCHIVE );
ConVar sv_player_gib_remove_per_frame_count( "sv_player_gib_remove_per_frame_count", "1", 0 );
ConVar bm_gib_on_health_below( "bm_gib_on_health_below", "-10", FCVAR_REPLICATED );

static ConVar *s_GibFrameRemoveLimitVars[ BM_GIB_TYPE_COUNT ] = { &sv_generic_gib_remove_per_frame_count, &sv_npc_gib_remove_per_frame_count, &sv_player_gib_remove_per_frame_count };
static ConVar *s_GibIdealLimitVars[ BM_GIB_TYPE_COUNT ] = { &sv_generic_gib_ideal_count, &sv_npc_gib_ideal_count, &sv_player_gib_ideal_count };
static ConVar *s_GibMaxLimitVars[ BM_GIB_TYPE_COUNT ] = { &sv_generic_gib_max_limit, &sv_npc_gib_max_limit, &sv_player_gib_max_limit };

static CBlackMesaGibManager s_BlackMesaGibManager( "Black Mesa Gib Manager: Server" );

bool CBlackMesaGibManager::ShouldSuppressGib( CBaseAnimating *pGib, int iGibType )
{
	return false;
}

void CBlackMesaGibManager::LevelShutdownPostEntity( void )
{
	for ( int i = 0; i < BM_GIB_TYPE_COUNT; i++ )
	{
		m_GibLists[i].Purge();
	}
}

bool CBlackMesaGibManager::ShouldRemoveGib( CHandle< CBaseAnimating > hGib, int iGibType )
{
	if ( !hGib )
		return true;

	if ( !UTIL_FindClientInPVS( hGib->edict() ) )
		return true;

	if ( !g_pGameRules->IsMultiplayer() )
	{
		CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
		if ( pPlayer && !pPlayer->FInViewCone( hGib ) )
		{
			if ( !pPlayer->FInViewCone( hGib ) )
				return true;
		}
	}

	return false;
}
#line 63

void CBlackMesaGibManager::RemoveGib( CBaseAnimating *pGib, int iGibType )
{
	if ( pGib )
	{
		UTIL_Remove( pGib );
	}
}

bool CBlackMesaGibManager::ShouldGib( const SBlackMesaGibCriteria &criteria )
{
	if ( criteria.m_bitsDamageType & ( DMG_NEVERGIB | DMG_REMOVENORAGDOLL | DMG_DISSOLVE ) )
		return false;

#ifdef _MSC_VER
	if ( !( criteria.m_bitsDamageType & ( DMG_ALWAYSGIB | DMG_ENERGYBEAM ) ) )
	{
		if ( !g_pGameRules->Damage_ShouldGibCorpse( criteria.m_bitsDamageType ) )
			return false;

		if ( criteria.m_flHealth > bm_gib_on_health_below.GetFloat() )
			return false;
	}

	return true;
#else
	if ( criteria.m_bitsDamageType & ( DMG_ALWAYSGIB | DMG_ENERGYBEAM ) )
		return true;

	if ( !g_pGameRules->Damage_ShouldGibCorpse( criteria.m_bitsDamageType ) )
		return false;

	return bm_gib_on_health_below.GetFloat() >= criteria.m_flHealth;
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
		SetMaxGibCount( i, s_GibMaxLimitVars[i]->GetInt() );
		SetIdealGibCount( i, s_GibIdealLimitVars[i]->GetInt() );
		SetPerFrameGibRemovalCount( i, s_GibFrameRemoveLimitVars[i]->GetInt() );
	}
}

void CBlackMesaGibManager::FrameUpdatePostEntityThink( void )
{
	UpdateGibLimits();
	PruneGibList();
}
