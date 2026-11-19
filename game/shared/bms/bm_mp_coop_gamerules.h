//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa co-op game rules (deathmatch rules plus the director).
//
//=============================================================================//

#ifndef BM_MP_COOP_GAMERULES_H
#define BM_MP_COOP_GAMERULES_H
#ifdef _WIN32
#pragma once
#endif

#include "bm_mp_gamerules.h"

#ifdef CLIENT_DLL
#define CBM_MP_Coop_GameRules C_BM_MP_Coop_GameRules
#define CBM_MP_Coop_GameRulesProxy C_BM_MP_Coop_GameRulesProxy
#endif

class CBlackMesaDirector;

class CBM_MP_Coop_GameRulesProxy : public CBM_MP_GameRulesProxy
{
public:
	DECLARE_CLASS( CBM_MP_Coop_GameRulesProxy, CBM_MP_GameRulesProxy );
	DECLARE_NETWORKCLASS();
};

class CBM_MP_Coop_GameRules : public CBM_MP_GameRules
{
public:
	DECLARE_CLASS( CBM_MP_Coop_GameRules, CBM_MP_GameRules );

#ifdef CLIENT_DLL
	DECLARE_CLIENTCLASS_NOBASE();
#else
	DECLARE_SERVERCLASS_NOBASE();
#endif

	CBM_MP_Coop_GameRules();
	virtual ~CBM_MP_Coop_GameRules();

#ifdef CLIENT_DLL
	virtual bool	IsCoOp( void );
#else
	virtual bool	IsCoOp( void ) { return true; }

	virtual void	Think( void );
	virtual bool	FPlayerCanTakeDamage( CBasePlayer *pPlayer, CBaseEntity *pAttacker, const CTakeDamageInfo &info );
	virtual int		PlayerRelationship( CBaseEntity *pPlayer, CBaseEntity *pTarget );
	virtual void	CreateStandardEntities( void );
	virtual void	OnStateEnter( EBM_MP_GameRulesStates state );
	virtual void	OnStateLeave( EBM_MP_GameRulesStates state );

	CBlackMesaDirector	*m_pDirector;
#endif
};

#endif // BM_MP_COOP_GAMERULES_H
