//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Kill streaks and the announcer voice. The server counts kills and sends a sound number, the client
//			plays that sound from the chosen voice pack.
//
//=============================================================================//

#include "cbase.h"
#include "bm_killstreak_announcer.h"

#ifndef CLIENT_DLL
#include "bm_mp_gamerules.h"
#include "recipientfilter.h"
#include "utlstring.h"
#else
#include "bm_mp_teamplay_gamerules.h"
#include "c_bms_player.h"
#endif
#line 15

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

static ConVar bm_killstreaks_enabled( "bm_killstreaks_enabled", "1", FCVAR_REPLICATED );
// Kills less than this many seconds apart count as a multikill. The console name is bm_killstreak_time_spacing.
static ConVar bm_killstreaks_time_spacing( "bm_killstreak_time_spacing", "5.0", 0 );

static CBlackMesaKillStreaks s_BlackMesaKillStreaks;

const char *CBlackMesaKillStreaks::Name( void )
{
	return "CBlackMesaKillStreaks";
}

void CBlackMesaKillStreaks::LevelInitPreEntity( void )
{
}

void CBlackMesaKillStreaks::LevelShutdownPreEntity( void )
{
}

bool CBlackMesaKillStreaks::Init( void )
{
	m_bFirstBloodAnnounced = false;
	ListenForGameEvent( "player_death" );
	ListenForGameEvent( "player_disconnect" );
	ClearAllKillStreaks();
	return true;
}

void CBlackMesaKillStreaks::LevelInitPostEntity( void )
{
	m_bFirstBloodAnnounced = false;
	ClearAllKillStreaks();
}

CBlackMesaKillStreaks *BlackMesaKillStreaksSystem( void )
{
	return &s_BlackMesaKillStreaks;
}

CBlackMesaKillStreaks::CBlackMesaKillStreaks()
{
}
#endif // !CLIENT_DLL
#line 62

const char *CBlackMesaKillStreaks::IdToSoundname( StreakSounds sound )
{
	switch ( sound )
	{
	case STREAK_FIRSTBLOOD:
		return "KillStreak.FirstBlood";
	case STREAK_DOUBLEKILL:
		return "KillStreak.DoubleKill";
	case STREAK_MULTIKILL:
		return "KillStreak.MultiKill";
	case STREAK_MEGAKILL:
		return "KillStreak.MegaKill";
	case STREAK_ULTRAKILL:
		return "KillStreak.UltraKill";
	case STREAK_LUDICROUSKILL:
		return "KillStreak.LudicrousKill";
	case STREAK_MONSTERKILL:
		return "KillStreak.MonsterKill";
	case STREAK_HOLYSHIT:
		return "KillStreak.HolyShit";
	case STREAK_KILLINGSPREE:
		return "KillStreak.KillingSpree";
	case STREAK_RAMPAGE:
		return "KillStreak.Rampage";
	case STREAK_DOMINATING:
		return "KillStreak.Dominating";
	case STREAK_UNSTOPPABLE:
		return "KillStreak.Unstoppable";
	case STREAK_GODLIKE:
		return "KillStreak.Godlike";
	case STREAK_WICKEDSICK:
		return "KillStreak.WickedSick";
	case STREAK_TIME_15MINUTES:
		return "Time.15Minutes";
	case STREAK_TIME_10MINUTES:
		return "Time.10Minutes";
	case STREAK_TIME_5MINUTES:
		return "Time.5Minutes";
	case STREAK_TIME_1MINUTE:
		return "Time.1Minute";
	case STREAK_TIME_30SECONDS:
		return "Time.30Seconds";
	case STREAK_TIME_10SECONDS:
		return "Time.10Seconds";
	case STREAK_TIME_5SECONDS:
		return "Time.5Seconds";
	case STREAK_TIME_4SECONDS:
		return "Time.4Seconds";
	case STREAK_TIME_3SECONDS:
		return "Time.3Seconds";
	case STREAK_TIME_2SECONDS:
		return "Time.2Seconds";
	case STREAK_TIME_1SECOND:
		return "Time.1Second";
	case STREAK_GAME_WIN:
		return "Game.Win";
	case STREAK_GAME_LOSE:
		return "Game.Lose";
	case STREAK_GAME_DRAW:
		return "Game.Draw";
	case STREAK_GAME_TIMEUP:
		return "Game.TimeUp";
	case STREAK_GAME_OVER:
		return "Game.Over";
	case STREAK_PLACEMENT_FIRST:
		return "Placement.First";
	case STREAK_PLACEMENT_SECOND:
		return "Placement.Second";
	case STREAK_PLACEMENT_THIRD:
		return "Placement.Third";
	case STREAK_TEAM_GAINEDLEAD:
		return "Team.GainedLead";
	case STREAK_TEAM_TIED:
		return "Team.Tied";
	case STREAK_TEAM_LOSTLEAD:
		return "Team.LostLead";
	default:
		break;
	}

	return "";
}

