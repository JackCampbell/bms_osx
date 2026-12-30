//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Team deathmatch. Team 2 = marines, team 3 = scientists.
//
//=============================================================================//

#ifndef BM_MP_TEAMPLAY_GAMERULES_H
#define BM_MP_TEAMPLAY_GAMERULES_H
#ifdef _WIN32
#pragma once
#endif

#include "bm_mp_gamerules.h"
#include "Color.h"

#ifdef CLIENT_DLL
#define CBM_MP_Teamplay_GameRules C_BM_MP_Teamplay_GameRules
#define CBM_MP_Teamplay_GameRulesProxy C_BM_MP_Teamplay_GameRulesProxy
#endif

struct CBMTeamColors
{
	int				m_iTeam;
	Color			m_HudColor;
	Color			m_OverrideColor1;
	Color			m_OverrideColor2;
	Color			m_OverrideColor3;
};

class CBM_MP_Teamplay_GameRulesProxy : public CBM_MP_GameRulesProxy
{
public:
	DECLARE_CLASS( CBM_MP_Teamplay_GameRulesProxy, CBM_MP_GameRulesProxy );
	DECLARE_NETWORKCLASS();

#ifndef CLIENT_DLL
	virtual void	Activate( void );
#endif
};

class CBM_MP_Teamplay_GameRules : public CBM_MP_GameRules
{
public:
	DECLARE_CLASS( CBM_MP_Teamplay_GameRules, CBM_MP_GameRules );

#ifdef CLIENT_DLL
	DECLARE_CLIENTCLASS_NOBASE();
#else
	DECLARE_SERVERCLASS_NOBASE();
#endif

	CBM_MP_Teamplay_GameRules();
	virtual ~CBM_MP_Teamplay_GameRules();

	virtual void	LevelInitPostEntity( void );
#ifndef CLIENT_DLL
	virtual void	LevelShutdownPostEntity( void );
#endif

	virtual bool	IsTeamplay( void );

#ifndef CLIENT_DLL
	virtual void	Precache( void );
	virtual void	Think( void );
	virtual const char *GetGameDescription( void );
	virtual bool	FPlayerCanTakeDamage( CBasePlayer *pPlayer, CBaseEntity *pAttacker, const CTakeDamageInfo &info );
	virtual bool	ShouldCreateRagdoll( CBasePlayer *pPlayer ) const;
	virtual bool	FPlayerCanRespawn( CBasePlayer *pPlayer );
	virtual int		IPointsForKill( CBasePlayer *pAttacker, CBasePlayer *pKilled );
	virtual void	PlayerKilled( CBasePlayer *pVictim, const CTakeDamageInfo &info );
	virtual int		PlayerRelationship( CBaseEntity *pPlayer, CBaseEntity *pTarget );
	virtual const char *GetChatPrefix( bool bTeamOnly, CBasePlayer *pPlayer );
	virtual const char *GetChatFormat( bool bTeamOnly, CBasePlayer *pPlayer );
#endif

	// iPlayer is really a team number
	virtual bool	GetOverrideColors( int iPlayer, color32 (&colors)[3] ) const;

#ifndef CLIENT_DLL
	virtual void	Activate( void );
	virtual bool	ArePlayersInSpawnPointPVS( CBaseEntity *pSpot );
	virtual int		GetFallbackSpawnpointTeam( CBlackMesaPlayer *pPlayer );
	virtual void	TriggerEndOfTheRoundAnnouncements( void );
	virtual bool	CheckFragLimitReached( CBlackMesaPlayer *pPlayer );
	virtual const char *GetOverrideCharacter( const char *pszCharacter, int iTeam ) const;
	virtual CCopyableUtlVector< SBodygroupOverride > GetOverrideBodyGroups( const char *pszCharacter, int iTeam ) const;
	virtual int		IsEntityASpawnpoint( CBaseEntity *pEntity, bool &bIsSpawnpoint );
#endif

	virtual bool	GetTeamColor( int iTeam, Color &color ) const;
	virtual bool	ReadInTeamColors( void );
#ifdef CLIENT_DLL
	virtual const char *GetGameDescription( void );
#endif
#ifndef CLIENT_DLL
	virtual bool	ShouldBlockTeamChange( int iOldTeam, int iNewTeam ) const;
	virtual int		GetTeamWithFewestPlayers( void ) const;
	virtual int		GetHighestScoringTeam( void ) const;
#ifndef CLIENT_DLL
	using CBM_MP_GameRules::OnForceWin;
#endif
	virtual void	OnForceWin( int iWinningTeam );
	virtual void	CreateTeams( void );

	int				m_iForcedWinningTeam;
#endif
	CUtlMap< int, CBMTeamColors, unsigned short > m_TeamColors;
};

inline CBM_MP_Teamplay_GameRules *BlackMesaMPTeamplayGameRules()
{
	if ( g_pGameRules && g_pGameRules->IsMultiplayer() && g_pGameRules->IsTeamplay() )
		return static_cast< CBM_MP_Teamplay_GameRules * >( g_pGameRules );

	return NULL;
}

#endif // BM_MP_TEAMPLAY_GAMERULES_H
