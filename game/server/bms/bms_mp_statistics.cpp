//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Kills and deaths of every player who was ever on this server, by Steam ID. Kept in ranked.stats and
//			ranked.namecache in the game folder. Players see them with !stats, !top and !top10 in the chat.
//
//=============================================================================//

#include "cbase.h"
#include "bms_mp_statistics.h"
#include "bm_mp_gamerules.h"
#include "filesystem.h"
#include "utlbuffer.h"
#include "steam/steam_api.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define STATISTICS_VERSION	2

const char *sStatisticsFilename = "ranked.stats";
const char *sNamecacheFilename = "ranked.namecache";

CBM_MP_statistics g_MPStatistics( "CBM_MP_statistics" );

ConVar sv_ranked( "sv_ranked", "1", FCVAR_GAMEDLL | FCVAR_ARCHIVE, "Are the statistics enabled or disabled." );

CON_COMMAND( bm_ranked_reset_stats, "Reset statistics for all the players" )
{
	GetStatistics()->ResetAllStats();
}

CUtlString strUnnamed( "unnamed" );

CBM_MP_statistics *GetStatistics( void )
{
	return &g_MPStatistics;
}

bool SteamIDSortedByKills::operator<( const SteamIDSortedByKills &other ) const
{
#ifdef _MSC_VER
	PlayerStatistics stats1 = *GetStatistics()->GetPlayerStatisticsForSteamID( m_steamID );
	PlayerStatistics stats2 = *GetStatistics()->GetPlayerStatisticsForSteamID( other.m_steamID );
	return stats1.m_iKills > stats2.m_iKills;
#else
	return GetStatistics()->GetPlayerStatisticsForSteamID( m_steamID )->m_iKills > GetStatistics()->GetPlayerStatisticsForSteamID( other.m_steamID )->m_iKills;
#endif
}

CBM_MP_statistics::CBM_MP_statistics( const char *pszName ) : CAutoGameSystem( pszName )
{
	m_PlayerStatistics.SetLessFunc( DefLessFunc( uint64 ) );
	m_NameCache.SetLessFunc( DefLessFunc( uint64 ) );
}

char const *CBM_MP_statistics::Name( void )
{
	return "CBM_MP_statistics";
}

bool CBM_MP_statistics::Init( void )
{
	LoadStatsFromDisk();
	return true;
}

void CBM_MP_statistics::Shutdown( void )
{
	SaveStatsToDisk();
}

void CBM_MP_statistics::LevelInitPostEntity( void )
{
	if ( !g_pGameRules->IsMultiplayer() )
		return;

	ListenForGameEvent( "player_death" );
	ListenForGameEvent( "player_say" );
	ListenForGameEvent( "player_changename" );
	ListenForGameEvent( "player_team" );
}

void CBM_MP_statistics::LevelShutdownPostEntity( void )
{
	StopListeningForAllEvents();
	SaveStatsToDisk();
}

void CBM_MP_statistics::FireGameEvent( IGameEvent *event )
{
	if ( !V_strcmp( event->GetName(), "player_death" ) )
		HandleDeathEvent( event );

	if ( !V_strcmp( event->GetName(), "player_say" ) )
		HandleChatEvent( event );

	if ( !V_strcmp( event->GetName(), "player_changename" ) )
		HandleNameChange( event );

	if ( !V_strcmp( event->GetName(), "player_team" ) )
		HandleTeamChange( event );
}

PlayerStatistics *CBM_MP_statistics::GetPlayerStatisticsForSteamID( uint64 steamID )
{
	return &m_PlayerStatistics[ m_PlayerStatistics.Find( steamID ) ];
}

CUtlString &CBM_MP_statistics::GetNameForSteamID( uint64 steamID )
{
	unsigned short idx = m_NameCache.Find( steamID );
	if ( idx == m_NameCache.InvalidIndex() )
	{
		CUtlString name = strUnnamed;
		if ( steamapicontext )
		{
			if ( steamapicontext->SteamFriends() )
			{
				name = steamapicontext->SteamFriends()->GetFriendPersonaName( CSteamID( steamID ) );
			}
			else
			{
				CBasePlayer *pPlayer = UTIL_PlayerBySteamID( CSteamID( steamID ) );
				if ( !pPlayer )
					return strUnnamed;

				name = pPlayer->GetPlayerName();
			}
		}

		idx = m_NameCache.Insert( steamID, name );
		return m_NameCache[ idx ];
	}

	return m_NameCache[ idx ];
}

void CBM_MP_statistics::ResetAllStats( void )
{
	DevMsg( "Reseting all statistics on the server!\n" );
	m_PlayerStatistics.RemoveAll();
	m_SortedByKills.RemoveAll();
	SaveStatsToDisk();
}