// bStripPrefix drops the voice pack's name: football.KillStreak.FirstBlood. Unknown names give FIRSTBLOOD.
CBlackMesaKillStreaks::StreakSounds CBlackMesaKillStreaks::SoundnameToId( const char *pszSoundname, bool bStripPrefix )
{
	if ( bStripPrefix )
	{
		const char *pszDot = V_strnchr( pszSoundname, '.', strlen( pszSoundname ) );
		if ( pszDot )
			pszSoundname = pszDot + 1;
	}

	if ( !V_strncmp( pszSoundname, "KillStreak.FirstBlood", 22 ) )
		return STREAK_FIRSTBLOOD;
	if ( !V_strncmp( pszSoundname, "KillStreak.DoubleKill", 22 ) )
		return STREAK_DOUBLEKILL;
	if ( !V_strncmp( pszSoundname, "KillStreak.MultiKill", 21 ) )
		return STREAK_MULTIKILL;
	if ( !V_strncmp( pszSoundname, "KillStreak.MegaKill", 20 ) )
		return STREAK_MEGAKILL;
	if ( !V_strncmp( pszSoundname, "KillStreak.UltraKill", 21 ) )
		return STREAK_ULTRAKILL;
	if ( !V_strncmp( pszSoundname, "KillStreak.LudicrousKill", 25 ) )
		return STREAK_LUDICROUSKILL;
	if ( !V_strncmp( pszSoundname, "KillStreak.MonsterKill", 23 ) )
		return STREAK_MONSTERKILL;
	if ( !V_strncmp( pszSoundname, "KillStreak.HolyShit", 20 ) )
		return STREAK_HOLYSHIT;
	if ( !V_strncmp( pszSoundname, "KillStreak.KillingSpree", 24 ) )
		return STREAK_KILLINGSPREE;
	if ( !V_strncmp( pszSoundname, "KillStreak.Rampage", 19 ) )
		return STREAK_RAMPAGE;
	if ( !V_strncmp( pszSoundname, "KillStreak.Dominating", 22 ) )
		return STREAK_DOMINATING;
	if ( !V_strncmp( pszSoundname, "KillStreak.Unstoppable", 23 ) )
		return STREAK_UNSTOPPABLE;
	if ( !V_strncmp( pszSoundname, "KillStreak.Godlike", 19 ) )
		return STREAK_GODLIKE;
	if ( !V_strncmp( pszSoundname, "KillStreak.WickedSick", 22 ) )
		return STREAK_WICKEDSICK;
	if ( !V_strncmp( pszSoundname, "Time.15Minutes", 15 ) )
		return STREAK_TIME_15MINUTES;
	if ( !V_strncmp( pszSoundname, "Time.10Minutes", 15 ) )
		return STREAK_TIME_10MINUTES;
	if ( !V_strncmp( pszSoundname, "Time.5Minutes", 14 ) )
		return STREAK_TIME_5MINUTES;
	if ( !V_strncmp( pszSoundname, "Time.1Minute", 13 ) )
		return STREAK_TIME_1MINUTE;
	if ( !V_strncmp( pszSoundname, "Time.30Seconds", 15 ) )
		return STREAK_TIME_30SECONDS;
	if ( !V_strncmp( pszSoundname, "Time.10Seconds", 15 ) )
		return STREAK_TIME_10SECONDS;
	if ( !V_strncmp( pszSoundname, "Time.5Seconds", 14 ) )
		return STREAK_TIME_5SECONDS;
	if ( !V_strncmp( pszSoundname, "Time.4Seconds", 14 ) )
		return STREAK_TIME_4SECONDS;
	if ( !V_strncmp( pszSoundname, "Time.3Seconds", 14 ) )
		return STREAK_TIME_3SECONDS;
	if ( !V_strncmp( pszSoundname, "Time.2Seconds", 14 ) )
		return STREAK_TIME_2SECONDS;
	if ( !V_strncmp( pszSoundname, "Time.1Second", 13 ) )
		return STREAK_TIME_1SECOND;
	if ( !V_strncmp( pszSoundname, "Game.Win", 9 ) )
		return STREAK_GAME_WIN;
	if ( !V_strncmp( pszSoundname, "Game.Lose", 10 ) )
		return STREAK_GAME_LOSE;
	if ( !V_strncmp( pszSoundname, "Game.Draw", 10 ) )
		return STREAK_GAME_DRAW;
	if ( !V_strncmp( pszSoundname, "Game.TimeUp", 12 ) )
		return STREAK_GAME_TIMEUP;
	if ( !V_strncmp( pszSoundname, "Game.Over", 10 ) )
		return STREAK_GAME_OVER;
	if ( !V_strncmp( pszSoundname, "Placement.First", 16 ) )
		return STREAK_PLACEMENT_FIRST;
	if ( !V_strncmp( pszSoundname, "Placement.Second", 17 ) )
		return STREAK_PLACEMENT_SECOND;
	if ( !V_strncmp( pszSoundname, "Placement.Third", 16 ) )
		return STREAK_PLACEMENT_THIRD;
	if ( !V_strncmp( pszSoundname, "Team.GainedLead", 16 ) )
		return STREAK_TEAM_GAINEDLEAD;
	if ( !V_strncmp( pszSoundname, "Team.Tied", 10 ) )
		return STREAK_TEAM_TIED;
	if ( !V_strncmp( pszSoundname, "Team.LostLead", 14 ) )
		return STREAK_TEAM_LOSTLEAD;

	return STREAK_FIRSTBLOOD;
}

