//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Team deathmatch: marines (team 2) against scientists (team 3). Player models are forced per team, and
//			the team colours come from cfg/teamplay_colors.txt, looked up by team name.
//
//=============================================================================//

#include "cbase.h"
#include <algorithm>
#ifndef CLIENT_DLL
#include "bm_mp_teamplay_gamerules.h"
#include "bms_player.h"
#include "bms_shareddefs.h"
#include "bm_killstreak_announcer.h"
#include "team.h"
#include "filesystem.h"
#include "KeyValues.h"
#endif
#ifdef CLIENT_DLL
#include "bm_mp_teamplay_gamerules.h"
#include "c_team.h"
#include "filesystem.h"
#include "KeyValues.h"
#endif
#line 17
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"
#ifndef CLIENT_DLL
#define TEAM_MARINES	2
#define TEAM_SCIENTISTS	3

extern ConVar friendlyfire;
extern ConVar teamlist;

ConVar mp_teamplay_ff_penalty( "mp_teamplay_ff_penalty", "1", FCVAR_NOTIFY, "If set to 1, will penalize players who kill members of their own team." );

REGISTER_GAMERULES_CLASS( CBM_MP_Teamplay_GameRules );

bool CBM_MP_Teamplay_GameRules::IsTeamplay( void )
{
	return true;
}

const char *CBM_MP_Teamplay_GameRules::GetGameDescription( void )
{
	return "Black Mesa: Team Deathmatch";
}

// Always allowed, so the "Team is full" message never appears
bool CBM_MP_Teamplay_GameRules::ShouldBlockTeamChange( int iOldTeam, int iNewTeam ) const
{
	return false;
}

BEGIN_NETWORK_TABLE_NOBASE( CBM_MP_Teamplay_GameRules, DT_BM_MP_Teamplay_GameRules )
	SendPropDataTable( "baseclass", 0, &REFERENCE_SEND_TABLE( DT_BM_MP_GameRules ), SendProxy_DataTableToDataTable ),
END_NETWORK_TABLE()

IMPLEMENT_NETWORKCLASS_ALIASED( BM_MP_Teamplay_GameRulesProxy, DT_BM_MP_Teamplay_GameRulesProxy )

LINK_ENTITY_TO_CLASS( blackmesa_mp_teamplay_gamerules, CBM_MP_Teamplay_GameRulesProxy );

void CBM_MP_Teamplay_GameRulesProxy::Activate( void )
{
	BlackMesaMPTeamplayGameRules()->Activate();
	BaseClass::Activate();
}

// Nothing calls this
int CBM_MP_Teamplay_GameRules::GetHighestScoringTeam( void ) const
{
	CTeam *pHighest = GetGlobalTeam( TEAM_MARINES );
	for ( int i = TEAM_MARINES; i < 4; i++ )
	{
		CTeam *pTeam = GetGlobalTeam( i );
		if ( pTeam->GetScore() > pHighest->GetScore() )
		{
			pHighest = pTeam;
		}
	}

	if ( pHighest )
		return pHighest->GetTeamNumber();

	return -1;
}

int CBM_MP_Teamplay_GameRules::GetTeamWithFewestPlayers( void ) const
{
	int iTeam = TEAM_MARINES;
	int iFewestPlayers = INT_MAX;

	for ( int i = TEAM_MARINES; i < GetNumberOfTeams(); i++ )
	{
		CTeam *pTeam = GetGlobalTeam( i );
		if ( pTeam->GetNumPlayers() < iFewestPlayers )
		{
			iFewestPlayers = pTeam->GetNumPlayers();
			iTeam = i;
		}
	}

	return iTeam;
}

bool CBM_MP_Teamplay_GameRules::ShouldCreateRagdoll( CBasePlayer *pPlayer ) const
{
	if ( !pPlayer )
		return false;

	return pPlayer->GetTeamNumber() == TEAM_MARINES || pPlayer->GetTeamNumber() == TEAM_SCIENTISTS;
}

