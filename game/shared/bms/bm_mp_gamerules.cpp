//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Deathmatch rules, and the base for team deathmatch and co-op: warmup, rounds and map change, spawn
//			points, scores and announcements. Gravity is forced to 800 here, singleplayer has 600 (gravityresetter.cpp).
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
#include <algorithm>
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

// Falls are safe up to 1.5 x 580 = 870 units per second, against 580 in singleplayer
ConVar bm_multiplayer_fall_protection( "bm_multiplayer_fall_protection", "1.5", FCVAR_GAMEDLL|FCVAR_REPLICATED );
// Players who reconnect during the same round get their score back
ConVar bm_multiplayer_persistent_scores( "bm_multiplayer_persistent_scores", "1", FCVAR_GAMEDLL );
// Boxes on the two spawn points being compared: green = chosen, blue = not chosen, yellow = counted as seen
ConVar bm_multiplayer_debug_spawns( "bm_multiplayer_debug_spawns", "0", FCVAR_GAMEDLL|FCVAR_CHEAT, "Display spawnpoint debug information." );
ConVar sv_preserve_teams( "sv_preserve_teams", "0", FCVAR_GAMEDLL );
ConVar bm_multiplayer_balanced_spawning_enabled( "bm_multiplayer_balanced_spawning_enabled", "1", FCVAR_GAMEDLL, "Enable balanced spawning with visual/time check on spawn selection. Set to 0 to get fully random spawns." );

struct PreviousTeam_t
{
	uint64	m_nSteamID;
	int		m_iTeam;
};

bool g_bPreviousTeamsInitialized = false;
PreviousTeam_t g_sPreviousTeams[MAX_PLAYERS];

#line 130
int CBM_MP_GameRules::GetFragLimit( void ) const
{
	return fraglimit.GetInt();
}

float CBM_MP_GameRules::CalcMaxSafeFallSpeed( void )
{
	float flProtection = MAX( bm_multiplayer_fall_protection.GetFloat(), 0.0f );
	return flProtection * PLAYER_MAX_SAFE_FALL_SPEED;
}

bool CBM_MP_GameRules::IsConnectedUserInfoChangeAllowed( CBasePlayer *pPlayer )
{
	return true;
}

void CBM_MP_GameRules::Precache( void )
{
	CBlackMesaPlayer::m_bBlackMesaPlayerNeedsPrecache = true;
}

const char *CBM_MP_GameRules::GetGameDescription( void )
{
	return "Black Mesa: Deathmatch";
}

bool CBM_MP_GameRules::CheckFragLimitReached( CBlackMesaPlayer *pPlayer )
{
	if ( pPlayer )
		return pPlayer->FragCount() >= GetFragLimit();

	return false;
}

void CBM_MP_GameRules::LevelInitPostEntity( void )
{
	BuildSpawnPointList();
}

int CBM_MP_GameRules::GetFallbackSpawnpointTeam( CBlackMesaPlayer *pPlayer )
{
	return -1;
}

// Maps can change this with a game_mp_gamerules entity (SetPointsPerFrag)
int CBM_MP_GameRules::IPointsForKill( CBasePlayer *pAttacker, CBasePlayer *pKilled )
{
	return m_nPointsPerFrag;
}

// Empty, so teams never swap sides, whatever SetTeamSwapOnNewRound says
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
		EBM_MP_GameRulesStates nextState = (EBM_MP_GameRulesStates)m_pCurrentState->GetNextState();
		State_Transition( nextState );
	}
}

void CBM_MP_GameRules::CreateStandardEntities( void )
{
	CGameRules::CreateStandardEntities();

	CBaseEntity::Create( "blackmesa_mp_gamerules", vec3_origin, vec3_angle );
}

// Puts the map back to how it started: removes all entities and spawns them again. Entities listed in
// s_szPreserveEnts survive, so add your own class there if it has to last for more than one round.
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
	if ( !pPlayer )
		return false;

	return pPlayer->GetTeamNumber() == TEAM_UNASSIGNED;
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

// New players: bots play at once, people get the join menu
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
			engine->ClientCommand( pPlayer->edict(), "spawnchooseteam" );
			iTeam = TEAM_SPECTATOR;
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

	CBasePlayer *pAttacker = ToBasePlayer( info.GetAttacker() );
	if ( pAttacker && GetFragLimit() && CheckFragLimitReached( static_cast< CBlackMesaPlayer * >( pAttacker ) ) )
	{
		OnFragLimitReached();
	}
#line 322
}