void CBM_MP_statistics::LoadStatsFromDisk( void )
{
	CUtlBuffer buf( 0, 0, 0 );
	m_SortedByKills.RemoveAll();

	if ( filesystem->ReadFile( sStatisticsFilename, "GAME", buf ) )
	{
		if ( buf.GetUnsignedInt() != STATISTICS_VERSION )
		{
			DevMsg( "Version mismatch for statistics file!\n" );
			return;
		}

		unsigned int nCount = buf.GetUnsignedInt();
		for ( unsigned int i = 0; i < nCount; i++ )
		{
			PlayerStatistics stats;
			stats.m_steamID = buf.GetUint64();
			stats.m_iKills = buf.GetUnsignedInt();
			stats.m_iDeaths = buf.GetUnsignedInt();
			m_PlayerStatistics.Insert( stats.m_steamID, stats );

			SteamIDSortedByKills sorted;
			sorted.m_steamID = stats.m_steamID;
			m_SortedByKills.Insert( sorted );
		}

		DevMsg( "Loaded %i players statistics from disk.\n", nCount );
	}
	else
	{
		DevMsg( "No multiplayer statistics present on disk... Most likely a new server with no stats recorded." );
	}

	LoadNameCacheFromDisk();
}

void CBM_MP_statistics::SaveStatsToDisk( void )
{
	FileHandle_t fh = filesystem->Open( sStatisticsFilename, "w", "GAME" );
	if ( !fh )
	{
		DevMsg( "Failed to open file for statistics! Check permissions!" );
		return;
	}

	CUtlBuffer buf( 0, 0, 0 );
	buf.SetBufferType( false, false );
	buf.PutUnsignedInt( STATISTICS_VERSION );
	buf.PutUnsignedInt( m_PlayerStatistics.Count() );
	for ( unsigned int i = 0; i < m_PlayerStatistics.Count(); i++ )
	{
		PlayerStatistics stats = m_PlayerStatistics[ i ];
		buf.PutUint64( stats.m_steamID );
		buf.PutUnsignedInt( stats.m_iKills );
		buf.PutUnsignedInt( stats.m_iDeaths );
	}

	filesystem->Write( buf.Base(), buf.Size(), fh );
	filesystem->Close( fh );

	DevMsg( "Stored statistics for %i players\n", m_PlayerStatistics.Count() );
	SaveNameCacheToDisk();
}

void CBM_MP_statistics::LoadNameCacheFromDisk( void )
{
	if ( steamapicontext->SteamFriends() )
		return;

	CUtlBuffer buf( 0, 0, 0 );
	if ( filesystem->ReadFile( sNamecacheFilename, "GAME", buf ) )
	{
		if ( buf.GetUnsignedInt() != STATISTICS_VERSION )
		{
			DevMsg( "Version mismatch for name cache!\n" );
			return;
		}

		unsigned int nCount = buf.GetUnsignedInt();
		for ( unsigned int i = 0; i < nCount; i++ )
		{
			uint64 steamID = buf.GetUint64();
			char szName[250];
			buf.GetString( szName );
			m_NameCache.Insert( steamID, CUtlString( szName ) );
		}

		DevMsg( "Name cache loaded from disk, total of %i names.\n", m_NameCache.Count() );
	}
}

void CBM_MP_statistics::SaveNameCacheToDisk( void )
{
	if ( steamapicontext->SteamFriends() )
		return;

	FileHandle_t fh = filesystem->Open( sNamecacheFilename, "w", "GAME" );
	if ( !fh )
	{
		DevMsg( "Failed to open file for statistics! Check permissions!" );
		return;
	}

	CUtlBuffer buf( 0, 0, 0 );
	buf.PutUnsignedInt( STATISTICS_VERSION );
	buf.PutUnsignedInt( m_NameCache.Count() );
	for ( unsigned int i = 0; i < m_NameCache.Count(); i++ )
	{
		uint64 steamID = m_NameCache.Key( i );
		CUtlString name = m_NameCache[ i ];
		buf.PutUint64( steamID );
		buf.PutString( name.Get() );
	}

	filesystem->Write( buf.Base(), buf.Size(), fh );
	filesystem->Close( fh );

	DevMsg( "Name cache saved to disk with %i names\n", m_NameCache.Count() );
}

// Only during a round. Bots have no statistics, but killing a bot counts as a kill, and so does a team mate.
void CBM_MP_statistics::HandleDeathEvent( IGameEvent *event )
{
	if ( !sv_ranked.GetBool() )
		return;

	if ( BlackMesaMPGameRules()->GetCurrentState() != BM_MP_STATE_ROUND )
		return;

	int iVictim = event->GetInt( "userid" );
	int iAttacker = event->GetInt( "attacker" );
	CBasePlayer *pAttacker = UTIL_PlayerByUserId( iAttacker );
	CBasePlayer *pVictim = UTIL_PlayerByUserId( iVictim );

	if ( pVictim )
	{
		if ( !pVictim->IsBot() )
		{
			uint64 steamID = pVictim->GetSteamIDAsUInt64();
			unsigned short idx = m_PlayerStatistics.Find( steamID );
			if ( idx != m_PlayerStatistics.InvalidIndex() )
			{
				m_PlayerStatistics[ idx ].m_iDeaths++;
			}
			else
			{
				PlayerStatistics stats;
				stats.m_steamID = steamID;
				stats.m_iKills = 0;
				stats.m_iDeaths = 1;
				m_PlayerStatistics.Insert( steamID, stats );

				SteamIDSortedByKills sorted;
				sorted.m_steamID = steamID;
				m_SortedByKills.Insert( sorted );
			}
		}
	}

	if ( pAttacker )
	{
		if ( pAttacker != pVictim )
		{
			if ( !pAttacker->IsBot() )
			{
				uint64 steamID = pAttacker->GetSteamIDAsUInt64();
				unsigned short idx = m_PlayerStatistics.Find( steamID );
				if ( idx != m_PlayerStatistics.InvalidIndex() )
				{
					m_PlayerStatistics[ idx ].m_iKills++;
				}
				else
				{
					PlayerStatistics stats;
					stats.m_steamID = steamID;
					stats.m_iDeaths = 0;
					stats.m_iKills = 1;
					m_PlayerStatistics.Insert( steamID, stats );

					SteamIDSortedByKills sorted;
					sorted.m_steamID = steamID;
					m_SortedByKills.Insert( sorted );
				}
			}
		}
	}
#line 314
}

