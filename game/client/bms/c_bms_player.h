//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the Black Mesa player.
//
//=============================================================================//

#ifndef C_BMS_PLAYER_H
#define C_BMS_PLAYER_H
#ifdef _WIN32
#pragma once
#endif

#include "c_baseplayer.h"

class C_BlackMesaBaseWeapon;

class C_BlackMesaPlayer : public C_BasePlayer
{
public:
	DECLARE_CLASS( C_BlackMesaPlayer, C_BasePlayer );

	C_BlackMesaBaseWeapon *GetActiveBlackMesaWeapon( void ) const;
};

inline C_BlackMesaPlayer *ToBlackMesaPlayer( C_BaseEntity *pEntity )
{
	return static_cast< C_BlackMesaPlayer * >( pEntity );
}

// The local player, or the player it is spectating in first person.
C_BasePlayer *GetLocalOrObservedPlayer( void );

#endif // C_BMS_PLAYER_H