#ifndef CLIENT_DLL
#line 231
void CBlackMesaKillStreaks::HandlePlayerDisconnect( IGameEvent *event )
{
	ClearKillStreak( event->GetInt( "userid" ) );
}

// iPlayer is a user ID here, but an entity index in FireSoundForSinglePlayer
void CBlackMesaKillStreaks::FireStreakSound( int iPlayer, StreakSounds sound )
{
	if ( SuppressSound( sound ) )
		return;

	IGameEvent *event = gameeventmanager->CreateEvent( "broadcast_killstreak" );
	if ( event )
	{
		event->SetInt( "soundid", sound );
		event->SetInt( "playerid", iPlayer );
		gameeventmanager->FireEvent( event );
	}
}

void CBlackMesaKillStreaks::FireTeamSound( int iTeam, StreakSounds sound )
{
	if ( SuppressSound( sound ) )
		return;

	IGameEvent *event = gameeventmanager->CreateEvent( "broadcast_teamsound" );
	if ( event )
	{
		event->SetInt( "soundid", sound );
		event->SetInt( "teamid", iTeam );
		gameeventmanager->FireEvent( event );
	}
}

void CBlackMesaKillStreaks::FireSoundForSinglePlayer( int iPlayer, StreakSounds sound )
{
	if ( SuppressSound( sound ) )
		return;

	IGameEvent *event = gameeventmanager->CreateEvent( "broadcast_playersound" );
	if ( event )
	{
		event->SetInt( "playerid", iPlayer );
		event->SetInt( "soundid", sound );
		gameeventmanager->FireEvent( event );
	}
}

