//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#ifndef CLIENT_DLL
#include "bm_mp_gamerules.h"
#include "bm_mp_coop_gamerules.h"
#include "bms_player.h"
#include "bms_shareddefs.h"
#include "bms_dm_entityfilter.h"
#include "voice_gamemgr.h"
#include "team.h"
#include "eventqueue.h"
#include "mapentities.h"
#include "gameinterface.h"
#include "bm_killstreak_announcer.h"
#include "hltvdirector.h"
#include "viewport_panel_names.h"
#include "info_multiplayer_spawn.h"
#include "utlpriorityqueue.h"
#endif
#ifdef CLIENT_DLL
#include "bm_mp_gamerules.h"
#include "igameresources.h"
#endif
#line 23
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"
#ifndef CLIENT_DLL
#define BM_DMG_TIMEBASED		0x7f8010
#define BM_DMG_GIBCORPSE		0x20002441
#define BM_DMG_SHOWNHUD			0x774118
#define BM_DMG_NOPHYSICSFORCE	0x1
#define BM_DMG_NOBLEED			0x120000

extern bool BlackMesaGlobalShouldCollide( int collisionGroup0, int collisionGroup1 );
extern void BlackMesa_Relationship_Init( void );
extern ConVar fraglimit;
extern ConVar mp_timelimit;
extern ConVar tv_delaymapchange;
extern ConVar sv_gravity;

ConVar bm_multiplayer_fall_protection( "bm_multiplayer_fall_protection", "1.5", FCVAR_GAMEDLL|FCVAR_REPLICATED );
ConVar bm_multiplayer_persistent_scores( "bm_multiplayer_persistent_scores", "1", FCVAR_GAMEDLL );
ConVar bm_multiplayer_debug_spawns( "bm_multiplayer_debug_spawns", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, "Display spawnpoint debug information." );
ConVar sv_preserve_teams( "sv_preserve_teams", "0", FCVAR_GAMEDLL );
ConVar bm_multiplayer_balanced_spawning_enabled( "bm_multiplayer_balanced_spawning_enabled", "1", FCVAR_GAMEDLL, "Enable balanced spawning with visual/time check on spawn selection. Set to 0 to get fully random spawns." );

struct PreviousTeam_t
{
	uint64	m_nSteamID;
	int		m_iTeam;
};

static bool g_bPreviousTeamsInitialized = false;
static PreviousTeam_t g_sPreviousTeams[MAX_PLAYERS + 1];

bool CBM_MP_GameRules::Damage_IsTimeBased( int iDmgType )
{
	return ( iDmgType & BM_DMG_TIMEBASED ) != 0;
}

bool CBM_MP_GameRules::Damage_ShouldGibCorpse( int iDmgType )
{
	return ( iDmgType & BM_DMG_GIBCORPSE ) != 0;
}

bool CBM_MP_GameRules::Damage_ShowOnHUD( int iDmgType )
{
	return ( iDmgType & BM_DMG_SHOWNHUD ) != 0;
}

bool CBM_MP_GameRules::Damage_NoPhysicsForce( int iDmgType )
{
	return ( iDmgType & BM_DMG_NOPHYSICSFORCE ) != 0;
}

bool CBM_MP_GameRules::Damage_ShouldNotBleed( int iDmgType )
{
	return ( iDmgType & BM_DMG_NOBLEED ) != 0;
}

int CBM_MP_GameRules::Damage_GetTimeBased( void )
{
	return BM_DMG_TIMEBASED;
}

int CBM_MP_GameRules::Damage_GetShouldGibCorpse( void )
{
	return BM_DMG_GIBCORPSE;
}

int CBM_MP_GameRules::Damage_GetShowOnHud( void )
{
	return BM_DMG_SHOWNHUD;
}

int CBM_MP_GameRules::Damage_GetNoPhysicsForce( void )
{
	return BM_DMG_NOPHYSICSFORCE;
}

int CBM_MP_GameRules::Damage_GetShouldNotBleed( void )
{
	return BM_DMG_NOBLEED;
}

bool CBM_MP_GameRules::IsSavingAllowed( void )
{
	return false;
}

bool CBM_MP_GameRules::FAllowFlashlight( void )
{
	return false;
}

bool CBM_MP_GameRules::GetOverrideColors( int iPlayer, color32 (&colors)[3] ) const
{
	return false;
}

void CBM_MP_GameRules::PlayerThink( CBasePlayer *pPlayer )
{
}

int CBM_MP_GameRules::GetFragLimit( void ) const
{
	return fraglimit.GetInt();
}

float CBM_MP_GameRules::CalcMaxSafeFallSpeed( void )
{
	if ( bm_multiplayer_fall_protection.GetFloat() > 0.0f )
		return bm_multiplayer_fall_protection.GetFloat() * PLAYER_MAX_SAFE_FALL_SPEED;

	return 0.0f;
}

bool CBM_MP_GameRules::IsConnectedUserInfoChangeAllowed( CBasePlayer *pPlayer )
{
	return true;
}

void CBM_MP_GameRules::Precache( void )
{
	CBaseEntity::m_bAllowPrecache = true;
}

const char *CBM_MP_GameRules::GetGameDescription( void )
{
	return "Deathmatch";
}

bool CBM_MP_GameRules::CheckFragLimitReached( CBlackMesaPlayer *pPlayer )
{
	if ( !pPlayer )
		return false;

	return GetFragLimit() <= pPlayer->FragCount();
}

void CBM_MP_GameRules::LevelInitPostEntity( void )
{
	BuildSpawnPointList();
}

int CBM_MP_GameRules::GetFallbackSpawnpointTeam( CBlackMesaPlayer *pPlayer )
{
	return -1;
}

int CBM_MP_GameRules::IPointsForKill( CBasePlayer *pAttacker, CBasePlayer *pKilled )
{
	return m_nPointsPerFrag;
}

void CBM_MP_GameRules::SwapTeams( void )
{
}

const char *CBM_MP_GameRules::GetOverrideCharacter( const char *pszCharacter, int iTeam ) const
{
	return pszCharacter;
}

void CBM_MP_GameRules::SetDropCanistersOnDeath( bool bDrop )
{
	m_bDropCanistersOnDeath = bDrop;
}

bool CBM_MP_GameRules::ShouldCanistersDropOnDeath( void )
{
	return m_bDropCanistersOnDeath;
}