// Prefers the spawn point that no player sees, otherwise the one that was used longest ago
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

	if ( bFirstSeen && !bSecondSeen )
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
	pPlayer->EquipSuit( true );

	CBlackMesaPlayer *pBMPlayer = ToBlackMesaPlayer( pPlayer );
	if ( !pBMPlayer )
		return;

	if ( !pBMPlayer->UsesSpawnpointWeapons() )
		pBMPlayer->GiveDefaultItems();
#line 378
}

void CBM_MP_GameRules::ResetPlayerScores( void )
{
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBlackMesaPlayer *pPlayer = ToBlackMesaPlayer( UTIL_PlayerByIndex( i ) );
		if ( pPlayer )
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
		CBlackMesaPlayer *pPlayer = ToBlackMesaPlayer( UTIL_PlayerByIndex( i ) );
		if ( pPlayer )
		{
			if ( !pPlayer->IsReadyToPlay() )
			{
				if ( pPlayer->ShouldGainInstantSpawn() )
					pPlayer->AllowInstantSpawn();
			}
			else
			{
				pPlayer->ForceRespawn();
				pPlayer->RemoveLongJump();
			}
		}
	}
#line 425
}

bool CBM_MP_GameRules::ClientCommand( CBaseEntity *pEdict, const CCommand &args )
{
	bool bHandled = false;
	if ( !BaseClass::ClientCommand( pEdict, args ) )
	{
		CBlackMesaPlayer *pPlayer = static_cast< CBlackMesaPlayer * >( pEdict );
		if ( pPlayer && pPlayer->ClientCommand( args ) )
			bHandled = true;
	}
	else
	{
		bHandled = true;
	}

	return bHandled;
#line 440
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

	return tr.fraction == 1.0f && tr.allsolid != true && tr.startsolid != true;
}

// Nothing calls this. The real limit is always mp_fraglimit.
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
	int nTeam = -1;
	if ( pEntity && pEntity->ClassMatches( "info_player_deathmatch" ) )
	{
		nTeam = 0;
		bIsSpawnpoint = true;
	}

	return nTeam;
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
		m_nCurrentStateId.Set( newState );
		m_pCurrentState->OnStateEnter();
		OnStateEnter( (EBM_MP_GameRulesStates)m_nCurrentStateId.Get() );
	}
}

void CBM_MP_GameRules::OnFragLimitChanged( void )
{
	m_nFragLimit = (std::max)( 0, fraglimit.GetInt() );
#line 548
}

void CBM_MP_GameRules::SetTeamSwapOnNewRound( bool bSwap )
{
	m_bSwapTeamsOnNewRound = bSwap;
}

