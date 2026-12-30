//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa deathmatch game rules, base of the teamplay and co-op
//			rules. Runs the warmup / round / intermission state machine.
//
//=============================================================================//

#ifndef BM_MP_GAMERULES_H
#define BM_MP_GAMERULES_H
#ifdef _WIN32
#pragma once
#endif

#include "gamerules.h"
#include "multiplay_gamerules.h"
#include "utlhashtable.h"
#include "utlmap.h"
#include "utllinkedlist.h"
#include "UtlSortVector.h"
#include "utlstring.h"
#include "bms_warmupstate.h"
#include "bms_roundstate.h"
#include "bms_intermissionstate.h"

#define BM_DMG_TIMEBASED		0x7f8010
// Damage types that can gib corpses: crush, blast, energy beam, always-gib and buckshot. Add 0x2 for bullets.
// Defined three times: here, in bm_mp_gamerules.cpp and in bm_sp_gamerules.h for singleplayer.
#define BM_DMG_GIBCORPSE		0x20002441
#define BM_DMG_SHOWNHUD			0x774118
#define BM_DMG_NOPHYSICSFORCE	0x1
#define BM_DMG_NOBLEED			0x120000

#ifdef CLIENT_DLL
#define CBM_MP_GameRules C_BM_MP_GameRules
#define CBM_MP_GameRulesProxy C_BM_MP_GameRulesProxy

extern ConVar fraglimit;
#endif

class CBlackMesaPlayer;
struct SBodygroupOverride;

enum EBM_MP_GameRulesStates
{
	BM_MP_STATE_NONE = -1,
	BM_MP_STATE_WARMUP = 0,								// 30 s of play, then 5 s frozen
	BM_MP_STATE_UNUSED,									// never entered
	BM_MP_STATE_ROUND,
	BM_MP_STATE_INTERMISSION,							// score board, then the next map
};

#define BM_MP_SPAWNPOINT_LISTS	4

struct SSpawnPointProperties
{
	CBaseEntity		*m_pSpawnPoint;
	float			m_flLastUseTime;
};

struct PlayerReconnectionInfo
{
	float			m_flFrags;
	float			m_flDeaths;
};

class CBM_MP_GameRulesProxy : public CGameRulesProxy
{
public:
	DECLARE_CLASS( CBM_MP_GameRulesProxy, CGameRulesProxy );
	DECLARE_NETWORKCLASS();

#ifndef CLIENT_DLL
	virtual void	Activate( void );
#endif
};

class CBM_MP_GameRules : public CMultiplayRules
{
public:
	DECLARE_CLASS( CBM_MP_GameRules, CMultiplayRules );

#ifdef CLIENT_DLL
	DECLARE_CLIENTCLASS_NOBASE();
#else
	DECLARE_SERVERCLASS_NOBASE();
#endif

	struct playerPlacementScore_t
	{
		int		m_iPlayerIndex;
		int		m_iScore;
		int		m_iPlacement;
		bool	m_bTied;

		bool operator<( const playerPlacementScore_t &other ) const { return m_iScore > other.m_iScore; }
	};

	typedef CUtlSortVector< playerPlacementScore_t > PlayerPlacements_t;
	typedef CUtlLinkedList< SSpawnPointProperties *, unsigned short > SpawnPointList_t;

	CBM_MP_GameRules();
	virtual ~CBM_MP_GameRules();

#ifdef CLIENT_DLL
	// CGameRules
	virtual bool	Damage_IsTimeBased( int iDmgType ) { return ( iDmgType & BM_DMG_TIMEBASED ) != 0; }
	virtual bool	Damage_ShouldGibCorpse( int iDmgType ) { return ( iDmgType & BM_DMG_GIBCORPSE ) != 0; }
	virtual bool	Damage_ShowOnHUD( int iDmgType ) { return ( iDmgType & BM_DMG_SHOWNHUD ) != 0; }
	virtual bool	Damage_NoPhysicsForce( int iDmgType ) { return ( iDmgType & BM_DMG_NOPHYSICSFORCE ) != 0; }
	virtual bool	Damage_ShouldNotBleed( int iDmgType ) { return ( iDmgType & BM_DMG_NOBLEED ) != 0; }
	virtual int		Damage_GetTimeBased( void ) { return BM_DMG_TIMEBASED; }
	virtual int		Damage_GetShouldGibCorpse( void ) { return BM_DMG_GIBCORPSE; }
	virtual int		Damage_GetShowOnHud( void ) { return BM_DMG_SHOWNHUD; }
	virtual int		Damage_GetNoPhysicsForce( void ) { return BM_DMG_NOPHYSICSFORCE; }
	virtual int		Damage_GetShouldNotBleed( void ) { return BM_DMG_NOBLEED; }