bool CBlackMesaKillStreaks::SuppressSound( StreakSounds sound )
{
	// Near the end of a round only the time, game and placement announcements play
	if ( BlackMesaMPGameRules()->GetTimeRemainingForCurrentState() < 10.0f )
	{
#ifdef BMS_WIN32_SERVER
		return sound >= STREAK_TIME_15MINUTES && sound <= STREAK_PLACEMENT_THIRD ? false : true;
#else
		if ( sound < STREAK_TIME_15MINUTES || sound > STREAK_PLACEMENT_THIRD )
			return true;
#endif
	}
	else if ( BlackMesaMPGameRules()->GetTimeRemainingForCurrentState() < 20.0f )
	{
#ifdef BMS_WIN32_SERVER
		return sound >= STREAK_TIME_15MINUTES && sound <= STREAK_TEAM_LOSTLEAD ? false : true;
#else
		if ( sound < STREAK_TIME_15MINUTES || sound > STREAK_TEAM_LOSTLEAD )
			return true;
#endif
	}

	return false;
}

void CBlackMesaKillStreaks::Reset( void )
{
	ClearAllKillStreaks();
	m_bFirstBloodAnnounced = false;
}

void CBlackMesaKillStreaks::ClearAllKillStreaks( void )
{
	V_memset( m_KillStreaks, 0, sizeof( m_KillStreaks ) );
}

void CBlackMesaKillStreaks::ClearKillStreak( int iPlayer )
{
	if ( iPlayer >= 0 && iPlayer <= MAX_PLAYERS )
	{
		V_memset( &m_KillStreaks[iPlayer], 0, sizeof( KillStreak_t ) );
	}
}

void CBlackMesaKillStreaks::PostChatMessage( const char *pszMessage, CBasePlayer *pPlayer )
{
	CRecipientFilter filter;
	filter.MakeReliable();
	filter.AddAllPlayers();
	UTIL_SayTextFilter( filter, pszMessage, pPlayer, true );
}

