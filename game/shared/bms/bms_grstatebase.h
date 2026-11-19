//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Base class of the multiplayer game rules states (warmup, round,
//			intermission). Each state is embedded in CBM_MP_GameRules and
//			networked through it.
//
//=============================================================================//

#ifndef BMS_GRSTATEBASE_H
#define BMS_GRSTATEBASE_H
#ifdef _WIN32
#pragma once
#endif

#include "networkvar.h"

class CGameRules;

#ifdef CLIENT_DLL
#define CBM_GameRulesStateBase C_BM_GameRulesStateBase
#endif

class CBM_GameRulesStateBase
{
public:
	DECLARE_CLASS_NOBASE( CBM_GameRulesStateBase );
	DECLARE_EMBEDDED_NETWORKVAR();

	CBM_GameRulesStateBase();
	virtual ~CBM_GameRulesStateBase();

#ifndef CLIENT_DLL
	virtual void	OnStateEnter( void ) = 0;
	virtual void	OnStateThink( void ) = 0;
	virtual void	OnStateLeave( void ) = 0;

	virtual float	GetIntermissionTime( void ) const;
	virtual void	GoToIntermission( void );
	virtual void	Initialize( CGameRules *pGameRules );
#endif
	virtual bool	HasPostStateIntermission( void ) const;
	virtual bool	IsInIntermission( void ) const;
	virtual bool	IsStateDone( void );
	virtual void	AddTime( int nSeconds );
	virtual void	RemoveTime( int nSeconds );
	virtual void	SetTimeLeft( int nSeconds );

	int				GetNextState( void ) const;
	void			SetNextState( const int &nState );
	float			GetRemainingTime( void ) const;

protected:
#ifndef CLIENT_DLL
	CGameRules		*m_pGameRules;
#endif

	CNetworkVarForDerived( int, m_nNextState );
	CNetworkVarForDerived( float, m_flStateDoneTime );
	CNetworkVarForDerived( bool, m_bIsInIntermission );
};

#endif // BMS_GRSTATEBASE_H
