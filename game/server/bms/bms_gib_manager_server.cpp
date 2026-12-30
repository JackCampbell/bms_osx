//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Decides whether a dying NPC or player gibs, and deletes server gibs nobody is looking at
//
//=============================================================================//

#include "cbase.h"
#include "bms_gib_manager_server.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// The three max_limit settings do nothing: ShouldSuppressGib() here is always false, so the server never
// refuses a gib. Only the client's cl_*_gib_max_limit work. ideal_count: above it, unseen gibs are deleted.
ConVar sv_generic_gib_max_limit( "sv_generic_gib_max_limit", "100", FCVAR_ARCHIVE );
ConVar sv_generic_gib_ideal_count( "sv_generic_gib_ideal_count", "50", FCVAR_ARCHIVE );
ConVar sv_generic_gib_remove_per_frame_count( "sv_generic_gib_remove_per_frame_count", "1", 0 );
ConVar sv_npc_gib_max_limit( "sv_npc_gib_max_limit", "100", FCVAR_ARCHIVE );
ConVar sv_npc_gib_ideal_count( "sv_npc_gib_ideal_count", "50", FCVAR_ARCHIVE );
ConVar sv_npc_gib_remove_per_frame_count( "sv_npc_gib_remove_per_frame_count", "1", 0 );
ConVar sv_player_gib_max_limit( "sv_player_gib_max_limit", "100", FCVAR_ARCHIVE );
ConVar sv_player_gib_ideal_count( "sv_player_gib_ideal_count", "50", FCVAR_ARCHIVE );
ConVar sv_player_gib_remove_per_frame_count( "sv_player_gib_remove_per_frame_count", "1", 0 );
// See ShouldGib() below. The client uses it for corpses too. 0 makes every kill by an allowed damage type gib.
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

// Called from CBaseCombatCharacter::ShouldGib, which first refuses models without gib pieces and obeys
// violence_hgibs / violence_agibs. Some NPCs override that function instead (gargantua, gonarch, leech, vehicles).
//   never:  DMG_NEVERGIB, DMG_REMOVENORAGDOLL, DMG_DISSOLVE
//   always: DMG_ALWAYSGIB, DMG_ENERGYBEAM (gluon, charged tau)
//   others: the type must be in BM_DMG_GIBCORPSE (crush, blast, buckshot) and m_flHealth must be at or below
//           bm_gib_on_health_below. m_flHealth is the health left after the killing hit MINUS that hit's damage
//           again, so any killing hit of 10 or more passes with the default -10.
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
