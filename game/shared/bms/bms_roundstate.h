//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Multiplayer round state.
//
//=============================================================================//

#ifndef BMS_ROUNDSTATE_H
#define BMS_ROUNDSTATE_H
#ifdef _WIN32
#pragma once
#endif

#include "bms_grstatebase.h"

#ifdef CLIENT_DLL
#define CBM_GameRulesStateRound C_BM_GameRulesStateRound
#endif

class CBM_GameRulesStateRound : public CBM_GameRulesStateBase
{
public:
	DECLARE_CLASS( CBM_GameRulesStateRound, CBM_GameRulesStateBase );
	DECLARE_EMBEDDED_NETWORKVAR();

	virtual ~CBM_GameRulesStateRound();

	virtual void	OnStateEnter( void );
	virtual void	OnStateThink( void );
	virtual void	OnStateLeave( void );

	virtual float	GetIntermissionTime( void ) const;
	virtual void	GoToIntermission( void );
	virtual bool	HasPostStateIntermission( void ) const;
	virtual bool	IsStateDone( void );

	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_nNextState );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_flStateDoneTime );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_bIsInIntermission );
};

#ifdef CLIENT_DLL
EXTERN_RECV_TABLE( DT_BM_GameRulesStateRound );
#else
EXTERN_SEND_TABLE( DT_BM_GameRulesStateRound );
#endif

#endif // BMS_ROUNDSTATE_H
