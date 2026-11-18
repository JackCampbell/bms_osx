//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the Black Mesa player.
//
//=============================================================================//

#include "cbase.h"
#include "c_bms_player.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Purpose: The local player, or the player it is spectating in first person.
//-----------------------------------------------------------------------------
C_BasePlayer *GetLocalOrObservedPlayer( void )
{
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer || pPlayer->GetObserverMode() != OBS_MODE_IN_EYE )
		return pPlayer;

	C_BaseEntity *pTarget = pPlayer->GetObserverTarget();
	if ( !pTarget || !pTarget->IsPlayer() )
		return pPlayer;

	return ToBasePlayer( pTarget );
}
