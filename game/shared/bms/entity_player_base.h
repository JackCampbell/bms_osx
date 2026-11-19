//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Player-like character entity (entity_player_base)
//
//=============================================================================//

#ifndef ENTITY_PLAYER_BASE_H
#define ENTITY_PLAYER_BASE_H
#ifdef _WIN32
#pragma once
#endif

#include "basecombatcharacter.h"

DECLARE_AUTO_LIST( IPlayerBaseAutoList );

class CEntityPlayerBase : public CBaseCombatCharacter, public IPlayerBaseAutoList
{
public:
	DECLARE_CLASS( CEntityPlayerBase, CBaseCombatCharacter );
	DECLARE_SERVERCLASS();

	virtual int		UpdateTransmitState( void );
	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual Class_T	Classify( void );
};

#endif // ENTITY_PLAYER_BASE_H
