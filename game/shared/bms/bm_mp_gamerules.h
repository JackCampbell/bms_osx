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
#include "utlsortvector.h"
#include "utlstring.h"
#include "bms_warmupstate.h"
#include "bms_roundstate.h"
#include "bms_intermissionstate.h"

#ifdef CLIENT_DLL
#define CBM_MP_GameRules C_BM_MP_GameRules
#define CBM_MP_GameRulesProxy C_BM_MP_GameRulesProxy
#endif

class CBlackMesaPlayer;

enum EBM_MP_GameRulesStates
{
	BM_MP_STATE_NONE = -1,
	BM_MP_STATE_WARMUP = 0,
	BM_MP_STATE_UNUSED,
	BM_MP_STATE_ROUND,
	BM_MP_STATE_INTERMISSION,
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

	// CAutoGameSystemPerFrame
	virtual void	LevelInitPostEntity( void );
	virtual void	LevelShutdownPostEntity( void );

	// CGameRules
	virtual bool	Damage_IsTimeBased( int iDmgType );
	virtual bool	Damage_ShouldGibCorpse( int iDmgType );
	virtual bool	Damage_ShowOnHUD( int iDmgType );
	virtual bool	Damage_NoPhysicsForce( int iDmgType );
	virtual bool	Damage_ShouldNotBleed( int iDmgType );
	virtual int		Damage_GetTimeBased( void );
	virtual int		Damage_GetShouldGibCorpse( void );
	virtual int		Damage_GetShowOnHud( void );
	virtual int		Damage_GetNoPhysicsForce( void );
	virtual int		Damage_GetShouldNotBleed( void );

	virtual bool	ShouldCollide( int collisionGroup0, int collisionGroup1 );
	virtual bool	IsConnectedUserInfoChangeAllowed( CBasePlayer *pPlayer );
	virtual float	CalcMaxSafeFallSpeed( void );

#ifndef CLIENT_DLL
	virtual void	Precache( void );
	virtual void	Think( void );
	virtual bool	FAllowFlashlight( void );
	virtual const char *GetGameDescription( void );
	virtual bool	IsSavingAllowed( void );
	virtual void	InitHUD( CBasePlayer *pPlayer );
	virtual void	ClientDisconnected( edict_t *pClient );
	virtual bool	ShouldCreateRagdoll( CBasePlayer *pPlayer ) const;
	virtual void	PlayerSpawn( CBasePlayer *pPlayer );
	virtual void	PlayerThink( CBasePlayer *pPlayer );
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
	// retail client slot 59 is inherited (C_MultiplayRules, returns true); 60 and 61 return false
	virtual bool	UnknownClientVirtual59( void ) { return true; }
	virtual bool	UnknownClientVirtual60( void ) { return false; }
	virtual bool	UnknownClientVirtual61( void ) { return false; }
#endif

	virtual int		GetFragLimit( void ) const;
	virtual bool	GetOverrideColors( int iPlayer, color32 (&colors)[3] ) const;

#ifdef CLIENT_DLL
	// retail client slot 64 (uses GameResources(); GetPlayerPlacements on the server)
	virtual void	UnknownClientVirtual64( void );
#endif

#ifndef CLIENT_DLL
	virtual void	GetPlayerPlacements( PlayerPlacements_t &placements );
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
	virtual int		GetOverrideBodyGroups( const char *pszCharacter, int iTeam ) const;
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
	virtual CBaseEntity *FindSpawnSpot( const SpawnPointList_t &spawnPoints, CBasePlayer *pPlayer );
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
	CNetworkVar( int, m_nFragLimit );
	CNetworkVar( bool, m_bSwapTeamsOnNewRound );
	CNetworkVarEmbedded( CBM_GameRulesStateWarmup, m_StateWarmup );
	CNetworkVarEmbedded( CBM_GameRulesStateRound, m_StateRound );
	CNetworkVarEmbedded( CBM_GameRulesStateIntermission, m_StateIntermission );

public:
#ifndef CLIENT_DLL
	CBM_GameRulesStateBase	*m_pCurrentState;
	CUtlHashtable< CUtlConstString > m_PreservedEntities;
	CUtlMap< uint64, PlayerReconnectionInfo, unsigned short > m_ReconnectionInfo;
	SpawnPointList_t m_SpawnPoints[ BM_MP_SPAWNPOINT_LISTS ];
	bool			m_bFragLimitOverridden;
	int				m_nLastTimeAnnouncement;
	SSpawnPointProperties *m_pLastSpawnPoint;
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
