//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: game_round_win, a map entity that ends the round with its input RoundWin. The map always changes
//			afterwards, whatever force_map_reset says.
//
//=============================================================================//

#include "cbase.h"
#include "bm_mp_gamerules.h"
#include "bm_mp_teamplay_gamerules.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CTeamplayRoundWin : public CPointEntity
{
public:
	DECLARE_CLASS( CTeamplayRoundWin, CPointEntity );
	DECLARE_DATADESC();

	CTeamplayRoundWin();

	void InputSetTeam( inputdata_t &inputdata );
	void InputRoundWin( inputdata_t &inputdata );

private:
	bool m_bForceMapReset;
	bool m_bSwitchTeamsOnWin;
	int m_iTeam;

	COutputEvent m_outputOnRoundWin;
};

BEGIN_DATADESC( CTeamplayRoundWin )
	DEFINE_KEYFIELD( m_bForceMapReset, FIELD_BOOLEAN, "force_map_reset" ),
	// No effect, swapping teams does nothing
	DEFINE_KEYFIELD( m_bSwitchTeamsOnWin, FIELD_BOOLEAN, "switch_teams" ),
	// 2 = marines, 3 = scientists
	DEFINE_KEYFIELD( m_iTeam, FIELD_INTEGER, "team" ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "SetTeam", InputSetTeam ),
	DEFINE_INPUTFUNC( FIELD_VOID, "RoundWin", InputRoundWin ),
	DEFINE_OUTPUT( m_outputOnRoundWin, "OnRoundWin" ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( game_round_win, CTeamplayRoundWin );

void CTeamplayRoundWin::InputSetTeam( inputdata_t &inputdata )
{
	m_iTeam = inputdata.value.Int();
}

void CTeamplayRoundWin::InputRoundWin( inputdata_t &inputdata )
{
	CBM_MP_GameRules *pRules = BlackMesaMPGameRules();
	if ( !pRules )
		return;

	if ( !pRules->IsStartingNewRound() )
		pRules->SetNewRoundState( m_bForceMapReset );

	pRules->SetTeamSwapOnNewRound( m_bSwitchTeamsOnWin );

	if ( pRules->IsTeamplay() )
	{
		CBM_MP_Teamplay_GameRules *pTeamRules = dynamic_cast< CBM_MP_Teamplay_GameRules * >( pRules );
		if ( pTeamRules )
			pTeamRules->OnForceWin( m_iTeam );
	}
	else
	{
		pRules->OnForceWin();
	}

	// Also sent during the warmup, when no round is ended
	m_outputOnRoundWin.FireOutput( this, this );
}

CTeamplayRoundWin::CTeamplayRoundWin()
{
}
