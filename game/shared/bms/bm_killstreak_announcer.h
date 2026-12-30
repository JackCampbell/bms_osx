//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Kill streaks and the announcer voice in multiplayer
//
//=============================================================================//

#ifndef BM_KILLSTREAK_ANNOUNCER_H
#define BM_KILLSTREAK_ANNOUNCER_H
#ifdef _WIN32
#pragma once
#endif

#include "igamesystem.h"
#include "GameEventListener.h"
#ifdef CLIENT_DLL
#include "utlqueue.h"
#endif

class CBlackMesaKillStreaks : public CAutoGameSystemPerFrame, public CGameEventListener
{
public:
	enum StreakSounds
	{
		STREAK_FIRSTBLOOD = 0,
		STREAK_DOUBLEKILL,
		STREAK_MULTIKILL,
		STREAK_MEGAKILL,
		STREAK_ULTRAKILL,
		STREAK_LUDICROUSKILL,
		STREAK_MONSTERKILL,
		STREAK_HOLYSHIT,
		STREAK_KILLINGSPREE,
		STREAK_RAMPAGE,
		STREAK_DOMINATING,
		STREAK_UNSTOPPABLE,
		STREAK_GODLIKE,
		STREAK_WICKEDSICK,
		STREAK_TIME_15MINUTES,
		STREAK_TIME_10MINUTES,
		STREAK_TIME_5MINUTES,
		STREAK_TIME_1MINUTE,
		STREAK_TIME_30SECONDS,
		STREAK_TIME_10SECONDS,
		STREAK_TIME_5SECONDS,
		STREAK_TIME_4SECONDS,
		STREAK_TIME_3SECONDS,
		STREAK_TIME_2SECONDS,
		STREAK_TIME_1SECOND,
		STREAK_GAME_WIN,
		STREAK_GAME_LOSE,
		STREAK_GAME_DRAW,
		STREAK_GAME_TIMEUP,								// never played
		STREAK_GAME_OVER,								// never played
		STREAK_PLACEMENT_FIRST,
		STREAK_PLACEMENT_SECOND,
		STREAK_PLACEMENT_THIRD,
		STREAK_TEAM_GAINEDLEAD,							// this and the next two are never played
		STREAK_TEAM_TIED,
		STREAK_TEAM_LOSTLEAD,

		STREAK_SOUND_COUNT
	};

	CBlackMesaKillStreaks();

#ifdef CLIENT_DLL
	// CAutoGameSystemPerFrame
	virtual const char *Name( void );
	virtual bool	Init( void );
	virtual void	LevelInitPreEntity( void );
	virtual void	LevelInitPostEntity( void );
	virtual void	LevelShutdownPreEntity( void );
	virtual void	Update( float frametime );

	// CGameEventListener
	virtual void	FireGameEvent( IGameEvent *event );

	const char		*IdToSoundname( StreakSounds sound );
	StreakSounds	SoundnameToId( const char *pszSoundname, bool bStripPrefix );

	bool			LoadTeamVoicePack( int iTeam );
	bool			LoadVoicePack( const char *pszFile );
	void			PlayStreakSound( const char *pszSoundname );

private:
	char			m_szVoicePack[64];
	CUtlQueue< int > m_SoundQueue;
	float			m_flSoundDurations[STREAK_SOUND_COUNT];
	float			m_flNextSoundTime;
#else
	// CAutoGameSystemPerFrame
	virtual const char *Name( void );
	virtual bool	Init( void );
	virtual void	LevelInitPreEntity( void );
	virtual void	LevelInitPostEntity( void );
	virtual void	LevelShutdownPreEntity( void );

	// CGameEventListener
	virtual void	FireGameEvent( IGameEvent *event );

	const char		*IdToSoundname( StreakSounds sound );
	StreakSounds	SoundnameToId( const char *pszSoundname, bool bStripPrefix );

	void			FireStreakSound( int iPlayer, StreakSounds sound );
	void			FireTeamSound( int iTeam, StreakSounds sound );
	void			FireSoundForSinglePlayer( int iPlayer, StreakSounds sound );
	bool			SuppressSound( StreakSounds sound );

	bool			LoadTeamVoicePack( int iTeam );
	bool			LoadVoicePack( const char *pszFile );

	void			Reset( void );
	void			ClearAllKillStreaks( void );
	void			ClearKillStreak( int iPlayer );

private:
	void			HandlePlayerDisconnect( IGameEvent *event );
	void			PostChatMessage( const char *pszMessage, CBasePlayer *pPlayer );
	void			HandlePlayerDeath( IGameEvent *event );

	struct KillStreak_t
	{
		int		m_iKills;
		float	m_flLastKillTime;
		int		m_iMultiKills;
	};

	KillStreak_t	m_KillStreaks[ MAX_PLAYERS + 1 ];	// by user ID
	bool			m_bFirstBloodAnnounced;
#endif
};

CBlackMesaKillStreaks *BlackMesaKillStreaksSystem( void );

#endif // BM_KILLSTREAK_ANNOUNCER_H