const char *CBM_MP_Teamplay_GameRules::GetChatFormat( bool bTeamOnly, CBasePlayer *pPlayer )
{
	if ( !pPlayer )
		return NULL;

	const char *pszFormat = NULL;

	if ( bTeamOnly == true )
	{
		if ( pPlayer->GetTeamNumber() == TEAM_MARINES )
		{
			pszFormat = ( pPlayer->m_lifeState == LIFE_ALIVE ) ? "BMS_Chat_HGRUNT" : "BMS_Chat_HGRUNT_Dead";
		}
		else if ( pPlayer->GetTeamNumber() == TEAM_SCIENTISTS )
		{
			pszFormat = ( pPlayer->m_lifeState == LIFE_ALIVE ) ? "BMS_Chat_SCIENTIST" : "BMS_Chat_SCIENTIST_Dead";
		}
		else if ( pPlayer->GetTeamNumber() == TEAM_SPECTATOR )
		{
			pszFormat = "BMS_Chat_Spec";
		}
	}
	else
	{
		if ( pPlayer->m_lifeState == LIFE_ALIVE )
		{
			pszFormat = "BMS_Chat_All";
		}
		else
		{
			pszFormat = ( pPlayer->GetTeamNumber() != TEAM_SPECTATOR ) ? "BMS_Chat_AllDead" : "BMS_Chat_AllSpec";
		}
	}

	return pszFormat;
}

// Friendly fire is off unless mp_friendlyfire is 1. You can always hurt yourself.
bool CBM_MP_Teamplay_GameRules::FPlayerCanTakeDamage( CBasePlayer *pPlayer, CBaseEntity *pAttacker, const CTakeDamageInfo &info )
{
	if ( pAttacker && PlayerRelationship( pPlayer, pAttacker ) == GR_TEAMMATE && !info.IsForceFriendlyFire() )
	{
		// my teammate hit me.
		if ( ( friendlyfire.GetInt() == 0 ) && ( pAttacker != pPlayer ) )
		{
			// friendly fire is off, and this hit came from someone other than myself,  then don't get hurt
			return false;
		}
	}

	return BaseClass::FPlayerCanTakeDamage( pPlayer, pAttacker, info );
}

void CBM_MP_Teamplay_GameRules::OnForceWin( int iWinningTeam )
{
	m_iForcedWinningTeam = iWinningTeam;

	if ( GetCurrentState() == BM_MP_STATE_ROUND )
	{
		State_Transition( BM_MP_STATE_INTERMISSION );
	}
}

void CBM_MP_Teamplay_GameRules::TriggerEndOfTheRoundAnnouncements( void )
{
	if ( m_iForcedWinningTeam != 0 )
	{
		if ( m_iForcedWinningTeam == TEAM_MARINES )
		{
			BlackMesaKillStreaksSystem()->FireTeamSound( TEAM_MARINES, CBlackMesaKillStreaks::STREAK_GAME_WIN );
			BlackMesaKillStreaksSystem()->FireTeamSound( TEAM_SCIENTISTS, CBlackMesaKillStreaks::STREAK_GAME_LOSE );
		}

		if ( m_iForcedWinningTeam == TEAM_SCIENTISTS )
		{
			BlackMesaKillStreaksSystem()->FireTeamSound( TEAM_MARINES, CBlackMesaKillStreaks::STREAK_GAME_LOSE );
			BlackMesaKillStreaksSystem()->FireTeamSound( TEAM_SCIENTISTS, CBlackMesaKillStreaks::STREAK_GAME_WIN );
		}

		m_iForcedWinningTeam = 0;
		return;
	}

	int iMarinesScore = GetGlobalTeam( TEAM_MARINES )->GetScore();
	int iScientistsScore = GetGlobalTeam( TEAM_SCIENTISTS )->GetScore();

	if ( iMarinesScore == iScientistsScore )
	{
		BlackMesaKillStreaksSystem()->FireTeamSound( TEAM_MARINES, CBlackMesaKillStreaks::STREAK_GAME_DRAW );
		BlackMesaKillStreaksSystem()->FireTeamSound( TEAM_SCIENTISTS, CBlackMesaKillStreaks::STREAK_GAME_DRAW );
	}
	else if ( iMarinesScore > iScientistsScore )
	{
		BlackMesaKillStreaksSystem()->FireTeamSound( TEAM_MARINES, CBlackMesaKillStreaks::STREAK_GAME_WIN );
		BlackMesaKillStreaksSystem()->FireTeamSound( TEAM_SCIENTISTS, CBlackMesaKillStreaks::STREAK_GAME_LOSE );
	}
	else
	{
		BlackMesaKillStreaksSystem()->FireTeamSound( TEAM_MARINES, CBlackMesaKillStreaks::STREAK_GAME_LOSE );
		BlackMesaKillStreaksSystem()->FireTeamSound( TEAM_SCIENTISTS, CBlackMesaKillStreaks::STREAK_GAME_WIN );
	}
}