void CBM_MP_GameRules::SetNewRoundState( bool bNewRound )
{
	m_StateRound.SetNextState( bNewRound ? BM_MP_STATE_ROUND : BM_MP_STATE_INTERMISSION );
}

bool CBM_MP_GameRules::ShouldCollide( int collisionGroup0, int collisionGroup1 )
{
	return BlackMesaGlobalShouldCollide( collisionGroup0, collisionGroup1 );
}

void CBM_MP_GameRules::UnfreezeAllPlayers( void )
{
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );
		if ( pPlayer )
		{
			pPlayer->RemoveFlag( FL_FROZEN );
		}
	}
}

void CBM_MP_GameRules::InitDefaultAIRelationships( void )
{
	CBaseCombatCharacter::AllocateDefaultRelationships();

	for ( int i = 0; i < NUM_AI_CLASSES; i++ )
	{
		for ( int j = 0; j < NUM_AI_CLASSES; j++ )
		{
			CBaseCombatCharacter::SetDefaultRelationship( (Class_T)i, (Class_T)j, D_NU, 0 );
		}
	}

	BlackMesa_Relationship_Init();
}

void CBM_MP_GameRules::Think( void )
{
	GetVoiceGameMgr()->Update( gpGlobals->frametime );

	if ( !m_pCurrentState )
		return;

	m_pCurrentState->OnStateThink();

	if ( !m_pCurrentState->IsInIntermission() )
	{
		UpdateTimeAnnouncements();
	}

	if ( m_pCurrentState->IsStateDone() )
	{
		State_Transition( (EBM_MP_GameRulesStates)m_pCurrentState->GetNextState() );
	}
}

void CBM_MP_GameRules::CreateStandardEntities( void )
{
	CGameRules::CreateStandardEntities();

	CBaseEntity::Create( "blackmesa_mp_gamerules", vec3_origin, vec3_angle );
}

void CBM_MP_GameRules::RestoreWorld( void )
{
	for ( CBaseEntity *pEnt = gEntList.NextEnt( NULL ); pEnt; pEnt = gEntList.NextEnt( pEnt ) )
	{
		if ( !ShouldIgnoreEntityOnCleanup( pEnt ) )
		{
			DevMsg( 1, "Removed Entity: %s\n", pEnt->GetClassname() );
			UTIL_Remove( pEnt );
		}
	}

	g_EventQueue.Clear();
	gEntList.CleanupDeleteList();

	engine->AllowImmediateEdictReuse();

	CBMSDMMapEntityFilter filter( this );
	filter.m_iIterator = g_MapEntityRefs.Head();
	MapEntity_ParseAllEntities( engine->GetMapEntitiesString(), &filter, true );
}

bool CBM_MP_GameRules::ShouldCreateRagdoll( CBasePlayer *pPlayer ) const
{
	return pPlayer && pPlayer->GetTeamNumber() == TEAM_UNASSIGNED;
}

void CBM_MP_GameRules::FreezeAllPlayers( void )
{
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );
		if ( pPlayer && pPlayer->GetTeamNumber() != TEAM_SPECTATOR )
		{
			pPlayer->AddFlag( FL_FROZEN );
		}
	}
}

void CBM_MP_GameRules::SaveTeamComposition( void )
{
	for ( int i = 0; i < ARRAYSIZE( g_sPreviousTeams ); i++ )
	{
		g_sPreviousTeams[i].m_nSteamID = 0;
		g_sPreviousTeams[i].m_iTeam = -1;
	}

	int nSaved = 0;
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );
		if ( pPlayer )
		{
			g_sPreviousTeams[nSaved].m_nSteamID = pPlayer->GetSteamIDAsUInt64();
			g_sPreviousTeams[nSaved].m_iTeam = pPlayer->GetTeamNumber();
			nSaved++;
		}
	}
}

const char *CBM_MP_GameRules::SetDefaultPlayerTeam( CBasePlayer *pPlayer )
{
	int iTeam = TEAM_UNASSIGNED;

	if ( !pPlayer->IsBot() )
	{
		CBlackMesaPlayer *pBMPlayer = ToBlackMesaPlayer( pPlayer );
		if ( pBMPlayer )
		{
			pBMPlayer->m_bHoldingUse = true;
		}

		if ( sv_preserve_teams.GetBool() )
		{
			for ( int i = 0; i < ARRAYSIZE( g_sPreviousTeams ); i++ )
			{
				if ( g_sPreviousTeams[i].m_nSteamID == pPlayer->GetSteamIDAsUInt64() )
				{
					iTeam = g_sPreviousTeams[i].m_iTeam;
					DevMsg( "RESTORING team %i for player %i !\n", iTeam, g_sPreviousTeams[i].m_nSteamID );
					break;
				}
			}
		}

		if ( iTeam == TEAM_UNASSIGNED )
		{
			iTeam = TEAM_SPECTATOR;
			engine->ClientCommand( pPlayer->edict(), "spawnchooseteam" );
		}
	}

	pPlayer->ChangeTeam( iTeam, false, true );

	CTeam *pTeam = GetGlobalTeam( iTeam );
	if ( pTeam )
	{
		Msg( "Player \"%s\" joined team %s\n", pPlayer->GetPlayerName(), pTeam->GetName() );
	}

	return GetIndexedTeamName( iTeam );
}

void CBM_MP_GameRules::ClientSettingsChanged( CBasePlayer *pPlayer )
{
	if ( !pPlayer || !pPlayer->IsPlayer() )
		return;

	static_cast< CBlackMesaPlayer * >( pPlayer )->OnClientSettingsChanged();
}

void CBM_MP_GameRules::PlayerKilled( CBasePlayer *pVictim, const CTakeDamageInfo &info )
{
	BaseClass::PlayerKilled( pVictim, info );

	CBaseEntity *pAttacker = info.GetAttacker();
	if ( !pAttacker || !pAttacker->IsPlayer() )
		return;

	if ( !GetFragLimit() )
		return;

	if ( CheckFragLimitReached( ToBlackMesaPlayer( pAttacker ) ) )
	{
		OnFragLimitReached();
	}
}