CBaseEntity *CBM_MP_GameRules::GetPlayerSpawnSpot( CBasePlayer *pPlayer )
{
	int iTeam = pPlayer->GetTeamNumber();
	int iFallbackTeam = GetFallbackSpawnpointTeam( ToBlackMesaPlayer( pPlayer ) );

	SSpawnPointProperties *pProperties = NULL;
	if ( m_SpawnPoints[iTeam].Count() > 0 )
	{
		pProperties = FindSpawnSpot( m_SpawnPoints[iTeam], pPlayer );
	}
	else if ( iFallbackTeam > -1 )
	{
		if ( m_SpawnPoints[iFallbackTeam].Count() > 0 )
		{
			pProperties = FindSpawnSpot( m_SpawnPoints[iFallbackTeam], pPlayer );
		}
		else
		{
			DevMsg( 1, "Could not find spawnpoint for player %s!\n", pPlayer->GetPlayerName() );
			return NULL;
		}
	}
	else
	{
		return NULL;
	}

	if ( pProperties )
	{
		CInfoMultiplayerSpawn *pSpawn = dynamic_cast< CInfoMultiplayerSpawn * >( pProperties->m_pSpawnPoint );
		if ( pSpawn )
		{
			pPlayer->SetLocalOrigin( pSpawn->GetAbsOrigin() + Vector( 0, 0, 1 ) );
			pPlayer->SetAbsVelocity( vec3_origin );
			pPlayer->SetLocalAngles( pSpawn->GetLocalAngles() );
			pPlayer->m_Local.m_vecPunchAngle = vec3_angle;
			pPlayer->m_Local.m_vecPunchAngleVel = vec3_angle;
			pPlayer->SnapEyeAngles( pSpawn->GetLocalAngles() );

			pSpawn->OnPlayerSpawned( ToBlackMesaPlayer( pPlayer ) );
		}

		return pProperties->m_pSpawnPoint;
	}

	return NULL;
#line 601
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

REGISTER_GAMERULES_CLASS( CBM_MP_GameRules );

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

void OnFragLimitCvarChanged( IConVar *pConVar, const char *pszOldValue, float flOldValue )
{
	CBM_MP_GameRules *pRules = BlackMesaMPGameRules();
	if ( pRules )
	{
		pRules->OnFragLimitChanged();
	}
}

// Meant to be true when a player can see the spot. The facing test is the wrong way round, though: it counts
// players who look away from it.
bool CBM_MP_GameRules::ArePlayersInSpawnPointPVS( CBaseEntity *pSpot )
{
	CBaseEntity *pEnt = NULL;
	while ( ( pEnt = UTIL_EntitiesInPVS( pSpot, pEnt ) ) != NULL )
	{
		if ( !pEnt->IsPlayer() )
			continue;

		CBasePlayer *pPlayer = ToBasePlayer( pEnt );
		if ( pPlayer )
		{
			QAngle angEye = pPlayer->EyeAngles();
			Vector vecForward;
			AngleVectors( angEye, &vecForward );

			Vector vecToSpot = pSpot->GetAbsOrigin() - pPlayer->GetAbsOrigin();
			vecToSpot.NormalizeInPlace();
			vecForward.NormalizeInPlace();
			if ( vecToSpot.Dot( vecForward ) <= 0.0f )
				return true;
		}
#line 678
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

	if ( IsInIntermission() )
		return false;

	if ( pPlayer->GetTeamNumber() == TEAM_INVALID || pPlayer->GetTeamNumber() == TEAM_SPECTATOR )
		return false;

	return BaseClass::FPlayerCanRespawn( pPlayer );
}

void CBM_MP_GameRules::OnFragLimitReached( void )
{
	if ( GetCurrentState() != BM_MP_STATE_ROUND || IsInIntermission() )
		return;

	State_Transition( (EBM_MP_GameRulesStates)m_pCurrentState->GetNextState() );
#line 713
}

// Spoken at 15, 10, 5 and 1 minutes, 30 and 10 seconds, and 5 to 1
void CBM_MP_GameRules::UpdateTimeAnnouncements( void )
{
	if ( !m_pCurrentState )
		return;

	int nTimeLeft = (int)GetTimeRemainingForCurrentState();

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
}





EBM_MP_GameRulesStates CBM_MP_GameRules::GetCurrentState( void ) const
{
	return (EBM_MP_GameRulesStates)m_nCurrentStateId.Get();
}

CBM_GameRulesStateBase *CBM_MP_GameRules::GetState( EBM_MP_GameRulesStates state ) const
{
	CBM_GameRulesStateBase *pState = NULL;
	switch ( state )
	{
	case BM_MP_STATE_WARMUP:
		pState = const_cast< NetworkVar_m_StateWarmup * >( &m_StateWarmup );
		break;
	case BM_MP_STATE_ROUND:
		pState = const_cast< NetworkVar_m_StateRound * >( &m_StateRound );
		break;
	case BM_MP_STATE_INTERMISSION:
		pState = const_cast< NetworkVar_m_StateIntermission * >( &m_StateIntermission );
		break;
	}
	return pState;
}

// In seconds. 999 when there is no time limit.
float CBM_MP_GameRules::GetTimeRemainingForCurrentState( void ) const
{
	if ( m_nCurrentStateId == BM_MP_STATE_ROUND )
	{
		if ( !IsGameUnderTimeLimit() )
			return 999.0f;
	}

	CBM_GameRulesStateBase *pState = GetState( GetCurrentState() );
	if ( pState )
		return pState->GetRemainingTime();

	return 0.0f;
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
	if ( pState )
		return pState->GetNextState() == BM_MP_STATE_ROUND;

	return false;
}

bool CBM_MP_GameRules::IsGameUnderTimeLimit( void ) const
{
	return mp_timelimit.GetFloat() > FLT_EPSILON;
}

bool CBM_MP_GameRules::IsSwappingTeams( void ) const
{
	return m_bSwapTeamsOnNewRound;
}

// Nothing calls this, so there are no per-map cfg files
bool CBM_MP_GameRules::ExecuteCfgFile( const char *pszFile )
{
	char szCommand[256];
	V_sprintf_safe( szCommand, "exec %s\n", pszFile );
	engine->ServerCommand( szCommand );
	return true;
}

// Fourth place and lower hears the "lose" sound, a tie the "draw" sound
void CBM_MP_GameRules::TriggerEndOfTheRoundAnnouncements( void )
{
	PlayerPlacements_t placements;
	GetPlayerPlacements( placements );

	for ( int i = 0; i < placements.Count(); i++ )
	{
		const playerPlacementScore_t &score = placements[i];
		if ( score.m_iPlacement > 2 )
		{
			BlackMesaKillStreaksSystem()->FireSoundForSinglePlayer( score.m_iPlayerIndex, CBlackMesaKillStreaks::STREAK_GAME_LOSE );
		}
		else if ( score.m_bTied == true )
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

	int iPlacement = 0;
	placements[0].m_iPlacement = iPlacement;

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

	for ( int i = 0; i < (int)ARRAYSIZE( g_szDefaultDeathmatchTeamNames ); i++ )
	{
		CTeam *pTeam = static_cast< CTeam * >( CreateEntityByName( "team_manager" ) );
		pTeam->Init( g_szDefaultDeathmatchTeamNames[i], GetNumberOfTeams() );
		g_Teams.AddToTail( pTeam );
	}
}

void CBM_MP_GameRules::SetupPreservedEntList( void )
{
	for ( int i = 0; i < (int)ARRAYSIZE( s_szPreserveEnts ); ++i )
	{
		const char *pszName = s_szPreserveEnts[i];
		if ( !pszName[0] )
			break;

		m_PreservedEntities.Insert( CUtlConstString( pszName ) );
	}
#line 1026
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

// With bm_multiplayer_balanced_spawning_enabled 0 the random pick below can be one past the end of the list
SSpawnPointProperties *CBM_MP_GameRules::FindSpawnSpot( const SpawnPointList_t &spawnPoints, CBasePlayer *pPlayer )
{
	SSpawnPointProperties *pBest = NULL;
	if ( spawnPoints.Count() > 0 )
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
			if ( bm_multiplayer_balanced_spawning_enabled.GetBool() )
			{
				pBest = validSpawnPoints.ElementAtHead();
			}
			else
			{
				return validSpawnPoints.Element( RandomInt( 0, validSpawnPoints.Count() ) );
			}
		}
	}

	m_pSpawningPlayer = NULL;

	if ( pBest )
	{
		pBest->m_flLastUseTime = gpGlobals->curtime;
	}

	return pBest;
#line 1128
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
				info.m_flDeaths = pPlayer->DeathCount();
				info.m_flFrags = pPlayer->FragCount();
				m_ReconnectionInfo.Insert( nSteamID, info );
			}

			for ( int i = 1; i < gpGlobals->maxClients; i++ )
			{
				CBlackMesaPlayer *pOther = ToBlackMesaPlayer( UTIL_PlayerByIndex( i ) );
				if ( pPlayer != pOther && pOther && pOther->IsConnected() )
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


	for ( CBaseEntity *pEnt = gEntList.FindEntityByClassname( NULL, "info_observer_menu" ); pEnt; pEnt = gEntList.FindEntityByClassname( pEnt, "info_observer_menu" ) )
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
#endif // !CLIENT_DLL

#ifdef CLIENT_DLL
extern bool BlackMesaGlobalShouldCollide( int collisionGroup0, int collisionGroup1 );
extern ConVar mp_timelimit;

ConVar bm_multiplayer_fall_protection( "bm_multiplayer_fall_protection", "1.5", FCVAR_GAMEDLL|FCVAR_REPLICATED );

REGISTER_GAMERULES_CLASS( CBM_MP_GameRules );

float CBM_MP_GameRules::CalcMaxSafeFallSpeed( void )
{
	float flProtection = MAX( bm_multiplayer_fall_protection.GetFloat(), 0.0f );
	return flProtection * PLAYER_MAX_SAFE_FALL_SPEED;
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
	char *pQuote = V_strstr( pBuf, "\"" );
	if ( !pQuote )
		return;

	int nLength = ( pBuf + strlen( pBuf ) ) - pQuote;
	int nRemoved = 0;
	for ( int i = 0; i < nLength; i++ )
	{
		if ( pQuote[i] != ';' )
		{
			pQuote[i - nRemoved] = pQuote[i];
		}
		else
		{
			nRemoved++;
		}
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
	if ( pState )
		return pState->GetRemainingTime();

	return 0.0f;
}

bool CBM_MP_GameRules::IsInIntermission( void ) const
{
	CBM_GameRulesStateBase *pState = GetState( GetCurrentState() );
	if ( pState )
		return pState->IsInIntermission();

	return true;
}

bool CBM_MP_GameRules::IsStartingNewRound( void ) const
{
	CBM_GameRulesStateBase *pState = GetState( GetCurrentState() );
	if ( pState )
		return pState->GetNextState() == BM_MP_STATE_ROUND;

	return false;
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