void CBlackMesaKillStreaks::HandlePlayerDeath( IGameEvent *event )
{
	int iVictim = event->GetInt( "userid" );
	int iAttacker = event->GetInt( "attacker" );
	if ( iVictim == iAttacker )
		iAttacker = 0;

	// User IDs go up with every connection, so on a server that runs for long new players get no kill streaks
	if ( (unsigned int)iVictim > MAX_PLAYERS || (unsigned int)iAttacker > MAX_PLAYERS )
		return;

	KillStreak_t &victim = m_KillStreaks[iVictim];
	KillStreak_t &attacker = m_KillStreaks[iAttacker];

	victim.m_iKills = 0;
	victim.m_iMultiKills = 0;

	if ( !iAttacker )
		return;

	if ( g_pGameRules->IsTeamplay() )
	{
		CBasePlayer *pAttacker = UTIL_PlayerByUserId( iAttacker );
		CBasePlayer *pVictim = UTIL_PlayerByUserId( iVictim );
		if ( pAttacker && pVictim && pAttacker->GetTeamNumber() == pVictim->GetTeamNumber() )
			return;
	}

	if ( !attacker.m_iKills && !attacker.m_iMultiKills )
	{
		attacker.m_iKills = 1;
		attacker.m_iMultiKills = 1;
		attacker.m_flLastKillTime = gpGlobals->curtime;

		if ( !m_bFirstBloodAnnounced )
		{
			m_bFirstBloodAnnounced = true;
			FireStreakSound( iAttacker, STREAK_FIRSTBLOOD );

			CBasePlayer *pPlayer = UTIL_PlayerByUserId( iAttacker );
			if ( pPlayer )
			{
				CUtlString message;
				message.Format( "%s got FIRST BLOOD!", pPlayer->GetPlayerName() );
				PostChatMessage( message.Get(), pPlayer );
			}
		}
	}
	else
	{
		attacker.m_iKills++;

		if ( gpGlobals->curtime - attacker.m_flLastKillTime < bm_killstreaks_time_spacing.GetFloat() )
		{
			attacker.m_iMultiKills++;
		}
		else
		{
			attacker.m_iMultiKills = 1;
		}
		attacker.m_flLastKillTime = gpGlobals->curtime;

		if ( attacker.m_iMultiKills > 1 )
		{
			switch ( attacker.m_iMultiKills )
			{
			case 2:
				FireStreakSound( iAttacker, STREAK_DOUBLEKILL );
				break;
			case 3:
				FireStreakSound( iAttacker, STREAK_MULTIKILL );
				break;
			case 4:
				FireStreakSound( iAttacker, STREAK_MEGAKILL );
				break;
			case 5:
				FireStreakSound( iAttacker, STREAK_ULTRAKILL );
				break;
			case 6:
				FireStreakSound( iAttacker, STREAK_LUDICROUSKILL );
				break;
			case 7:
				FireStreakSound( iAttacker, STREAK_MONSTERKILL );
				break;
			default:
				FireStreakSound( iAttacker, STREAK_HOLYSHIT );
				break;
			}
		}

		const char *pszStreak;
		// Kills without dying
		switch ( attacker.m_iKills )
		{
		case 4:
			FireStreakSound( iAttacker, STREAK_KILLINGSPREE );
			pszStreak = "on a KILLING SPREE";
			break;
		case 6:
			FireStreakSound( iAttacker, STREAK_RAMPAGE );
			pszStreak = "on a RAMPAGE";
			break;
		case 9:
			FireStreakSound( iAttacker, STREAK_DOMINATING );
			pszStreak = "DOMINATING";
			break;
		case 12:
			FireStreakSound( iAttacker, STREAK_UNSTOPPABLE );
			pszStreak = "UNSTOPPABLE";
			break;
		case 15:
			FireStreakSound( iAttacker, STREAK_GODLIKE );
			pszStreak = "GODLIKE";
			break;
		case 18:
			FireStreakSound( iAttacker, STREAK_WICKEDSICK );
			pszStreak = "WICKED SICK";
			break;
		default:
			return;
		}

		CBasePlayer *pPlayer = UTIL_PlayerByUserId( iAttacker );
		if ( pPlayer )
		{
			CUtlString message;
			message.Format( "%s is %s!", pPlayer->GetPlayerName(), pszStreak );
			PostChatMessage( message.Get(), pPlayer );
		}
	}
}

void CBlackMesaKillStreaks::FireGameEvent( IGameEvent *event )
{
	if ( !g_pGameRules || !g_pGameRules->IsMultiplayer() )
		return;

	if ( bm_killstreaks_enabled.GetBool() )
	if ( event )
	{
		if ( !V_strcmp( event->GetName(), "player_death" ) )
		{
			HandlePlayerDeath( event );
		}
		else if ( !V_strcmp( event->GetName(), "player_disconnect" ) )
		{
			HandlePlayerDisconnect( event );
		}
	}
}

#endif // !CLIENT_DLL

#ifdef CLIENT_DLL

ConVar bm_killstreaks_enabled( "bm_killstreaks_enabled", "1", FCVAR_REPLICATED );
ConVar bm_announcer( "bm_announcer", "1", FCVAR_ARCHIVE, "0: disable\n1: announce self\n2: announce all" );

static CBlackMesaKillStreaks s_BlackMesaKillStreaks;