SSpawnPointProperties *CBM_MP_GameRules::DetermineFavorableSpawnpoint( SSpawnPointProperties *pFirst, SSpawnPointProperties *pSecond )
{
	CBaseEntity *pFirstSpot = pFirst->m_pSpawnPoint;
	CBaseEntity *pSecondSpot = pSecond->m_pSpawnPoint;

	bool bFirstSeen = ArePlayersInSpawnPointPVS( pFirstSpot );
	bool bSecondSeen = ArePlayersInSpawnPointPVS( pSecondSpot );

	if ( bm_multiplayer_debug_spawns.GetBool() )
	{
		if ( bFirstSeen )
		{
			debugoverlay->AddBoxOverlay( pFirstSpot->GetAbsOrigin(), VEC_HULL_MIN, VEC_HULL_MAX, pFirstSpot->GetAbsAngles(), 255, 255, 0, 255, 5.0f );
		}

		if ( bSecondSeen )
		{
			debugoverlay->AddBoxOverlay( pSecondSpot->GetAbsOrigin(), VEC_HULL_MIN, VEC_HULL_MAX, pSecondSpot->GetAbsAngles(), 255, 255, 0, 255, 5.0f );
		}
	}

	if ( !bSecondSeen && bFirstSeen )
		return pSecond;

	if ( !bFirstSeen && bSecondSeen )
		return pFirst;

	if ( pFirst->m_flLastUseTime > pSecond->m_flLastUseTime )
		return pSecond;

	return pFirst;
}

static bool SpawnPointSortFunc( SSpawnPointProperties * const &pLeft, SSpawnPointProperties * const &pRight )
{
	SSpawnPointProperties *pBest = BlackMesaMPGameRules()->DetermineFavorableSpawnpoint( pLeft, pRight );

	if ( bm_multiplayer_debug_spawns.GetBool() )
	{
		CBaseEntity *pBestSpot = pBest->m_pSpawnPoint;
		CBaseEntity *pOtherSpot = ( pBest == pLeft ) ? pRight->m_pSpawnPoint : pLeft->m_pSpawnPoint;

		debugoverlay->AddBoxOverlay( pBestSpot->GetAbsOrigin(), VEC_HULL_MIN, VEC_HULL_MAX, pBestSpot->GetAbsAngles(), 0, 255, 0, 255, 5.0f );
		debugoverlay->AddBoxOverlay( pOtherSpot->GetAbsOrigin(), VEC_HULL_MIN, VEC_HULL_MAX, pOtherSpot->GetAbsAngles(), 0, 0, 255, 255, 5.0f );
	}

	return pBest == pRight;
}

void CBM_MP_GameRules::PlayerSpawn( CBasePlayer *pPlayer )
{
	CBlackMesaPlayer *pBMPlayer = static_cast< CBlackMesaPlayer * >( pPlayer );

	pBMPlayer->EquipSuit( true );

	if ( !pBMPlayer->IsPlayer() || pBMPlayer->UsesSpawnpointWeapons() )
		return;

	pBMPlayer->GiveDefaultItems();
}

void CBM_MP_GameRules::ResetPlayerScores( void )
{
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBlackMesaPlayer *pPlayer = static_cast< CBlackMesaPlayer * >( UTIL_PlayerByIndex( i ) );
		if ( pPlayer && pPlayer->IsPlayer() )
		{
			pPlayer->ResetScores();
			pPlayer->ClearAllDominations();
		}
	}

	for ( int i = FIRST_GAME_TEAM; i < GetNumberOfTeams(); i++ )
	{
		CTeam *pTeam = GetGlobalTeam( i );
		if ( pTeam )
		{
			pTeam->ResetScores();
		}
	}

	BlackMesaKillStreaksSystem()->ClearAllKillStreaks();
	BlackMesaKillStreaksSystem()->Reset();

	ClearReconnectionInformation();
}

void CBM_MP_GameRules::RespawnPlayers( void ) const
{
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBlackMesaPlayer *pPlayer = static_cast< CBlackMesaPlayer * >( UTIL_PlayerByIndex( i ) );
		if ( !pPlayer || !pPlayer->IsPlayer() )
			continue;

		if ( pPlayer->IsReadyToPlay() )
		{
			pPlayer->ForceRespawn();
			pPlayer->RemoveLongJump();
		}
		else if ( pPlayer->ShouldGainInstantSpawn() )
		{
			pPlayer->AllowInstantSpawn();
		}
	}
}

bool CBM_MP_GameRules::ClientCommand( CBaseEntity *pEdict, const CCommand &args )
{
	if ( BaseClass::ClientCommand( pEdict, args ) )
		return true;

	CBlackMesaPlayer *pPlayer = static_cast< CBlackMesaPlayer * >( pEdict );
	if ( pPlayer && pPlayer->ClientCommand( args ) )
		return true;

	return false;
}

void CBM_MP_GameRules::GoToIntermission( void )
{
	if ( g_fGameOver )
		return;

	g_fGameOver = true;

	float flWaitTime = m_pCurrentState->GetRemainingTime();

	if ( tv_delaymapchange.GetBool() && HLTVDirector()->IsActive() )
	{
		flWaitTime = MAX( flWaitTime, HLTVDirector()->GetDelay() );
	}

	m_flIntermissionEndTime = gpGlobals->curtime + flWaitTime;

	for ( int i = 1; i <= MAX_PLAYERS; i++ )
	{
		CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );
		if ( pPlayer )
		{
			pPlayer->ShowViewPortPanel( PANEL_SCOREBOARD );
		}
	}
}

bool CBM_MP_GameRules::IsSpawnPointValid( CBaseEntity *pSpot, CBasePlayer *pPlayer, bool bIgnorePlayers )
{
	CInfoMultiplayerSpawn *pSpawn = dynamic_cast< CInfoMultiplayerSpawn * >( pSpot );
	if ( !pSpawn || !pSpawn->IsSpawnEnabled() )
		return false;

	Vector vecOrigin = pSpot->GetAbsOrigin();
	Vector vecMins = pPlayer->CollisionProp()->OBBMins();
	Vector vecMaxs = pPlayer->CollisionProp()->OBBMaxs();

	if ( !pSpot->IsTriggered( pSpot ) )
		return false;

	CTraceFilterSkipTwoEntities filter( NULL, NULL, COLLISION_GROUP_NONE );
	filter.SetPassEntity( pSpot );
	filter.SetPassEntity2( pPlayer );

	trace_t tr;
	UTIL_TraceHull( vecOrigin, vecOrigin, vecMins, vecMaxs, MASK_PLAYERSOLID, &filter, &tr );

	if ( tr.DidHitNonWorldEntity() )
		return false;

	return tr.fraction == 1.0f && !tr.allsolid && !tr.startsolid;
}

void CBM_MP_GameRules::OverrideFragLimit( int nFragLimit )
{
	m_bFragLimitOverridden = true;
	m_nFragLimit = nFragLimit;
}

