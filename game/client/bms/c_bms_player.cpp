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

//-----------------------------------------------------------------------------
// Purpose: The local player, or the player it is spectating in first person or chase mode.
//-----------------------------------------------------------------------------
C_BasePlayer *GetLocalOrObservedOrChasedPlayer( void )
{
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( pPlayer && ( pPlayer->GetObserverMode() == OBS_MODE_IN_EYE || pPlayer->GetObserverMode() == OBS_MODE_CHASE ) )
	{
		C_BaseEntity *pTarget = pPlayer->GetObserverTarget();
		if ( pTarget && pTarget->IsPlayer() )
			return ToBasePlayer( pTarget );
	}

	return pPlayer;
}

bool IsLocalPlayerEntity( const C_BaseEntity *pEntity )
{
	return pEntity == C_BasePlayer::GetLocalPlayer();
}

bool IsLocalOrObservedPlayer( const C_BaseEntity *pEntity )
{
	return pEntity == GetLocalOrObservedPlayer();
}

bool C_BlackMesaPlayer::IsZooming( void )
{
	return m_bZooming;
}

void C_BlackMesaPlayer::Virtual_3b2ff0( void )
{
}

void C_BlackMesaPlayer::Virtual_3b5950( void )
{
}

void C_BlackMesaPlayer::Virtual_3b21a0( void )
{
}

int C_BlackMesaPlayer::Virtual_3b2120( void )
{
	return 0;
}

void C_BlackMesaPlayer::Virtual_3b0150( void )
{
}

void C_BlackMesaPlayer::Virtual_3b2b40( void )
{
}
