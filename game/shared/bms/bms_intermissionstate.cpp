//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: The end of the game: everybody is frozen with the score board for mp_chattime seconds, then the map changes
//
//=============================================================================//

#include "cbase.h"
#ifndef CLIENT_DLL
#include "bms_intermissionstate.h"
#include "bm_mp_gamerules.h"
#endif
#ifdef CLIENT_DLL
#include "bms_intermissionstate.h"
#endif
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"
#ifndef CLIENT_DLL
extern ConVar mp_chattime;

BEGIN_SEND_TABLE_NOBASE( CBM_GameRulesStateIntermission, DT_BM_GameRulesStateIntermission )
	SendPropFloat( SENDINFO( m_flStateDoneTime ) ),
	SendPropInt( SENDINFO( m_nNextState ) ),
	SendPropBool( SENDINFO( m_bIsInIntermission ) ),
END_SEND_TABLE()

void CBM_GameRulesStateIntermission::OnStateThink( void )
{
}

bool CBM_GameRulesStateIntermission::IsInIntermission( void ) const
{
	return true;
}

void CBM_GameRulesStateIntermission::OnStateLeave( void )
{
	CBM_MP_GameRules *pRules = dynamic_cast< CBM_MP_GameRules * >( m_pGameRules );
	if ( pRules )
	{
		pRules->ChangeLevel();
	}
}

void CBM_GameRulesStateIntermission::OnStateEnter( void )
{
	CBM_MP_GameRules *pRules = dynamic_cast< CBM_MP_GameRules * >( m_pGameRules );
	if ( pRules )
	{
		pRules->FreezeAllPlayers();
		pRules->EndMultiplayerGame();
	}

	m_flStateDoneTime = gpGlobals->curtime + mp_chattime.GetFloat();
}
#endif // !CLIENT_DLL

#ifdef CLIENT_DLL
bool CBM_GameRulesStateIntermission::IsInIntermission( void ) const
{
	return true;
}

BEGIN_RECV_TABLE_NOBASE( CBM_GameRulesStateIntermission, DT_BM_GameRulesStateIntermission )
	RecvPropFloat( RECVINFO( m_flStateDoneTime ) ),
	RecvPropInt( RECVINFO( m_nNextState ) ),
	RecvPropBool( RECVINFO( m_bIsInIntermission ) ),
END_RECV_TABLE()
#endif // CLIENT_DLL