void CBM_MP_GameRules::OnForceWin( void )
{
	if ( m_nCurrentStateId == BM_MP_STATE_ROUND )
	{
		State_Transition( BM_MP_STATE_INTERMISSION );
	}
}

int CBM_MP_GameRules::IsEntityASpawnpoint( CBaseEntity *pEntity, bool &bIsSpawnpoint )
{
	if ( pEntity && pEntity->ClassMatches( "info_player_deathmatch" ) )
	{
		bIsSpawnpoint = true;
		return 0;
	}

	return -1;
}

CCopyableUtlVector< SBodygroupOverride > CBM_MP_GameRules::GetOverrideBodyGroups( const char *pszCharacter, int iTeam ) const
{
	return CCopyableUtlVector< SBodygroupOverride >();
}

void CBM_MP_GameRules::State_Transition( EBM_MP_GameRulesStates newState )
{
	CBM_GameRulesStateBase *pNewState = GetState( newState );

	if ( m_pCurrentState )
	{
		OnStateLeave( (EBM_MP_GameRulesStates)m_nCurrentStateId.Get() );
		m_pCurrentState->OnStateLeave();
		m_pCurrentState = NULL;
	}

	if ( pNewState )
	{
		m_pCurrentState = pNewState;
		m_nCurrentStateId = newState;
		m_pCurrentState->OnStateEnter();
		OnStateEnter( (EBM_MP_GameRulesStates)m_nCurrentStateId.Get() );
	}
}

void CBM_MP_GameRules::OnFragLimitChanged( void )
{
	m_nFragLimit = Max( 0, fraglimit.GetInt() );
}

void CBM_MP_GameRules::SetTeamSwapOnNewRound( bool bSwap )
{
	m_bSwapTeamsOnNewRound = bSwap;
}

CBaseEntity *CBM_MP_GameRules::GetPlayerSpawnSpot( CBasePlayer *pPlayer )
{
	int iTeam = pPlayer->GetTeamNumber();
	int iFallbackTeam = GetFallbackSpawnpointTeam( ToBlackMesaPlayer( pPlayer ) );

	SSpawnPointProperties *pProperties;
	if ( m_SpawnPoints[iTeam].Count() )
	{
		pProperties = FindSpawnSpot( m_SpawnPoints[iTeam], pPlayer );
	}
	else
	{
		if ( iFallbackTeam < 0 )
			return NULL;

		if ( !m_SpawnPoints[iFallbackTeam].Count() )
		{
			DevMsg( 1, "Could not find spawnpoint for player %s!\n", pPlayer->GetPlayerName() );
			return NULL;
		}

		pProperties = FindSpawnSpot( m_SpawnPoints[iFallbackTeam], pPlayer );
	}

	if ( !pProperties )
		return NULL;

	CBaseEntity *pSpawnSpot = pProperties->m_pSpawnPoint;
	if ( !pSpawnSpot )
		return NULL;

	CInfoMultiplayerSpawn *pSpawn = dynamic_cast< CInfoMultiplayerSpawn * >( pSpawnSpot );
	if ( !pSpawn )
		return pSpawnSpot;

	pPlayer->SetLocalOrigin( pSpawn->GetAbsOrigin() + Vector( 0, 0, 1 ) );
	pPlayer->SetAbsVelocity( vec3_origin );
	pPlayer->SetLocalAngles( pSpawn->GetLocalAngles() );
	pPlayer->m_Local.m_vecPunchAngle = vec3_angle;
	pPlayer->m_Local.m_vecPunchAngleVel = vec3_angle;
	pPlayer->SnapEyeAngles( pSpawn->GetLocalAngles() );

	pSpawn->OnPlayerSpawned( ToBlackMesaPlayer( pPlayer ) );

	return pProperties->m_pSpawnPoint;
}

void *SendProxy_BM_MP_GameRules( const SendProp *pProp, const void *pStructBase, const void *pData, CSendProxyRecipients *pRecipients, int objectID )
{
	CBM_MP_GameRules *pRules = BlackMesaMPGameRules();
	Assert( pRules );
	if ( pRecipients )
	{
		pRecipients->SetAllRecipients();
	}
	return pRules;
}

BEGIN_NETWORK_TABLE_NOBASE( CBM_MP_GameRules, DT_BM_MP_GameRules )
	SendPropDataTable( SENDINFO_DT( m_StateWarmup ), &REFERENCE_SEND_TABLE( DT_BM_GameRulesStateWarmup ) ),
	SendPropDataTable( SENDINFO_DT( m_StateRound ), &REFERENCE_SEND_TABLE( DT_BM_GameRulesStateRound ) ),
	SendPropDataTable( SENDINFO_DT( m_StateIntermission ), &REFERENCE_SEND_TABLE( DT_BM_GameRulesStateIntermission ) ),
	SendPropInt( SENDINFO( m_nCurrentStateId ) ),
	SendPropInt( SENDINFO( m_nFragLimit ), 0, SPROP_UNSIGNED ),
	SendPropBool( SENDINFO( m_bSwapTeamsOnNewRound ) ),
END_NETWORK_TABLE()

IMPLEMENT_NETWORKCLASS_ALIASED( BM_MP_GameRulesProxy, DT_BM_MP_GameRulesProxy )

LINK_ENTITY_TO_CLASS( blackmesa_mp_gamerules, CBM_MP_GameRulesProxy );

void CBM_MP_GameRulesProxy::Activate( void )
{
	BlackMesaMPGameRules()->Activate();
	BaseClass::Activate();
}

BEGIN_SEND_TABLE( CBM_MP_GameRulesProxy, DT_BM_MP_GameRulesProxy )
	SendPropDataTable( "blackmesa_mp_gamerules_data", 0, &REFERENCE_SEND_TABLE( DT_BM_MP_GameRules ), SendProxy_BM_MP_GameRules ),
END_SEND_TABLE()

REGISTER_GAMERULES_CLASS( CBM_MP_GameRules );

void OnFragLimitCvarChanged( IConVar *pConVar, const char *pszOldValue, float flOldValue )
{
	CBM_MP_GameRules *pRules = BlackMesaMPGameRules();
	if ( pRules )
	{
		pRules->OnFragLimitChanged();
	}
}

