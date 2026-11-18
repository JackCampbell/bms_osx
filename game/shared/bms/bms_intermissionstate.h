//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Multiplayer end-of-game intermission state.
//
//=============================================================================//

#ifndef BMS_INTERMISSIONSTATE_H
#define BMS_INTERMISSIONSTATE_H
#ifdef _WIN32
#pragma once
#endif

#include "bms_grstatebase.h"

#ifdef CLIENT_DLL
#define CBM_GameRulesStateIntermission C_BM_GameRulesStateIntermission
#endif

class CBM_GameRulesStateIntermission : public CBM_GameRulesStateBase
{
public:
	DECLARE_CLASS( CBM_GameRulesStateIntermission, CBM_GameRulesStateBase );
	DECLARE_EMBEDDED_NETWORKVAR();

	virtual ~CBM_GameRulesStateIntermission();

	virtual void	OnStateEnter( void );
	virtual void	OnStateThink( void );
	virtual void	OnStateLeave( void );

	virtual bool	IsInIntermission( void ) const;

	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_nNextState );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_flStateDoneTime );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_bIsInIntermission );
};

#ifdef CLIENT_DLL
EXTERN_RECV_TABLE( DT_BM_GameRulesStateIntermission );
#else
EXTERN_SEND_TABLE( DT_BM_GameRulesStateIntermission );
#endif

#endif // BMS_INTERMISSIONSTATE_H
