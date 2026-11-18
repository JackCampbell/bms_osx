//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Multiplayer warmup state.
//
//=============================================================================//

#ifndef BMS_WARMUPSTATE_H
#define BMS_WARMUPSTATE_H
#ifdef _WIN32
#pragma once
#endif

#include "bms_grstatebase.h"

#ifdef CLIENT_DLL
#define CBM_GameRulesStateWarmup C_BM_GameRulesStateWarmup
#endif

class CBM_GameRulesStateWarmup : public CBM_GameRulesStateBase
{
public:
	DECLARE_CLASS( CBM_GameRulesStateWarmup, CBM_GameRulesStateBase );
	DECLARE_EMBEDDED_NETWORKVAR();

	virtual ~CBM_GameRulesStateWarmup();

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
EXTERN_RECV_TABLE( DT_BM_GameRulesStateWarmup );
#else
EXTERN_SEND_TABLE( DT_BM_GameRulesStateWarmup );
#endif

#endif // BMS_WARMUPSTATE_H