bool CBM_MP_GameRules::ArePlayersInSpawnPointPVS( CBaseEntity *pSpot )
{
	CBaseEntity *pEnt = NULL;
	while ( ( pEnt = UTIL_EntitiesInPVS( pSpot, pEnt ) ) != NULL )
	{
		if ( !pEnt->IsPlayer() )
			continue;

		CBasePlayer *pPlayer = ToBasePlayer( pEnt );
		if ( !pPlayer )
			continue;

		QAngle angEye = pPlayer->EyeAngles();
		Vector vecForward;
		AngleVectors( angEye, &vecForward );

		Vector vecToSpot = pSpot->GetAbsOrigin() - pPlayer->GetAbsOrigin();
		VectorNormalize( vecToSpot );
		VectorNormalize( vecForward );

		if ( DotProduct( vecToSpot, vecForward ) <= 0.0f )
			return true;
	}

	return false;
}

bool CBM_MP_GameRules::ShouldCreateEntity( const char *pszClassName ) const
{
	return m_PreservedEntities.Find( pszClassName ) == m_PreservedEntities.InvalidHandle();
}

bool CBM_MP_GameRules::ShouldIgnoreEntityOnCleanup( CBaseEntity *pEnt ) const
{
	return m_PreservedEntities.Find( pEnt->GetClassname() ) != m_PreservedEntities.InvalidHandle();
}

bool CBM_MP_GameRules::FPlayerCanRespawn( CBasePlayer *pPlayer )
{
	if ( g_fGameOver )
		return false;

	CBM_GameRulesStateBase *pState = GetState( GetCurrentState() );
	if ( !pState )
		return false;

	if ( pState->IsInIntermission() )
		return false;

	if ( pPlayer->GetTeamNumber() == TEAM_INVALID || pPlayer->GetTeamNumber() == TEAM_SPECTATOR )
		return false;

	return BaseClass::FPlayerCanRespawn( pPlayer );
}

void CBM_MP_GameRules::OnFragLimitReached( void )
{
	if ( GetCurrentState() == BM_MP_STATE_ROUND )
	{
		CBM_GameRulesStateBase *pState = GetState( GetCurrentState() );
		if ( !pState->IsInIntermission() )
		{
			State_Transition( (EBM_MP_GameRulesStates)m_pCurrentState->GetNextState() );
		}
	}
}

void CBM_MP_GameRules::UpdateTimeAnnouncements( void )
{
	if ( !m_pCurrentState )
		return;

	if ( m_nCurrentStateId == BM_MP_STATE_ROUND && !IsGameUnderTimeLimit() )
		return;

	int nTimeLeft = 0;
	CBM_GameRulesStateBase *pState = GetState( GetCurrentState() );
	if ( pState )
	{
		nTimeLeft = (int)pState->GetRemainingTime();
	}

	if ( m_nLastTimeAnnouncement == nTimeLeft )
		return;

	CBlackMesaKillStreaks::StreakSounds sound;
	switch ( nTimeLeft )
	{
	case 900:
		sound = CBlackMesaKillStreaks::STREAK_TIME_15MINUTES;
		break;
	case 600:
		sound = CBlackMesaKillStreaks::STREAK_TIME_10MINUTES;
		break;
	case 300:
		sound = CBlackMesaKillStreaks::STREAK_TIME_5MINUTES;
		break;
	case 60:
		sound = CBlackMesaKillStreaks::STREAK_TIME_1MINUTE;
		break;
	case 30:
		sound = CBlackMesaKillStreaks::STREAK_TIME_30SECONDS;
		break;
	case 10:
		sound = CBlackMesaKillStreaks::STREAK_TIME_10SECONDS;
		break;
	case 5:
		sound = CBlackMesaKillStreaks::STREAK_TIME_5SECONDS;
		break;
	case 4:
		sound = CBlackMesaKillStreaks::STREAK_TIME_4SECONDS;
		break;
	case 3:
		sound = CBlackMesaKillStreaks::STREAK_TIME_3SECONDS;
		break;
	case 2:
		sound = CBlackMesaKillStreaks::STREAK_TIME_2SECONDS;
		break;
	case 1:
		sound = CBlackMesaKillStreaks::STREAK_TIME_1SECOND;
		break;
	default:
		return;
	}

	BlackMesaKillStreaksSystem()->FireTeamSound( TEAM_ANY, sound );
	m_nLastTimeAnnouncement = nTimeLeft;
}

void CBM_MP_GameRules::ClearReconnectionInformation( void )
{
	m_ReconnectionInfo.RemoveAll();
}

void CBM_MP_GameRules::LevelShutdownPostEntity( void )
{
	for ( int i = 0; i < BM_MP_SPAWNPOINT_LISTS; i++ )
	{
		m_SpawnPoints[i].PurgeAndDeleteElements();
	}
}

CBM_MP_GameRules::~CBM_MP_GameRules()
{
	for ( int i = 0; i < BM_MP_SPAWNPOINT_LISTS; i++ )
	{
		m_SpawnPoints[i].PurgeAndDeleteElements();
	}
}

EBM_MP_GameRulesStates CBM_MP_GameRules::GetCurrentState( void ) const
{
	return (EBM_MP_GameRulesStates)m_nCurrentStateId.Get();
}

CBM_GameRulesStateBase *CBM_MP_GameRules::GetState( EBM_MP_GameRulesStates state ) const
{
	switch ( state )
	{
	case BM_MP_STATE_WARMUP:
		return const_cast< NetworkVar_m_StateWarmup * >( &m_StateWarmup );
	case BM_MP_STATE_ROUND:
		return const_cast< NetworkVar_m_StateRound * >( &m_StateRound );
	case BM_MP_STATE_INTERMISSION:
		return const_cast< NetworkVar_m_StateIntermission * >( &m_StateIntermission );
	default:
		return NULL;
	}
}

float CBM_MP_GameRules::GetTimeRemainingForCurrentState( void ) const
{
	if ( m_nCurrentStateId == BM_MP_STATE_ROUND && !IsGameUnderTimeLimit() )
		return -1.0f;

	CBM_GameRulesStateBase *pState = GetState( GetCurrentState() );
	if ( !pState )
		return 0.0f;

	return pState->GetRemainingTime();
}

bool CBM_MP_GameRules::IsInIntermission( void ) const
{
	CBM_GameRulesStateBase *pState = GetState( GetCurrentState() );
	if ( !pState )
		return true;

	return pState->IsInIntermission();
}

bool CBM_MP_GameRules::IsStartingNewRound( void ) const
{
	CBM_GameRulesStateBase *pState = GetState( GetCurrentState() );
	if ( !pState )
		return false;

	return pState->GetNextState() == BM_MP_STATE_ROUND;
}