void CBM_MP_statistics::HandleNameChange( IGameEvent *event )
{
	if ( steamapicontext->SteamFriends() )
		return;

	int iUserID = event->GetInt( "userid" );
	const char *pszNewName = event->GetString( "newname" );
	CBasePlayer *pPlayer = UTIL_PlayerByUserId( iUserID );
	if ( !pPlayer )
		return;

	CUtlString name( pszNewName );
	m_NameCache.InsertOrReplace( pPlayer->GetSteamIDAsUInt64(), name );
}

void CBM_MP_statistics::HandleTeamChange( IGameEvent *event )
{
	if ( steamapicontext->SteamFriends() )
		return;

	CBasePlayer *pPlayer = UTIL_PlayerByUserId( event->GetInt( "userid" ) );
	if ( !pPlayer )
		return;

	CUtlString name( pPlayer->GetPlayerName() );
	m_NameCache.InsertOrReplace( pPlayer->GetSteamIDAsUInt64(), name );
}

void CBM_MP_statistics::HandleChatEvent( IGameEvent *event )
{
	if ( !V_strcmp( event->GetString( "text" ), "!stats" ) )
		StatsRequest( event->GetInt( "userid" ) );

	if ( !V_strcmp( event->GetString( "text" ), "!top" ) )
		TopRequest();

	if ( !V_strcmp( event->GetString( "text" ), "!top10" ) )
		TopRequest();
}

void CBM_MP_statistics::SendMessage( int iPlayer, CUtlString &message )
{
	CRecipientFilter filter;
	filter.MakeReliable();
	filter.AddRecipient( UTIL_PlayerByUserId( iPlayer ) );
#ifdef _MSC_VER
	const char *pszMessage = message.Get();
	UTIL_SayTextFilter( filter, pszMessage, UTIL_PlayerByUserId( iPlayer ), true );
#else
	UTIL_SayTextFilter( filter, message.Get(), UTIL_PlayerByUserId( iPlayer ), true );
#endif
}

void CBM_MP_statistics::SendMessageToAll( CUtlString &message )
{
	CRecipientFilter filter;
	filter.MakeReliable();
	filter.AddAllPlayers();
	UTIL_SayTextFilter( filter, message.Get(), NULL, true );
}

void CBM_MP_statistics::StatsRequest( int iPlayer )
{
	if ( !sv_ranked.GetBool() )
		return;

	PlayerStatistics stats;
	unsigned short idx = m_PlayerStatistics.Find( UTIL_PlayerByUserId( iPlayer )->GetSteamIDAsUInt64() );
	if ( idx != m_PlayerStatistics.InvalidIndex() )
	{
		stats = m_PlayerStatistics[ idx ];
		CUtlString message;
		if ( stats.m_iDeaths == 0 )
			message.Format( "Kills: %u Deaths: %u", stats.m_iKills, stats.m_iDeaths );
		else
			message.Format( "Kills: %u Deaths: %u (KD-ratio: %.1f)", stats.m_iKills, stats.m_iDeaths, (float)stats.m_iKills / (float)stats.m_iDeaths );

		SendMessage( iPlayer, message );
	}
	else
	{
		CUtlString message( "No stats recorded yet! Go kill someone." );
		SendMessage( iPlayer, message );
	}
}

void CBM_MP_statistics::TopRequest( void )
{
	if ( !sv_ranked.GetBool() )
		return;

	m_SortedByKills.RedoSort( true );

	CUtlString header( "Top players on this server (!top10)" );
	SendMessageToAll( header );

	for ( int i = 0; i < MIN( m_SortedByKills.Count(), 10 ); i++ )
	{
		PlayerStatistics stats = *GetPlayerStatisticsForSteamID( m_SortedByKills[ i ].m_steamID );
		if ( stats.m_steamID != m_SortedByKills[ i ].m_steamID )
			continue;

		CUtlString name = GetNameForSteamID( stats.m_steamID );
		CUtlString message;
		message.Format( "# %i %s with %u kills", i + 1, name.Get(), stats.m_iKills );
		SendMessageToAll( message );
	}
}