	virtual bool	ShouldCollide( int collisionGroup0, int collisionGroup1 );
	virtual bool	IsConnectedUserInfoChangeAllowed( CBasePlayer *pPlayer );
	virtual float	CalcMaxSafeFallSpeed( void );
	virtual void	ModifySentChat( char *pBuf, int iBufSize );
#else
	// CAutoGameSystemPerFrame
	virtual void	LevelInitPostEntity( void );
	virtual void	LevelShutdownPostEntity( void );

	// CGameRules
	virtual bool	Damage_IsTimeBased( int iDmgType ) { return ( iDmgType & BM_DMG_TIMEBASED ) != 0; }
	virtual bool	Damage_ShouldGibCorpse( int iDmgType ) { return ( iDmgType & BM_DMG_GIBCORPSE ) != 0; }
	virtual bool	Damage_ShowOnHUD( int iDmgType ) { return ( iDmgType & BM_DMG_SHOWNHUD ) != 0; }
	virtual bool	Damage_NoPhysicsForce( int iDmgType ) { return ( iDmgType & BM_DMG_NOPHYSICSFORCE ) != 0; }
	virtual bool	Damage_ShouldNotBleed( int iDmgType ) { return ( iDmgType & BM_DMG_NOBLEED ) != 0; }
	virtual int		Damage_GetTimeBased( void ) { return BM_DMG_TIMEBASED; }
	virtual int		Damage_GetShouldGibCorpse( void ) { return BM_DMG_GIBCORPSE; }
	virtual int		Damage_GetShowOnHud( void ) { return BM_DMG_SHOWNHUD; }
	virtual int		Damage_GetNoPhysicsForce( void ) { return BM_DMG_NOPHYSICSFORCE; }
	virtual int		Damage_GetShouldNotBleed( void ) { return BM_DMG_NOBLEED; }

	virtual bool	ShouldCollide( int collisionGroup0, int collisionGroup1 );
	virtual bool	IsConnectedUserInfoChangeAllowed( CBasePlayer *pPlayer );
	virtual float	CalcMaxSafeFallSpeed( void );

	virtual void	Precache( void );
	virtual void	Think( void );
	virtual bool	FAllowFlashlight( void ) { return false; }
	virtual const char *GetGameDescription( void );
	virtual bool	IsSavingAllowed( void ) { return false; }
	virtual void	InitHUD( CBasePlayer *pPlayer );
	virtual void	ClientDisconnected( edict_t *pClient );
	virtual bool	ShouldCreateRagdoll( CBasePlayer *pPlayer ) const;
	virtual void	PlayerSpawn( CBasePlayer *pPlayer );
	virtual void	PlayerThink( CBasePlayer *pPlayer ) {}
	virtual bool	FPlayerCanRespawn( CBasePlayer *pPlayer );
	virtual CBaseEntity *GetPlayerSpawnSpot( CBasePlayer *pPlayer );
	virtual bool	IsSpawnPointValid( CBaseEntity *pSpot, CBasePlayer *pPlayer, bool bIgnorePlayers );
	virtual bool	ClientCommand( CBaseEntity *pEdict, const CCommand &args );
	virtual void	ClientSettingsChanged( CBasePlayer *pPlayer );
	virtual int		IPointsForKill( CBasePlayer *pAttacker, CBasePlayer *pKilled );
	virtual void	PlayerKilled( CBasePlayer *pVictim, const CTakeDamageInfo &info );
	virtual void	InitDefaultAIRelationships( void );
	virtual const char *SetDefaultPlayerTeam( CBasePlayer *pPlayer );
	virtual void	CreateStandardEntities( void );

	// CMultiplayRules
	virtual void	GoToIntermission( void );
#endif

#ifdef CLIENT_DLL
	// Only on the client, and always false
	virtual bool	Virtual_29a0b0( void ) { return false; }
	virtual bool	Virtual_29a0c0( void ) { return false; }

