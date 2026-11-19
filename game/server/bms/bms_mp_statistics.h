//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Ranked multiplayer statistics (kills, deaths, name cache)
//
//=============================================================================//

#ifndef BMS_MP_STATISTICS_H
#define BMS_MP_STATISTICS_H
#ifdef _WIN32
#pragma once
#endif

#include "igamesystem.h"
#include "GameEventListener.h"
#include "utlmap.h"
#include "utlsortvector.h"
#include "utlstring.h"

struct PlayerStatistics
{
	PlayerStatistics()
	{
		m_steamID = 0;
		m_iKills = 0;
		m_iDeaths = 0;
	}

	uint64			m_steamID;
	unsigned int	m_iKills;
	unsigned int	m_iDeaths;
};

struct SteamIDSortedByKills
{
	uint64 m_steamID;

	bool operator<( const SteamIDSortedByKills &other ) const;
};

class CBM_MP_statistics : public CAutoGameSystem, public CGameEventListener
{
public:
	CBM_MP_statistics( const char *pszName );

	// CAutoGameSystem
	virtual char const *Name( void );
	virtual bool Init( void );
	virtual void Shutdown( void );
	virtual void LevelInitPostEntity( void );
	virtual void LevelShutdownPostEntity( void );

	// CGameEventListener
	virtual void FireGameEvent( IGameEvent *event );

	PlayerStatistics *GetPlayerStatisticsForSteamID( uint64 steamID );
	CUtlString &GetNameForSteamID( uint64 steamID );

	void ResetAllStats( void );

	void LoadStatsFromDisk( void );
	void SaveStatsToDisk( void );
	void LoadNameCacheFromDisk( void );
	void SaveNameCacheToDisk( void );

	void HandleDeathEvent( IGameEvent *event );
	void HandleNameChange( IGameEvent *event );
	void HandleTeamChange( IGameEvent *event );
	void HandleChatEvent( IGameEvent *event );

	void SendMessage( int iPlayer, CUtlString &message );
	void SendMessageToAll( CUtlString &message );

	void StatsRequest( int iPlayer );
	void TopRequest( void );

private:
	CUtlMap< uint64, PlayerStatistics, unsigned short > m_PlayerStatistics;
	CUtlSortVector< SteamIDSortedByKills > m_SortedByKills;
	CUtlMap< uint64, CUtlString, unsigned short > m_NameCache;
};

CBM_MP_statistics *GetStatistics( void );

#endif // BMS_MP_STATISTICS_H
