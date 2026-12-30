//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: entity_player_base: the base that players defend in co-op survival
//
//=============================================================================//

#ifndef ENTITY_PLAYER_BASE_H
#define ENTITY_PLAYER_BASE_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
#include "c_basecombatcharacter.h"
#define CEntityPlayerBase C_EntityPlayerBase
#else
#include "basecombatcharacter.h"
#endif

DECLARE_AUTO_LIST( IPlayerBaseAutoList );

class CEntityPlayerBase final : public CBaseCombatCharacter, public IPlayerBaseAutoList
{
public:
	DECLARE_CLASS( CEntityPlayerBase, CBaseCombatCharacter );
	DECLARE_NETWORKCLASS();

#ifndef CLIENT_DLL
	virtual int		UpdateTransmitState( void );
	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual Class_T	Classify( void );
#endif
};

#endif // ENTITY_PLAYER_BASE_H
