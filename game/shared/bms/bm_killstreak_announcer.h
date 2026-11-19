//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Multiplayer kill streak tracking and announcements.
//
//=============================================================================//

#ifndef BM_KILLSTREAK_ANNOUNCER_H
#define BM_KILLSTREAK_ANNOUNCER_H
#ifdef _WIN32
#pragma once
#endif

class CBlackMesaKillStreaks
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
		STREAK_GAME_TIMEUP,
		STREAK_GAME_OVER,
		STREAK_PLACEMENT_FIRST,
		STREAK_PLACEMENT_SECOND,
		STREAK_PLACEMENT_THIRD,
		STREAK_TEAM_GAINEDLEAD,
		STREAK_TEAM_TIED,
		STREAK_TEAM_LOSTLEAD,

		STREAK_SOUND_COUNT
	};

	void			FireStreakSound( int iPlayer, StreakSounds sound );
	void			FireTeamSound( int iTeam, StreakSounds sound );
	void			FireSoundForSinglePlayer( int iPlayer, StreakSounds sound );
	void			ClearAllKillStreaks( void );
	void			Reset( void );
};

CBlackMesaKillStreaks *BlackMesaKillStreaksSystem( void );

#endif // BM_KILLSTREAK_ANNOUNCER_H
