//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: What the warmup, round and intermission states have in common: an end time and an optional pause
//			("intermission") between the end of the state and the next one
//
//=============================================================================//

#include "cbase.h"
#include "bms_grstatebase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

CBM_GameRulesStateBase::~CBM_GameRulesStateBase()
{
#ifndef CLIENT_DLL
	m_pGameRules = NULL;
#endif
}

#ifndef CLIENT_DLL
void CBM_GameRulesStateBase::Initialize( CGameRules *pGameRules )
{
	m_pGameRules = pGameRules;
}

float CBM_GameRulesStateBase::GetIntermissionTime( void ) const
{
	return 0.0f;
}
#endif

bool CBM_GameRulesStateBase::HasPostStateIntermission( void ) const
{
	return false;
}

bool CBM_GameRulesStateBase::IsStateDone( void )
{
	return gpGlobals->curtime >= m_flStateDoneTime;
}

bool CBM_GameRulesStateBase::IsInIntermission( void ) const
{
	return m_bIsInIntermission;
}

#ifndef CLIENT_DLL
void CBM_GameRulesStateBase::GoToIntermission( void )
{
	if ( HasPostStateIntermission() && !IsInIntermission() )
	{
		m_flStateDoneTime = gpGlobals->curtime + GetIntermissionTime();
		m_bIsInIntermission = true;
	}
}
#endif

void CBM_GameRulesStateBase::AddTime( int nSeconds )
{
	m_flStateDoneTime += nSeconds;
}

void CBM_GameRulesStateBase::RemoveTime( int nSeconds )
{
	m_flStateDoneTime -= nSeconds;
}

void CBM_GameRulesStateBase::SetTimeLeft( int nSeconds )
{
	m_flStateDoneTime = gpGlobals->curtime + nSeconds;
}

CBM_GameRulesStateBase::CBM_GameRulesStateBase()
#ifndef CLIENT_DLL
	: m_pGameRules( NULL )
#endif
{
	m_nNextState = -1;
	m_flStateDoneTime = 0.0f;
	m_bIsInIntermission = false;
}

void CBM_GameRulesStateBase::SetNextState( const int &nState )
{
	m_nNextState = nState;
}

int CBM_GameRulesStateBase::GetNextState( void ) const
{
	return m_nNextState;
}

float CBM_GameRulesStateBase::GetRemainingTime( void ) const
{
	return MAX( 0.0f, m_flStateDoneTime - gpGlobals->curtime );
}