int CBM_MP_Teamplay_GameRules::PlayerRelationship( CBaseEntity *pPlayer, CBaseEntity *pTarget )
{
	if ( pPlayer && pTarget )
		return ( pPlayer->GetTeamNumber() == pTarget->GetTeamNumber() ) ? GR_TEAMMATE : GR_ENEMY;

	return BaseClass::PlayerRelationship( pPlayer, pTarget );
}

const char *CBM_MP_Teamplay_GameRules::GetChatPrefix( bool bTeamOnly, CBasePlayer *pPlayer )
{
	const char *pszPrefix = NULL;
	if ( !pPlayer )
	{
		pszPrefix = "";
	}
	else if ( bTeamOnly == true )
	{
		if ( pPlayer->GetTeamNumber() == TEAM_MARINES )
			pszPrefix = ( pPlayer->m_lifeState == LIFE_ALIVE ) ? "(Marine)" : "*DEAD*(Marine)";
		else if ( pPlayer->GetTeamNumber() == TEAM_SCIENTISTS )
			pszPrefix = ( pPlayer->m_lifeState == LIFE_ALIVE ) ? "(Scientist)" : "*DEAD*(Scientist)";
		else if ( pPlayer->GetTeamNumber() == TEAM_SPECTATOR )
			pszPrefix = "(Spectator)";
	}
	else if ( pPlayer->m_lifeState == LIFE_ALIVE )
	{
		pszPrefix = "";
	}
	else
	{
		pszPrefix = ( pPlayer->GetTeamNumber() != TEAM_SPECTATOR ) ? "*DEAD*" : "*SPEC*";
	}

	return pszPrefix;
}

void *SendProxy_BM_MP_Teamplay_GameRules( const SendProp *pProp, const void *pStructBase, const void *pData, CSendProxyRecipients *pRecipients, int objectID )
{
	CBM_MP_Teamplay_GameRules *pRules = BlackMesaMPTeamplayGameRules();
	Assert( pRules );
	if ( pRecipients )
	{
		pRecipients->SetAllRecipients();
	}
	return pRules;
}

BEGIN_SEND_TABLE( CBM_MP_Teamplay_GameRulesProxy, DT_BM_MP_Teamplay_GameRulesProxy )
	SendPropDataTable( "blackmesa_mp_teamplay_gamerules_data", 0, &REFERENCE_SEND_TABLE( DT_BM_MP_Teamplay_GameRules ), SendProxy_BM_MP_Teamplay_GameRules ),
END_SEND_TABLE()

// The facing test is the wrong way round here too, see CBM_MP_GameRules::ArePlayersInSpawnPointPVS
bool CBM_MP_Teamplay_GameRules::ArePlayersInSpawnPointPVS( CBaseEntity *pSpot )
{
	CBaseEntity *pEnt = NULL;
	while ( ( pEnt = UTIL_EntitiesInPVS( pSpot, pEnt ) ) != NULL )
	{
		if ( pEnt->IsPlayer() )
		{
			CBasePlayer *pPlayer = ToBasePlayer( pEnt );
			if ( pPlayer && pPlayer->GetTeamNumber() != m_pSpawningPlayer->GetTeamNumber() )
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
		}
	}

	return false;
#line 286
}

CBM_MP_Teamplay_GameRules::~CBM_MP_Teamplay_GameRules()
{
}

bool CBM_MP_Teamplay_GameRules::GetTeamColor( int iTeam, Color &color ) const
{
	bool bFound = false;
	int iIndex = m_TeamColors.Find( iTeam );
	if ( iIndex != m_TeamColors.InvalidIndex() )
	{
		color = m_TeamColors[iIndex].m_HudColor;
		bFound = true;
	}
	else
	{
		DevWarning( 1, "Could not find HUD color for team %d.\n", iTeam );
	}

	return bFound;
}

