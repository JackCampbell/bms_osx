//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa player code shared by the client and server
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base.h"

#ifdef CLIENT_DLL
#include "c_bms_player.h"
#else
#include "bms_player.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

CBlackMesaBaseWeapon *CBlackMesaPlayer::GetActiveBlackMesaWeapon( void ) const
{
	CBaseCombatWeapon *pWeapon = GetActiveWeapon();
	if ( pWeapon && pWeapon->IsBaseCombatWeapon() )
		return static_cast< CBlackMesaBaseWeapon * >( pWeapon );

	return NULL;
}