bool CBM_MP_GameRules::IsGameUnderTimeLimit( void ) const
{
	return mp_timelimit.GetFloat() > FLT_EPSILON;
}

bool CBM_MP_GameRules::IsSwappingTeams( void ) const
{
	return m_bSwapTeamsOnNewRound;
}

bool CBM_MP_GameRules::ExecuteCfgFile( const char *pszFile )
{
	char szCommand[256];
	V_sprintf_safe( szCommand, "exec %s\n", pszFile );
	engine->ServerCommand( szCommand );
	return true;
}

void CBM_MP_GameRules::TriggerEndOfTheRoundAnnouncements( void )
{
	PlayerPlacements_t placements;
	GetPlayerPlacements( placements );

	for ( int i = 0; i < placements.Count(); i++ )
	{
		const playerPlacementScore_t &score = placements[i];
		if ( score.m_iPlacement >= 3 )
		{
			BlackMesaKillStreaksSystem()->FireSoundForSinglePlayer( score.m_iPlayerIndex, CBlackMesaKillStreaks::STREAK_GAME_LOSE );
		}
		else if ( score.m_bTied )
		{
			BlackMesaKillStreaksSystem()->FireSoundForSinglePlayer( score.m_iPlayerIndex, CBlackMesaKillStreaks::STREAK_GAME_DRAW );
		}
		else
		{
			switch ( score.m_iPlacement )
			{
			case 0:
				BlackMesaKillStreaksSystem()->FireSoundForSinglePlayer( score.m_iPlayerIndex, CBlackMesaKillStreaks::STREAK_PLACEMENT_FIRST );
				break;
			case 1:
				BlackMesaKillStreaksSystem()->FireSoundForSinglePlayer( score.m_iPlayerIndex, CBlackMesaKillStreaks::STREAK_PLACEMENT_SECOND );
				break;
			case 2:
				BlackMesaKillStreaksSystem()->FireSoundForSinglePlayer( score.m_iPlayerIndex, CBlackMesaKillStreaks::STREAK_PLACEMENT_THIRD );
				break;
			}
		}
	}
}

void CBM_MP_GameRules::GetPlayerPlacements( PlayerPlacements_t &placements )
{
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );
		if ( !pPlayer || !pPlayer->IsPlayer() )
			continue;

		playerPlacementScore_t score;
		score.m_iPlayerIndex = i;
		score.m_iScore = pPlayer->FragCount();
		score.m_bTied = false;
		placements.Insert( score );
	}

	if ( !placements.Count() )
		return;

	placements[0].m_iPlacement = 0;

	int iPlacement = 0;
	for ( int i = 1; i < placements.Count(); i++ )
	{
		if ( placements[i].m_iScore == placements[i - 1].m_iScore )
		{
			placements[i].m_iPlacement = iPlacement;
			placements[i].m_bTied = true;
			placements[i - 1].m_bTied = true;
		}
		else
		{
			placements[i].m_iPlacement = ++iPlacement;
		}
	}
}

static const char *s_szPreserveEnts[] =
{
	"ai_hint",
	"ai_network",
	"blackmesa_mp_gamerules",
	"blackmesa_mp_teamplay_gamerules",
	"blackmesa_viewmodel",
	"bot_roster",
	"commentary_auto",
	"director_resource",
	"env_cascade_light",
	"env_fog_controller",
	"env_soundscape",
	"env_soundscape_proxy",
	"env_soundscape_triggerable",
	"env_sprite",
	"env_lensflare",
	"env_sun",
	"env_wind",
	"func_illusionary",
	"func_precipitation",
	"func_team_wall",
	"func_wall",
	"game_player_equip",
	"game_ragdoll_manager",
	"info_ladder",
	"info_node",
	"info_node_hint",
	"info_observer_menu",
	"info_player_coop",
	"info_player_deathmatch",
	"info_player_marine",
	"info_player_scientist",
	"info_player_start",
	"info_populator",
	"info_projecteddecal",
	"info_target",
	"infodecal",
	"keyframe_ropemove_rope",
	"player",
	"player_manager",
	"point_commentary_node",
	"point_commentary_viewpoint",
	"point_viewcontrol",
	"scene_manager",
	"shadow_control",
	"sky_camera",
	"soundent",
	"team_manager",
	"trigger_soundscape",
	"viewmodel",
	"worldspawn",
	"",
};

static const char *g_szDefaultDeathmatchTeamNames[] =
{
	"unassigned",
	"spectator",
};

void CBM_MP_GameRules::CreateDefaultTeams( void )
{
	DevMsg( 1, "Creating default teams.\n" );

	for ( int i = 0; i < ARRAYSIZE( g_szDefaultDeathmatchTeamNames ); i++ )
	{
		CTeam *pTeam = static_cast< CTeam * >( CreateEntityByName( "team_manager" ) );
		pTeam->Init( g_szDefaultDeathmatchTeamNames[i], GetNumberOfTeams() );
		g_Teams.AddToTail( pTeam );
	}
}

void CBM_MP_GameRules::SetupPreservedEntList( void )
{
	for ( int i = 0; i < ARRAYSIZE( s_szPreserveEnts ) && s_szPreserveEnts[i][0]; i++ )
	{
		m_PreservedEntities.Insert( CUtlConstString( s_szPreserveEnts[i] ) );
	}
}

CBM_MP_GameRules::CBM_MP_GameRules()
{
	m_nCurrentStateId = BM_MP_STATE_NONE;
	m_pCurrentState = NULL;
	m_bFragLimitOverridden = false;
	m_nLastTimeAnnouncement = 0;
	m_pSpawningPlayer = NULL;
	m_bDropCanistersOnDeath = true;
	m_nPointsPerFrag = 1;

	m_StateWarmup.Initialize( this );
	m_StateRound.Initialize( this );
	m_StateIntermission.Initialize( this );

	SetupPreservedEntList();

	fraglimit.InstallChangeCallback( OnFragLimitCvarChanged );

	SetDefLessFunc( m_ReconnectionInfo );

	if ( !g_bPreviousTeamsInitialized )
	{
		for ( int i = 0; i < ARRAYSIZE( g_sPreviousTeams ); i++ )
		{
			g_sPreviousTeams[i].m_nSteamID = 0;
			g_sPreviousTeams[i].m_iTeam = -1;
		}
		g_bPreviousTeamsInitialized = true;
	}

	int nNextState = BM_MP_STATE_ROUND;
	m_StateWarmup.SetNextState( nNextState );
	nNextState = BM_MP_STATE_INTERMISSION;
	m_StateRound.SetNextState( nNextState );
	nNextState = BM_MP_STATE_NONE;
	m_StateIntermission.SetNextState( nNextState );

	m_bSwapTeamsOnNewRound = false;
}