CBM_MP_Teamplay_GameRules::CBM_MP_Teamplay_GameRules()
{
	SetDefLessFunc( m_TeamColors );
	m_iForcedWinningTeam = 0;
}

bool CBM_MP_Teamplay_GameRules::GetOverrideColors( int iPlayer, color32 (&colors)[3] ) const
{
	bool bFound = false;
	unsigned short iIndex = m_TeamColors.Find( iPlayer );
	if ( iIndex != m_TeamColors.InvalidIndex() )
	{
		const CBMTeamColors &teamColors = m_TeamColors[iIndex];

		CUtlVector< const Color * > overrideColors;
		overrideColors.AddToTail( &teamColors.m_OverrideColor1 );
		overrideColors.AddToTail( &teamColors.m_OverrideColor2 );
		overrideColors.AddToTail( &teamColors.m_OverrideColor3 );

		for ( int i = 0; i < overrideColors.Count(); i++ )
		{
			const Color &clr = *overrideColors[i];
			colors[i].r = clr.r();
			colors[i].g = clr.g();
			colors[i].b = clr.b();
			colors[i].a = clr.a();
		}

		bFound = true;
	}
	else
	{
		DevWarning( 1, "GetOverrideColors() called with invalid team %d!\n", iPlayer );
	}

	return bFound;
}

CCopyableUtlVector< SBodygroupOverride > CBM_MP_Teamplay_GameRules::GetOverrideBodyGroups( const char *pszCharacter, int iTeam ) const
{
	CCopyableUtlVector< SBodygroupOverride > overrides;

	if ( iTeam == TEAM_MARINES )
	{
		SBodygroupOverride head;
		head.m_iszBodygroup = AllocPooledString( "head" );
		head.m_nValue = 2;
		overrides.AddToTail( head );
		SBodygroupOverride gloves;
		gloves.m_iszBodygroup = AllocPooledString( "gloves" );
		gloves.m_nValue = 1;
		overrides.AddToTail( gloves );
		SBodygroupOverride holster;
		holster.m_iszBodygroup = AllocPooledString( "holster" );
		holster.m_nValue = 1;
		overrides.AddToTail( holster );
		SBodygroupOverride packsChest;
		packsChest.m_iszBodygroup = AllocPooledString( "packs_chest" );
		packsChest.m_nValue = 1;
		overrides.AddToTail( packsChest );
		SBodygroupOverride packsChest2;
		packsChest2.m_iszBodygroup = AllocPooledString( "packs_chest" );
		packsChest2.m_nValue = 1;
		overrides.AddToTail( packsChest2 );
		SBodygroupOverride packsThigh;
		packsThigh.m_iszBodygroup = AllocPooledString( "packs_thigh" );
		packsThigh.m_nValue = 1;
		overrides.AddToTail( packsThigh );
	}

	return overrides;
}

// Team names come from mp_teamlist. Its last character is cut off, so it has to end with a semicolon.
void CBM_MP_Teamplay_GameRules::CreateTeams( void )
{
	const char *pszTeamList = teamlist.GetString();
	int nLength = strlen( pszTeamList );
	char *pszTeams = new char[nLength];
	V_strncpy( pszTeams, pszTeamList, nLength );

	for ( char *pszTeam = strtok( pszTeams, ";" ); pszTeam; pszTeam = strtok( NULL, ";" ) )
	{
		CTeam *pTeam = static_cast< CTeam * >( CreateEntityByName( "team_manager" ) );
		pTeam->Init( pszTeam, GetNumberOfTeams() );
		g_Teams.AddToTail( pTeam );
	}

	delete [] pszTeams;
}

