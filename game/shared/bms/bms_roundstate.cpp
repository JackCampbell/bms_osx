//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: The round itself. It starts with a clean map, zero scores and everybody respawned, and ends on
//			mp_timelimit, mp_fraglimit or a game_round_win entity. Normally the map changes after one round.
//
//=============================================================================//

#include "cbase.h"
#ifndef CLIENT_DLL
#include "bms_roundstate.h"
#include "bm_mp_gamerules.h"
#include "bms_mp_statistics.h"
#endif
#ifdef CLIENT_DLL
#include "bms_roundstate.h"
#include "bm_mp_gamerules.h"
#endif
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"
#ifndef CLIENT_DLL

extern ConVar mp_timelimit;

// Only used when this round is followed by another one
static ConVar mp_round_intermission_time( "mp_round_intermission_time", "10", FCVAR_GAMEDLL|FCVAR_NOTIFY|FCVAR_REPLICATED, "Time to wait between round changes (in seconds)", true, 0.0f, false, 0.0f );

BEGIN_SEND_TABLE_NOBASE( CBM_GameRulesStateRound, DT_BM_GameRulesStateRound )
	SendPropFloat( SENDINFO( m_flStateDoneTime ) ),
	SendPropInt( SENDINFO( m_nNextState ) ),
	SendPropBool( SENDINFO( m_bIsInIntermission ) ),
END_SEND_TABLE()

void CBM_GameRulesStateRound::OnStateThink( void )
{
}

float CBM_GameRulesStateRound::GetIntermissionTime( void ) const
{
	return mp_round_intermission_time.GetFloat();
}

void CBM_GameRulesStateRound::OnStateLeave( void )
{
	CBM_MP_GameRules *pRules = dynamic_cast< CBM_MP_GameRules * >( m_pGameRules );
	pRules->TriggerEndOfTheRoundAnnouncements();
	pRules->SaveTeamComposition();

	GetStatistics()->TopRequest();
}

bool CBM_GameRulesStateRound::HasPostStateIntermission( void ) const
{
	return GetNextState() == BM_MP_STATE_ROUND;
}

void CBM_GameRulesStateRound::OnStateEnter( void )
{
	CBM_MP_GameRules *pRules = dynamic_cast< CBM_MP_GameRules * >( m_pGameRules );
	if ( pRules )
	{
		pRules->RestoreWorld();
		pRules->UnfreezeAllPlayers();
		pRules->ResetPlayerScores();
		pRules->RespawnPlayers();

		// mp_timelimit is in seconds here, not minutes
		if ( mp_timelimit.GetFloat() > 0.0f )
		{
			m_flStateDoneTime = gpGlobals->curtime + mp_timelimit.GetFloat();
		}
		else
		{
			// No time limit: this time is ignored (IsStateDone)
			m_flStateDoneTime = gpGlobals->curtime + 5.0f;
		}
	}

	IGameEvent *event = gameeventmanager->CreateEvent( "round_start" );
	event->SetInt( "fraglimit", pRules->GetFragLimit() );
	event->SetInt( "timelimit", (int)GetRemainingTime() );
	event->SetString( "objective", pRules->GetGameDescription() );
	gameeventmanager->FireEvent( event );

	m_bIsInIntermission = false;

	GetStatistics()->TopRequest();
}

void CBM_GameRulesStateRound::GoToIntermission( void )
{
	BaseClass::GoToIntermission();

	CBM_MP_GameRules *pRules = BlackMesaMPGameRules();
	if ( pRules )
	{
		pRules->FreezeAllPlayers();
	}
}

bool CBM_GameRulesStateRound::IsStateDone( void )
{
	if ( HasPostStateIntermission() )
	{
		return IsInIntermission() && GetRemainingTime() <= 0.0f;
	}

	CBM_MP_GameRules *pRules = BlackMesaMPGameRules();
	if ( pRules && !pRules->IsGameUnderTimeLimit() )
		return false;

	return BaseClass::IsStateDone();
}
#endif // !CLIENT_DLL

#ifdef CLIENT_DLL
static ConVar mp_round_intermission_time( "mp_round_intermission_time", "10", FCVAR_GAMEDLL|FCVAR_NOTIFY|FCVAR_REPLICATED, "Time to wait between round changes (in seconds)", true, 0.0f, false, 0.0f );

bool CBM_GameRulesStateRound::HasPostStateIntermission( void ) const
{
	return GetNextState() == BM_MP_STATE_ROUND;
}

BEGIN_RECV_TABLE_NOBASE( CBM_GameRulesStateRound, DT_BM_GameRulesStateRound )
	RecvPropFloat( RECVINFO( m_flStateDoneTime ) ),
	RecvPropInt( RECVINFO( m_nNextState ) ),
	RecvPropBool( RECVINFO( m_bIsInIntermission ) ),
END_RECV_TABLE()

bool CBM_GameRulesStateRound::IsStateDone( void )
{
	if ( HasPostStateIntermission() )
	{
		return IsInIntermission() && GetRemainingTime() <= 0.0f;
	}

	CBM_MP_GameRules *pRules = BlackMesaMPGameRules();
	if ( pRules && !pRules->IsGameUnderTimeLimit() )
		return false;

	return BaseClass::IsStateDone();
}
#endif // CLIENT_DLL
