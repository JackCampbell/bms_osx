//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: The warmup before the first round: mp_warmup_time seconds of normal play, then everybody is frozen for
//			mp_warmup_intermission_time seconds, then the round starts.
//
//=============================================================================//

#include "cbase.h"
#ifndef CLIENT_DLL
#include "bms_warmupstate.h"
#include "bm_mp_gamerules.h"
#endif
#ifdef CLIENT_DLL
#include "bms_warmupstate.h"
#endif
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"
#ifndef CLIENT_DLL
static ConVar mp_warmup_time( "mp_warmup_time", "30", FCVAR_GAMEDLL|FCVAR_NOTIFY, "Length of the warm up round in seconds.", true, 0.0f, false, 0.0f );
static ConVar mp_warmup_intermission_time( "mp_warmup_intermission_time", "5", FCVAR_GAMEDLL|FCVAR_NOTIFY, "Post-warmup freeze time in seconds.", true, 0.0f, false, 0.0f );

BEGIN_SEND_TABLE_NOBASE( CBM_GameRulesStateWarmup, DT_BM_GameRulesStateWarmup )
	SendPropFloat( SENDINFO( m_flStateDoneTime ) ),
	SendPropInt( SENDINFO( m_nNextState ) ),
	SendPropBool( SENDINFO( m_bIsInIntermission ) ),
END_SEND_TABLE()

void CBM_GameRulesStateWarmup::OnStateEnter( void )
{
	m_flStateDoneTime = gpGlobals->curtime + mp_warmup_time.GetFloat();
	m_bIsInIntermission = false;

	IGameEvent *event = gameeventmanager->CreateEvent( "warmup_start" );
	gameeventmanager->FireEvent( event );
}

void CBM_GameRulesStateWarmup::OnStateLeave( void )
{
}

float CBM_GameRulesStateWarmup::GetIntermissionTime( void ) const
{
	return mp_warmup_intermission_time.GetFloat();
}

bool CBM_GameRulesStateWarmup::HasPostStateIntermission( void ) const
{
	return true;
}

bool CBM_GameRulesStateWarmup::IsStateDone( void )
{
	return IsInIntermission() && GetRemainingTime() <= 0.0f;
}

void CBM_GameRulesStateWarmup::OnStateThink( void )
{
	if ( !IsInIntermission() && GetRemainingTime() <= 0.0f )
	{
		GoToIntermission();
	}
}

void CBM_GameRulesStateWarmup::GoToIntermission( void )
{
	BaseClass::GoToIntermission();

	CBM_MP_GameRules *pRules = BlackMesaMPGameRules();
	if ( pRules )
	{
		pRules->FreezeAllPlayers();
	}
}
#endif // !CLIENT_DLL

#ifdef CLIENT_DLL
bool CBM_GameRulesStateWarmup::HasPostStateIntermission( void ) const
{
	return true;
}

BEGIN_RECV_TABLE_NOBASE( CBM_GameRulesStateWarmup, DT_BM_GameRulesStateWarmup )
	RecvPropFloat( RECVINFO( m_flStateDoneTime ) ),
	RecvPropInt( RECVINFO( m_nNextState ) ),
	RecvPropBool( RECVINFO( m_bIsInIntermission ) ),
END_RECV_TABLE()

bool CBM_GameRulesStateWarmup::IsStateDone( void )
{
	return IsInIntermission() && GetRemainingTime() <= 0.0f;
}
#endif // CLIENT_DLL