bool CBM_MP_Teamplay_GameRules::ReadInTeamColors( void )
{
	bool bResult = true;
	KeyValues *pKV = new KeyValues( "TeamColors" );

	if ( pKV->LoadFromFile( filesystem, "cfg/teamplay_colors.txt", "GAME", true ) )
	{
		for ( int i = 0; i < 4; i++ )
		{
			CTeam *pTeam = GetGlobalTeam( i );
			if ( !pTeam )
			{
				Warning( "Invalid team object for team %d.\n", i );
				bResult = false;
				break;
			}

			const char *pszTeamName = pTeam->GetName();
			if ( !pszTeamName )
			{
				Warning( "Invalid team name for team %d.\n", i );
				bResult = false;
				break;
			}

			KeyValues *pTeamKV = pKV->FindKey( pszTeamName );
			if ( !pTeamKV )
			{
				Warning( "No team color set found for team %s.\n", (const char *)pTeamKV );
				bResult = false;
				break;
			}

			KeyValues *pHudColor = pTeamKV->FindKey( "hud_color" );
			KeyValues *pOverrideColor1 = pTeamKV->FindKey( "override_color1" );
			KeyValues *pOverrideColor2 = pTeamKV->FindKey( "override_color2" );
			KeyValues *pOverrideColor3 = pTeamKV->FindKey( "override_color3" );

			CBMTeamColors teamColors;

			if ( pHudColor )
				teamColors.m_HudColor = pHudColor->GetColor();
			else
				Warning( "Invalid HUD color for team %s.\n", pszTeamName );

			if ( pOverrideColor1 )
				teamColors.m_OverrideColor1 = pOverrideColor1->GetColor();
			else
				Warning( "Invalid override color #1 for team %s.\n", pszTeamName );

			if ( pOverrideColor2 )
				teamColors.m_OverrideColor2 = pOverrideColor2->GetColor();
			else
				Warning( "Invalid override color #2 for team %s.\n", pszTeamName );

			if ( pOverrideColor3 )
				teamColors.m_OverrideColor3 = pOverrideColor3->GetColor();
			else
				Warning( "Invalid override color #3 for team %s.\n", pszTeamName );

			teamColors.m_iTeam = i;
			m_TeamColors.Insert( i, teamColors );

			DevMsg( 1, "Added color set for team %s.\n", pszTeamName );
		}
	}

	pKV->deleteThis();
	return bResult;
}

void CBM_MP_Teamplay_GameRules::LevelInitPostEntity( void )
{
	ReadInTeamColors();
	BaseClass::LevelInitPostEntity();
}

void CBM_MP_Teamplay_GameRules::Activate( void )
{
	BaseClass::Activate();
	CreateTeams();
}

void CBM_MP_Teamplay_GameRules::Think( void )
{
	BaseClass::Think();
}

void CBM_MP_Teamplay_GameRules::Precache( void )
{
	BaseClass::Precache();
}

void CBM_MP_Teamplay_GameRules::LevelShutdownPostEntity( void )
{
	BaseClass::LevelShutdownPostEntity();

	for ( short i = TEAM_MARINES; i <= TEAM_SCIENTISTS; i++ )
	{
		m_SpawnPoints[i].PurgeAndDeleteElements();
	}
}

int CBM_MP_Teamplay_GameRules::IsEntityASpawnpoint( CBaseEntity *pEntity, bool &bIsSpawnpoint )
{
	int iTeam = -1;
	if ( pEntity )
	{
		if ( pEntity->ClassMatches( "info_player_scientist" ) )
		{
			iTeam = TEAM_SCIENTISTS;
			bIsSpawnpoint = true;
		}
		else if ( pEntity->ClassMatches( "info_player_marine" ) )
		{
			iTeam = TEAM_MARINES;
			bIsSpawnpoint = true;
		}
		else
		{
			iTeam = BaseClass::IsEntityASpawnpoint( pEntity, bIsSpawnpoint );
		}
	}

	return iTeam;
}

// Marines are always mp_marine and scientists mp_scientist_hev, whatever character the player chose
const char *CBM_MP_Teamplay_GameRules::GetOverrideCharacter( const char *pszCharacter, int iTeam ) const
{
	switch ( iTeam )
	{
	case TEAM_MARINES:
		return "mp_marine";
	case TEAM_SCIENTISTS:
		return "mp_scientist_hev";
	}

	return BaseClass::GetOverrideCharacter( pszCharacter, iTeam );
}

bool CBM_MP_Teamplay_GameRules::FPlayerCanRespawn( CBasePlayer *pPlayer )
{
	if ( pPlayer->GetTeamNumber() <= TEAM_SPECTATOR )
		return false;

	return BaseClass::FPlayerCanRespawn( pPlayer );
}