static void VoicePackChangedCallback( IConVar *var, const char *pOldValue, float flOldValue );
ConVar bm_killstreaks_voice_pack_file( "bm_killstreaks_voice_pack_file", "scripts/killstreak/game_sounds_killstreak_scientist.txt", FCVAR_ARCHIVE, "Killstreak voice pack to use.", VoicePackChangedCallback );

const char *CBlackMesaKillStreaks::Name( void )
{
	return "CBlackMesaKillStreaks";
}

bool CBlackMesaKillStreaks::Init( void )
{
	ListenForGameEvent( "broadcast_killstreak" );
	ListenForGameEvent( "broadcast_teamsound" );
	ListenForGameEvent( "broadcast_playersound" );
	return true;
}

void CBlackMesaKillStreaks::LevelInitPreEntity( void )
{
	m_flNextSoundTime = 0.0f;
}

void CBlackMesaKillStreaks::LevelShutdownPreEntity( void )
{
}

static void VoicePackChangedCallback( IConVar *var, const char *pOldValue, float flOldValue )
{
	// In team games the pack comes from the player's team, see LoadTeamVoicePack() in SoundEmitterSystem.cpp
	if ( BlackMesaMPTeamplayGameRules() )
		return;

	C_BaseEntity::SetAllowPrecache( true );

	// Going back to the default pack loads nothing here: the old voice stays until the next map
	if ( strcmp( static_cast<ConVar *>( var )->GetString(), bm_killstreaks_voice_pack_file.GetDefault() ) && !s_BlackMesaKillStreaks.LoadVoicePack( bm_killstreaks_voice_pack_file.GetString() ) )
	{
		static_cast<ConVar *>( var )->SetValue( pOldValue );
	}

	C_BaseEntity::SetAllowPrecache( false );
}

void CBlackMesaKillStreaks::LevelInitPostEntity( void )
{
	C_BaseEntity::SetAllowPrecache( true );
	LoadVoicePack( bm_killstreaks_voice_pack_file.GetString() );
	C_BaseEntity::SetAllowPrecache( false );
}

CBlackMesaKillStreaks *BlackMesaKillStreaksSystem( void )
{
	return &s_BlackMesaKillStreaks;
}

CBlackMesaKillStreaks::CBlackMesaKillStreaks()
{
}

void CBlackMesaKillStreaks::FireGameEvent( IGameEvent *event )
{
	if ( !g_pGameRules || !g_pGameRules->IsMultiplayer() )
		return;
	if ( !bm_killstreaks_enabled.GetBool() )
		return;
	if ( !event )
		return;

		if ( !V_strcmp( event->GetName(), "broadcast_killstreak" ) )
		{
			C_BlackMesaPlayer *pLocalPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
			int iPlayer = event->GetInt( "playerid" );
			int iLocalPlayer = pLocalPlayer ? pLocalPlayer->GetUserID() : -1;
			if ( iPlayer == -1 || bm_announcer.GetInt() == 2 || ( bm_announcer.GetInt() == 1 && iPlayer == iLocalPlayer ) )
				m_SoundQueue.Insert( event->GetInt( "soundid" ) );
		}
		else if ( !V_strcmp( event->GetName(), "broadcast_teamsound" ) )
		{
			C_BlackMesaPlayer *pLocalPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
			if ( pLocalPlayer )
			{
				int iTeam = event->GetInt( "teamid" );
				// -2 = TEAM_ANY, everyone. Team and player sounds play whatever bm_announcer is set to.
				if ( iTeam == -2 || pLocalPlayer->GetTeamNumber() == iTeam )
					m_SoundQueue.Insert( event->GetInt( "soundid" ) );
			}
		}
		else if ( !V_strcmp( event->GetName(), "broadcast_playersound" ) )
		{
			int iLocal = engine->GetLocalPlayer();
			if ( event->GetInt( "playerid" ) == iLocal )
				m_SoundQueue.Insert( event->GetInt( "soundid" ) );
		}
}

#endif // CLIENT_DLL