void CBM_MP_GameRules::BuildSpawnPointList( void )
{
	DevMsg( 1, "Building list of spawnpoints..\n" );

	for ( CBaseEntity *pEnt = gEntList.NextEnt( NULL ); pEnt; pEnt = gEntList.NextEnt( pEnt ) )
	{
		bool bIsSpawnpoint = false;
		int iList = IsEntityASpawnpoint( pEnt, bIsSpawnpoint );
		if ( !bIsSpawnpoint || iList == -1 )
			continue;

		SSpawnPointProperties *pProperties = new SSpawnPointProperties;
		pProperties->m_pSpawnPoint = pEnt;
		pProperties->m_flLastUseTime = 0.0f;
		m_SpawnPoints[iList].AddToTail( pProperties );
	}

	for ( int i = 0; i < BM_MP_SPAWNPOINT_LISTS; i++ )
	{
		Msg( "Team %d: %d spawnpoints.\n", i, m_SpawnPoints[i].Count() );
	}
}

SSpawnPointProperties *CBM_MP_GameRules::FindSpawnSpot( const SpawnPointList_t &spawnPoints, CBasePlayer *pPlayer )
{
	if ( !spawnPoints.Count() )
	{
		m_pSpawningPlayer = NULL;
		return NULL;
	}

	SSpawnPointProperties *pBest = NULL;
	{
		CUtlPriorityQueue< SSpawnPointProperties * > validSpawnPoints( 0, 0, SpawnPointSortFunc );

		m_pSpawningPlayer = ToBlackMesaPlayer( pPlayer );

		for ( int i = 0; i < spawnPoints.Count(); i++ )
		{
			SSpawnPointProperties *pProperties = spawnPoints[i];
			if ( !pProperties || !pProperties->m_pSpawnPoint )
				continue;

			if ( IsSpawnPointValid( dynamic_cast< CInfoMultiplayerSpawn * >( pProperties->m_pSpawnPoint ), pPlayer, false ) )
			{
				validSpawnPoints.Insert( pProperties );
			}
		}

		if ( validSpawnPoints.Count() > 0 )
		{
			if ( !bm_multiplayer_balanced_spawning_enabled.GetBool() )
				return validSpawnPoints.Element( RandomInt( 0, validSpawnPoints.Count() ) );

			pBest = validSpawnPoints.ElementAtHead();
		}
	}

	m_pSpawningPlayer = NULL;

	if ( pBest )
	{
		pBest->m_flLastUseTime = gpGlobals->curtime;
	}

	return pBest;
}

void CBM_MP_GameRules::InitHUD( CBasePlayer *pPlayer )
{
	CBlackMesaPlayer *pBMPlayer = ToBlackMesaPlayer( pPlayer );
	uint64 nSteamID = pBMPlayer->GetSteamIDAsUInt64();
	if ( nSteamID )
	{
		unsigned short i = m_ReconnectionInfo.Find( nSteamID );
		if ( i != m_ReconnectionInfo.InvalidIndex() )
		{
			PlayerReconnectionInfo info = m_ReconnectionInfo[i];
			if ( bm_multiplayer_persistent_scores.GetBool() )
			{
				pBMPlayer->ResetScores();
				pBMPlayer->IncrementFragCount( (int)info.m_flFrags );
				pBMPlayer->IncrementDeathCount( (int)info.m_flDeaths );
			}

			m_ReconnectionInfo.Remove( nSteamID );
		}
	}

	BaseClass::InitHUD( pPlayer );
}

void CBM_MP_GameRules::ClientDisconnected( edict_t *pClient )
{
	if ( pClient )
	{
		CBasePlayer *pPlayer = (CBasePlayer *)CBaseEntity::Instance( pClient );
		if ( pPlayer && pPlayer->IsPlayer() )
		{
			uint64 nSteamID = pPlayer->GetSteamIDAsUInt64();
			if ( nSteamID )
			{
				PlayerReconnectionInfo info;
				info.m_flFrags = pPlayer->FragCount();
				info.m_flDeaths = pPlayer->DeathCount();
				m_ReconnectionInfo.Insert( nSteamID, info );
			}

			for ( int i = 1; i < gpGlobals->maxClients; i++ )
			{
				CBlackMesaPlayer *pOther = ToBlackMesaPlayer( UTIL_PlayerByIndex( i ) );
				if ( pOther && pOther != pPlayer && pOther->IsConnected() )
				{
					pOther->RemoveDominationIndex( static_cast< CBlackMesaPlayer * >( pPlayer ) );
				}
			}
		}
	}

	BaseClass::ClientDisconnected( pClient );
}

void CBM_MP_GameRules::Activate( void )
{
	if ( sv_gravity.GetFloat() != 800.0f )
	{
		sv_gravity.SetValue( 800 );
	}

	char szCfgFile[2048];
	V_sprintf_safe( szCfgFile, "%s.cfg\n", STRING( gpGlobals->mapname ) );

	CreateDefaultTeams();

	CBaseEntity *pEnt = NULL;
	while ( ( pEnt = gEntList.FindEntityByClassname( pEnt, "info_observer_menu" ) ) != NULL )
	{
		DispatchSpawn( pEnt );
	}

	State_Transition( BM_MP_STATE_WARMUP );
}

void CBM_MP_GameRules::OnStateEnter( EBM_MP_GameRulesStates state )
{
}

void CBM_MP_GameRules::OnStateLeave( EBM_MP_GameRulesStates state )
{
}

bool CBM_MP_Coop_GameRules::IsCoOp( void )
{
	return true;
}
#endif // !CLIENT_DLL

#ifdef CLIENT_DLL
extern bool BlackMesaGlobalShouldCollide( int collisionGroup0, int collisionGroup1 );
extern ConVar mp_timelimit;

ConVar bm_multiplayer_fall_protection( "bm_multiplayer_fall_protection", "1.5", FCVAR_GAMEDLL|FCVAR_REPLICATED );

REGISTER_GAMERULES_CLASS( CBM_MP_GameRules );