// Killing a team mate costs a point (mp_teamplay_ff_penalty 1)
int CBM_MP_Teamplay_GameRules::IPointsForKill( CBasePlayer *pAttacker, CBasePlayer *pKilled )
{
	if ( PlayerRelationship( pAttacker, pKilled ) == GR_TEAMMATE && mp_teamplay_ff_penalty.GetBool() )
		return -1;

	return BaseClass::IPointsForKill( pAttacker, pKilled );
}

// Counts the score of the whole team
bool CBM_MP_Teamplay_GameRules::CheckFragLimitReached( CBlackMesaPlayer *pPlayer )
{
	if ( pPlayer )
	{
		CTeam *pTeam = pPlayer->GetTeam();
		if ( pTeam )
			return pTeam->GetScore() >= GetFragLimit();
	}

	return BaseClass::CheckFragLimitReached( pPlayer );
}

void CBM_MP_Teamplay_GameRules::PlayerKilled( CBasePlayer *pVictim, const CTakeDamageInfo &info )
{
	CBaseEntity *pInflictor = info.GetInflictor();
	CBaseEntity *pKiller = info.GetAttacker();
	CBasePlayer *pScorer = GetDeathScorer( pKiller, pInflictor, pVictim );

	if ( pScorer )
	{
		int iPoints = IPointsForKill( pScorer, pVictim );
#ifdef _MSC_VER
		int iMin = 0;
		CTeam *pTeam = pScorer->GetTeam();
		if ( pTeam )
		{
			pTeam->AddScore( (std::max)( iMin, iPoints ) );
		}
#else
		iPoints = MAX( 0, iPoints );
		CTeam *pTeam = pScorer->GetTeam();
		if ( pTeam )
		{
			pTeam->AddScore( iPoints );
		}
#endif
	}

	BaseClass::PlayerKilled( pVictim, info );
}

// Maps without team spawn points use the deathmatch ones
int CBM_MP_Teamplay_GameRules::GetFallbackSpawnpointTeam( CBlackMesaPlayer *pPlayer )
{
	return 0;
}
#endif // !CLIENT_DLL

#ifdef CLIENT_DLL
REGISTER_GAMERULES_CLASS( CBM_MP_Teamplay_GameRules );

bool CBM_MP_Teamplay_GameRules::IsTeamplay( void )
{
	return true;
}

const char *CBM_MP_Teamplay_GameRules::GetGameDescription( void )
{
	return "Black Mesa: Team Deathmatch";
}

BEGIN_NETWORK_TABLE_NOBASE( CBM_MP_Teamplay_GameRules, DT_BM_MP_Teamplay_GameRules )
	RecvPropDataTable( "baseclass", 0, 0, &REFERENCE_RECV_TABLE( DT_BM_MP_GameRules ) ),
END_NETWORK_TABLE()

IMPLEMENT_NETWORKCLASS_ALIASED( BM_MP_Teamplay_GameRulesProxy, DT_BM_MP_Teamplay_GameRulesProxy )

LINK_ENTITY_TO_CLASS( blackmesa_mp_teamplay_gamerules, CBM_MP_Teamplay_GameRulesProxy );

void RecvProxy_BM_MP_Teamplay_GameRules( const RecvProp *pProp, void **pOut, void *pData, int objectID )
{
	CBM_MP_Teamplay_GameRules *pRules = BlackMesaMPTeamplayGameRules();
	Assert( pRules );
	*pOut = pRules;
}

BEGIN_RECV_TABLE( CBM_MP_Teamplay_GameRulesProxy, DT_BM_MP_Teamplay_GameRulesProxy )
	RecvPropDataTable( "blackmesa_mp_teamplay_gamerules_data", 0, 0, &REFERENCE_RECV_TABLE( DT_BM_MP_Teamplay_GameRules ), RecvProxy_BM_MP_Teamplay_GameRules ),
END_RECV_TABLE()

CBM_MP_Teamplay_GameRules::~CBM_MP_Teamplay_GameRules()
{
}

