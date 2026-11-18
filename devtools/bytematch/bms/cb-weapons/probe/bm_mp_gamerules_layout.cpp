// Layout and vtable probe for the multiplayer game rules and their states (retail offsets from
// the constructors, send tables and __CreateGameRules_* allocation sizes). Compile with
// PROBE_OBJ=1 and run vtcheck.py on the object for the vtables.
#include "cbase.h"
#include "bm_mp_teamplay_gamerules.h"
#include "bm_mp_coop_gamerules.h"

#define CHECK( c, m, off ) static_assert( offsetof( c, m ) == off, #c "::" #m )
static_assert( sizeof( CMultiplayRules ) == 64, "CMultiplayRules" );
static_assert( sizeof( CBM_GameRulesStateBase ) == 20, "state" );
static_assert( sizeof( CBM_MP_GameRules ) == 0x144, "CBM_MP_GameRules" );
static_assert( sizeof( CBM_MP_Teamplay_GameRules ) == 0x164, "CBM_MP_Teamplay_GameRules" );
static_assert( sizeof( CBM_MP_Coop_GameRules ) == 0x148, "CBM_MP_Coop_GameRules" );
static_assert( sizeof( CBM_MP_GameRules::playerPlacementScore_t ) == 16, "placement" );
static_assert( sizeof( CUtlMap< int, TeamColors_t, unsigned short >::Node_t ) == 24, "team colours node" );
static_assert( sizeof( CUtlMap< uint64, PlayerReconnectionInfo, unsigned short >::Node_t ) == 16, "reconnect node" );

struct StateProbe : public CBM_GameRulesStateWarmup
{
	static void Check()
	{
		CHECK( StateProbe, m_pGameRules, 4 ); CHECK( StateProbe, m_nNextState, 8 );
		CHECK( StateProbe, m_flStateDoneTime, 12 ); CHECK( StateProbe, m_bIsInIntermission, 16 );
	}
};

struct RulesProbe : public CBM_MP_Coop_GameRules
{
	static void Check()
	{
		CHECK( RulesProbe, m_nCurrentStateId, 0x40 ); CHECK( RulesProbe, m_nFragLimit, 0x44 );
		CHECK( RulesProbe, m_bSwapTeamsOnNewRound, 0x48 ); CHECK( RulesProbe, m_StateWarmup, 0x4c );
		CHECK( RulesProbe, m_StateRound, 0x60 ); CHECK( RulesProbe, m_StateIntermission, 0x74 );
		CHECK( RulesProbe, m_pCurrentState, 0x88 ); CHECK( RulesProbe, m_PreservedEntities, 0x8c );
		CHECK( RulesProbe, m_ReconnectionInfo, 0xa4 ); CHECK( RulesProbe, m_SpawnPoints, 0xc0 );
		CHECK( RulesProbe, m_bFragLimitOverridden, 0x130 ); CHECK( RulesProbe, m_nLastTimeAnnouncement, 0x134 );
		CHECK( RulesProbe, m_pLastSpawnPoint, 0x138 ); CHECK( RulesProbe, m_bDropCanistersOnDeath, 0x13c );
		CHECK( RulesProbe, m_nPointsPerFrag, 0x140 ); CHECK( RulesProbe, m_pDirector, 0x144 );
	}
};

CHECK( CBM_MP_Teamplay_GameRules, m_iForcedWinningTeam, 0x144 );
CHECK( CBM_MP_Teamplay_GameRules, m_TeamColors, 0x148 );

CBM_GameRulesStateBase::~CBM_GameRulesStateBase() {}
CBM_GameRulesStateWarmup::~CBM_GameRulesStateWarmup() {}
CBM_GameRulesStateRound::~CBM_GameRulesStateRound() {}
CBM_GameRulesStateIntermission::~CBM_GameRulesStateIntermission() {}
CBM_MP_GameRules::~CBM_MP_GameRules() {}
CBM_MP_Teamplay_GameRules::~CBM_MP_Teamplay_GameRules() {}
CBM_MP_Coop_GameRules::~CBM_MP_Coop_GameRules() {}