	virtual int		GetFragLimit( void ) const { return fraglimit.GetInt(); }
	// iPlayer is really a team number
	virtual bool	GetOverrideColors( int iPlayer, color32 (&colors)[3] ) const { return false; }
#else
	virtual int		GetFragLimit( void ) const;
	virtual bool	GetOverrideColors( int iPlayer, color32 (&colors)[3] ) const { return false; }
#endif
	virtual void	GetPlayerPlacements( PlayerPlacements_t &placements );

#ifndef CLIENT_DLL
	virtual void	Activate( void );
	virtual void	RestoreWorld( void );
	virtual void	State_Transition( EBM_MP_GameRulesStates newState );
	virtual void	SetNewRoundState( bool bNewRound );
	virtual void	OnStateEnter( EBM_MP_GameRulesStates state );
	virtual void	OnStateLeave( EBM_MP_GameRulesStates state );
	virtual void	FreezeAllPlayers( void );
	virtual void	UnfreezeAllPlayers( void );
	virtual void	ResetPlayerScores( void );
	virtual void	RespawnPlayers( void ) const;
	virtual bool	ArePlayersInSpawnPointPVS( CBaseEntity *pSpot );
	virtual SSpawnPointProperties *DetermineFavorableSpawnpoint( SSpawnPointProperties *pFirst, SSpawnPointProperties *pSecond );
	virtual int		GetFallbackSpawnpointTeam( CBlackMesaPlayer *pPlayer );
	virtual void	TriggerEndOfTheRoundAnnouncements( void );
	virtual void	SaveTeamComposition( void );
	virtual void	OnFragLimitChanged( void );
	virtual bool	CheckFragLimitReached( CBlackMesaPlayer *pPlayer );
	virtual void	OnFragLimitReached( void );
	virtual void	OnForceWin( void );
	virtual void	OverrideFragLimit( int nFragLimit );
	virtual void	SetTeamSwapOnNewRound( bool bSwap );
	virtual const char *GetOverrideCharacter( const char *pszCharacter, int iTeam ) const;
	virtual CCopyableUtlVector< SBodygroupOverride > GetOverrideBodyGroups( const char *pszCharacter, int iTeam ) const;
	virtual void	SetDropCanistersOnDeath( bool bDrop );
	virtual bool	ShouldCanistersDropOnDeath( void );
	virtual bool	ExecuteCfgFile( const char *pszFile );
	virtual void	CreateDefaultTeams( void );
	virtual void	SetupPreservedEntList( void );
	virtual bool	ShouldCreateEntity( const char *pszClassName ) const;
	virtual bool	ShouldIgnoreEntityOnCleanup( CBaseEntity *pEnt ) const;
	virtual void	SwapTeams( void );
	virtual void	UpdateTimeAnnouncements( void );
	virtual void	ClearReconnectionInformation( void );
	virtual void	BuildSpawnPointList( void );
	virtual SSpawnPointProperties *FindSpawnSpot( const SpawnPointList_t &spawnPoints, CBasePlayer *pPlayer );
	virtual int		IsEntityASpawnpoint( CBaseEntity *pEntity, bool &bIsSpawnpoint );
#endif

	EBM_MP_GameRulesStates	GetCurrentState( void ) const;
	CBM_GameRulesStateBase	*GetState( EBM_MP_GameRulesStates state ) const;
	float			GetTimeRemainingForCurrentState( void ) const;
	bool			IsInIntermission( void ) const;
	bool			IsStartingNewRound( void ) const;
	bool			IsGameUnderTimeLimit( void ) const;
	bool			IsSwappingTeams( void ) const;

protected:
	CNetworkVar( int, m_nCurrentStateId );
	CNetworkVar( int, m_nFragLimit );					// for display only, the rules read mp_fraglimit
	CNetworkVar( bool, m_bSwapTeamsOnNewRound );		// no effect
	CNetworkVarEmbedded( CBM_GameRulesStateWarmup, m_StateWarmup );
	CNetworkVarEmbedded( CBM_GameRulesStateRound, m_StateRound );
	CNetworkVarEmbedded( CBM_GameRulesStateIntermission, m_StateIntermission );

public:
#ifndef CLIENT_DLL
	CBM_GameRulesStateBase	*m_pCurrentState;
	CUtlHashtable< CUtlConstString > m_PreservedEntities;
	CUtlMap< uint64, PlayerReconnectionInfo, unsigned short > m_ReconnectionInfo;
	SpawnPointList_t m_SpawnPoints[ BM_MP_SPAWNPOINT_LISTS ];	// 0 = deathmatch, 2 = marines, 3 = scientists
	bool			m_bFragLimitOverridden;
	int				m_nLastTimeAnnouncement;
	CBasePlayer		*m_pSpawningPlayer;
	bool			m_bDropCanistersOnDeath;
	int				m_nPointsPerFrag;
#endif
};

#ifdef CLIENT_DLL
EXTERN_RECV_TABLE( DT_BM_MP_GameRules );
#else
EXTERN_SEND_TABLE( DT_BM_MP_GameRules );
#endif

inline CBM_MP_GameRules *BlackMesaMPGameRules()
{
	if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
		return static_cast< CBM_MP_GameRules * >( g_pGameRules );

	return NULL;
}

#endif // BM_MP_GAMERULES_H