bool CBM_MP_Teamplay_GameRules::GetTeamColor( int iTeam, Color &color ) const
{
	bool bFound = false;
	int iIndex = m_TeamColors.Find( iTeam );
	if ( iIndex != m_TeamColors.InvalidIndex() )
	{
		color = m_TeamColors[iIndex].m_HudColor;
		bFound = true;
	}
	else
	{
		DevWarning( 1, "Could not find HUD color for team %d.\n", iTeam );
	}

	return bFound;
}

CBM_MP_Teamplay_GameRules::CBM_MP_Teamplay_GameRules()
{
	SetDefLessFunc( m_TeamColors );
}

bool CBM_MP_Teamplay_GameRules::GetOverrideColors( int iPlayer, color32 (&colors)[3] ) const
{
	bool bFound = false;
	unsigned short iIndex = m_TeamColors.Find( iPlayer );
	if ( iIndex != m_TeamColors.InvalidIndex() )
	{
		const CBMTeamColors &teamColors = m_TeamColors[iIndex];

		CUtlVector< const Color * > overrideColors;
		overrideColors.AddToTail( &teamColors.m_OverrideColor1 );
		overrideColors.AddToTail( &teamColors.m_OverrideColor2 );
		overrideColors.AddToTail( &teamColors.m_OverrideColor3 );

		for ( int i = 0; i < overrideColors.Count(); i++ )
		{
			const Color &clr = *overrideColors[i];
			colors[i].r = clr.r();
			colors[i].g = clr.g();
			colors[i].b = clr.b();
			colors[i].a = clr.a();
		}

		bFound = true;
	}
	else
	{
		DevWarning( 1, "GetOverrideColors() called with invalid team %d!\n", iPlayer );
	}

	return bFound;
}

bool CBM_MP_Teamplay_GameRules::ReadInTeamColors( void )
{
	bool bResult = true;
	KeyValues *pKV = new KeyValues( "TeamColors" );

	if ( pKV->LoadFromFile( filesystem, "cfg/teamplay_colors.txt", "GAME", true ) )
	{
		for ( int i = 0; i < 4; i++ )
		{
			C_Team *pTeam = GetGlobalTeam( i );
			if ( !pTeam )
			{
				Warning( "Invalid team object for team %d.\n", i );
				bResult = false;
				break;
			}

			const char *pszTeamName = pTeam->Get_Name();
			if ( !pszTeamName )
			{
				Warning( "Invalid team name for team %d.\n", i );
				bResult = false;
				break;
			}

			KeyValues *pTeamKV = pKV->FindKey( pszTeamName );
			if ( !pTeamKV )
			{
				Warning( "No team color set found for team %s.\n", (const char *)pTeamKV );
				bResult = false;
				break;
			}

			KeyValues *pHudColor = pTeamKV->FindKey( "hud_color" );
			KeyValues *pOverrideColor1 = pTeamKV->FindKey( "override_color1" );
			KeyValues *pOverrideColor2 = pTeamKV->FindKey( "override_color2" );
			KeyValues *pOverrideColor3 = pTeamKV->FindKey( "override_color3" );

			CBMTeamColors teamColors;

			if ( pHudColor )
				teamColors.m_HudColor = pHudColor->GetColor();
			else
				Warning( "Invalid HUD color for team %s.\n", pszTeamName );

			if ( pOverrideColor1 )
				teamColors.m_OverrideColor1 = pOverrideColor1->GetColor();
			else
				Warning( "Invalid override color #1 for team %s.\n", pszTeamName );

			if ( pOverrideColor2 )
				teamColors.m_OverrideColor2 = pOverrideColor2->GetColor();
			else
				Warning( "Invalid override color #2 for team %s.\n", pszTeamName );

			if ( pOverrideColor3 )
				teamColors.m_OverrideColor3 = pOverrideColor3->GetColor();
			else
				Warning( "Invalid override color #3 for team %s.\n", pszTeamName );

			teamColors.m_iTeam = i;
			m_TeamColors.Insert( i, teamColors );

			DevMsg( 1, "Added color set for team %s.\n", pszTeamName );
		}
	}

	pKV->deleteThis();
	return bResult;
}

void CBM_MP_Teamplay_GameRules::LevelInitPostEntity( void )
{
	ReadInTeamColors();
	BaseClass::LevelInitPostEntity();
}
#endif // CLIENT_DLL