float CBM_MP_GameRules::CalcMaxSafeFallSpeed( void )
{
	if ( bm_multiplayer_fall_protection.GetFloat() > 0.0f )
		return bm_multiplayer_fall_protection.GetFloat() * PLAYER_MAX_SAFE_FALL_SPEED;

	return 0.0f;
}

bool CBM_MP_GameRules::IsConnectedUserInfoChangeAllowed( CBasePlayer *pPlayer )
{
	return true;
}

BEGIN_NETWORK_TABLE_NOBASE( CBM_MP_GameRules, DT_BM_MP_GameRules )
	RecvPropDataTable( RECVINFO_DT( m_StateWarmup ), 0, &REFERENCE_RECV_TABLE( DT_BM_GameRulesStateWarmup ) ),
	RecvPropDataTable( RECVINFO_DT( m_StateRound ), 0, &REFERENCE_RECV_TABLE( DT_BM_GameRulesStateRound ) ),
	RecvPropDataTable( RECVINFO_DT( m_StateIntermission ), 0, &REFERENCE_RECV_TABLE( DT_BM_GameRulesStateIntermission ) ),
	RecvPropInt( RECVINFO( m_nCurrentStateId ) ),
	RecvPropInt( RECVINFO( m_nFragLimit ) ),
	RecvPropBool( RECVINFO( m_bSwapTeamsOnNewRound ) ),
END_NETWORK_TABLE()

IMPLEMENT_NETWORKCLASS_ALIASED( BM_MP_GameRulesProxy, DT_BM_MP_GameRulesProxy )

void RecvProxy_BM_MP_GameRules( const RecvProp *pProp, void **pOut, void *pData, int objectID )
{
	CBM_MP_GameRules *pRules = BlackMesaMPGameRules();
	Assert( pRules );
	*pOut = pRules;
}

bool CBM_MP_GameRules::ShouldCollide( int collisionGroup0, int collisionGroup1 )
{
	return BlackMesaGlobalShouldCollide( collisionGroup0, collisionGroup1 );
}

LINK_ENTITY_TO_CLASS( blackmesa_mp_gamerules, CBM_MP_GameRulesProxy );

BEGIN_RECV_TABLE( CBM_MP_GameRulesProxy, DT_BM_MP_GameRulesProxy )
	RecvPropDataTable( "blackmesa_mp_gamerules_data", 0, 0, &REFERENCE_RECV_TABLE( DT_BM_MP_GameRules ), RecvProxy_BM_MP_GameRules ),
END_RECV_TABLE()

void CBM_MP_GameRules::ModifySentChat( char *pBuf, int iBufSize )
{
	char *pQuote = strchr( pBuf, '"' );
	if ( !pQuote )
		return;

	int nLength = ( pBuf + strlen( pBuf ) ) - pQuote;
	int nRemoved = 0;
	for ( int i = 0; i < nLength; i++ )
	{
		if ( pQuote[i] == ';' )
		{
			nRemoved++;
			continue;
		}

		pQuote[i - nRemoved] = pQuote[i];
	}

	pBuf[nLength - nRemoved] = '\0';
}

CBM_MP_GameRules::~CBM_MP_GameRules()
{
}

EBM_MP_GameRulesStates CBM_MP_GameRules::GetCurrentState( void ) const
{
	return (EBM_MP_GameRulesStates)m_nCurrentStateId.Get();
}

CBM_GameRulesStateBase *CBM_MP_GameRules::GetState( EBM_MP_GameRulesStates state ) const
{
	switch ( state )
	{
	case BM_MP_STATE_WARMUP:
		return const_cast< NetworkVar_m_StateWarmup * >( &m_StateWarmup );
	case BM_MP_STATE_ROUND:
		return const_cast< NetworkVar_m_StateRound * >( &m_StateRound );
	case BM_MP_STATE_INTERMISSION:
		return const_cast< NetworkVar_m_StateIntermission * >( &m_StateIntermission );
	default:
		return NULL;
	}
}

float CBM_MP_GameRules::GetTimeRemainingForCurrentState( void ) const
{
	if ( m_nCurrentStateId == BM_MP_STATE_ROUND )
	{
		if ( !IsGameUnderTimeLimit() )
			return 999.0f;
	}

	CBM_GameRulesStateBase *pState = GetState( GetCurrentState() );
	if ( !pState )
		return 0.0f;

	return pState->GetRemainingTime();
}

bool CBM_MP_GameRules::IsInIntermission( void ) const
{
	CBM_GameRulesStateBase *pState = GetState( GetCurrentState() );
	if ( !pState )
		return true;

	return pState->IsInIntermission();
}

bool CBM_MP_GameRules::IsStartingNewRound( void ) const
{
	CBM_GameRulesStateBase *pState = GetState( GetCurrentState() );
	if ( !pState )
		return false;

	return pState->GetNextState() == BM_MP_STATE_ROUND;
}

bool CBM_MP_GameRules::IsGameUnderTimeLimit( void ) const
{
	return mp_timelimit.GetFloat() > FLT_EPSILON;
}

bool CBM_MP_GameRules::IsSwappingTeams( void ) const
{
	return m_bSwapTeamsOnNewRound;
}

CBM_MP_GameRules::CBM_MP_GameRules()
{
	m_nCurrentStateId = BM_MP_STATE_NONE;

	int nNextState = BM_MP_STATE_ROUND;
	m_StateWarmup.SetNextState( nNextState );
	nNextState = BM_MP_STATE_INTERMISSION;
	m_StateRound.SetNextState( nNextState );
	nNextState = BM_MP_STATE_NONE;
	m_StateIntermission.SetNextState( nNextState );

	m_bSwapTeamsOnNewRound = false;
}

void CBM_MP_GameRules::GetPlayerPlacements( PlayerPlacements_t &placements )
{
	IGameResources *pResources = GameResources();

	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		playerPlacementScore_t score;
		score.m_iScore = pResources->GetPlayerScore( i );
		score.m_iPlayerIndex = i;
		score.m_bTied = false;
		placements.Insert( score );
	}

	if ( !placements.Count() )
		return;

	placements[0].m_iPlacement = 0;

	int iPlacement = 0;
	for ( int i = 1; i < placements.Count(); i++ )
	{
		if ( placements[i].m_iScore == placements[i - 1].m_iScore )
		{
			placements[i].m_iPlacement = iPlacement;
			placements[i].m_bTied = true;
			placements[i - 1].m_bTied = true;
		}
		else
		{
			placements[i].m_iPlacement = ++iPlacement;
		}
	}
}
#endif // CLIENT_DLL
